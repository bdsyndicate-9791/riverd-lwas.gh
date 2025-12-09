#ifndef CLIENT_CONNECTION_HANDLER_H
#define CLIENT_CONNECTION_HANDLER_H

#include "types.h"
#include "protocol_router.h"
#include "worker_manager.h"
#include "worker_selector.h"

// Estructura para almacenar información de contexto de la conexión
typedef struct {
    app_server_t* server;
    worker_selector_t* selector;
    char client_ip[INET_ADDRSTRLEN];
    int client_socket;
} connection_context_t;

// Función para inicializar el contexto de conexión
connection_context_t* init_connection_context(app_server_t* server, worker_selector_t* selector, 
                                           const char* client_ip, int client_socket);

// Función para limpiar el contexto de conexión
void cleanup_connection_context(connection_context_t* context);

// Función para procesar la solicitud del cliente
int process_client_request(connection_context_t* context);

// Función para validar la solicitud antes de procesarla
int validate_request(const char* request_buffer, size_t bytes_read, const char* client_ip);

// Función para verificar límites de solicitud multipart
int check_multipart_limits(const char* request_buffer, const char* method, const char* uri);

#endif