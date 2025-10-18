CC = gcc
CFLAGS = -I./tinycrypt/lib/include -DuECC_POSIX
SRCDIR = tinycrypt/lib/source
SRC = $(wildcard $(SRCDIR)/*.c) verify.c
OBJ = $(SRC:.c=.o)
TARGET = verify.exe

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)