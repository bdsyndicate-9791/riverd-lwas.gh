#ifndef RESOURCE_CONTROL_H
#define RESOURCE_CONTROL_H

#include "types.h"
#include "logging.h"

// Variables para control de recursos
extern int g_max_connections;        // Número máximo de conexiones concurrentes
extern int g_client_timeout;         // Tiempo de espera para clientes (en segundos)
extern int g_connections_per_ip;     // Número máximo de conexiones por IP
extern int g_current_connections;    // Contador de conexiones actuales
extern ip_connection_t *g_ip_connections;
extern int g_ip_connections_count;
extern int g_ip_connections_capacity;

// Prototipos de funciones de control de recursos
void init_resource_control();
void cleanup_resource_control();
int find_ip_index(const char* ip);
int register_connection(const char* client_ip);
void unregister_connection(const char* client_ip);
int set_socket_timeout(int sockfd, int timeout_seconds);

#endif