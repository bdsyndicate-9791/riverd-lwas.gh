#include "plugin_manager.h"
#include "logging.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Variables globales
plugin_entry_t g_plugins[MAX_PLUGINS];
int g_num_plugins = 0;
plugin_manager_t* g_plugin_manager = NULL;


// Implementación de las funciones del sistema de plugins
int init_plugin_system() {
    // Inicializar la estructura del plugin manager
    if (!g_plugin_manager) {
        g_plugin_manager = malloc(sizeof(plugin_manager_t));
        if (!g_plugin_manager) {
            if (g_logging_enabled) {
                write_log(3, "Error al inicializar el sistema de plugins: no se pudo asignar memoria");
            }
            return -1;
        }
    }

    // Asignar funciones a la interfaz del plugin manager
    g_plugin_manager->load_plugin = internal_load_plugin;
    g_plugin_manager->unload_plugin = internal_unload_plugin;
    g_plugin_manager->get_plugin_by_name = internal_get_plugin_by_name;
    g_plugin_manager->register_plugin = internal_register_plugin;
    g_plugin_manager->initialize_all_plugins = internal_initialize_all_plugins;
    g_plugin_manager->cleanup_all_plugins = internal_cleanup_all_plugins;

    // Inicializar array de plugins
    memset(g_plugins, 0, sizeof(g_plugins));
    g_num_plugins = 0;

    if (g_logging_enabled) {
        write_log(1, "Sistema de plugins inicializado correctamente");
    }

    return 0;
}

plugin_interface_t* internal_load_plugin(const char* filepath) {
    // En esta implementación inicial, simularemos la carga de plugins estáticos
    // En versiones futuras, esto cargaría dinámicamente bibliotecas .so
    
    if (!filepath || g_num_plugins >= MAX_PLUGINS) {
        if (g_logging_enabled) {
            write_log(3, "Error al cargar plugin: límite de plugins alcanzado o archivo inválido");
        }
        return NULL;
    }

    // Verificar que la ruta sea segura
    if (!is_safe_path(filepath)) {
        if (g_logging_enabled) {
            write_log(3, "Error al cargar plugin: ruta insegura: %s", filepath);
        }
        return NULL;
    }

    // En esta implementación inicial, simplemente registramos el path
    plugin_entry_t* entry = &g_plugins[g_num_plugins];
    strncpy(entry->name, "dummy_plugin", PLUGIN_NAME_LENGTH - 1);
    entry->name[PLUGIN_NAME_LENGTH - 1] = '\0';
    
    strncpy(entry->path, filepath, PLUGIN_PATH_LENGTH - 1);
    entry->path[PLUGIN_PATH_LENGTH - 1] = '\0';
    
    entry->interface = NULL;  // No hay interfaz real en esta implementación inicial
    entry->loaded = 1;
    entry->handle = NULL;

    g_num_plugins++;

    if (g_logging_enabled) {
        write_log(1, "Plugin registrado: %s", filepath);
    }

    return NULL; // En esta implementación inicial, no devolvemos una interfaz real
}

int internal_unload_plugin(plugin_interface_t* plugin) {
    // En la implementación inicial, simplemente marcamos como no cargado
    for (int i = 0; i < g_num_plugins; i++) {
        if (g_plugins[i].interface == plugin) {
            g_plugins[i].loaded = 0;
            g_plugins[i].interface = NULL;
            if (g_plugins[i].handle) {
                // En implementaciones futuras, aquí se haría dlclose()
                g_plugins[i].handle = NULL;
            }
            
            if (g_logging_enabled) {
                write_log(1, "Plugin descargado: %s", g_plugins[i].name);
            }
            return 0;
        }
    }
    
    return -1; // Plugin no encontrado
}

plugin_interface_t* internal_get_plugin_by_name(const char* name) {
    if (!name) return NULL;
    
    for (int i = 0; i < g_num_plugins; i++) {
        if (g_plugins[i].loaded && strcmp(g_plugins[i].name, name) == 0) {
            return g_plugins[i].interface;
        }
    }
    
    return NULL;
}

int internal_register_plugin(plugin_interface_t* plugin) {
    if (!plugin || !plugin->name || g_num_plugins >= MAX_PLUGINS) {
        return -1;
    }

    // Verificar si ya existe un plugin con este nombre
    for (int i = 0; i < g_num_plugins; i++) {
        if (g_plugins[i].loaded && strcmp(g_plugins[i].name, plugin->name) == 0) {
            if (g_logging_enabled) {
                write_log(2, "Plugin ya registrado: %s", plugin->name);
            }
            return -1;
        }
    }

    // Registrar el nuevo plugin
    plugin_entry_t* entry = &g_plugins[g_num_plugins];
    strncpy(entry->name, plugin->name, PLUGIN_NAME_LENGTH - 1);
    entry->name[PLUGIN_NAME_LENGTH - 1] = '\0';
    
    entry->interface = plugin;
    entry->loaded = 1;
    entry->handle = NULL;

    // Copiar el path como "plugin_name.so" para demostración
    snprintf(entry->path, PLUGIN_PATH_LENGTH, "./%s.so", plugin->name);

    g_num_plugins++;

    if (g_logging_enabled) {
        write_log(1, "Plugin registrado: %s (tipo: %d)", plugin->name, plugin->type);
    }

    return 0;
}

int internal_initialize_all_plugins(void) {
    int initialized_count = 0;
    
    for (int i = 0; i < g_num_plugins; i++) {
        if (g_plugins[i].loaded && g_plugins[i].interface && g_plugins[i].interface->init) {
            int result = g_plugins[i].interface->init(NULL); // Pasar configuración vacía por ahora
            if (result == 0) {
                initialized_count++;
            } else {
                if (g_logging_enabled) {
                    write_log(2, "Plugin falló en inicialización: %s", g_plugins[i].name);
                }
            }
        }
    }

    if (g_logging_enabled) {
        write_log(1, "%d de %d plugins inicializados", initialized_count, g_num_plugins);
    }

    return initialized_count;
}

int internal_cleanup_all_plugins(void) {
    int cleaned_count = 0;
    
    for (int i = 0; i < g_num_plugins; i++) {
        if (g_plugins[i].loaded && g_plugins[i].interface && g_plugins[i].interface->cleanup) {
            if (g_plugins[i].interface->cleanup() == 0) {
                cleaned_count++;
            }
        }
    }
    
    // Resetear sistema
    memset(g_plugins, 0, sizeof(g_plugins));
    g_num_plugins = 0;

    if (g_logging_enabled) {
        write_log(1, "%d plugins limpiados", cleaned_count);
    }

    return cleaned_count;
}

// Funciones wrapper para acceso externo
int load_plugin(const char* filepath) {
    if (!g_plugin_manager) return -1;
    plugin_interface_t* result = g_plugin_manager->load_plugin(filepath);
    return result ? 0 : -1;
}

int unload_plugin(const char* name) {
    if (!g_plugin_manager) return -1;
    plugin_interface_t* plugin = get_plugin_by_name(name);
    if (!plugin) return -1;
    return g_plugin_manager->unload_plugin(plugin);
}

plugin_interface_t* get_plugin_by_name(const char* name) {
    if (!g_plugin_manager) return NULL;
    return g_plugin_manager->get_plugin_by_name(name);
}

int register_plugin_interface(plugin_interface_t* plugin) {
    if (!g_plugin_manager) return -1;
    return g_plugin_manager->register_plugin(plugin);
}

int initialize_all_plugins() {
    if (!g_plugin_manager) return -1;
    return g_plugin_manager->initialize_all_plugins();
}

int cleanup_all_plugins() {
    if (!g_plugin_manager) return -1;
    return g_plugin_manager->cleanup_all_plugins();
}

// Función para ejecutar plugins de un tipo específico
int run_plugins_by_type(plugin_type_t type, void* data) {
    int executed = 0;
    
    for (int i = 0; i < g_num_plugins; i++) {
        if (g_plugins[i].loaded &&
            g_plugins[i].interface &&
            (plugin_type_t)g_plugins[i].interface->type == type &&
            g_plugins[i].interface->process_request) {

            if (g_plugins[i].interface->process_request(data, NULL) == 0) {
                executed++;
            }
        }
    }
    
    return executed;
}