#ifndef TYPES_H
#define TYPES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <stdint.h>
#include <errno.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <poll.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/sysinfo.h>
#include <strings.h>
#include <time.h>
#include <stdarg.h>
#include <arpa/inet.h>

#define DEFAULT_PORT 8080
#define MAX_WORKERS 3
#define MAX_BACKLOG 100
#define BUFFER_SIZE 8192
#define INITIAL_BUFFER_SIZE 8192  // Tamaño inicial para buffers dinámicos
#define MAX_PATH_LENGTH 1024
#define MAX_CONFIGURED_WORKERS 100  // Límite máximo configurable de workers
#define MAX_FILE_TYPES_LENGTH 1024  // Longitud máxima para la lista de tipos de archivo permitidos

// Estructura para buffer dinámico
typedef struct {
    char *data;
    size_t size;
    size_t capacity;
} dynamic_buffer_t;

// Estructura para representar un worker
typedef struct {
    int socket_fd;
    pid_t process_id;
    int active;
} worker_t;

// Estructura para representar el servidor
typedef struct {
    int server_fd;
    int port;
    int running;
    worker_t *workers;  // Cambiado de array fijo a puntero dinámico
    int num_workers;
    int max_workers;    // Nuevo campo para almacenar el máximo de workers configurados
} app_server_t;

// Estructura para rastrear conexiones por IP
typedef struct {
    char ip[INET_ADDRSTRLEN];
    int count;
    time_t last_access;
} ip_connection_t;

#endif