CC=gcc
CFLAGS=-D_GNU_SOURCE -Wall -Wextra -std=c99
LDFLAGS=

# Archivos para la aplicación principal
SOURCES=riverd.c logging.c resource_control.c utils.c config.c http_protocol.c protocol_selector.c plugin_manager.c http2_plugin.c multipart_plugin.c communication_layer.c worker_manager.c worker_selector.c protocol_router.c response_handler.c client_connection_handler.c
LIB_OBJECTS=$(SOURCES:.c=.o)

# Archivo de prueba
TEST_SOURCE=test_multipart_simple.c
TEST_OBJECT=test_multipart_simple.o
TEST_TARGET=test_multipart_simple

all: riverd

riverd: $(LIB_OBJECTS)
	$(CC) $(LIB_OBJECTS) -o riverd $(LDFLAGS)

# Compilar objeto de prueba
$(TEST_OBJECT): $(TEST_SOURCE)
	$(CC) $(CFLAGS) -c $(TEST_SOURCE) -o $(TEST_OBJECT)

# Compilar la prueba con dependencias necesarias
test: $(TEST_OBJECT) utils.o logging.o communication_layer.o
	$(CC) $(TEST_OBJECT) utils.o logging.o communication_layer.o -o $(TEST_TARGET) $(LDFLAGS)
	
# Compilar objetos individuales
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Limpiar archivos objeto
clean:
	rm -f $(LIB_OBJECTS) $(TEST_OBJECT) $(TEST_TARGET) riverd

# Instalar
install: riverd
	cp riverd /usr/local/bin/

.PHONY: all clean install test