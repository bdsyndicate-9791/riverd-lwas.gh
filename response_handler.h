#ifndef RESPONSE_HANDLER_H
#define RESPONSE_HANDLER_H

#include "types.h"
#include "protocol_router.h"

// Tipos de error HTTP comunes
#define HTTP_ERROR_400 "Bad Request"
#define HTTP_ERROR_413 "Payload Too Large"
#define HTTP_ERROR_503 "Service Unavailable"

// Función para crear mensajes de error HTTP según el protocolo
char* create_error_response_for_protocol(int protocol_type, int error_code, size_t* response_len);

// Función para enviar respuesta al cliente según el protocolo
int send_response_to_client_by_protocol(int client_socket, 
                                       protocol_router_response_t* http_response, 
                                       protocol_router_request_t* original_request);

// Función para procesar respuesta según el protocolo del cliente
int process_response_by_protocol(int client_socket,
                               const char* raw_response_data, 
                               size_t response_length,
                               protocol_router_request_t* original_request);

#endif