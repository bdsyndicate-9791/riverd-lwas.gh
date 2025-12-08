#include "worker_manager.h"
#include "logging.h"
#include "config.h"
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <time.h>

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