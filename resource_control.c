#include "resource_control.h"

// Variables para límites de recursos
int g_max_connections = 100;        // Número máximo de conexiones concurrentes
int g_client_timeout = 30;          // Tiempo de espera para clientes (en segundos)
int g_connections_per_ip = 10;      // Número máximo de conexiones por IP
int g_current_connections = 0;      // Contador de conexiones actuales

// Array para rastrear conexiones por IP
ip_connection_t *g_ip_connections = NULL;
int g_ip_connections_count = 0;
int g_ip_connections_capacity = 0;

// Función para inicializar el sistema de control de recursos
void init_resource_control() {
    // Inicializar array dinámico para rastrear IPs
    g_ip_connections_capacity = 100;  // Capacidad inicial
    g_ip_connections = malloc(g_ip_connections_capacity * sizeof(ip_connection_t));
    if (!g_ip_connections) {
        if (g_logging_enabled) {
            write_log(3, "Error al inicializar control de recursos: no se pudo asignar memoria");
        }
        return;
    }
    
    g_ip_connections_count = 0;
    g_current_connections = 0;
    
    if (g_logging_enabled) {
        write_log(1, "Sistema de control de recursos inicializado: max_connections=%d, connections_per_ip=%d, client_timeout=%d", 
                  g_max_connections, g_connections_per_ip, g_client_timeout);
    }
}

// Función para limpiar el sistema de control de recursos
void cleanup_resource_control() {
    if (g_ip_connections) {
        free(g_ip_connections);
        g_ip_connections = NULL;
    }
    g_ip_connections_count = 0;
    g_ip_connections_capacity = 0;
}

// Función para encontrar una IP en el array de conexiones
int find_ip_index(const char* ip) {
    for (int i = 0; i < g_ip_connections_count; i++) {
        if (strcmp(g_ip_connections[i].ip, ip) == 0) {
            return i;
        }
    }
    return -1;
}

// Función para registrar una nueva conexión
int register_connection(const char* client_ip) {
    // Verificar límites generales
    if (g_max_connections > 0 && g_current_connections >= g_max_connections) {
        if (g_logging_enabled) {
            write_log(2, "Límite de conexiones máximas alcanzado: %d/%d", g_current_connections, g_max_connections);
        }
        return 0;  // No se puede aceptar más conexiones
    }

    // Verificar límites por IP
    int ip_index = find_ip_index(client_ip);
    if (ip_index >= 0) {
        // IP ya registrada
        if (g_connections_per_ip > 0 && g_ip_connections[ip_index].count >= g_connections_per_ip) {
            if (g_logging_enabled) {
                write_log(2, "Límite de conexiones por IP alcanzado para %s: %d/%d", 
                          client_ip, g_ip_connections[ip_index].count, g_connections_per_ip);
            }
            return 0;  // No se puede aceptar más conexiones de esta IP
        }
        // Incrementar contador de esta IP
        g_ip_connections[ip_index].count++;
    } else {
        // Nueva IP
        if (g_connections_per_ip > 0) {  // Solo si hay límite por IP
            // Verificar si necesitamos más espacio
            if (g_ip_connections_count >= g_ip_connections_capacity) {
                // Aumentar tamaño del array
                g_ip_connections_capacity *= 2;
                ip_connection_t *temp = realloc(g_ip_connections, 
                                                g_ip_connections_capacity * sizeof(ip_connection_t));
                if (!temp) {
                    if (g_logging_enabled) {
                        write_log(3, "Error al redimensionar array de IP: no se pudo asignar memoria");
                    }
                    return 0;
                }
                g_ip_connections = temp;
            }
            
            // Agregar nueva IP
            strncpy(g_ip_connections[g_ip_connections_count].ip, client_ip, INET_ADDRSTRLEN - 1);
            g_ip_connections[g_ip_connections_count].ip[INET_ADDRSTRLEN - 1] = '\0';
            g_ip_connections[g_ip_connections_count].count = 1;
            g_ip_connections[g_ip_connections_count].last_access = time(NULL);
            g_ip_connections_count++;
        }
    }
    
    // Incrementar contador global
    g_current_connections++;
    
    if (g_logging_enabled) {
        write_log(0, "Conexión registrada: IP=%s, total actual=%d", client_ip, g_current_connections);
    }
    
    return 1;  // Conexión registrada con éxito
}

// Función para eliminar una conexión
void unregister_connection(const char* client_ip) {
    // Decrementar contador global
    if (g_current_connections > 0) {
        g_current_connections--;
    }
    
    // Actualizar contador por IP
    int ip_index = find_ip_index(client_ip);
    if (ip_index >= 0) {
        if (g_ip_connections[ip_index].count > 0) {
            g_ip_connections[ip_index].count--;
        }
        
        // Si no quedan conexiones de esta IP, podemos considerar removerla
        if (g_ip_connections[ip_index].count <= 0) {
            // Mover el último elemento al lugar del eliminado (orden no importa)
            g_ip_connections[ip_index] = g_ip_connections[g_ip_connections_count - 1];
            g_ip_connections_count--;
        }
    }
    
    if (g_logging_enabled) {
        write_log(0, "Conexión removida: IP=%s, total actual=%d", client_ip, g_current_connections);
    }
}

// Función para establecer timeout en socket
int set_socket_timeout(int sockfd, int timeout_seconds) {
    struct timeval timeout;  
    timeout.tv_sec = timeout_seconds;
    timeout.tv_usec = 0;
    
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        if (g_logging_enabled) {
            write_log(2, "Error al establecer timeout de recepción: %s", strerror(errno));
        }
        return -1;
    }
    
    if (setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) < 0) {
        if (g_logging_enabled) {
            write_log(2, "Error al establecer timeout de envío: %s", strerror(errno));
        }
        return -1;
    }
    
    return 0;
}