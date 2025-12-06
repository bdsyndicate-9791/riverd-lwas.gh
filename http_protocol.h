#ifndef HTTP_PROTOCOL_H
#define HTTP_PROTOCOL_H

#include "types.h"

// Definición de estructuras para representar mensajes HTTP
typedef enum {
    HTTP_GET,
    HTTP_POST,
    HTTP_PUT,
    HTTP_DELETE,
    HTTP_HEAD,
    HTTP_OPTIONS,
    HTTP_PATCH,
    HTTP_CONNECT,
    HTTP_TRACE,
    HTTP_UNKNOWN
} http_method_t;

typedef enum {
    HTTP_1_0,
    HTTP_1_1,
    HTTP_2_0,
    HTTP_UNKNOWN_VERSION
} http_version_t;

typedef struct {
    http_method_t method;
    char uri[2048];  // URI de la solicitud
    http_version_t version;
    char **headers;  // Array de strings de headers
    int num_headers;
    char *body;      // Cuerpo del mensaje
    size_t body_len;
} http_request_t;

typedef struct {
    int status_code;
    char *reason_phrase;
    http_version_t version;
    char **headers;  // Array de strings de headers
    int num_headers;
    char *body;      // Cuerpo del mensaje
    size_t body_len;
} http_response_t;

// Variables globales para configuración de protocolo
extern size_t g_max_request_size;
extern size_t g_max_header_size;
extern int g_max_headers_count;

// Prototipos de funciones
http_request_t* parse_http_request(const char* data, size_t len);
void free_http_request(http_request_t* request);
int validate_http_request(const http_request_t* request);
int is_valid_method(const char* method_str);
http_method_t get_method_from_string(const char* method_str);
int is_valid_uri(const char* uri);

// Función para verificación básica de protocolo (equivalente a la función anterior)
int is_valid_http_request(const char* data, size_t len);

#endif