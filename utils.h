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


// Prototipos de funciones de utilidades
int is_safe_path(const char* path);
int get_system_cores();
int setup_signal_handlers();
void* handle_connections(void* arg);
void str_to_lowercase(char* str);

#endif