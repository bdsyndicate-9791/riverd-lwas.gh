#include "logging.h"

// Variables para logging
int g_logging_enabled = 0;
char g_log_file_path[MAX_PATH_LENGTH] = "/tmp/phpwkd.log";  // Ruta por defecto
int g_log_level = 2;  // 0: debug, 1: info, 2: warn, 3: error

// Función para inicializar el sistema de logging
void init_logging() {
    if (!g_logging_enabled) {
        return;
    }

    // Intentar abrir el archivo de log para verificar si es escribible
    FILE *log_file = fopen(g_log_file_path, "a");
    if (!log_file) {
        printf("Error: No se puede escribir en el archivo de log: %s\n", g_log_file_path);
        g_logging_enabled = 0;
        return;
    }
    fclose(log_file);
}

// Función para escribir logs
void write_log(int level, const char *format, ...) {
    if (!g_logging_enabled || level < g_log_level) {
        return;
    }

    // Mapear nivel de log a cadena
    const char *level_str;
    switch (level) {
        case 0: level_str = "DEBUG"; break;
        case 1: level_str = "INFO"; break;
        case 2: level_str = "WARN"; break;
        case 3: level_str = "ERROR"; break;
        default: level_str = "INFO"; break;
    }

    FILE *log_file = fopen(g_log_file_path, "a");
    if (!log_file) {
        return;
    }

    // Obtener timestamp
    time_t current_time = time(NULL);
    struct tm *local_time = localtime(&current_time);

    // Formatear mensaje
    fprintf(log_file, "[%04d-%02d-%02d %02d:%02d:%02d] [%s] ", 
           local_time->tm_year + 1900, 
           local_time->tm_mon + 1, 
           local_time->tm_mday,
           local_time->tm_hour, 
           local_time->tm_min, 
           local_time->tm_sec,
           level_str);

    // Procesar argumentos variables
    va_list args;
    va_start(args, format);
    vfprintf(log_file, format, args);
    va_end(args);

    fprintf(log_file, "\n");
    fclose(log_file);
}