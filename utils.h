#ifndef UTILS_H
#define UTILS_H

#include "types.h"

// Variables globales
extern app_server_t g_server;
extern volatile sig_atomic_t g_running;
extern char g_worker_path[MAX_PATH_LENGTH];
extern int g_configured_port;
extern int g_configured_num_workers;
extern char g_binary_path[MAX_PATH_LENGTH];
extern char g_binary_flags[MAX_PATH_LENGTH];
extern char g_config_file_path[MAX_PATH_LENGTH];
extern char g_supported_http_versions[256];
extern int g_http_keep_alive;
extern int g_max_requests_per_connection;

// Variables globales para límites de archivos
extern size_t g_max_file_size;           // Tamaño máximo por archivo individual
extern int g_max_files_per_request;      // Número máximo de archivos por solicitud
extern char g_allowed_file_types[MAX_FILE_TYPES_LENGTH];  // Tipos de archivos permitidos
extern int g_validate_mime_types;        // Validar tipos MIME

// Prototipos de funciones de utilidades
int is_safe_path(const char* path);
int get_system_cores();
int setup_signal_handlers();
void* handle_connections(void* arg);

#endif