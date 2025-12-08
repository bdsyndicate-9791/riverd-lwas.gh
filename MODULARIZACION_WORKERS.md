# Modularización de la creación, recreación y comunicación con workers

## Introducción

Este documento describe cómo modularizar específicamente los procesos de creación, recreación y comunicación con workers para mejorar la mantenibilidad y claridad del código existente.

## Módulos propuestos

### 1. Módulo de gestión de workers (`worker_manager`)

#### Archivos: `worker_manager.c` y `worker_manager.h`

Responsabilidades:
- Creación de nuevos workers
- Monitoreo del estado de los workers
- Recreación automática de workers caídos

**worker_manager.h:**
```c
#ifndef WORKER_MANAGER_H
#define WORKER_MANAGER_H

#include "types.h"

// Estructura para gestionar un worker
typedef struct {
    int socket_fd;     // Socket para comunicación con el worker
    pid_t process_id;  // PID del proceso hijo
    int active;        // Indicador de estado activo
    time_t last_used;  // Última vez que se usó este worker
    time_t start_time; // Tiempo de inicio del worker
    int request_count; // Número de solicitudes procesadas por este worker
} worker_info_t;

// Estructura para gestionar el pool de workers
typedef struct {
    worker_info_t *workers;
    int num_workers;
    int max_workers;
    int active_count;  // Número de workers actualmente activos
} worker_pool_t;

// Funciones principales
int init_worker_pool(worker_pool_t *pool, int num_workers);
int create_worker(worker_pool_t *pool, int index);
int destroy_worker(worker_pool_t *pool, int index);
int recreate_worker(worker_pool_t *pool, int index);
int check_worker_status(worker_pool_t *pool, int index);
int monitor_worker_pool(worker_pool_t *pool);
int cleanup_worker_pool(worker_pool_t *pool);

// Funciones auxiliares
pid_t spawn_worker_process(int server_socket);

#endif
```

**worker_manager.c:**
```c
#include "worker_manager.h"
#include "logging.h"
#include "config.h"
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

int init_worker_pool(worker_pool_t *pool, int num_workers) {
    if (!pool || num_workers <= 0) {
        return -1;
    }

    pool->workers = calloc(num_workers, sizeof(worker_info_t));
    if (!pool->workers) {
        if (g_logging_enabled) {
            write_log(3, "Error al asignar memoria para workers: %s", strerror(errno));
        }
        return -1;
    }

    pool->num_workers = num_workers;
    pool->max_workers = num_workers;
    pool->active_count = 0;

    // Inicializar cada worker
    for (int i = 0; i < num_workers; i++) {
        pool->workers[i].socket_fd = -1;
        pool->workers[i].process_id = -1;
        pool->workers[i].active = 0;
        pool->workers[i].last_used = 0;
        pool->workers[i].start_time = 0;
        pool->workers[i].request_count = 0;
    }

    return 0;
}

int create_worker(worker_pool_t *pool, int index) {
    if (!pool || !pool->workers || index < 0 || index >= pool->num_workers) {
        return -1;
    }

    worker_info_t *worker = &pool->workers[index];

    // Cerrar el socket existente si está abierto
    if (worker->socket_fd > 0) {
        close(worker->socket_fd);
    }

    // Crear un nuevo socket para el nuevo worker
    int worker_socket[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, worker_socket) == -1) {
        if (g_logging_enabled) {
            write_log(3, "Error creando socketpair para worker %d: %s", index, strerror(errno));
        }
        return -1;
    }

    // Crear un nuevo proceso worker
    pid_t pid = spawn_worker_process(worker_socket[0]);
    if (pid == -1) {
        close(worker_socket[0]);
        close(worker_socket[1]);
        if (g_logging_enabled) {
            write_log(3, "Error creando worker %d", index);
        }
        return -1;
    }

    // Actualizar la información del worker
    worker->socket_fd = worker_socket[1];
    worker->process_id = pid;
    worker->active = 1;
    worker->start_time = time(NULL);
    worker->last_used = 0;
    worker->request_count = 0;

    close(worker_socket[0]); // Cerrar extremo del worker en el servidor

    if (g_logging_enabled) {
        write_log(1, "Nuevo worker %d creado exitosamente (PID: %d)", index, (int)pid);
    }

    pool->active_count++;
    return 0;
}

int destroy_worker(worker_pool_t *pool, int index) {
    if (!pool || !pool->workers || index < 0 || index >= pool->num_workers) {
        return -1;
    }

    worker_info_t *worker = &pool->workers[index];

    if (worker->socket_fd > 0) {
        close(worker->socket_fd);
        worker->socket_fd = -1;
    }

    if (worker->process_id > 0) {
        // Terminar el proceso del worker
        kill(worker->process_id, SIGTERM);
        
        // Esperar un momento para que el proceso termine
        sleep(1);
        
        // Verificar si el proceso sigue existiendo y usar SIGKILL si es necesario
        int status;
        pid_t result = waitpid(worker->process_id, &status, WNOHANG);
        if (result == 0) {
            // El proceso no ha terminado, enviar SIGKILL
            kill(worker->process_id, SIGKILL);
            waitpid(worker->process_id, NULL, 0);
        }
        
        worker->process_id = -1;
    }

    worker->active = 0;
    pool->active_count--;

    if (g_logging_enabled) {
        write_log(1, "Worker %d destruido", index);
    }

    return 0;
}

int recreate_worker(worker_pool_t *pool, int index) {
    if (!pool || !pool->workers || index < 0 || index >= pool->num_workers) {
        return -1;
    }

    worker_info_t *worker = &pool->workers[index];

    // Limpiar cualquier zombie si existía
    int status;
    if (worker->process_id > 0) {
        waitpid(worker->process_id, &status, WNOHANG);
    }

    // Marcar como inactivo temporalmente
    worker->active = 0;
    if (pool->active_count > 0) {
        pool->active_count--;
    }

    // Crear un nuevo worker para reemplazarlo
    if (create_worker(pool, index) == 0) {
        if (g_logging_enabled) {
            write_log(1, "Worker %d recreado exitosamente", index);
        }
        return 0;
    } else {
        if (g_logging_enabled) {
            write_log(3, "Error recreando worker %d", index);
        }
        return -1;
    }
}

int check_worker_status(worker_pool_t *pool, int index) {
    if (!pool || !pool->workers || index < 0 || index >= pool->num_workers) {
        return -1;
    }

    worker_info_t *worker = &pool->workers[index];

    // Verificar si el proceso del worker sigue existiendo
    if (worker->process_id > 0) {
        // Usar kill() para verificar si el proceso existe
        if (kill(worker->process_id, 0) == -1 && errno == ESRCH) {
            // El proceso no existe (ESRCH significa que no se encontró el proceso)
            worker->active = 0;
            if (pool->active_count > 0) {
                pool->active_count--;
            }
            
            if (g_logging_enabled) {
                write_log(2, "Worker %d (PID %d) no existe, marcado como inactivo", index, (int)worker->process_id);
            }
            
            return 0;  // Inactivo
        } else {
            return worker->active;  // Estado actual
        }
    }

    return 0;  // Inactivo
}

int monitor_worker_pool(worker_pool_t *pool) {
    if (!pool || !pool->workers) {
        return -1;
    }

    int recreated_count = 0;
    int total_active = 0;

    // Limpiar cualquier proceso zombie que pueda existir
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        // Encontramos un proceso hijo que terminó, buscarlo en nuestros workers
        for (int i = 0; i < pool->num_workers; i++) {
            if (pool->workers[i].process_id == pid) {
                if (g_logging_enabled) {
                    if (WIFEXITED(status)) {
                        write_log(2, "Worker %d terminó normalmente con código: %d (zombie limpiado)", i, WEXITSTATUS(status));
                    } else if (WIFSIGNALED(status)) {
                        write_log(2, "Worker %d terminó por señal: %d (zombie limpiado)", i, WTERMSIG(status));
                    }
                }

                // Marcar como inactivo para que sea recreado
                pool->workers[i].active = 0;
                if (pool->active_count > 0) {
                    pool->active_count--;
                }
                break;
            }
        }
    }

    // Verificar activamente si los procesos workers aún existen
    for (int i = 0; i < pool->num_workers; i++) {
        int status = check_worker_status(pool, i);
        if (status > 0) {
            total_active++;
        } else if (status == 0 && pool->workers[i].active == 0) {
            // Intentar recrear workers inactivos
            if (recreate_worker(pool, i) == 0) {
                recreated_count++;
                total_active++;
            }
        }
    }

    // Actualizar contador de activos
    pool->active_count = total_active;

    return recreated_count;
}

int cleanup_worker_pool(worker_pool_t *pool) {
    if (!pool || !pool->workers) {
        return -1;
    }

    for (int i = 0; i < pool->num_workers; i++) {
        destroy_worker(pool, i);
    }

    free(pool->workers);
    pool->workers = NULL;
    pool->num_workers = 0;
    pool->max_workers = 0;
    pool->active_count = 0;

    return 0;
}

pid_t spawn_worker_process(int server_socket) {
    pid_t pid = fork();

    if (pid == 0) {
        // Proceso hijo - worker multi-lenguaje
        char socket_fd_str[16];
        int n = snprintf(socket_fd_str, sizeof(socket_fd_str), "%d", server_socket);
        if (n < 0 || (size_t)n >= sizeof(socket_fd_str)) {
            fprintf(stderr, "Error: Formateo de descriptor de archivo fallido\n");
            exit(EXIT_FAILURE);
        }

        // Crear array de argumentos con espacio suficiente
        char *args[MAX_PATH_LENGTH / 2];
        int args_count = 0;

        // Agregar el nombre del binario del lenguaje
        args[args_count++] = g_binary_path;
        args[args_count++] = g_worker_path;
        args[args_count++] = socket_fd_str;
        args[args_count] = NULL;

        execv(g_binary_path, args);
        perror("execv failed");
        exit(EXIT_FAILURE);
    } else if (pid > 0) {
        return pid;  // Proceso padre
    } else {
        perror("fork failed");
        return -1;
    }
}
```

### 2. Módulo de comunicación con workers (`worker_communication`)

#### Archivos: `worker_communication.c` y `worker_communication.h`

Responsabilidades:
- Envío y recepción de mensajes entre RiverD y workers
- Manejo de buffers dinámicos
- Control de errores en la comunicación

**worker_communication.h:**
```c
#ifndef WORKER_COMMUNICATION_H
#define WORKER_COMMUNICATION_H

#include "types.h"

// Estructura para encapsular el resultado de una operación de comunicación
typedef struct {
    int success;                    // 1 si fue exitosa, 0 en caso contrario
    ssize_t bytes_transferred;     // Cantidad de bytes transferidos
    char* error_message;           // Mensaje de error si falló
    int response_code;             // Código de respuesta HTTP si aplica
} communication_result_t;

// Funciones de comunicación
communication_result_t send_request_to_worker(int worker_socket, const char* request_buffer, ssize_t request_len);
communication_result_t receive_response_from_worker(int worker_socket, char* response_buffer, size_t buffer_size);
communication_result_t receive_response_from_worker_dynamic(int worker_socket, dynamic_buffer_t* dynamic_buffer);
communication_result_t communicate_with_worker(int worker_socket,
                                              const char* request_buffer,
                                              ssize_t request_len,
                                              char* response_buffer,
                                              size_t buffer_size);
communication_result_t communicate_with_worker_dynamic(int worker_socket,
                                                      const char* request_buffer,
                                                      ssize_t request_len,
                                                      dynamic_buffer_t* dynamic_buffer);
void free_communication_result(communication_result_t* result);

// Funciones auxiliares
int is_chunked_response(const char* response_headers);
size_t parse_chunk_size(const char* chunk_header);

#endif
```

**worker_communication.c:**
```c
#include "worker_communication.h"
#include "logging.h"
#include "utils.h"
#include <errno.h>
#include <string.h>
#include <ctype.h>

// Función auxiliar para buscar una subcadena sin distinguir mayúsculas/minúsculas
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
                    write_log(3, "Error al expandir buffer dinámico para worker (socket_fd: %d) con %zd bytes recibidos: %s", 
                             worker_socket, received_bytes, strerror(errno));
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

// Funciones auxiliares para detección de tipos de respuesta
int is_chunked_response(const char* response_headers) {
    if (!response_headers) return 0;
    
    return (strcasestr_custom(response_headers, "Transfer-Encoding: chunked") != NULL ||
            strcasestr_custom(response_headers, "Transfer-Encoding:chunked") != NULL);
}

size_t parse_chunk_size(const char* chunk_header) {
    if (!chunk_header) return 0;
    
    // Convertir desde hexadecimal
    char *endptr;
    size_t size = strtol(chunk_header, &endptr, 16);
    
    return size;
}
```

## Beneficios de la modularización

1. **Separación de responsabilidades**: Cada módulo tiene una única responsabilidad clara
2. **Mantenibilidad**: Cambios en la creación de workers no afectan la lógica de comunicación
3. **Testabilidad**: Se pueden probar cada módulo de forma aislada
4. **Reutilización**: Los módulos pueden reutilizarse en otras partes del sistema
5. **Colaboración**: Diferentes desarrolladores pueden trabajar en módulos diferentes
6. **Depuración**: Es más fácil identificar problemas en módulos específicos

## Integración con el código existente

Para integrar estos módulos con el código existente en `riverd.c`, se deben:

1. Reemplazar las funciones existentes de gestión de workers con las del nuevo módulo `worker_manager`
2. Reemplazar las funciones de comunicación con las del nuevo módulo `worker_communication`
3. Actualizar las referencias en las cabeceras para usar las nuevas interfaces
4. Ajustar la lógica de monitoreo de workers para usar las funciones del nuevo módulo

## Consideraciones de implementación

1. **Compatibilidad**: Asegurar que las nuevas interfaces sean compatibles con el código existente
2. **Gestión de errores**: Cada módulo debe manejar y reportar errores de manera consistente
3. **Inicialización y limpieza**: Cada módulo debe tener funciones claras de inicialización y limpieza
4. **Dependencias**: Evitar dependencias circulares entre los módulos