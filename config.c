#include "config.h"

// Función simple para leer configuración desde archivo INI
int read_config_file(const char* filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        printf("Advertencia: No se pudo abrir el archivo de configuración %s, usando valores por defecto\n", filename);
        return 0; // Devolver 0 para continuar con valores por defecto
    }

    char line[4096];  // Aumentar el tamaño del buffer para líneas más largas
    int in_workers_section = 0;
    int in_server_section = 0;
    int in_general_section = 0;  // Nuevo: sección general para configuración de workers
    int in_logging_section = 0;  // Nueva: sección para configuración de logging
    int in_limits_section = 0;   // Nueva: sección para configuración de límites
    int in_http_section = 0;     // Nueva: sección para configuración de HTTP
    while (fgets(line, sizeof(line), file)) {
        // Eliminar salto de línea
        line[strcspn(line, "\n")] = 0;

        // Saltar comentarios y líneas vacías
        if (line[0] == '#' || line[0] == ';' || strlen(line) == 0) {
            continue;
        }

        // Verificar si estamos entrando en una sección
        if (line[0] == '[' && line[strlen(line)-1] == ']') {
            if (strstr(line, "server") != NULL) {
                in_server_section = 1;
                in_workers_section = 0;
                in_general_section = 0;
                in_logging_section = 0;
                in_limits_section = 0;
                in_http_section = 0;
                continue;
            } else if (strstr(line, "workers") != NULL) {
                in_workers_section = 1;
                in_server_section = 0;
                in_general_section = 0;
                in_logging_section = 0;
                in_limits_section = 0;
                in_http_section = 0;
                continue;
            } else if (strstr(line, "logging") != NULL) {
                in_logging_section = 1;
                in_server_section = 0;
                in_workers_section = 0;
                in_general_section = 0;
                in_limits_section = 0;
                in_http_section = 0;
                continue;
            } else if (strstr(line, "limits") != NULL) {
                in_limits_section = 1;
                in_server_section = 0;
                in_workers_section = 0;
                in_general_section = 0;
                in_logging_section = 0;
                in_http_section = 0;
                continue;
            } else if (strstr(line, "http") != NULL) {
                in_http_section = 1;
                in_server_section = 0;
                in_workers_section = 0;
                in_general_section = 0;
                in_logging_section = 0;
                in_limits_section = 0;
                continue;
            } else if (strstr(line, "uploads") != NULL || strstr(line, "multipart") != NULL) {
                // Tratar esta sección como uploads/multipart para la configuración del plugin
                // Por ahora, no cambiar ningún flag ya que la configuración se manejará en el plugin
                continue;
            } else {  // Sección general u otra sección que pueda contener configuración de workers
                in_general_section = 1;
                in_server_section = 0;
                in_workers_section = 0;
                in_logging_section = 0;
                in_limits_section = 0;
                in_http_section = 0;
                continue;
            }
        }

        // Parsear configuración
        if (in_server_section || in_workers_section || in_general_section || in_logging_section || in_limits_section || in_http_section) {  // Solo procesar si estamos en una sección válida
            // Hacer una copia de la línea para no dañar la original al usar strtok
            char line_copy[4096];  // Aumentar tamaño también para la copia
            size_t len = strlen(line);
            if (len >= sizeof(line_copy)) {
                printf("Advertencia: Línea demasiado larga, truncando\n");
                len = sizeof(line_copy) - 1;
            }
            memcpy(line_copy, line, len);
            line_copy[len] = '\0';

            char *key = strtok(line_copy, "=");
            char *value = strtok(NULL, "=");

            if (key && value) {
                // Eliminar espacios en blanco de la clave
                while (*key == ' ' || *key == '\t') key++;
                char *key_end = key + strlen(key) - 1;
                while (key_end > key && (*key_end == ' ' || *key_end == '\t')) {
                    *key_end = '\0';
                    key_end--;
                }

                // Eliminar espacios en blanco del valor
                while (*value == ' ' || *value == '\t') value++;

                if (in_server_section && strcmp(key, "port") == 0) {
                    g_configured_port = atoi(value);
                    if (g_configured_port <= 0 || g_configured_port > 65535) {
                        printf("Advertencia: Puerto inválido en configuración, usando valor por defecto\n");
                        g_configured_port = DEFAULT_PORT;
                    }
                } else if ((in_workers_section || in_general_section) && strcmp(key, "num_workers") == 0) {
                    // Verificar si el valor es "auto"
                    if (strcasecmp(value, "auto") == 0) {
                        g_configured_num_workers = 0;  // 0 indica que se debe usar el número automático de núcleos
                    } else {
                        int num = atoi(value);
                        if (num <= 0) {
                            printf("Advertencia: Número inválido de workers en configuración, usando auto (núcleos del sistema)\n");
                            g_configured_num_workers = 0;
                        } else {
                            if (num > MAX_CONFIGURED_WORKERS) {
                                printf("Advertencia: Número de workers excede el máximo permitido (%d), limitando a %d\n",
                                       MAX_CONFIGURED_WORKERS, MAX_CONFIGURED_WORKERS);
                                num = MAX_CONFIGURED_WORKERS;
                            }
                            g_configured_num_workers = num;
                        }
                    }
                } else if (in_workers_section && strcmp(key, "binary_path") == 0) {
                    size_t value_len = strlen(value);
                    if (value_len >= MAX_PATH_LENGTH) {
                        printf("Advertencia: Ruta del binario demasiado larga, truncando\n");
                        value_len = MAX_PATH_LENGTH - 1;
                    }
                    memcpy(g_binary_path, value, value_len);
                    g_binary_path[value_len] = '\0';

                    // Validar que la ruta sea segura
                    if (!is_safe_path(g_binary_path)) {
                        printf("Advertencia: Ruta del binario contiene secuencias de directorio inseguras, usando valor por defecto\n");
                        strncpy(g_binary_path, "/usr/bin/php", MAX_PATH_LENGTH - 1);
                        g_binary_path[MAX_PATH_LENGTH - 1] = '\0';
                    }
                } else if (in_workers_section && strcmp(key, "worker_path") == 0) {
                    size_t value_len = strlen(value);
                    if (value_len >= MAX_PATH_LENGTH) {
                        printf("Advertencia: Ruta del worker demasiado larga, truncando\n");
                        value_len = MAX_PATH_LENGTH - 1;
                    }
                    memcpy(g_worker_path, value, value_len);
                    g_worker_path[value_len] = '\0';

                    // Validar que la ruta sea segura
                    if (!is_safe_path(g_worker_path)) {
                        printf("Advertencia: Ruta del worker contiene secuencias de directorio inseguras, usando valor por defecto\n");
                        strncpy(g_worker_path, "simple_php_worker.php", MAX_PATH_LENGTH - 1);
                        g_worker_path[MAX_PATH_LENGTH - 1] = '\0';
                    }
                } else if (in_workers_section && strcmp(key, "binary_flags") == 0) {
                    size_t value_len = strlen(value);
                    if (value_len >= MAX_PATH_LENGTH) {
                        printf("Advertencia: Flags del binario demasiado largas, truncando\n");
                        value_len = MAX_PATH_LENGTH - 1;
                    }
                    memcpy(g_binary_flags, value, value_len);
                    g_binary_flags[value_len] = '\0';
                } else if (in_logging_section && strcmp(key, "enabled") == 0) {
                    g_logging_enabled = atoi(value) ? 1 : 0;
                } else if (in_logging_section && strcmp(key, "log_file") == 0) {
                    size_t value_len = strlen(value);
                    if (value_len >= MAX_PATH_LENGTH) {
                        printf("Advertencia: Ruta del archivo de log demasiado larga, truncando\n");
                        value_len = MAX_PATH_LENGTH - 1;
                    }
                    memcpy(g_log_file_path, value, value_len);
                    g_log_file_path[value_len] = '\0';

                    // Validar que la ruta sea segura
                    if (!is_safe_path(g_log_file_path)) {
                        printf("Advertencia: Ruta del archivo de log contiene secuencias de directorio inseguras, usando valor por defecto\n");
                        strncpy(g_log_file_path, "/tmp/phpwkd.log", MAX_PATH_LENGTH - 1);
                        g_log_file_path[MAX_PATH_LENGTH - 1] = '\0';
                    }
                } else if (in_logging_section && strcmp(key, "level") == 0) {
                    if (strcasecmp(value, "debug") == 0) {
                        g_log_level = 0;
                    } else if (strcasecmp(value, "info") == 0) {
                        g_log_level = 1;
                    } else if (strcasecmp(value, "warn") == 0) {
                        g_log_level = 2;
                    } else if (strcasecmp(value, "error") == 0) {
                        g_log_level = 3;
                    } else {
                        printf("Advertencia: Nivel de log inválido '%s', usando 'info' por defecto\n", value);
                        g_log_level = 1;
                    }
                } else if (in_limits_section && strcmp(key, "max_connections") == 0) {
                    int max_conn = atoi(value);
                    g_max_connections = (max_conn > 0) ? max_conn : 0;  // 0 significa ilimitado
                } else if (in_limits_section && strcmp(key, "client_timeout") == 0) {
                    int timeout = atoi(value);
                    g_client_timeout = (timeout > 0) ? timeout : 30;  // Valor por defecto 30 segundos
                } else if (in_limits_section && strcmp(key, "connections_per_ip") == 0) {
                    int conn_per_ip = atoi(value);
                    g_connections_per_ip = (conn_per_ip > 0) ? conn_per_ip : 0;  // 0 significa ilimitado
                } else if (in_http_section && strcmp(key, "supported_versions") == 0) {
                    size_t value_len = strlen(value);
                    if (value_len >= sizeof(g_supported_http_versions)) {
                        printf("Advertencia: Lista de versiones HTTP demasiado larga, truncando\n");
                        value_len = sizeof(g_supported_http_versions) - 1;
                    }
                    memcpy(g_supported_http_versions, value, value_len);
                    g_supported_http_versions[value_len] = '\0';
                } else if (in_http_section && strcmp(key, "keep_alive") == 0) {
                    g_http_keep_alive = atoi(value) ? 1 : 0;
                } else if (in_http_section && strcmp(key, "max_requests_per_connection") == 0) {
                    int max_requests = atoi(value);
                    g_max_requests_per_connection = (max_requests > 0) ? max_requests : 1;  // Valor mínimo 1
                }

                // Para la sección de uploads/multipart - manejar en el plugin
                // Solo procesamos la configuración si estamos en la sección uploads
                else if (strstr(line, "[uploads]") || strstr(line, "[UPLOADS]") || strstr(line, "[multipart]") || strstr(line, "[MULTIPART]")) {
                    // La configuración específica se manejará en el plugin
                    continue;
                }
            }
        }
    }

    fclose(file);
    return 0;
}