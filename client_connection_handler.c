#include "client_connection_handler.h"
#include "logging.h"
#include "utils.h"
#include "http_protocol.h"
#include "protocol_router.h"
#include "protocol_selector.h"
#include "communication_layer.h"
#include "response_handler.h"
#include "config.h"  // Para la función unregister_connection
#include "worker_manager.h"  // Para check_and_recreate_dead_workers
#include "worker_selector.h"  // Para select_next_worker_info
#include <string.h>
#include <stdio.h>

// Función para inicializar el contexto de conexión
connection_context_t* init_connection_context(app_server_t* server, worker_selector_t* selector, 
                                           const char* client_ip, int client_socket) {
    connection_context_t* context = malloc(sizeof(connection_context_t));
    if (!context) {
        if (g_logging_enabled) {
            write_log(3, "Error al asignar memoria para contexto de conexión");
        }
        return NULL;
    }
    
    context->server = server;
    context->selector = selector;
    strncpy(context->client_ip, client_ip, INET_ADDRSTRLEN - 1);
    context->client_ip[INET_ADDRSTRLEN - 1] = '\0';
    context->client_socket = client_socket;
    
    return context;
}

// Función para limpiar el contexto de conexión
void cleanup_connection_context(connection_context_t* context) {
    if (context) {
        free(context);
    }
}

// Función para validar la solicitud antes de procesarla
int validate_request(const char* request_buffer, size_t bytes_read, const char* client_ip) {
    if (!is_valid_http_request(request_buffer, bytes_read)) {
        printf("Solicitud HTTP inválida detectada, cerrando conexión\n");
        if (g_logging_enabled) {
            write_log(2, "Solicitud HTTP inválida detectada desde %s", client_ip);
        }
        return -1;
    }
    return 0;
}

// Función para verificar límites de solicitud multipart
int check_multipart_limits(const char* request_buffer, const char* method, const char* uri) {
    // Verificar si es una solicitud multipart
    if ((strcmp(method, "POST") == 0 || strcmp(method, "PUT") == 0) &&
        (strcasestr_public(request_buffer, "Content-Type: multipart/form-data") ||
         strcasestr_public(request_buffer, "Content-Type:multipart/form-data") ||
         strcasestr_public(request_buffer, "content-type: multipart/form-data") ||
         strcasestr_public(request_buffer, "content-type:multipart/form-data"))) {

        // Verificar Content-Length
        char *content_length_header = strcasestr_public(request_buffer, "Content-Length:");
        if (content_length_header != NULL) {
            content_length_header += 15; // Longitud de "Content-Length:"
            while (*content_length_header == ' ' || *content_length_header == '\t') {
                content_length_header++;
            }

            int content_length = atoi(content_length_header);

            // Si Content-Length excede el límite total permitido, rechazar antes de procesar
            if (content_length > (int)g_max_request_size) {
                if (g_logging_enabled) {
                    write_log(2, "Solicitud multipart excede límite total (%d > %zu): %s %s",
                             content_length, g_max_request_size, method, uri);
                }
                return -1; // Indica que excede el límite
            }
        }
    }
    return 0; // Dentro de los límites
}

// Función para procesar la solicitud del cliente
int process_client_request(connection_context_t* context) {
    if (!context) return -1;
    
    char request_buffer[BUFFER_SIZE];
    ssize_t bytes_read = 0;
    ssize_t total_bytes = 0;

    // Establecer el tamaño máximo para la solicitud basado en la configuración
    size_t max_request_size = g_max_request_size;
    if (max_request_size == 0 || max_request_size > BUFFER_SIZE - 1) {
        max_request_size = BUFFER_SIZE - 1;  // Usar el tamaño del buffer como límite máximo
    }

    // Recibir datos en bloques hasta encontrar el final de los headers (\r\n\r\n)
    // o hasta alcanzar el límite máximo de tamaño de solicitud
    int headers_complete = 0;
    while ((size_t)total_bytes < max_request_size && !headers_complete) {
        ssize_t bytes_to_read = (sizeof(request_buffer) - 1) - total_bytes;
        if (bytes_to_read <= 0) break;

        ssize_t current_read = recv(context->client_socket, request_buffer + total_bytes,
                                   bytes_to_read, 0);

        if (current_read <= 0) {
            if (g_logging_enabled) {
                write_log(2, "Error al recibir datos del cliente: %s", strerror(errno));
            }
            close(context->client_socket);
            unregister_connection(context->client_ip);
            return -1;
        }

        total_bytes += current_read;

        // Verificar si hemos recibido todos los headers (terminados en \r\n\r\n)
        if (total_bytes >= 4) {
            char *end_of_headers = strstr(request_buffer, "\r\n\r\n");
            if (end_of_headers != NULL) {
                headers_complete = 1;
                end_of_headers += 4; // Apuntar después de \r\n\r\n
                size_t headers_size = end_of_headers - request_buffer;

                // Verificar Content-Length para aplicar validación
                char *content_length_header = strcasestr_public(request_buffer, "Content-Length:");
                if (content_length_header != NULL) {
                    content_length_header += 15; // Longitud de "Content-Length:"
                    while (*content_length_header == ' ' || *content_length_header == '\t') {
                        content_length_header++;
                    }

                    int content_length = atoi(content_length_header);

                    // Validar que Content-Length no exceda el límite configurado
                    if (content_length > (int)g_max_request_size) {
                        if (g_logging_enabled) {
                            write_log(2, "Solicitud HTTP rechazada - Content-Length excede límite: %d (máximo: %zu)",
                                     content_length, g_max_request_size);
                        }
                        size_t error_response_len;
                        char* error_response = create_error_response_for_protocol(1, 413, &error_response_len);
                        if (error_response) {
                            send(context->client_socket, error_response, error_response_len, 0);
                            free(error_response);
                        }
                        close(context->client_socket);
                        unregister_connection(context->client_ip);
                        return -1;
                    }

                    // Verificar si es una solicitud multipart
                    if (strcasestr_public(request_buffer, "Content-Type: multipart/form-data") ||
                        strcasestr_public(request_buffer, "Content-Type:multipart/form-data") ||
                        strcasestr_public(request_buffer, "content-type: multipart/form-data") ||
                        strcasestr_public(request_buffer, "content-type:multipart/form-data")) {

                        // Para solicitudes multipart, validar Content-Length contra límites de archivo
                        if (content_length > (int)g_max_request_size) {
                            if (g_logging_enabled) {
                                write_log(2, "Solicitud multipart rechazada - tamaño excede límite: %d > %zu",
                                         content_length, g_max_request_size);
                            }
                            size_t error_response_len;
                            char* error_response = create_error_response_for_protocol(1, 413, &error_response_len);
                            if (error_response) {
                                send(context->client_socket, error_response, error_response_len, 0);
                                free(error_response);
                            }
                            close(context->client_socket);
                            unregister_connection(context->client_ip);
                            return -1;
                        }
                    }

                    // Si ya tenemos todos los datos esperados para el cuerpo
                    if ((size_t)total_bytes >= headers_size + content_length) {
                        break; // Hemos recibido toda la solicitud
                    }

                    // Asegurarse de que no excedamos el tamaño máximo
                    if (headers_size + content_length > max_request_size) {
                        if (g_logging_enabled) {
                            write_log(2, "Solicitud HTTP rechazada - Tamaño total excede límite: %zu",
                                     headers_size + content_length);
                        }
                        size_t error_response_len;
                        char* error_response = create_error_response_for_protocol(1, 413, &error_response_len);
                        if (error_response) {
                            send(context->client_socket, error_response, error_response_len, 0);
                            free(error_response);
                        }
                        close(context->client_socket);
                        unregister_connection(context->client_ip);
                        return -1;
                    }
                } else {
                    // Si no hay Content-Length, asumir que la primera línea es suficiente
                    break;
                }
            }
        }
    }

    // Verificar si excedimos el tamaño máximo
    if ((size_t)total_bytes >= max_request_size) {
        if (g_logging_enabled) {
            write_log(2, "Solicitud HTTP rechazada - tamaño excede límite: %zu", max_request_size);
        }
        size_t error_response_len;
        char* error_response = create_error_response_for_protocol(1, 413, &error_response_len);
        if (error_response) {
            send(context->client_socket, error_response, error_response_len, 0);
            free(error_response);
        }
        close(context->client_socket);
        unregister_connection(context->client_ip);
        return -1;
    }

    bytes_read = total_bytes;
    request_buffer[bytes_read] = '\0';  // Asegurar terminación nula

    // Validar que sea una solicitud HTTP mínimamente válida
    if (validate_request(request_buffer, bytes_read, context->client_ip) != 0) {
        close(context->client_socket);
        unregister_connection(context->client_ip);
        return -1;
    }

    // Extraer la línea de solicitud (método, URI, versión)
    char request_line[512] = {0};
    char *line_end = strstr(request_buffer, "\r\n");
    if (line_end) {
        size_t line_len = line_end - request_buffer;
        if (line_len >= sizeof(request_line)) line_len = sizeof(request_line) - 1;
        memcpy(request_line, request_buffer, line_len);
        request_line[line_len] = '\0';
    } else {
        // Si no encontramos \r\n, usar la primera línea
        strncpy(request_line, request_buffer, sizeof(request_line) - 1);
        request_line[sizeof(request_line) - 1] = '\0';
    }

    // Parsear la línea de solicitud para obtener el método y la URI
    char method[16] = {0};
    char uri[512] = {0};
    int parsed = sscanf(request_line, "%15s %511s", method, uri);
    if (parsed < 2) {
        if (g_logging_enabled) {
            write_log(2, "Error al parsear línea de solicitud: %s", request_line);
        }
        size_t error_response_len;
        char* error_response = create_error_response_for_protocol(1, 400, &error_response_len);
        if (error_response) {
            send(context->client_socket, error_response, error_response_len, 0);
            free(error_response);
        }
        close(context->client_socket);
        unregister_connection(context->client_ip);
        return -1;
    }

    // Verificar si es una solicitud multipart que excede límites
    if (check_multipart_limits(request_buffer, method, uri) != 0) {
        size_t error_response_len;
        char* error_response = create_error_response_for_protocol(1, 413, &error_response_len);
        if (error_response) {
            send(context->client_socket, error_response, error_response_len, 0);
            free(error_response);
        }
        close(context->client_socket);
        unregister_connection(context->client_ip);
        return -1;
    }

    if (g_logging_enabled) {
        // Extraer la ruta de la solicitud HTTP para el log
        char log_buffer[BUFFER_SIZE];
        strncpy(log_buffer, request_buffer, BUFFER_SIZE - 1);
        log_buffer[BUFFER_SIZE - 1] = '\0';

        // Analizar la primera línea de la solicitud para obtener método y ruta
        char *saveptr;
        char *first_line = strtok_r(log_buffer, "\r\n", &saveptr);
        if (first_line) {
            char parsed_method[16] = {0};
            char path[512] = {0};

            // Extraer método y ruta
            int scanned = sscanf(first_line, "%15s %511s", parsed_method, path);
            if (scanned == 2) {
                // Registrar la conexión con detalles solo si el nivel es DEBUG
                if (g_log_level == 0) {  // DEBUG
                    write_log(0, "REQUEST: IP=%s, Method=%s, Path=%s", context->client_ip, parsed_method, path);

                    // Registrar todos los headers de la solicitud
                    char *line;
                    while ((line = strtok_r(NULL, "\r\n", &saveptr)) != NULL) {
                        if (strlen(line) == 0) {  // Fin de headers
                            break;
                        }
                        write_log(0, "REQUEST_HEADER: %s", line);
                    }
                }
            }
        }

        write_log(0, "Nueva conexión procesada desde %s", context->client_ip);
    }

    // Crear representación estructurada de la solicitud HTTP para enrutamiento de protocolo
    protocol_router_request_t* http_request = create_http_request(request_buffer, bytes_read);
    if (!http_request) {
        if (g_logging_enabled) {
            write_log(3, "Error al crear representación estructurada de la solicitud HTTP");
        }
        close(context->client_socket);
        unregister_connection(context->client_ip);
        return -1;
    }

    // Verificar activamente si hay workers muertos antes de seleccionar uno
    check_and_recreate_dead_workers(context->server);

    // Seleccionar un worker disponible - con manejo de workers recreados
    int worker_idx = select_next_worker_info(context->selector, 
                                           context->server->worker_pool.workers, 
                                           context->server->worker_pool.num_workers);
    if (worker_idx == -1) {
        if (g_logging_enabled) {
            write_log(2, "No hay workers activos disponibles para procesar la solicitud");
        }
        free_protocol_router_request(http_request);
        close(context->client_socket);
        unregister_connection(context->client_ip);
        return -1;
    }

    worker_info_t *worker = &context->server->worker_pool.workers[worker_idx];
    if (!worker || !worker->active) {
        if (g_logging_enabled) {
            write_log(2, "Worker seleccionado no válido o inactivo");
        }
        free_protocol_router_request(http_request);
        close(context->client_socket);
        unregister_connection(context->client_ip);
        return -1;
    }

    // Adaptar la solicitud para el worker (si es necesario)
    char* adapted_request = adapt_request_for_worker(http_request);
    if (!adapted_request) {
        if (g_logging_enabled) {
            write_log(3, "Error al adaptar la solicitud para el worker");
        }
        free_protocol_router_request(http_request);
        close(context->client_socket);
        unregister_connection(context->client_ip);
        return -1;
    }

    // Usar la nueva capa de comunicación con buffer dinámico para enviar la solicitud y recibir la respuesta
    dynamic_buffer_t dynamic_response_buffer = {0}; // Inicializar el buffer dinámico

    // Antes de comunicar con el worker, verificar si es un worker recién reiniciado
    // Enviar solicitud con control de errores
    communication_result_t comm_result = communicate_with_worker_dynamic(
        worker->socket_fd,
        adapted_request,
        strlen(adapted_request),
        &dynamic_response_buffer
    );

    if (!comm_result.success) {
        // Si falla la comunicación, intentar recrear este worker específico
        if (g_logging_enabled) {
            if (g_log_level <= 1) {  // DEBUG (0) o INFO (1)
                write_log(2, "Error de comunicación con worker %d (PID: %d), socket_fd: %d, intentando recrear...", worker_idx, (int)worker->process_id, worker->socket_fd);
                if (comm_result.error_message) {
                    write_log(2, "Detalles del error: %s", comm_result.error_message);
                }
            } else {
                write_log(2, "Error de comunicación con worker %d, recreando...", worker_idx);
            }
        }

        // Marcar como inactivo para que se detecte y se recreen los workers muertos
        worker->active = 0;

        // Limpiar cualquier zombie si existía
        int status;
        waitpid(worker->process_id, &status, WNOHANG);

        // Verificar y recrear workers muertos
        check_and_recreate_dead_workers(context->server);

        // Enviar mensaje de error al cliente
        size_t error_response_len;
        char* error_response = create_error_response_for_protocol(http_request->protocol_type, 503, &error_response_len);
        if (error_response) {
            send(context->client_socket, error_response, error_response_len, 0);
            free(error_response);
        }
    } else if (comm_result.success) {
        // Adaptar la respuesta del worker al protocolo original del cliente
        protocol_router_response_t* http_response = adapt_response_for_client(dynamic_response_buffer.data, http_request);
        if (http_response) {
            // Registrar la respuesta si el nivel es DEBUG
            if (g_logging_enabled && g_log_level == 0) {  // DEBUG
                // Hacer una copia del buffer de respuesta para análisis
                size_t response_size = dynamic_response_buffer.size;
                if (response_size > g_max_request_size) {
                    response_size = g_max_request_size;  // Limitar al tamaño máximo configurado
                }

                char *response_log_buffer = malloc(response_size + 1);
                if (response_log_buffer) {
                    // Copiar solo la cantidad segura de datos para evitar buffer overflow
                    strncpy(response_log_buffer, http_response->raw_data, response_size);
                    response_log_buffer[response_size] = '\0';

                    char *response_saveptr;
                    char *first_response_line = strtok_r(response_log_buffer, "\r\n", &response_saveptr);
                    if (first_response_line) {
                        write_log(0, "RESPONSE: %s", first_response_line);

                        // Registrar headers de respuesta
                        char *response_line;
                        while ((response_line = strtok_r(NULL, "\r\n", &response_saveptr)) != NULL) {
                            if (strlen(response_line) == 0) {  // Fin de headers
                                break;
                            }
                            write_log(0, "RESPONSE_HEADER: %s", response_line);
                        }
                    }

                    free(response_log_buffer);
                }
            }

            // Enviar respuesta al cliente usando la lógica de protocolo
            send_response_to_client_by_protocol(context->client_socket, http_response, http_request);

            // Liberar recursos de la respuesta adaptada
            free(http_response->raw_data);
            free(http_response);
        } else {
            // Si no se pudo adaptar la respuesta, usar la original
            if (g_logging_enabled) {
                write_log(2, "No se pudo adaptar la respuesta para el protocolo original, usando respuesta directa");
            }

            // Procesar respuesta directamente según el protocolo original
            process_response_by_protocol(context->client_socket, 
                                      dynamic_response_buffer.data, 
                                      comm_result.bytes_transferred,
                                      http_request);
        }
    }

    // Liberar recursos
    free(adapted_request);
    free_protocol_router_request(http_request);
    free_communication_result(&comm_result);

    // Liberar buffer dinámico
    if (dynamic_response_buffer.data) {
        free(dynamic_response_buffer.data);
        dynamic_response_buffer.data = NULL;
        dynamic_response_buffer.size = 0;
        dynamic_response_buffer.capacity = 0;
    }

    close(context->client_socket);
    unregister_connection(context->client_ip);
    
    return 0;
}