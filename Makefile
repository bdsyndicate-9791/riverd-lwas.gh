CC=gcc
CFLAGS=-D_GNU_SOURCE -Wall -Wextra -std=c99
LDFLAGS=

SOURCES=riverd.c logging.c resource_control.c utils.c config.c http_protocol.c protocol_selector.c plugin_manager.c http2_plugin.c communication_layer.c worker_selector.c protocol_router.c
OBJECTS=$(SOURCES:.c=.o)
TARGET=riverd

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

install: $(TARGET)
	cp $(TARGET) /usr/local/bin/

.PHONY: all clean install