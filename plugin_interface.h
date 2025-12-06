#ifndef PLUGIN_INTERFACE_H
#define PLUGIN_INTERFACE_H

#include "types.h"

// Identificador de plugin
#define PLUGIN_API_VERSION 1

// Estructura básica de un plugin
typedef struct {
    const char* name;
    const char* version;
    int api_version;
    int type;  // Tipo de plugin (HTTP, LOGGING, etc.)
    
    // Punteros a funciones del plugin
    int (*init)(void* config);
    int (*process_request)(void* request_data, void** response_data);
    int (*cleanup)(void);
    void* (*get_interface)(const char* interface_name);
} plugin_interface_t;

// Tipos de plugins
typedef enum {
    PLUGIN_HTTP_PROTOCOL = 1,
    PLUGIN_LOGGING = 2,
    PLUGIN_RESOURCE_CONTROL = 3,
    PLUGIN_MISC = 99
} plugin_type_t;

// Funciones para el sistema de plugins
typedef struct {
    plugin_interface_t* (*load_plugin)(const char* filepath);
    int (*unload_plugin)(plugin_interface_t* plugin);
    plugin_interface_t* (*get_plugin_by_name)(const char* name);
    int (*register_plugin)(plugin_interface_t* plugin);
    int (*initialize_all_plugins)(void);
    int (*cleanup_all_plugins)(void);
} plugin_manager_t;

// Funciones estándar que el servidor provee a los plugins
typedef struct {
    void (*log_message)(int level, const char* format, ...);
    int (*is_safe_path)(const char* path);
    void* (*allocate_memory)(size_t size);
    void (*free_memory)(void* ptr);
} server_interface_t;

#endif