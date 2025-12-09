#include "response_handler.h"
#include "logging.h"
#include "utils.h"
#include <string.h>
#include <stdio.h>

// Función para crear mensajes de error HTTP según el protocolo
char* create_error_response_for_protocol(int protocol_type, int error_code, size_t* response_len) {
    if (!response_len) return NULL;
    
    const char* protocol_str;
    switch (protocol_type) {
        case 2:  // HTTP/2
            protocol_str = "HTTP/2.0";
            break;
        case 1:  // HTTP/1.1
        default:
            protocol_str = "HTTP/1.1";
            break;
    }
    
    const char* error_description;
    switch (error_code) {
        case 400:
            error_description = HTTP_ERROR_400;
            break;
        case 413:
            error_description = HTTP_ERROR_413;
            break;
        case 503:
            error_description = HTTP_ERROR_503;
            break;
        default:
            error_description = "Unknown Error";
            break;
    }
    
    // Crear el mensaje de error
    char error_response[512];
    snprintf(error_response, sizeof(error_response),
             "%s %d %s\r\nContent-Length: 0\r\nConnection: close\r\n\r\n",
             protocol_str, error_code, error_description);
    
    *response_len = strlen(error_response);
    
    // Asignar memoria y copiar la respuesta
    char* response = malloc(*response_len + 1);
    if (!response) {
        if (g_logging_enabled) {
            write_log(3, "Error al asignar memoria para respuesta de error");
        }
        return NULL;
    }
    
    strcpy(response, error_response);
    return response;
}

// Función para enviar respuesta al cliente según el protocolo
int send_response_to_client_by_protocol(int client_socket, 
                                       protocol_router_response_t* http_response, 
                                       protocol_router_request_t* original_request) {
    if (!http_response || !original_request) {
        return -1;
    }
    
    // Si hay una respuesta estructurada, usarla
    if (http_response->raw_data && http_response->length > 0) {
        return process_response_by_protocol(client_socket, 
                                         http_response->raw_data, 
                                         http_response->length,
                                         original_request);
    }
    
    return -1;
}

// Función para procesar respuesta según el protocolo del cliente
int process_response_by_protocol(int client_socket,
                               const char* raw_response_data, 
                               size_t response_length,
                               protocol_router_request_t* original_request) {
    if (!raw_response_data || response_length == 0 || !original_request) {
        return -1;
    }
    
    // Por ahora, enviar la respuesta tal como está
    // En una implementación más completa, aquí se adaptaría la respuesta
    // según el protocolo del cliente (HTTP/1.1, HTTP/2, etc.)
    ssize_t sent = send(client_socket, raw_response_data, response_length, 0);
    if (sent != (ssize_t)response_length) {
        if (g_logging_enabled) {
            write_log(3, "Error al enviar respuesta al cliente: %s", strerror(errno));
        }
        return -1;
    }
    
    return 0;
}