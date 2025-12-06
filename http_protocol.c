#include "http_protocol.h"
#include "logging.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Variables globales para configuración de protocolo
size_t g_max_request_size = 1048576;  // 1MB por defecto
size_t g_max_header_size = 8192;     // 8KB por defecto
int g_max_headers_count = 100;    // 100 headers máximos

// Función para convertir string de método a enum
http_method_t get_method_from_string(const char* method_str) {
    if (strcmp(method_str, "GET") == 0) return HTTP_GET;
    if (strcmp(method_str, "POST") == 0) return HTTP_POST;
    if (strcmp(method_str, "PUT") == 0) return HTTP_PUT;
    if (strcmp(method_str, "DELETE") == 0) return HTTP_DELETE;
    if (strcmp(method_str, "HEAD") == 0) return HTTP_HEAD;
    if (strcmp(method_str, "OPTIONS") == 0) return HTTP_OPTIONS;
    if (strcmp(method_str, "PATCH") == 0) return HTTP_PATCH;
    if (strcmp(method_str, "CONNECT") == 0) return HTTP_CONNECT;
    if (strcmp(method_str, "TRACE") == 0) return HTTP_TRACE;
    return HTTP_UNKNOWN;
}

// Función para verificar si un método es válido
int is_valid_method(const char* method_str) {
    http_method_t method = get_method_from_string(method_str);
    return method != HTTP_UNKNOWN;
}

// Función para verificar si una URI es válida (simplificada)
int is_valid_uri(const char* uri) {
    // Verificar que no esté vacía y que comience con /
    if (!uri || strlen(uri) == 0) return 0;
    if (uri[0] != '/' && uri[0] != '*') return 0;  // '*' para CONNECT
    
    // Verificar que no contenga secuencias de directorio inseguras
    if (strstr(uri, "../") || strstr(uri, "..\\")) {
        return 0;
    }
    
    return 1;
}

// Función para verificación básica de protocolo (mantiene compatibilidad)
int is_valid_http_request(const char* data, size_t len) {
    if (len == 0) return 0;
    if (len < 4) return 0;

    // Verificar que comience con un método HTTP (GET, POST, PUT, DELETE, etc.)
    if (strncmp(data, "GET ", 4) == 0 ||
        strncmp(data, "POS", 3) == 0 ||  // POST, OPTIONS, PATCH
        strncmp(data, "PUT ", 4) == 0 ||
        strncmp(data, "DEL", 3) == 0 ||  // DELETE
        strncmp(data, "HEA", 3) == 0 ||  // HEAD
        strncmp(data, "CON", 3) == 0) {  // CONNECT
        return 1;
    }

    return 0;
}

// Función para parsear una solicitud HTTP
http_request_t* parse_http_request(const char* data, size_t len) {
    if (!data || len == 0) return NULL;
    
    // Verificar tamaño máximo de solicitud
    if (len > g_max_request_size) {
        if (g_logging_enabled) {
            write_log(3, "Tamaño de solicitud excede el límite: %zu", len);
        }
        return NULL;
    }

    http_request_t* request = calloc(1, sizeof(http_request_t));
    if (!request) return NULL;

    // Crear una copia del buffer para parsear (strtok modifica la cadena)
    char* buffer = malloc(len + 1);
    if (!buffer) {
        free(request);
        return NULL;
    }
    memcpy(buffer, data, len);
    buffer[len] = '\0';

    // Parsear la primera línea (método, URI, versión)
    char* line = strtok(buffer, "\r\n");
    if (!line) {
        free(buffer);
        free(request);
        return NULL;
    }

    // Parsear método, URI y versión
    char method_str[16] = {0};
    char uri[2048] = {0};
    char version_str[16] = {0};

    int parsed = sscanf(line, "%15s %2047s %15s", method_str, uri, version_str);
    if (parsed < 2) {  // Método y URI son obligatorios
        free(buffer);
        free(request);
        return NULL;
    }

    // Si solo hay 2 partes (método y URI), asumir HTTP/1.1
    if (parsed == 2) {
        strcpy(version_str, "HTTP/1.1");
    }

    // Validar método
    request->method = get_method_from_string(method_str);
    if (request->method == HTTP_UNKNOWN) {
        free(buffer);
        free(request);
        return NULL;
    }

    // Validar URI
    if (!is_valid_uri(uri)) {
        free(buffer);
        free(request);
        return NULL;
    }
    strcpy(request->uri, uri);

    // Parsear versión HTTP
    if (strcmp(version_str, "HTTP/1.0") == 0) {
        request->version = HTTP_1_0;
    } else if (strcmp(version_str, "HTTP/1.1") == 0) {
        request->version = HTTP_1_1;
    } else if (strcmp(version_str, "HTTP/2.0") == 0) {
        request->version = HTTP_2_0;
    } else {
        free(buffer);
        free(request);
        return NULL;
    }

    // Parsear headers
    request->headers = NULL;
    request->num_headers = 0;

    char* temp_line;
    int header_count = 0;
    
    // Contar los headers antes del cuerpo
    while ((temp_line = strtok(NULL, "\r\n")) != NULL) {
        if (strlen(temp_line) == 0) {
            // Fin de headers, inicio del cuerpo
            break;
        }
        if (header_count >= g_max_headers_count) {
            // Límite de headers alcanzado
            break;
        }
        if (strlen(temp_line) > g_max_header_size) {
            continue; // Saltar headers demasiado largos
        }
        header_count++;
    }

    if (header_count > 0) {
        // Reiniciar el parsing de headers
        strcpy(buffer, data);
        line = strtok(buffer, "\r\n"); // Saltar la primera línea (ya procesada)
        
        request->headers = malloc(sizeof(char*) * header_count);
        if (request->headers) {
            int header_idx = 0;
            while ((line = strtok(NULL, "\r\n")) != NULL) {
                if (strlen(line) == 0) {
                    // Fin de headers, inicio del cuerpo
                    break;
                }
                if (header_idx >= header_count) {
                    break;
                }
                if (strlen(line) > g_max_header_size) {
                    continue; // Saltar headers demasiado largos
                }
                
                request->headers[header_idx] = malloc(strlen(line) + 1);
                if (request->headers[header_idx]) {
                    strcpy(request->headers[header_idx], line);
                    header_idx++;
                }
            }
            request->num_headers = header_idx;
        }
    }

    // Buscar el cuerpo del mensaje si existe
    // Esta es una implementación simplificada que busca el doble \r\n
    char* body_start = strstr(data, "\r\n\r\n");
    if (body_start) {
        body_start += 4; // Saltar \r\n\r\n
        size_t body_length = (data + len) - body_start;
        if (body_length > 0) {
            request->body = malloc(body_length + 1);
            if (request->body) {
                memcpy(request->body, body_start, body_length);
                request->body[body_length] = '\0';
                request->body_len = body_length;
            }
        }
    }

    free(buffer);
    return request;
}

// Función para liberar una solicitud HTTP
void free_http_request(http_request_t* request) {
    if (!request) return;

    if (request->headers) {
        for (int i = 0; i < request->num_headers; i++) {
            if (request->headers[i]) {
                free(request->headers[i]);
            }
        }
        free(request->headers);
    }

    if (request->body) {
        free(request->body);
    }

    free(request);
}

// Función para validar una solicitud HTTP
int validate_http_request(const http_request_t* request) {
    if (!request) return 0;

    // Validar método
    if (request->method == HTTP_UNKNOWN) return 0;

    // Validar URI
    if (!is_valid_uri(request->uri)) return 0;

    // Validar versión
    if (request->version == HTTP_UNKNOWN_VERSION) return 0;

    return 1;
}