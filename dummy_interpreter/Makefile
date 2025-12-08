# Makefile para compilar el dummy interpreter de WebASM (sin extensión)

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
SOURCE_INTERPRETER = dummy_interpreter.c
TARGET_INTERPRETER = dummy_interpreter

all: $(TARGET_INTERPRETER)

$(TARGET_INTERPRETER): $(SOURCE_INTERPRETER)
	$(CC) $(CFLAGS) -o $(TARGET_INTERPRETER) $(SOURCE_INTERPRETER)

clean:
	rm -f $(TARGET_INTERPRETER)

install: $(TARGET_INTERPRETER)
	cp $(TARGET_INTERPRETER) /usr/local/bin/

.PHONY: all clean install