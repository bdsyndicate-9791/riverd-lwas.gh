# Makefile para compilar el worker en C de WebASM con extensión .bin

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
SOURCE_C = worker_en_c.c
TARGET_C = worker_en_c.bin

all: $(TARGET_C)

$(TARGET_C): $(SOURCE_C)
	$(CC) $(CFLAGS) -o $(TARGET_C) $(SOURCE_C)

clean:
	rm -f $(TARGET_C)

install: $(TARGET_C)
	cp $(TARGET_C) /usr/local/bin/

.PHONY: all clean install