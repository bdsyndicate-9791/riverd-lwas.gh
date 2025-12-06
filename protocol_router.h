#ifndef PROTOCOL_ROUTER_H
#define PROTOCOL_ROUTER_H

#include "types.h"

/**
 * @brief Estructura para representar una solicitud HTTP entrante para el router de protocolos
 */
typedef struct {
    char* raw_data;              // Datos brutos de la solicitud
    size_t length;               // Longitud de los datos
    char http_version[16];       // Versión HTTP (HTTP/1.1, HTTP/2, etc.)
    int protocol_type;           // Tipo de protocolo (1 para HTTP/1.1, 2 para HTTP/2)
} protocol_router_request_t;

/**
 * @brief Estructura para representar una respuesta HTTP para el router de protocolos
 */
typedef struct {
    char* raw_data;              // Datos brutos de la respuesta
    size_t length;               // Longitud de los datos
    char http_version[16];       // Versión HTTP de la respuesta
    int protocol_type;           // Tipo de protocolo (1 para HTTP/1.1, 2 para HTTP/2)
} protocol_router_response_t;

/**
 * @brief Identifica el protocolo de una solicitud HTTP entrante
 * 
 * @param request_buffer Buffer con la solicitud
 * @param request_len Longitud del buffer
 * @param detected_protocol Puntero para almacenar el protocolo detectado
 * @return 0 en éxito, -1 en error
 */
int detect_protocol(const char* request_buffer, size_t request_len, int* detected_protocol);

/**
 * @brief Crea una representación estructurada de una solicitud HTTP
 *
 * @param raw_request Datos brutos de la solicitud
 * @param request_len Longitud de los datos
 * @return protocol_router_request_t* Puntero a la solicitud estructurada, NULL en error
 */
protocol_router_request_t* create_http_request(const char* raw_request, size_t request_len);

/**
 * @brief Libera recursos de una solicitud HTTP del router de protocolos
 *
 * @param request Puntero a la solicitud a liberar
 */
void free_protocol_router_request(protocol_router_request_t* request);

/**
 * @brief Adapta la solicitud HTTP para ser procesada por un worker
 *
 * @param request Solicitud HTTP entrante
 * @return char* Solicitud adaptada para el worker, NULL en error
 */
char* adapt_request_for_worker(const protocol_router_request_t* request);

/**
 * @brief Adapta la respuesta del worker al protocolo correspondiente
 *
 * @param worker_response Respuesta del worker
 * @param original_request Solicitud original para contexto
 * @return protocol_router_response_t* Respuesta adaptada al protocolo original, NULL en error
 */
protocol_router_response_t* adapt_response_for_client(const char* worker_response, const protocol_router_request_t* original_request);

#endif