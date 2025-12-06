#include "protocol_selector.h"
#include "logging.h"
#include "utils.h"
#include <string.h>
#include <stdlib.h>

// Función para verificar si una versión HTTP está soportada
int is_http_version_supported(const char* version) {
    // Parsear la lista de versiones soportadas desde la configuración
    int count;
    char** supported_versions = parse_supported_versions(g_supported_http_versions, &count);
    
    for (int i = 0; i < count; i++) {
        if (strcmp(supported_versions[i], version) == 0) {
            free_supported_versions(supported_versions, count);
            return 1;
        }
    }
    
    free_supported_versions(supported_versions, count);
    return 0;
}

// Función para parsear la cadena de versiones soportadas
char** parse_supported_versions(const char* versions_str, int* count) {
    if (!versions_str || !count) return NULL;
    
    // Contar las versiones
    int temp_count = 0;
    char* temp_str = strdup(versions_str);
    if (!temp_str) return NULL;
    
    char* token = strtok(temp_str, ",");
    while (token) {
        // Eliminar espacios en blanco
        while (*token == ' ') token++;
        char* end = token + strlen(token) - 1;
        while (end > token && *end == ' ') end--;
        *(end + 1) = '\0';
        
        temp_count++;
        token = strtok(NULL, ",");
    }
    
    free(temp_str);
    
    if (temp_count == 0) {
        *count = 0;
        return NULL;
    }
    
    // Ahora parsear las versiones
    char** versions = malloc(temp_count * sizeof(char*));
    if (!versions) {
        *count = 0;
        return NULL;
    }
    
    temp_str = strdup(versions_str);
    if (!temp_str) {
        free(versions);
        *count = 0;
        return NULL;
    }
    
    int idx = 0;
    token = strtok(temp_str, ",");
    while (token && idx < temp_count) {
        // Eliminar espacios en blanco
        while (*token == ' ') token++;
        char* end = token + strlen(token) - 1;
        while (end > token && *end == ' ') end--;
        *(end + 1) = '\0';
        
        versions[idx] = strdup(token);
        if (!versions[idx]) {
            // Si falla la duplicación, liberar los anteriores
            for (int i = 0; i < idx; i++) {
                free(versions[i]);
            }
            free(versions);
            free(temp_str);
            *count = 0;
            return NULL;
        }
        idx++;
        token = strtok(NULL, ",");
    }
    
    free(temp_str);
    *count = temp_count;
    return versions;
}

// Función para liberar versiones parseadas
void free_supported_versions(char** versions, int count) {
    if (!versions) return;
    
    for (int i = 0; i < count; i++) {
        if (versions[i]) {
            free(versions[i]);
        }
    }
    free(versions);
}

// Función para seleccionar el handler de protocolo adecuado
protocol_handler_t* select_protocol_handler(const char* protocol_version) {
    if (!protocol_version) return NULL;
    
    // Verificar si la versión está soportada
    if (!is_http_version_supported(protocol_version)) {
        if (g_logging_enabled) {
            write_log(2, "Versión HTTP no soportada: %s", protocol_version);
        }
        return NULL;
    }
    
    // Por ahora, solo soportamos HTTP/1.1, pero preparado para expandir
    static protocol_handler_t handler;
    if (strcmp(protocol_version, "1.1") == 0) {
        handler.type = PROTO_HTTP_1_1;
        // Inicializar funciones para HTTP/1.1 (actualmente usaríamos http_protocol.c)
        handler.parse_request = NULL;  // Será implementado cuando se integre completamente
        handler.validate_request = NULL;
        handler.free_request = NULL;
        handler.send_response = NULL;
        return &handler;
    }
    else if (strcmp(protocol_version, "2") == 0) {
        handler.type = PROTO_HTTP_2;
        // Las funciones para HTTP/2 se implementarán más adelante
        handler.parse_request = NULL;
        handler.validate_request = NULL;
        handler.free_request = NULL;
        handler.send_response = NULL;
        return &handler;
    }
    
    return NULL;
}

// Inicializar el sistema de protocolos
int initialize_protocol_system() {
    // Validar que la configuración de versiones sea válida
    int count;
    char** versions = parse_supported_versions(g_supported_http_versions, &count);
    
    if (!versions) {
        if (g_logging_enabled) {
            write_log(1, "No se especificaron versiones HTTP soportadas, usando valor por defecto '1.1'");
        }
        strcpy(g_supported_http_versions, "1.1");
        return 1;
    }
    
    // Verificar que todas las versiones sean válidas
    for (int i = 0; i < count; i++) {
        if (strcmp(versions[i], "1.1") != 0 && strcmp(versions[i], "2") != 0) {
            if (g_logging_enabled) {
                write_log(2, "Versión HTTP no soportada en configuración: %s", versions[i]);
            }
            // Solo permitir versiones reconocidas
        }
    }
    
    free_supported_versions(versions, count);
    
    if (g_logging_enabled) {
        write_log(1, "Sistema de protocolos inicializado. Versiones soportadas: %s", g_supported_http_versions);
    }
    
    return 1;
}

// Limpiar el sistema de protocolos
void cleanup_protocol_system() {
    // Actualmente no hay recursos dinámicos que liberar
    if (g_logging_enabled) {
        write_log(1, "Sistema de protocolos limpiado");
    }
}