/*
 * riverd.c
 * RiverD LWAS - Linux WEB Application Server - Servidor de aplicaciones multi-lenguaje con workers persistentes
 *
 * Autor: Benjamin Sanchez Cardenas
 * Email: bsanchezcardenas@gmail.com
 * Licencia: Apache 2.0
 * Descripción: Servidor maestro que gestiona workers persistentes y efímeros en diferentes lenguajes
 * para manejar solicitudes HTTP de manera eficiente.
 */

#include "types.h"
#include "logging.h"
#include "resource_control.h"
#include "utils.h"
#include "config.h"
#include "http_protocol.h"
#include "protocol_selector.h"
#include "plugin_manager.h"
#include "http2_plugin.h"
#include "communication_layer.h"
#include "worker_selector.h"
#include "protocol_router.h"
#include "multipart.h"
#include <ctype.h>

// Variable global para la interfaz del servidor (para plugins)
static server_interface_t g_server_interface = {
    .log_message = write_log,
    .is_safe_path = is_safe_path,
    .allocate_memory = malloc,
    .free_memory = free
};

int create_socket(int port) {
    int server_fd;
    struct sockaddr_in address;
    int opt = 1;

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        return -1;
    }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("setsockopt");
        close(server_fd);
        return -1;
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        close(server_fd);
        return -1;
    }

    if (listen(server_fd, MAX_BACKLOG) < 0) {
        perror("listen");
        close(server_fd);
        return -1;
    }

    return server_fd;
}

int spawn_worker(int server_socket) {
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
        char *args[MAX_PATH_LENGTH / 2]; // Tamaño suficientemente grande
        int args_count = 0;

        // Agregar el nombre del binario del lenguaje
        args[args_count++] = g_binary_path;

        args[args_count++] = g_worker_path;  // Ruta del worker
        args[args_count++] = socket_fd_str;      // File descriptor
        args[args_count] = NULL;                 // NULL terminador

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

int init_server(app_server_t *server, int port) {
    if (!server) return -1;

    memset(server, 0, sizeof(app_server_t));
    server->port = port;
    server->running = 0;

    // Inicializar variables de workers pero no crearlos aún
    server->workers = NULL;
    server->num_workers = 0;
    server->max_workers = 0;

    return 0;
}

// Función para inicializar workers después de iniciar el servidor
int init_workers(app_server_t *server) {
    if (!server) return -1;

    // Determinar el número real de workers a usar
    int num_workers;
    if (g_configured_num_workers == 0) {
        // Configurado como "auto" - usar número de núcleos
        num_workers = get_system_cores();
        printf("Usando número automático de workers: %d (basado en núcleos del sistema)\n", num_workers);
        if (g_logging_enabled) {
            write_log(1, "Usando número automático de workers: %d (basado en núcleos del sistema)", num_workers);
        }
    } else if (g_configured_num_workers == -1) {
        // No se ha configurado explícitamente, usar "auto" por defecto
        num_workers = get_system_cores();
        printf("Usando número automático de workers por defecto: %d (basado en núcleos del sistema)\n", num_workers);
        if (g_logging_enabled) {
            write_log(1, "Usando número automático de workers por defecto: %d (basado en núcleos del sistema)", num_workers);
        }
    } else {
        // Usar el número configurado
        num_workers = g_configured_num_workers;
        printf("Usando número configurado de workers: %d\n", num_workers);
        if (g_logging_enabled) {
            write_log(1, "Usando número configurado de workers: %d", num_workers);
        }
    }

    // Limitar al máximo permitido
    if (num_workers > MAX_CONFIGURED_WORKERS) {
        num_workers = MAX_CONFIGURED_WORKERS;
    }

    server->num_workers = num_workers;
    server->max_workers = num_workers;

    // Asignar memoria para los workers
    server->workers = calloc(num_workers, sizeof(worker_t));
    if (!server->workers) {
        perror("calloc failed for workers");
        if (g_logging_enabled) {
            write_log(3, "Error al asignar memoria para workers: %s", strerror(errno));
        }
        return -1;
    }

    // Crear workers
    for (int i = 0; i < num_workers; i++) {
        int worker_socket[2];
        if (socketpair(AF_UNIX, SOCK_STREAM, 0, worker_socket) == -1) {
            perror("socketpair failed");
            if (g_logging_enabled) {
                write_log(3, "Error creando socketpair para worker %d: %s", i, strerror(errno));
            }
            // Limpiar los workers ya creados
            for (int j = 0; j < i; j++) {
                close(server->workers[j].socket_fd);
                kill(server->workers[j].process_id, SIGTERM);
                waitpid(server->workers[j].process_id, NULL, 0);
            }
            free(server->workers);
            return -1;
        }

        pid_t pid = spawn_worker(worker_socket[0]);
        if (pid == -1) {
            close(worker_socket[0]);
            close(worker_socket[1]);
            if (g_logging_enabled) {
                write_log(3, "Error creando proceso para worker %d", i);
            }
            // Limpiar los workers ya creados
            for (int j = 0; j < i; j++) {
                close(server->workers[j].socket_fd);
                kill(server->workers[j].process_id, SIGTERM);
                waitpid(server->workers[j].process_id, NULL, 0);
            }
            free(server->workers);
            return -1;
        }

        server->workers[i].socket_fd = worker_socket[1];
        server->workers[i].process_id = pid;
        server->workers[i].active = 1;

        close(worker_socket[0]); // Cerrar extremo del worker en el servidor
    }

    return 0;
}

int start_server(app_server_t *server) {
    if (!server) return -1;

    server->server_fd = create_socket(server->port);
    if (server->server_fd < 0) {
        if (g_logging_enabled) {
            write_log(3, "Error al crear socket en puerto %d", server->port);
        }
        return -1;
    }

    if (setup_signal_handlers() != 0) {
        if (g_logging_enabled) {
            write_log(3, "Error al configurar manejadores de señal");
        }
        close(server->server_fd);
        return -1;
    }

    server->running = 1;

    printf("RiverD LWAS - Servidor iniciado en puerto %d sin workers inicializados\n", server->port);
    if (g_logging_enabled) {
        write_log(1, "RiverD LWAS - Servidor iniciado en puerto %d sin workers inicializados", server->port);
    }

    // Ejecutar el manejo de conexiones en el hilo principal
    handle_connections(server);

    return 0;
}

// Función para crear un nuevo worker
int create_new_worker(app_server_t *server, int worker_idx) {
    if (!server || !server->workers || worker_idx < 0 || worker_idx >= server->num_workers) {
        return -1;
    }

    worker_t *worker = &server->workers[worker_idx];

    // Cerrar el socket existente si está abierto
    if (worker->socket_fd > 0) {
        close(worker->socket_fd);
        worker->socket_fd = -1;  // Marcar como inválido
    }

    // Crear un nuevo socket para el nuevo worker
    int worker_socket[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, worker_socket) == -1) {
        perror("socketpair failed when creating new worker");
        if (g_logging_enabled) {
            write_log(3, "Error creando socketpair para worker %d: %s", worker_idx, strerror(errno));
        }
        return -1;
    }

    // Crear un nuevo proceso worker
    pid_t pid = spawn_worker(worker_socket[0]);
    if (pid == -1) {
        close(worker_socket[0]);
        close(worker_socket[1]);
        if (g_logging_enabled) {
            write_log(3, "Error creando worker %d", worker_idx);
        }
        return -1;
    }

    // Actualizar la información del worker
    worker->socket_fd = worker_socket[1];
    worker->process_id = pid;
    worker->active = 1;

    close(worker_socket[0]); // Cerrar extremo del worker en el servidor

    if (g_logging_enabled) {
        write_log(1, "Nuevo worker %d creado exitosamente (PID: %d)", worker_idx, (int)pid);
    }

    return 0;
}

// Función para verificar y recrear workers muertos
int check_and_recreate_dead_workers(app_server_t *server) {
    if (!server || !server->workers) {
        return -1;
    }

    int recreated_count = 0;
    for (int i = 0; i < server->num_workers; i++) {
        worker_t *worker = &server->workers[i];

        // Verificar si el proceso del worker sigue existiendo
        if (worker->process_id > 0) {
            // Usar kill() para verificar si el proceso existe
            if (kill(worker->process_id, 0) == -1 && errno == ESRCH) {
                // El proceso no existe (ESRCH significa que no se encontró el proceso)
                if (g_logging_enabled) {
                    write_log(2, "Worker %d (PID %d) no existe, recreando...", i, (int)worker->process_id);
                }

                worker->active = 0;  // Marcar como inactivo

                // Limpiar cualquier zombie si existía
                int status;
                waitpid(worker->process_id, &status, WNOHANG);

                // Crear un nuevo worker para reemplazarlo
                if (create_new_worker(server, i) == 0) {
                    recreated_count++;
                } else {
                    if (g_logging_enabled) {
                        write_log(3, "Error recreando worker %d", i);
                    }
                }
            }
        }
    }

    return recreated_count;
}

// Función para verificar el estado de los workers y recrear los que hayan terminado
void monitor_workers(app_server_t *server) {
    if (!server || !server->workers) {
        return;
    }

    // Limpiar cualquier proceso zombie que pueda existir
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        // Encontramos un proceso hijo que terminó, buscarlo en nuestros workers
        for (int i = 0; i < server->num_workers; i++) {
            if (server->workers[i].process_id == pid) {
                if (g_logging_enabled) {
                    if (WIFEXITED(status)) {
                        write_log(2, "Worker %d terminó normalmente con código: %d (zombie limpiado)", i, WEXITSTATUS(status));
                    } else if (WIFSIGNALED(status)) {
                        write_log(2, "Worker %d terminó por señal: %d (zombie limpiado)", i, WTERMSIG(status));
                    }
                }

                // Marcar como inactivo para que sea recreado
                server->workers[i].active = 0;
                break;
            }
        }
    }

    // Verificar activamente si los procesos workers aún existen
    check_and_recreate_dead_workers(server);
}

// Hilo para manejar conexiones HTTP
void* handle_connections(void* arg) {
    app_server_t *server = (app_server_t*)arg;

    // Inicializar las capas de comunicación
    init_communication_layer();

    // Verificar y crear workers si no están inicializados
    if (!server->workers) {
        if (init_workers(server) != 0) {
            if (g_logging_enabled) {
                write_log(3, "Error al inicializar workers en handle_connections");
            }
            return NULL;
        }

        // Actualizar log para reflejar la cantidad de workers inicializados
        printf("RiverD LWAS - Servidor iniciado en puerto %d con %d workers\n", server->port, server->num_workers);
        if (g_logging_enabled) {
            write_log(1, "RiverD LWAS - Servidor iniciado en puerto %d con %d workers", server->port, server->num_workers);
        }
    }

    // Inicializar el selector de workers
    worker_selector_t selector;
    if (init_worker_selector(&selector, server->num_workers) != 0) {
        if (g_logging_enabled) {
            write_log(3, "Error al inicializar el selector de workers");
        }
        return NULL;
    }

    while (g_running) {
        // Monitorear y recrear workers que hayan terminado
        monitor_workers(server);

        // Usar accept con timeout para permitir verificación regular de workers
        struct timeval timeout;
        timeout.tv_sec = 1;  // Timeout de 1 segundo
        timeout.tv_usec = 0;

        setsockopt(server->server_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

        struct sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);
        int client_socket = accept(server->server_fd,
                                   (struct sockaddr*)&client_addr, &addr_len);

        if (client_socket < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // Timeout - continuar para verificar workers
                continue;
            } else if (g_running) {
                perror("accept failed");
                if (g_logging_enabled) {
                    write_log(3, "Error al aceptar conexión: %s", strerror(errno));
                }
            }
            continue;
        }

        // Obtener IP del cliente
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);

        // Registrar y verificar límites de conexión
        if (!register_connection(client_ip)) {
            if (g_logging_enabled) {
                write_log(2, "Conexión rechazada por límites: IP=%s", client_ip);
            }
            close(client_socket);
            continue;
        }

        // Establecer timeout en el socket del cliente
        if (g_client_timeout > 0) {
            set_socket_timeout(client_socket, g_client_timeout);
        }

        // Recibir solicitud HTTP del cliente con verificación de tamaño
        char request_buffer[BUFFER_SIZE];
        ssize_t bytes_read = 0;
        ssize_t total_bytes = 0;

        // Establecer el tamaño máximo para la solicitud basado en la configuración
        size_t max_request_size = g_max_request_size;
        if (max_request_size == 0 || max_request_size > BUFFER_SIZE - 1) {
            max_request_size = BUFFER_SIZE - 1;  // Usar el tamaño del buffer como límite máximo
        }

        // Esta sección se movió para mejorar la validación multipart

        // Recibir datos en bloques hasta encontrar el final de los headers (\r\n\r\n)
        // o hasta alcanzar el límite máximo de tamaño de solicitud
        int headers_complete = 0;
        while ((size_t)total_bytes < max_request_size && !headers_complete) {
            ssize_t bytes_to_read = (sizeof(request_buffer) - 1) - total_bytes;
            if (bytes_to_read <= 0) break;

            ssize_t current_read = recv(client_socket, request_buffer + total_bytes,
                                       bytes_to_read, 0);

            if (current_read <= 0) {
                if (g_logging_enabled) {
                    write_log(2, "Error al recibir datos del cliente: %s", strerror(errno));
                }
                close(client_socket);
                // Desregistrar la conexión ya que fue rechazada
                unregister_connection(client_ip);
                continue;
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
                            const char *error_response = "HTTP/1.1 413 Payload Too Large\r\n"
                                                         "Content-Length: 0\r\n"
                                                         "Connection: close\r\n"
                                                         "\r\n";
                            send(client_socket, error_response, strlen(error_response), 0);
                            close(client_socket);
                            // Desregistrar la conexión ya que fue rechazada
                            unregister_connection(client_ip);
                            continue;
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
                                const char *error_response = "HTTP/1.1 413 Payload Too Large\r\n"
                                                             "Content-Length: 0\r\n"
                                                             "Connection: close\r\n"
                                                             "\r\n";
                                send(client_socket, error_response, strlen(error_response), 0);
                                close(client_socket);
                                // Desregistrar la conexión ya que fue rechazada
                                unregister_connection(client_ip);
                                continue;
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
                            const char *error_response = "HTTP/1.1 413 Payload Too Large\r\n"
                                                         "Content-Length: 0\r\n"
                                                         "Connection: close\r\n"
                                                         "\r\n";
                            send(client_socket, error_response, strlen(error_response), 0);
                            close(client_socket);
                            // Desregistrar la conexión ya que fue rechazada
                            unregister_connection(client_ip);
                            continue;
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
            const char *error_response = "HTTP/1.1 413 Payload Too Large\r\n"
                                         "Content-Length: 0\r\n"
                                         "Connection: close\r\n"
                                         "\r\n";
            send(client_socket, error_response, strlen(error_response), 0);
            close(client_socket);
            // Desregistrar la conexión ya que fue rechazada
            unregister_connection(client_ip);
            continue;
        }

        bytes_read = total_bytes;
        request_buffer[bytes_read] = '\0';  // Asegurar terminación nula

        // Validar que sea una solicitud HTTP mínimamente válida (además de la verificación básica)
        if (!is_valid_http_request(request_buffer, bytes_read)) {
            printf("Solicitud HTTP inválida detectada, cerrando conexión\n");
            if (g_logging_enabled) {
                write_log(2, "Solicitud HTTP inválida detectada desde %s", client_ip);
            }
            close(client_socket);
            // Desregistrar la conexión ya que fue rechazada
            unregister_connection(client_ip);
            continue;
        }

        // Extraer la línea de solicitud (método, URI, versión) para verificar si la ruta existe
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
            const char *error_response = "HTTP/1.1 400 Bad Request\r\n"
                                         "Content-Length: 0\r\n"
                                         "Connection: close\r\n"
                                         "\r\n";
            send(client_socket, error_response, strlen(error_response), 0);
            close(client_socket);
            unregister_connection(client_ip);
            continue;
        }

        // Verificar si es una solicitud POST multipart a una ruta específica
        if ((strcmp(method, "POST") == 0 || strcmp(method, "PUT") == 0) &&
            (strcasestr_public(request_buffer, "Content-Type: multipart/form-data") ||
             strcasestr_public(request_buffer, "Content-Type:multipart/form-data") ||
             strcasestr_public(request_buffer, "content-type: multipart/form-data") ||
             strcasestr_public(request_buffer, "content-type:multipart/form-data"))) {

            // Verificar si la solicitud excede los límites ANTES de procesarla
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
                    const char *error_response = "HTTP/1.1 413 Payload Too Large\r\n"
                                                 "Content-Length: 0\r\n"
                                                 "Connection: close\r\n"
                                                 "\r\n";
                    send(client_socket, error_response, strlen(error_response), 0);
                    close(client_socket);
                    unregister_connection(client_ip);
                    continue;
                }
            }

            // Verificar si es una solicitud multipart y aplicar validaciones específicas
            const char* content_type_start = strcasestr_public(request_buffer, "Content-Type:");
            if (content_type_start) {
                content_type_start += 13; // Saltar "Content-Type:"
                while (*content_type_start == ' ' || *content_type_start == '\t') content_type_start++;

                const char* content_type_end = strchr(content_type_start, '\r');
                if (!content_type_end) content_type_end = strchr(content_type_start, '\n');
                if (!content_type_end) content_type_end = content_type_start + strlen(content_type_start);

                size_t content_type_len = content_type_end - content_type_start;
                char* content_type = malloc(content_type_len + 1);
                if (content_type) {
                    strncpy(content_type, content_type_start, content_type_len);
                    content_type[content_type_len] = '\0';

                    // Parsear PARCIALMENTE para verificar límites sin procesar completamente
                    // Variables eliminadas por no ser utilizadas

                    // Extraer el boundary
                    const char* boundary_start = strstr(content_type, "boundary=");
                    if (boundary_start) {
                        boundary_start += 7; // Saltar "boundary="
                        while (*boundary_start == ' ' || *boundary_start == '\t') boundary_start++;

                        int quoted = 0;
                        if (*boundary_start == '"') {
                            boundary_start++;
                            quoted = 1;
                        }

                        const char* boundary_end = boundary_start;
                        if (quoted) {
                            while (*boundary_end && *boundary_end != '"') boundary_end++;
                        } else {
                            while (*boundary_end &&
                                   (isalnum(*boundary_end) ||
                                    *boundary_end == '-' ||
                                    *boundary_end == '_' ||
                                    *boundary_end == '.' ||
                                    *boundary_end == '=')) {
                                boundary_end++;
                            }
                        }

                        if (boundary_end > boundary_start) {
                            size_t boundary_len = boundary_end - boundary_start;
                            char* boundary = malloc(boundary_len + 3); // +3 para "--" al inicio y "\0"
                            if (boundary) {
                                strcpy(boundary, "--");
                                strncat(boundary, boundary_start, boundary_len);

                                // Contar boundaries para estimar número de archivos
                                const char* body_start = strstr(request_buffer, "\r\n\r\n");
                                if (body_start) {
                                    body_start += 4; // Saltar \r\n\r\n

                                    // Contar apariciones del boundary (aproximadamente el número de partes)
                                    int count = 0;
                                    const char* search_pos = body_start;
                                    while ((search_pos = strstr(search_pos, boundary)) != NULL) {
                                        search_pos += strlen(boundary);
                                        count++;
                                    }

                                    // Restar 1 porque la última es el cierre
                                    if (count > 0) count--;

                                    // Si hay más partes que el límite configurado, rechazar
                                    if (count > g_max_files_per_request) {
                                        if (g_logging_enabled) {
                                            write_log(2, "Solicitud multipart excede límite de archivos (%d > %d): %s %s",
                                                     count, g_max_files_per_request, method, uri);
                                        }
                                        const char *error_response = "HTTP/1.1 400 Bad Request\r\n"
                                                                     "Content-Length: 0\r\n"
                                                                     "Connection: close\r\n"
                                                                     "\r\n";
                                        send(client_socket, error_response, strlen(error_response), 0);
                                        close(client_socket);
                                        unregister_connection(client_ip);
                                        free(boundary);
                                        free(content_type);
                                        continue;
                                    }
                                }
                                free(boundary);
                            }
                        }
                    }
                    free(content_type);
                }
            }
        }

        if (g_logging_enabled) {
            // Extraer la ruta de la solicitud HTTP para el log
            // Hacer una copia del buffer para análisis sin modificar el original
            char log_buffer[BUFFER_SIZE];
            strncpy(log_buffer, request_buffer, BUFFER_SIZE - 1);
            log_buffer[BUFFER_SIZE - 1] = '\0';

            // Analizar la primera línea de la solicitud para obtener método y ruta
            char *saveptr;
            char *first_line = strtok_r(log_buffer, "\r\n", &saveptr);
            if (first_line) {
                char method[16] = {0};
                char path[512] = {0};

                // Extraer método y ruta
                int scanned = sscanf(first_line, "%15s %511s", method, path);
                if (scanned == 2) {
                    // Registrar la conexión con detalles solo si el nivel es DEBUG
                    if (g_log_level == 0) {  // DEBUG
                        write_log(0, "REQUEST: IP=%s, Method=%s, Path=%s", client_ip, method, path);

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

            write_log(0, "Nueva conexión procesada desde %s", client_ip);
        }

        // Crear representación estructurada de la solicitud HTTP para enrutamiento de protocolo
        protocol_router_request_t* http_request = create_http_request(request_buffer, bytes_read);
        if (!http_request) {
            if (g_logging_enabled) {
                write_log(3, "Error al crear representación estructurada de la solicitud HTTP");
            }
            close(client_socket);
            // Desregistrar la conexión ya que fue rechazada
            unregister_connection(client_ip);
            continue;
        }

        // Verificar activamente si hay workers muertos antes de seleccionar uno
        check_and_recreate_dead_workers(server);

        // Seleccionar un worker disponible - con manejo de workers recreados
        int worker_idx = select_next_worker(&selector, server->workers, server->num_workers);
        if (worker_idx == -1) {
            if (g_logging_enabled) {
                write_log(2, "No hay workers activos disponibles para procesar la solicitud");
            }
            free_protocol_router_request(http_request);
            close(client_socket);
            // Desregistrar la conexión ya que fue rechazada
            unregister_connection(client_ip);
            continue;
        }

        worker_t *worker = get_worker_by_index(server->workers, worker_idx);
        if (!worker || !worker->active) {
            if (g_logging_enabled) {
                write_log(2, "Worker seleccionado no válido o inactivo");
            }
            free_protocol_router_request(http_request);
            close(client_socket);
            // Desregistrar la conexión ya que fue rechazada
            unregister_connection(client_ip);
            continue;
        }

        // Adaptar la solicitud para el worker (si es necesario)
        char* adapted_request = adapt_request_for_worker(http_request);
        if (!adapted_request) {
            if (g_logging_enabled) {
                write_log(3, "Error al adaptar la solicitud para el worker");
            }
            free_protocol_router_request(http_request);
            close(client_socket);
            // Desregistrar la conexión ya que fue rechazada
            unregister_connection(client_ip);
            continue;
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
            check_and_recreate_dead_workers(server);

            // Enviar mensaje de error al cliente
            const char *error_response = "HTTP/1.1 503 Service Unavailable\r\n"
                                         "Content-Length: 0\r\n"
                                         "Connection: close\r\n"
                                         "\r\n";
            send(client_socket, error_response, strlen(error_response), 0);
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

                send(client_socket, http_response->raw_data, http_response->length, 0);

                // Liberar recursos de la respuesta adaptada
                free(http_response->raw_data);
                free(http_response);
            } else {
                // Si no se pudo adaptar la respuesta, usar la original
                if (g_logging_enabled) {
                    write_log(2, "No se pudo adaptar la respuesta para el protocolo original, usando respuesta directa");
                }

                send(client_socket, dynamic_response_buffer.data, comm_result.bytes_transferred, 0);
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

        close(client_socket);
        // Desregistrar la conexión al finalizar
        unregister_connection(client_ip);
    }

    return NULL;
}

void print_usage(char *program_name) {
    printf("Uso: %s [-c config_file] [puerto] [ruta_worker] [num_workers]\n", program_name);
    printf("  -c config_file: Ruta al archivo de configuración (por defecto: server_config.ini)\n");
    printf("  puerto: Puerto para escuchar (por defecto: %d)\n", DEFAULT_PORT);
    printf("  ruta_worker: Ruta al script del worker (por defecto: simple_php_worker.php)\n");
    printf("  num_workers: Número de workers a usar ('auto' para núcleos del sistema, por defecto: auto)\n");
    printf("\nEjemplos:\n");
    printf("  %s                          # Puerto %d, worker por defecto, workers automáticos\n", program_name, DEFAULT_PORT);
    printf("  %s -c my_config.ini         # Puerto %d, worker por defecto, workers automáticos, con config personalizado\n", program_name, DEFAULT_PORT);
    printf("  %s 9000                     # Puerto 9000, worker por defecto, workers automáticos\n", program_name);
    printf("  %s 9000 my_app_worker.php   # Puerto 9000, worker personalizado, workers automáticos\n", program_name);
    printf("  %s 9000 my_app_worker.php 8 # Puerto 9000, worker personalizado, 8 workers\n", program_name);
    printf("  %s 9000 my_app_worker.php auto # Puerto 9000, worker personalizado, workers según núcleos\n", program_name);
    printf("  %s -c my_config.ini 9000 my_app_worker.php 8 # Puerto 9000, worker personalizado, 8 workers, con config personalizado\n", program_name);
}

int main(int argc, char *argv[]) {
    // Inicializar con valor por defecto antes de leer la configuración
    g_configured_port = DEFAULT_PORT;
    g_configured_num_workers = -1;  // -1 indica que no se ha configurado aún, se usará auto (núcleos del sistema)

    // Inicializar archivo de configuración por defecto
    strncpy(g_config_file_path, "server_config.ini", MAX_PATH_LENGTH - 1);
    g_config_file_path[MAX_PATH_LENGTH - 1] = '\0';

    // Procesar argumentos de línea de comandos para encontrar -c
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-c") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: La opción -c requiere un argumento.\n");
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
            size_t config_path_len = strlen(argv[i + 1]);
            if (config_path_len >= MAX_PATH_LENGTH) {
                fprintf(stderr, "Error: Ruta al archivo de configuración demasiado larga.\n");
                return EXIT_FAILURE;
            }
            memcpy(g_config_file_path, argv[i + 1], config_path_len);
            g_config_file_path[config_path_len] = '\0';

            // Validar que la ruta sea segura
            if (!is_safe_path(g_config_file_path)) {
                fprintf(stderr, "Error: Ruta del archivo de configuración contiene secuencias de directorio inseguras (../, ..\\, etc.)\n");
                return EXIT_FAILURE;
            }

            // Remover los argumentos -c y la ruta del archivo de argv
            for (int j = i; j < argc - 2; j++) {
                argv[j] = argv[j + 2];
            }
            argc -= 2;
            break;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        }
    }

    // Leer archivo de configuración antes de procesar otros argumentos
    read_config_file(g_config_file_path);

    // Inicializar sistema de logging
    init_logging();

    // Inicializar sistema de control de recursos
    init_resource_control();

    // Inicializar sistema de protocolos
    initialize_protocol_system();

    // Inicializar sistema de plugins
    init_plugin_system();

    // Registrar el plugin de HTTP/2
    register_http2_plugin(&g_server_interface);

    // Registrar inicio del servidor
    if (g_logging_enabled) {
        write_log(1, "RiverD LWAS - Servidor iniciado - Leyendo configuración");
    }

    int port = g_configured_port;  // Usar el valor leído del archivo como base

    // Parsear argumentos de línea de comandos (sobrescribe la configuración si se proporciona)
    if (argc > 1) {
        if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        }

        port = atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            fprintf(stderr, "Error: Puerto inválido. Debe estar entre 1 y 65535.\n");
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }

        g_configured_port = port;  // Actualizar la variable global
    }

    if (argc > 2) {
        size_t worker_path_len = strlen(argv[2]);
        if (worker_path_len >= MAX_PATH_LENGTH) {
            fprintf(stderr, "Error: Ruta al worker demasiado larga.\n");
            return EXIT_FAILURE;
        }

        memcpy(g_worker_path, argv[2], worker_path_len);
        g_worker_path[worker_path_len] = '\0';

        // Validar que la ruta sea segura
        if (!is_safe_path(g_worker_path)) {
            fprintf(stderr, "Error: Ruta contiene secuencias de directorio inseguras (../, ..\\, etc.)\n");
            return EXIT_FAILURE;
        }
    }

    // Procesar tercer argumento: número de workers
    if (argc > 3) {
        if (strcasecmp(argv[3], "auto") == 0) {
            g_configured_num_workers = 0;  // 0 indica que se debe usar el número automático de núcleos
        } else {
            int num = atoi(argv[3]);
            if (num <= 0) {
                fprintf(stderr, "Error: Número inválido de workers: %s\n", argv[3]);
                print_usage(argv[0]);
                return EXIT_FAILURE;
            }
            if (num > MAX_CONFIGURED_WORKERS) {
                printf("Advertencia: Número de workers excede el máximo permitido (%d), limitando a %d\n",
                       MAX_CONFIGURED_WORKERS, MAX_CONFIGURED_WORKERS);
                num = MAX_CONFIGURED_WORKERS;
            }
            g_configured_num_workers = num;
        }
    }

    if (init_server(&g_server, g_configured_port) != 0) {
        fprintf(stderr, "Error inicializando el servidor\n");
        return EXIT_FAILURE;
    }

    if (start_server(&g_server) != 0) {
        fprintf(stderr, "Error iniciando el servidor\n");
        // Liberar recursos en caso de error
        if (g_server.workers) {
            for (int i = 0; i < g_server.num_workers; i++) {
                if (g_server.workers[i].socket_fd > 0) {
                    close(g_server.workers[i].socket_fd);
                }
                if (g_server.workers[i].process_id > 0) {
                    kill(g_server.workers[i].process_id, SIGTERM);
                    waitpid(g_server.workers[i].process_id, NULL, 0);
                }
            }
            free(g_server.workers);
        }
        return EXIT_FAILURE;
    }

    // Limpiar sistema de control de recursos
    cleanup_resource_control();

    // Limpiar sistema de protocolos
    cleanup_protocol_system();

    // Finalizar workers antes de salir
    if (g_server.workers) {
        for (int i = 0; i < g_server.num_workers; i++) {
            if (g_server.workers[i].socket_fd > 0) {
                close(g_server.workers[i].socket_fd);
            }
            if (g_server.workers[i].process_id > 0) {
                // Enviar señal SIGTERM para terminar el worker
                kill(g_server.workers[i].process_id, SIGTERM);
                // Esperar un momento para que el proceso termine
                sleep(1);
                // Verificar si el proceso sigue existiendo y usar SIGKILL si es necesario
                int status;
                pid_t result = waitpid(g_server.workers[i].process_id, &status, WNOHANG);
                if (result == 0) {
                    // El proceso no ha terminado, enviar SIGKILL
                    kill(g_server.workers[i].process_id, SIGKILL);
                    waitpid(g_server.workers[i].process_id, NULL, 0);
                }
            }
        }
        free(g_server.workers);
    }

    // Registrar apagado del servidor
    if (g_logging_enabled) {
        write_log(1, "RiverD LWAS - Servidor detenido");
    }

    printf("RiverD LWAS - Servidor detenido.\n");
    return EXIT_SUCCESS;
}