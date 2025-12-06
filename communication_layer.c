#include "communication_layer.h"
#include "logging.h"
#include "utils.h"
#include <errno.h>
#include <string.h>
#include <ctype.h>

// Función auxiliar para buscar una subcadena sin distinguir mayúsculas/minúsculas
// Implementación simple de una función similar a strcasestr
static char* strcasestr_custom(const char* haystack, const char* needle) {
    if (!haystack || !needle) return NULL;

    // Convertir needle a minúsculas para comparación
    size_t needle_len = strlen(needle);
    char* needle_lower = malloc(needle_len + 1);
    if (!needle_lower) return NULL;

    for (size_t i = 0; i < needle_len; i++) {
        needle_lower[i] = (char)tolower(needle[i]);
    }
    needle_lower[needle_len] = '\0';

    size_t haystack_len = strlen(haystack);

    for (size_t i = 0; i <= haystack_len - needle_len; i++) {
        // Comparar subcadena en posición i sin distinguir mayúsculas
        int match = 1;
        for (size_t j = 0; j < needle_len; j++) {
            if (tolower(haystack[i + j]) != needle_lower[j]) {
                match = 0;
                break;
            }
        }

        if (match) {
            free(needle_lower);
            return (char*)(haystack + i);
        }
    }

    free(needle_lower);
    return NULL;
}

// Función de inicialización para la capa de comunicación (si se necesita)
void init_communication_layer() {
    // Registrar en modo debug que se ha inicializado la capa de comunicación
    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Capa de comunicación con workers inicializada");
    }
}

// Función para inicializar un buffer dinámico
static int init_dynamic_buffer(dynamic_buffer_t* buffer) {
    buffer->capacity = INITIAL_BUFFER_SIZE;
    buffer->size = 0;
    buffer->data = malloc(buffer->capacity);
    if (!buffer->data) {
        return -1;
    }
    return 0;
}

// Función para expandir un buffer dinámico si es necesario
static int expand_dynamic_buffer(dynamic_buffer_t* buffer, size_t required_size) {
    if (buffer->size + required_size > buffer->capacity) {
        size_t new_capacity = buffer->capacity;
        while (new_capacity < buffer->size + required_size) {
            new_capacity *= 2;  // Duplicar el tamaño
        }

        char *new_data = realloc(buffer->data, new_capacity);
        if (!new_data) {
            return -1;  // Error al reallocar
        }

        buffer->data = new_data;
        buffer->capacity = new_capacity;
    }
    return 0;
}


communication_result_t send_request_to_worker(int worker_socket, const char* request_buffer, ssize_t request_len) {
    communication_result_t result = {0};

    // Registrar envío en modo DEBUG
    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Enviando solicitud al worker (socket_fd: %d), tamaño: %zd bytes", worker_socket, request_len);
    }

    ssize_t sent_bytes = send(worker_socket, request_buffer, request_len, 0);
    if (sent_bytes <= 0) {
        result.success = 0;
        result.bytes_transferred = 0;

        if (g_logging_enabled) {
            if (g_log_level <= 1) {  // DEBUG (0) o INFO (1)
                write_log(3, "Error al enviar solicitud al worker (socket_fd: %d): %s", worker_socket, strerror(errno));
            } else {
                write_log(3, "Error al enviar solicitud al worker: %s", strerror(errno));
            }
        }

        // Crear mensaje de error
        const char* error_prefix = "Error al enviar solicitud al worker: ";
        size_t error_len = strlen(error_prefix) + strlen(strerror(errno)) + 1;
        result.error_message = malloc(error_len);
        if (result.error_message) {
            snprintf(result.error_message, error_len, "%s%s", error_prefix, strerror(errno));
        }
    } else {
        result.success = 1;
        result.bytes_transferred = sent_bytes;
        result.error_message = NULL;

        // Registrar envío exitoso en modo DEBUG
        if (g_logging_enabled && g_log_level == 0) {  // DEBUG
            write_log(0, "Solicitud enviada exitosamente al worker (socket_fd: %d), enviados: %zd bytes", worker_socket, sent_bytes);
        }
    }

    return result;
}

communication_result_t receive_response_from_worker(int worker_socket, char* response_buffer, size_t buffer_size) {
    communication_result_t result = {0};

    // Registrar inicio de recepción en modo DEBUG
    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Iniciando recepción de respuesta del worker (socket_fd: %d)", worker_socket);
    }

    ssize_t received_bytes = recv(worker_socket, response_buffer, buffer_size - 1, 0);
    if (received_bytes <= 0) {
        result.success = 0;
        result.bytes_transferred = 0;

        if (g_logging_enabled) {
            if (g_log_level <= 1) {  // DEBUG (0) o INFO (1)
                write_log(3, "Error al recibir respuesta del worker (socket_fd: %d): %s", worker_socket, strerror(errno));
            } else {
                write_log(3, "Error al recibir respuesta del worker: %s", strerror(errno));
            }
        }

        // Crear mensaje de error
        const char* error_prefix = "Error al recibir respuesta del worker: ";
        size_t error_len = strlen(error_prefix) + strlen(strerror(errno)) + 1;
        result.error_message = malloc(error_len);
        if (result.error_message) {
            snprintf(result.error_message, error_len, "%s%s", error_prefix, strerror(errno));
        }
    } else {
        // Asegurarse de que el buffer esté terminado en null
        if (received_bytes >= (ssize_t)buffer_size) {
            received_bytes = buffer_size - 1;
        }
        response_buffer[received_bytes] = '\0';

        result.success = 1;
        result.bytes_transferred = received_bytes;
        result.error_message = NULL;

        // Registrar recepción exitosa en modo DEBUG
        if (g_logging_enabled && g_log_level == 0) {  // DEBUG
            write_log(0, "Respuesta recibida exitosamente desde worker (socket_fd: %d), recibidos: %zd bytes", worker_socket, received_bytes);
        }
    }

    return result;
}

// Nueva función para recibir respuesta con buffer dinámico
communication_result_t receive_response_from_worker_dynamic(int worker_socket, dynamic_buffer_t* dynamic_buffer) {
    communication_result_t result = {0};

    // Inicializar el buffer dinámico si no tiene datos
    if (!dynamic_buffer->data) {
        if (init_dynamic_buffer(dynamic_buffer) != 0) {
            result.success = 0;
            result.bytes_transferred = 0;

            if (g_logging_enabled) {
                write_log(3, "Error al inicializar buffer dinámico: %s", strerror(errno));
            }

            const char* error_prefix = "Error al inicializar buffer dinámico: ";
            size_t error_len = strlen(error_prefix) + strlen(strerror(errno)) + 1;
            result.error_message = malloc(error_len);
            if (result.error_message) {
                snprintf(result.error_message, error_len, "%s%s", error_prefix, strerror(errno));
            }
            return result;
        }
    }

    // Recibir datos en bloques
    char temp_buffer[BUFFER_SIZE];
    ssize_t received_bytes;

    // Registrar inicio de recepción en modo DEBUG
    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Iniciando recepción de respuesta del worker (socket_fd: %d)", worker_socket);
    }

    // Primero limpiar el buffer dinámico
    dynamic_buffer->size = 0;

    // Variable para rastrear si estamos procesando una respuesta chunked
    int is_chunked = 0;
    size_t expected_chunk_size = 0;
    size_t total_processed = 0;

    while((received_bytes = recv(worker_socket, temp_buffer, sizeof(temp_buffer) - 1, 0)) > 0) {
        // Asegurar que el buffer dinámico tenga espacio suficiente
        if (expand_dynamic_buffer(dynamic_buffer, received_bytes) != 0) {
            result.success = 0;
            result.bytes_transferred = 0;

            if (g_logging_enabled) {
                if (g_log_level <= 1) {  // DEBUG (0) o INFO (1)
                    write_log(3, "Error al expandir buffer dinámico para worker (socket_fd: %d) con %zd bytes recibidos: %s", worker_socket, received_bytes, strerror(errno));
                } else {
                    write_log(3, "Error al expandir buffer dinámico: %s", strerror(errno));
                }
            }

            const char* error_prefix = "Error al expandir buffer dinámico: ";
            size_t error_len = strlen(error_prefix) + strlen(strerror(errno)) + 1;
            result.error_message = malloc(error_len);
            if (result.error_message) {
                snprintf(result.error_message, error_len, "%s%s", error_prefix, strerror(errno));
            }
            return result;
        }

        // Comprobar límite de tamaño para prevenir abusos (por ejemplo, 100MB)
        if (dynamic_buffer->size + received_bytes > 100 * 1024 * 1024) {
            result.success = 0;
            result.bytes_transferred = 0;

            if (g_logging_enabled) {
                if (g_log_level <= 1) {  // DEBUG (0) o INFO (1)
                    write_log(3, "Respuesta del worker excede límite de tamaño permitido (100MB): tamaño actual %zu + %zd recibidos > 104857600 bytes (socket_fd: %d)",
                             dynamic_buffer->size, received_bytes, worker_socket);
                } else {
                    write_log(3, "Respuesta del worker excede límite de tamaño permitido (100MB)");
                }
            }

            const char* error_prefix = "Respuesta del worker excede límite de tamaño permitido (100MB): ";
            size_t error_len = strlen(error_prefix);
            result.error_message = malloc(error_len + 1);
            if (result.error_message) {
                strcpy(result.error_message, error_prefix);
            }
            return result;
        }

        // Copiar los datos recibidos al buffer dinámico
        memcpy(dynamic_buffer->data + dynamic_buffer->size, temp_buffer, received_bytes);
        dynamic_buffer->size += received_bytes;

        // Asegurar terminación nula para strings (útil para HTTP)
        dynamic_buffer->data[dynamic_buffer->size] = '\0';

        // Verificar si es una respuesta chunked
        if (!is_chunked && dynamic_buffer->size >= 4) {
            char *end_headers = strstr(dynamic_buffer->data, "\r\n\r\n");
            if (end_headers != NULL) {
                // Verificar si hay Transfer-Encoding: chunked
                if (strcasestr_custom(dynamic_buffer->data, "Transfer-Encoding: chunked") ||
                    strcasestr_custom(dynamic_buffer->data, "Transfer-Encoding:chunked")) {
                    is_chunked = 1;
                    total_processed = end_headers + 4 - dynamic_buffer->data; // Apuntar después de \r\n\r\n
                } else {
                    // Verificar si hay un header Content-Length
                    char *content_length_header = strcasestr_custom(dynamic_buffer->data, "Content-Length:");
                    if (content_length_header != NULL) {
                        // Extraer el valor de Content-Length
                        content_length_header += 15; // Longitud de "Content-Length:"
                        while (*content_length_header == ' ' || *content_length_header == '\t') {
                            content_length_header++;
                        }

                        int content_length = atoi(content_length_header);
                        size_t headers_size = end_headers - dynamic_buffer->data;
                        size_t expected_total = headers_size + content_length;

                        // Si ya tenemos todos los datos esperados
                        if (dynamic_buffer->size >= expected_total) {
                            result.success = 1;
                            result.bytes_transferred = dynamic_buffer->size;
                            result.error_message = NULL;
                            return result;
                        }
                    } else {
                        // Si no hay Content-Length, asumir que es un mensaje simple que termina en \r\n\r\n
                        // o termina con cierre de conexión
                        // Verificar también si hay Connection: close o si es HTTP/1.0
                        if (strcasestr_custom(dynamic_buffer->data, "Connection: close") ||
                            (memcmp(dynamic_buffer->data, "HTTP/1.0", 8) == 0)) {
                            // En estos casos, se puede asumir que el mensaje está completo
                            result.success = 1;
                            result.bytes_transferred = dynamic_buffer->size;
                            result.error_message = NULL;
                            return result;
                        }
                    }
                }
            }
        }

        if (is_chunked) {
            // Procesar chunks en Transfer-Encoding: chunked
            while (total_processed < dynamic_buffer->size) {
                // Buscar tamaño del chunk (en formato hexadecimal seguido de CRLF)
                char *chunk_start = dynamic_buffer->data + total_processed;
                char *crlf_ptr = strstr(chunk_start, "\r\n");

                if (!crlf_ptr) {
                    // No encontramos el terminador CRLF, necesitamos más datos
                    break;
                }

                // Extraer tamaño del chunk en hexadecimal
                *crlf_ptr = '\0';  // Terminar temporalmente la cadena para atoi
                expected_chunk_size = strtol(chunk_start, NULL, 16);  // Interpretar como hexadecimal
                *crlf_ptr = '\r';  // Restaurar el caracter original

                total_processed = (crlf_ptr - dynamic_buffer->data) + 2; // Apuntar después de \r\n

                if (expected_chunk_size == 0) {
                    // Chunk final (tamaño 0), encontrar el \r\n\r\n que sigue
                    char *final_chunk_end = strstr(dynamic_buffer->data + total_processed, "\r\n");
                    if (final_chunk_end) {
                        result.success = 1;
                        result.bytes_transferred = final_chunk_end + 2 - dynamic_buffer->data; // Incluir \r\n final
                        result.error_message = NULL;
                        return result;
                    } else {
                        // Aún no tenemos el final
                        break;
                    }
                }

                // Asegurarnos de que tenemos suficientes datos para el chunk actual
                if (dynamic_buffer->size < total_processed + expected_chunk_size + 2) { // +2 para el \r\n que sigue al chunk
                    // Aún no tenemos todos los datos del chunk
                    break;
                }

                // Saltar al siguiente chunk (chunk_data + CRLF)
                total_processed += expected_chunk_size + 2;

                // Si este es el último chunk, verificar que sea el chunk final (tamaño 0)
                if (total_processed >= dynamic_buffer->size) {
                    break;
                }
            }
        }

        // Si no recibimos datos suficientes en esta iteración, es posible que sea el final
        if (received_bytes < (ssize_t)(sizeof(temp_buffer) - 1)) {
            break;
        }
    }

    // Si llegamos aquí, verificar si ocurrió un error o si es EOF (received_bytes == 0)
    if (received_bytes < 0) {
        result.success = 0;
        result.bytes_transferred = 0;

        if (g_logging_enabled) {
            if (g_log_level <= 1) {  // DEBUG (0) o INFO (1)
                write_log(3, "Error al recibir respuesta del worker (socket_fd: %d): %s", worker_socket, strerror(errno));
            } else {
                write_log(3, "Error al recibir respuesta del worker: %s", strerror(errno));
            }
        }

        const char* error_prefix = "Error al recibir respuesta del worker: ";
        size_t error_len = strlen(error_prefix) + strlen(strerror(errno)) + 1;
        result.error_message = malloc(error_len);
        if (result.error_message) {
            snprintf(result.error_message, error_len, "%s%s", error_prefix, strerror(errno));
        }
        return result;
    }

    result.success = 1;
    result.bytes_transferred = dynamic_buffer->size;
    result.error_message = NULL;

    return result;
}

// Nueva función para comunicación con buffer dinámico
communication_result_t communicate_with_worker_dynamic(int worker_socket,
                                                      const char* request_buffer,
                                                      ssize_t request_len,
                                                      dynamic_buffer_t* dynamic_buffer) {
    // Enviar la solicitud
    communication_result_t send_result = send_request_to_worker(worker_socket, request_buffer, request_len);
    if (!send_result.success) {
        return send_result; // Devolver el resultado de fallo al enviar
    }

    // Recibir la respuesta con buffer dinámico
    communication_result_t recv_result = receive_response_from_worker_dynamic(worker_socket, dynamic_buffer);

    // Limpiar el resultado de envío ya que no lo necesitamos
    free_communication_result(&send_result);

    return recv_result;
}

communication_result_t communicate_with_worker(int worker_socket,
                                              const char* request_buffer,
                                              ssize_t request_len,
                                              char* response_buffer,
                                              size_t buffer_size) {
    // Enviar la solicitud
    communication_result_t send_result = send_request_to_worker(worker_socket, request_buffer, request_len);
    if (!send_result.success) {
        return send_result; // Devolver el resultado de fallo al enviar
    }

    // Recibir la respuesta
    communication_result_t recv_result = receive_response_from_worker(worker_socket, response_buffer, buffer_size);

    // Limpiar el resultado de envío ya que no lo necesitamos
    free_communication_result(&send_result);

    return recv_result;
}

void free_communication_result(communication_result_t* result) {
    if (result && result->error_message) {
        free(result->error_message);
        result->error_message = NULL;
    }
}

// Función wrapper pública para exponer strcasestr_custom
char* strcasestr_public(const char* haystack, const char* needle) {
    return strcasestr_custom(haystack, needle);
}