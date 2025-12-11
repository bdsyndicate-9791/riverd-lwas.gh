#ifndef MULTIPART_PLUGIN_H
#define MULTIPART_PLUGIN_H

#include "plugin_interface.h"
#include "types.h"
#include <time.h>

// Parámetros de configuración por defecto
#define DEFAULT_MULTIPART_ENABLED 1
#define DEFAULT_TEMP_DIR "/tmp/riverd_uploads"
#define DEFAULT_MAX_FILE_SIZE 10485760  // 10MB
#define DEFAULT_MAX_REQUEST_SIZE 52428800  // 50MB
#define DEFAULT_TTL_SECONDS 3600  // 1 hora
#define DEFAULT_CLEANUP_INTERVAL 300  // 5 minutos
#define DEFAULT_PRESERVE_TEMP_FILES 0  // 0 = eliminar archivos temporales, 1 = conservar

// Estructura para información de archivos temporales
typedef struct {
    char filename[256];
    char temp_path[1024];
    size_t size;
    char content_type[128];  // Tipo MIME del archivo
    time_t created_time;
    time_t ttl_time;
    int in_use;  // Bandera para saber si está siendo usado
} temp_file_info_t;

// Estructura para el almacenamiento de archivos temporales
typedef struct {
    temp_file_info_t *files;
    int count;
    int capacity;
    pthread_mutex_t mutex;
} temp_file_store_t;

// Configuración del plugin
typedef struct {
    int enabled;
    char temp_dir[1024];
    size_t max_file_size;
    size_t max_request_size;
    int ttl_seconds;
    int cleanup_interval;
    int preserve_temp_files;  // Nuevo parámetro: 1 para conservar archivos temporales, 0 para eliminarlos
} multipart_config_t;

// Interfaz específica del plugin de multipart
typedef struct {
    int (*process_multipart_request)(const char* request_data, char** processed_request);
    int (*cleanup_temp_files)(void);
    int (*add_file_headers)(char* response_buffer, const temp_file_info_t* files, int file_count);
} multipart_plugin_interface_t;

// Variables globales
extern multipart_config_t g_multipart_config;
extern temp_file_store_t g_temp_files;

// Declaración de la interfaz pública del plugin
extern plugin_interface_t multipart_plugin;

// Funciones de inicialización del plugin
int multipart_plugin_init(void* config);
int multipart_plugin_process_request(void* request_data, void** response_data);
int multipart_plugin_cleanup(void);
void* multipart_plugin_get_interface(const char* interface_name);

// Función para registrar el plugin
int register_multipart_plugin(server_interface_t* server_iface);

// Funciones auxiliares
int init_temp_file_store(void);
int cleanup_temp_file_store(void);
int add_temp_file(const char* filename, const char* temp_path, size_t size, const char* content_type, int ttl_seconds);
int remove_temp_file(const char* temp_path);
int cleanup_expired_files(void);
int validate_multipart_request(const char* request_data, size_t request_size);
int process_multipart_data(const char* request_data, char** processed_request);
int start_cleanup_scheduler(void);
int stop_cleanup_scheduler(void);

// Funciones para manipular headers de respuesta
int add_uploaded_files_to_headers(char* response_buffer, const temp_file_info_t* files, int file_count);

// Función para eliminar archivos temporales asociados a una solicitud
int cleanup_request_temp_files(void);

#endif