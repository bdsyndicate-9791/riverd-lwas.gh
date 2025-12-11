#include "protocol_router.h"
#include "logging.h"
#include "utils.h"
#include <string.h>
#include <stdio.h>

int detect_protocol(const char* request_buffer, size_t request_len, int* detected_protocol) {
    if (!request_buffer || !detected_protocol || request_len == 0) {
        if (g_logging_enabled) {
            write_log(3, "Protocol Router: Parámetros inválidos para detección de protocolo");
        }
        return -1;
    }

    // Registrar en debug el contenido de la solicitud
    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Protocol Router: Analizando solicitud de %zu bytes para detección de protocolo", request_len);
    }

    // Buscar la primera línea de la solicitud HTTP para identificar la versión
    const char* first_line_end = strstr(request_buffer, "\r\n");
    if (!first_line_end) {
        first_line_end = strchr(request_buffer, '\n');
        if (!first_line_end) {
            // No se encontró fin de línea, suponer error
            if (g_logging_enabled) {
                write_log(3, "Protocol Router: No se encontró fin de línea en la solicitud");
            }
            return -1;
        }
    }

    // Copiar la primera línea para analizarla
    size_t first_line_len = first_line_end - request_buffer;
    char* first_line = malloc(first_line_len + 1);
    if (!first_line) {
        if (g_logging_enabled) {
            write_log(3, "Protocol Router: Error al asignar memoria para primera línea");
        }
        return -1;
    }

    strncpy(first_line, request_buffer, first_line_len);
    first_line[first_line_len] = '\0';

    // Registrar la primera línea para debug
    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Protocol Router: Primera línea de solicitud: %s", first_line);
    }

    // Detectar protocolo basado en la versión HTTP
    if (strstr(first_line, "HTTP/2") || strstr(first_line, "HTTP/2.0")) {
        *detected_protocol = 2;  // HTTP/2
        if (g_logging_enabled) {
            write_log(1, "Protocol Router: Protocolo HTTP/2 detectado");
        }
    } else if (strstr(first_line, "HTTP/1.1")) {
        *detected_protocol = 1;  // HTTP/1.1
        if (g_logging_enabled) {
            write_log(1, "Protocol Router: Protocolo HTTP/1.1 detectado");
        }
    } else if (strstr(first_line, "HTTP/1.0")) {
        *detected_protocol = 1;  // HTTP/1.0 (tratado como HTTP/1.1)
        if (g_logging_enabled) {
            write_log(1, "Protocol Router: Protocolo HTTP/1.0 detectado y tratado como HTTP/1.1");
        }
    } else {
        // Por defecto asumir HTTP/1.1 si no se puede detectar
        *detected_protocol = 1;
        if (g_logging_enabled) {
            write_log(2, "Protocol Router: No se pudo detectar versión HTTP, asumiendo HTTP/1.1");
        }
    }

    free(first_line);

    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Protocol Router: Protocolo detectado: %s",
                  *detected_protocol == 2 ? "HTTP/2" : "HTTP/1.1");
    }

    return 0;
}

protocol_router_request_t* create_http_request(const char* raw_request, size_t request_len) {
    if (!raw_request || request_len == 0) {
        if (g_logging_enabled) {
            write_log(3, "Protocol Router: Parámetros inválidos para crear solicitud HTTP");
        }
        return NULL;
    }

    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Protocol Router: Creando solicitud con %zu bytes de datos", request_len);
        write_log(0, "Protocol Router: Contenido completo recibido (%zu bytes): %.500s", request_len, raw_request);
    }

    protocol_router_request_t* request = malloc(sizeof(protocol_router_request_t));
    if (!request) {
        if (g_logging_enabled) {
            write_log(3, "Protocol Router: Error al asignar memoria para estructura de solicitud");
        }
        return NULL;
    }

    // Inicializar la estructura
    memset(request, 0, sizeof(protocol_router_request_t));
    request->length = request_len;

    // Copiar los datos brutos
    request->raw_data = malloc(request_len + 1);
    if (!request->raw_data) {
        if (g_logging_enabled) {
            write_log(3, "Protocol Router: Error al asignar memoria para datos de solicitud");
        }
        free(request);
        return NULL;
    }

    memcpy(request->raw_data, raw_request, request_len);
    request->raw_data[request_len] = '\0';

    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Protocol Router: Copiados %zu bytes a estructura, contenido: %.500s", request_len, request->raw_data);
    }

    // Detectar el protocolo
    if (detect_protocol(raw_request, request_len, &request->protocol_type) == 0) {
        snprintf(request->http_version, sizeof(request->http_version),
                 "HTTP/%d.1", request->protocol_type);
        if (request->protocol_type == 2) {
            strcpy(request->http_version, "HTTP/2.0");
        }
        if (g_logging_enabled) {
            write_log(1, "Protocol Router: Solicitud HTTP creada con protocolo: %s", request->http_version);
        }
    } else {
        request->protocol_type = 1;  // Por defecto HTTP/1.1
        strcpy(request->http_version, "HTTP/1.1");
        if (g_logging_enabled) {
            write_log(2, "Protocol Router: Error en detección de protocolo, usando default: %s", request->http_version);
        }
    }

    return request;
}

void free_protocol_router_request(protocol_router_request_t* request) {
    if (request) {
        if (request->raw_data) {
            free(request->raw_data);
        }
        free(request);
    }
}

char* adapt_request_for_worker(const protocol_router_request_t* request) {
    if (!request || !request->raw_data) {
        if (g_logging_enabled) {
            write_log(3, "Protocol Router: Parámetros inválidos para adaptar solicitud para worker");
        }
        return NULL;
    }

    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Protocol Router: Adaptando solicitud para worker - longitud: %zu bytes", request->length);
        write_log(0, "Protocol Router: Contenido antes de adaptar: %.500s", request->raw_data);
    }

    // En este caso, simplemente copiar la solicitud ya que los workers
    // pueden manejar ambos protocolos
    char* adapted_request = malloc(request->length + 1);
    if (!adapted_request) {
        if (g_logging_enabled) {
            write_log(3, "Protocol Router: Error al asignar memoria para solicitud adaptada");
        }
        return NULL;
    }

    memcpy(adapted_request, request->raw_data, request->length);
    adapted_request[request->length] = '\0';

    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Protocol Router: Solicitud adaptada creada, longitud: %zu bytes", strlen(adapted_request));
        write_log(0, "Protocol Router: Contenido después de adaptar: %.500s", adapted_request);
    }

    return adapted_request;
}

protocol_router_response_t* adapt_response_for_client(const char* worker_response, const protocol_router_request_t* original_request) {
    if (!worker_response || !original_request) {
        if (g_logging_enabled) {
            write_log(3, "Protocol Router: Parámetros inválidos para adaptar respuesta para cliente");
        }
        return NULL;
    }

    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Protocol Router: Adaptando respuesta del worker para cliente con protocolo: %s",
                  original_request->http_version);
    }

    protocol_router_response_t* response = malloc(sizeof(protocol_router_response_t));
    if (!response) {
        if (g_logging_enabled) {
            write_log(3, "Protocol Router: Error al asignar memoria para respuesta adaptada");
        }
        return NULL;
    }

    // Inicializar la estructura
    memset(response, 0, sizeof(protocol_router_response_t));
    response->protocol_type = original_request->protocol_type;
    strcpy(response->http_version, original_request->http_version);

    // Copiar la respuesta del worker
    size_t response_len = strlen(worker_response);
    response->raw_data = malloc(response_len + 1);
    if (!response->raw_data) {
        if (g_logging_enabled) {
            write_log(3, "Protocol Router: Error al asignar memoria para datos de respuesta");
        }
        free(response);
        return NULL;
    }

    strcpy(response->raw_data, worker_response);
    response->length = response_len;

    if (g_logging_enabled) {
        write_log(1, "Protocol Router: Respuesta adaptada exitosamente para protocolo %s (%zu bytes)",
                  response->http_version, response_len);
    }

    return response;
}