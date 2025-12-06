#ifndef PLUGIN_MANAGER_H
#define PLUGIN_MANAGER_H

#include "plugin_interface.h"

// Constantes del sistema de plugins
#define MAX_PLUGINS 32
#define PLUGIN_NAME_LENGTH 128
#define PLUGIN_PATH_LENGTH 512

// Estructura para almacenar información de plugins cargados
typedef struct {
    char name[PLUGIN_NAME_LENGTH];
    char path[PLUGIN_PATH_LENGTH];
    plugin_interface_t* interface;
    int loaded;
    void* handle;  // Para bibliotecas dinámicas (en versiones futuras)
} plugin_entry_t;

// Variables globales del sistema de plugins
extern plugin_entry_t g_plugins[MAX_PLUGINS];
extern int g_num_plugins;
extern plugin_manager_t* g_plugin_manager;

// Funciones del sistema de plugins
int init_plugin_system();
int load_plugin(const char* filepath);
int unload_plugin(const char* name);
int register_plugin_interface(plugin_interface_t* plugin);
int initialize_all_plugins();
int cleanup_all_plugins();
plugin_interface_t* get_plugin_by_name(const char* name);
int run_plugins_by_type(plugin_type_t type, void* data);

// Funciones para implementar la interfaz del plugin manager
plugin_interface_t* internal_load_plugin(const char* filepath);
int internal_unload_plugin(plugin_interface_t* plugin);
plugin_interface_t* internal_get_plugin_by_name(const char* name);
int internal_register_plugin(plugin_interface_t* plugin);
int internal_initialize_all_plugins(void);
int internal_cleanup_all_plugins(void);

#endif