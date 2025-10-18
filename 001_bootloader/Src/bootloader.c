#include <stddef.h>
#include <string.h>

#include "min_bsp.h"
#include "tinycrypt/sha256.h"
#include "tinycrypt/ecc.h"
#include "tinycrypt/ecc_dsa.h"
#include "public_key.h"
#include "bootloader_port.h"


#define CHUNK_ACK	0xAA
#define COMMAND_ACK	0xBB
#define CHUNK_SIZE_WORDS 1024
#define BUFFLEN 128

char cmd[BUFFLEN];
uint32_t firmware_buffer[CHUNK_SIZE_WORDS];

/*Application start address from linker script*/
extern uint32_t _app_start;

typedef enum
{
	LS_COMMANDS = 0U,
	LS_WAIT_FOR_HEADER,
	LS_READ_CHUNK,
	LS_DONE
} Loader_State_t;


static void attempt_autoboot()
{
	console_write("\r\n\r\n");
	console_write("====================MiniBOOT====================\r\n");
	console_write("Attempting auto boot. Press any key to escape...\r\n");
	console_write("Auto boot in  ");
	for (int i=3; i>=0; i--)
	{
		console_write("\b");
		console_write_ch(i+'0');

		char c;
		if (console_read(&c, 1000) == DEV_OK)
		{
			console_write("\r\nAuto boot aborted\r\n");
			return;
		}
	}
	console_write("\r\n");

	console_write("Starting application...\r\n");
	bsp_disable();
	autoboot((uint32_t)&_app_start);
}

static void process_command(char* buff, Loader_State_t *state)
{
	if (strcmp(buff, "upload")==0)
	{
		console_write_ch(COMMAND_ACK);
		*state = LS_WAIT_FOR_HEADER;
	}
	else if (strcmp(buff, "boot")==0)
	{
		console_write("Starting application...\r\n");
		bsp_disable();
		autoboot((uint32_t)&_app_start);
	}
}

static int verify_firmware(uint8_t* firmware_address, uint32_t firmware_len)
{
	uint32_t payload_len = firmware_len-64;

	struct tc_sha256_state_struct sha;
	uint8_t hash_calc[TC_SHA256_DIGEST_SIZE];

	tc_sha256_init(&sha);
	tc_sha256_update(&sha, firmware_address, payload_len);
	tc_sha256_final(hash_calc, &sha);

	int rc = uECC_verify(
		FW_PUBKEY_P256,
		hash_calc, 32,
		firmware_address+payload_len,
		uECC_secp256r1()
	);

	return rc;
}

void bootloader_main()
{
	bsp_init();

	delay_ms(500);
	attempt_autoboot();

	Dev_Status_t status;
	Loader_State_t state = LS_COMMANDS;

	uint32_t firmware_size_words=0;
	uint32_t firmware_size_cnt = 4;


	uint32_t chunk_cnt = 0;
	uint32_t chunk_byte_cnt = 0;
	uint32_t chunk_size_words = 0;
	uint32_t read_firmware_words = 0;
	uint32_t app_flash_origin = (uint32_t)&_app_start;

	while(1)
	{
		switch(state)
		{
			case LS_COMMANDS:
				status = console_read_str(cmd, 100);
				if (status == DEV_OK)
				{
					process_command(cmd, &state);
				}

				if (state==LS_WAIT_FOR_HEADER)
				{
					firmware_size_words = 0;
					firmware_size_cnt = 4;
				}
				break;

			case LS_WAIT_FOR_HEADER:
				char byte;
				status = console_read(&byte, 100);
				if (status == DEV_OK)
				{
					firmware_size_words = (firmware_size_words<<8)+byte;
					firmware_size_cnt--;
					if (firmware_size_cnt == 0)
					{
						flash_erase(app_flash_origin, firmware_size_words);

						console_write_ch((uint8_t)(CHUNK_SIZE_WORDS>>24));
						console_write_ch((uint8_t)(CHUNK_SIZE_WORDS>>16));
						console_write_ch((uint8_t)(CHUNK_SIZE_WORDS>>8));
						console_write_ch((uint8_t)(CHUNK_SIZE_WORDS));

						if (firmware_size_words < CHUNK_SIZE_WORDS)
						{
							chunk_size_words = firmware_size_words;
						}
						else
						{
							chunk_size_words = CHUNK_SIZE_WORDS;
						}

						chunk_cnt = 0;
						chunk_byte_cnt = 0;
						read_firmware_words = 0;

						state = LS_READ_CHUNK;
					}
				}
				break;

			case LS_READ_CHUNK:
				status = console_read(((char*)firmware_buffer)+chunk_byte_cnt, 1);
				if (status == DEV_OK)
				{
					chunk_byte_cnt++;
					if (chunk_byte_cnt == chunk_size_words*4)
					{
						flash_write(app_flash_origin + chunk_cnt*CHUNK_SIZE_WORDS*4, firmware_buffer, chunk_size_words);

						chunk_byte_cnt = 0;
						chunk_cnt++;
						read_firmware_words += chunk_size_words;

						console_write_ch(CHUNK_ACK);
						if (read_firmware_words == firmware_size_words)
						{
							if (verify_firmware((uint8_t*)app_flash_origin, firmware_size_words*4))
							{
								console_write("Firmware verified.\r\n");
							}
							else
							{
								console_write("Firmware not verified.\r\n");
							}

							state = LS_COMMANDS;
						}
						else
						{
							if (firmware_size_words - read_firmware_words > CHUNK_SIZE_WORDS)
							{
								chunk_size_words = CHUNK_SIZE_WORDS;
							}
							else
							{
								chunk_size_words = firmware_size_words - read_firmware_words;
							}
						}

					}
				}
				break;

			default: break;
		}
	}
}
