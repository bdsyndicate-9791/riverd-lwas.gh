#ifndef PROTOCOL_SELECTOR_H
#define PROTOCOL_SELECTOR_H

#include "types.h"
#include "http_protocol.h"

// Tipos de protocolo soportados
typedef enum {
    PROTO_HTTP_1_1,
    PROTO_HTTP_2,
    PROTO_UNKNOWN
} protocol_type_t;

// Estructura para representar un protocolo
typedef struct {
    protocol_type_t type;
    void* protocol_data;  // Datos específicos del protocolo
    int (*parse_request)(const char* data, size_t len, void** request);
    int (*validate_request)(void* request);
    void (*free_request)(void* request);
    int (*send_response)(int socket_fd, void* response);
} protocol_handler_t;

// Prototipos de funciones
protocol_handler_t* select_protocol_handler(const char* protocol_version);
int is_http_version_supported(const char* version);
char** parse_supported_versions(const char* versions_str, int* count);
void free_supported_versions(char** versions, int count);
int initialize_protocol_system();
void cleanup_protocol_system();

#endif