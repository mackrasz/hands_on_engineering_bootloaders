import serial
import threading
import sys
import queue
import time

running = False
state = "Console"
console_queue = queue.Queue()
rx_queue = queue.Queue()
tx_queue = queue.Queue()
buffer = []

def serial_receive(ser):
    global running, rx_queue
    
    while running:
        try:
            byte = ser.read(1)
            if byte:
                rx_queue.put(byte)
        except Exception as e:
            print(f"Receive error: {e}")

def serial_transmit(ser):
    global running, tx_queue
    while running:
        try:
            data = tx_queue.get(block=True, timeout=0.1)
            if data:
                if type(data) is str:
                    ser.write(bytes(data, encoding='ascii'))
                    ser.write(bytes([0]))
                else:
                    ser.write(data)
        except queue.Empty:
            pass
        except Exception as e:
            print(f"Transmit error: {e}")
            break

def console():
    global console_queue
    while True:
        try:
            line = sys.stdin.readline()
            if line:
                if line=="\n":
                    console_queue.put(line)
                else:
                    console_queue.put(line.strip())
        except Exception as e:
            print(f"Error: {e}")

def execute_command(cmd, args):
    global running, tx_queue, state, buffer
    if cmd=="exit":
        running = False
    elif cmd=="upload":
        state="UploadAck"
        if len(args)!=1:
            print("Invalid arguments for upload command")
            return
        
        with open(args[0], "rb") as f:
            buffer = f.read()
        print(f"Loaded {len(buffer)} bytes from app.bin")
        tx_queue.put(cmd)
    else:
        tx_queue.put(cmd)

def main():

    global running, console_queue, rx_queue, tx_queue, state

    if len(sys.argv)>1:
        port_name = sys.argv[1]
    else:
        port_name = "COM5"
    baud_rate = 115200

    try:
        ser = serial.Serial(port_name, baud_rate, timeout=0.01)
        print(f"Connected with {port_name} with baud rate {baud_rate}")
    except Exception as e:
        print(f"Failed to open port {port_name}: {e}")
        sys.exit(1)

    running = True

    read_thread = threading.Thread(target=serial_receive, args=(ser,))
    write_thread = threading.Thread(target=serial_transmit, args=(ser,))
    console_thread = threading.Thread(target=console, daemon=True)

    read_thread.start()
    write_thread.start()
    console_thread.start()

    state = "Console"
    buffer_ptr = 0
    chunk_size_words = 64
    chunk_size_bytes = 256
    chunk_size_bytes_cnt = 0

    while (running):
        try:
            if state=="Console":
                try:
                    user_command = console_queue.get(block=False)
                    if user_command:
                        parts = user_command.split()
                        if len(parts)==0:
                            execute_command(" ", [])
                        else:
                            cmd = parts[0]
                            args = parts[1:] if len(parts) > 1 else []
                            execute_command(cmd, args)
                except queue.Empty:
                    pass

                try:
                    rx_byte = rx_queue.get(block=False)
                    if rx_byte:
                        rx_byte = rx_byte.decode('ascii', errors='replace')
                        print(rx_byte, end="", flush=True)
                except queue.Empty:
                    pass

            elif state=="UploadAck":
                try:
                    rx_byte = rx_queue.get(block=False)
                    if rx_byte:
                        if rx_byte[0] == 0xBB:
                            state = "Upload"
                        else:
                            print("Error: No acknowledged by device.")
                            state = "Console"
                except queue.Empty:
                    pass

            elif state=="Upload":
                chunk_size_words = 0
                chunk_size_bytes_cnt = 0
                state = "ReadChunkSize"
                tx_queue.put((len(buffer)//4).to_bytes(4, 'big'))

            elif state=="ReadChunkSize":
                try:
                    rx_byte = rx_queue.get(block=False)
                    if rx_byte:
                        chunk_size_words = chunk_size_words*256 + rx_byte[0]
                        chunk_size_bytes = chunk_size_words*4
                        chunk_size_bytes_cnt += 1
                        if chunk_size_bytes_cnt == 4:
                            print(f"Getting chunk size from the device: {chunk_size_bytes}B")
                            state = "SendChunk"
                            buffer_ptr = 0
                except queue.Empty:
                    pass

            elif state=="SendChunk":
                if len(buffer) - buffer_ptr < chunk_size_bytes:
                    tx_queue.put(buffer[buffer_ptr:], block=False)
                    buffer_ptr = len(buffer)
                else:
                    tx_queue.put(buffer[buffer_ptr:buffer_ptr+chunk_size_bytes])
                    buffer_ptr += chunk_size_bytes

                print(f"Sent {buffer_ptr}/{len(buffer)} bytes")

                state = "WaitForAck"
            
            elif state=="WaitForAck":
                try:
                    rx_byte = rx_queue.get(block=False)
                    if rx_byte:
                        if rx_byte[0] == 0xAA:
                            if buffer_ptr == len(buffer):
                                print("Firmware sent.")
                                state = "Console"
                            else:
                                state = "SendChunk"
                        else:
                            print("Error: Data chunk not acknowledged by device.")
                            state="Console"
                except queue.Empty:
                    pass
        except Exception as e:
            state = "Console"
            print(f"Error: {e}")


    print("Closing...")

    write_thread.join()
    read_thread.join()

    ser.close()
    print("Serial port closed")

if __name__ == "__main__":
    main()