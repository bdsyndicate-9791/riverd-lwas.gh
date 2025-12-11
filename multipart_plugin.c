#include "multipart_plugin.h"
#include "logging.h"
#include "utils.h"
#include "config.h"
#include "plugin_manager.h"
#include "communication_layer.h"  // Para strcasestr_public
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>
#include <pthread.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>

// Variables globales
multipart_config_t g_multipart_config = {
    .enabled = DEFAULT_MULTIPART_ENABLED,
    .temp_dir = DEFAULT_TEMP_DIR,
    .max_file_size = DEFAULT_MAX_FILE_SIZE,
    .max_request_size = DEFAULT_MAX_REQUEST_SIZE,
    .ttl_seconds = DEFAULT_TTL_SECONDS,
    .cleanup_interval = DEFAULT_CLEANUP_INTERVAL,
    .preserve_temp_files = DEFAULT_PRESERVE_TEMP_FILES
};
temp_file_store_t g_temp_files = {0};
pthread_t g_cleanup_thread;
volatile int g_cleanup_running = 0;

// Función específica para búsqueda insensible a mayúsculas/minúsculas de cadenas
static char* find_case_insensitive_substring(const char* haystack, const char* needle) {
    if (!haystack || !needle) return NULL;

    size_t needle_len = strlen(needle);
    size_t haystack_len = strlen(haystack);

    if (needle_len > haystack_len) return NULL;

    for (size_t i = 0; i <= haystack_len - needle_len; i++) {
        int match = 1;
        for (size_t j = 0; j < needle_len; j++) {
            if (tolower(haystack[i + j]) != tolower(needle[j])) {
                match = 0;
                break;
            }
        }
        if (match) {
            return (char*)(haystack + i);
        }
    }
    return NULL;
}

// Función específica para encontrar header Content-Type en solicitud multipart
static const char* find_content_type_header(const char* request_data) {
    if (!request_data) return NULL;

    // Buscar el final de los headers (después de \r\n\r\n)
    const char* headers_end = strstr(request_data, "\r\n\r\n");
    if (!headers_end) {
        // Si no encontramos \r\n\r\n, intentamos \n\n como fallback
        headers_end = strstr(request_data, "\n\n");
        if (headers_end) {
            headers_end += 2; // Saltar \n\n
        } else {
            headers_end = request_data + strlen(request_data); // Todo es headers
        }
    } else {
        headers_end += 4; // Saltar \r\n\r\n
    }

    if (g_logging_enabled) {
        write_log(0, "Multipart: Buscando headers hasta la posición: %ld", headers_end - request_data);
    }

    // Buscar Content-Type: en los headers (antes del cuerpo)
    const char* pos = request_data;
    while (pos < headers_end) {
        // Buscar la siguiente línea
        const char* newline = strchr(pos, '\n');
        if (!newline) {
            newline = headers_end; // Tomar hasta el final si no hay más newlines
        }

        if (newline > headers_end) {
            newline = headers_end; // Asegurar que no excedamos el límite
        }

        size_t line_len = newline - pos;

        // Ajustar por \r si está presente
        if (line_len > 0 && newline > pos && *(newline - 1) == '\r') {
            line_len--; // Ajustar por \r
        }

        if (line_len > 0) {
            char line_copy[512];
            size_t copy_len = (line_len < sizeof(line_copy) - 1) ? line_len : sizeof(line_copy) - 1;
            strncpy(line_copy, pos, copy_len);
            line_copy[copy_len] = '\0';

            if (g_logging_enabled) {
                write_log(0, "Multipart: Evaluando línea: %s", line_copy);
            }

            // Convertir a minúsculas para comparación insensible a mayúsculas
            char line_lower[512];
            strncpy(line_lower, line_copy, sizeof(line_lower) - 1);
            line_lower[sizeof(line_lower) - 1] = '\0';
            str_to_lowercase(line_lower);

            // Verificar si esta línea contiene Content-Type (en minúsculas)
            if (strstr(line_lower, "content-type:")) {
                if (g_logging_enabled) {
                    write_log(0, "Multipart: Content-Type encontrado: %s", line_copy);
                }
                return pos; // Devolver toda la línea encontrada
            }
        }

        if (newline >= headers_end) {
            break; // No hay más líneas que analizar
        }

        pos = newline + 1; // Saltar al siguiente línea
    }

    if (g_logging_enabled) {
        write_log(1, "Multipart: No se encontró header Content-Type en la solicitud");
    }

    return NULL;
}

// Función para crear directorio si no existe
static int ensure_directory_exists(const char* dir_path) {
    struct stat st = {0};

    if (g_logging_enabled) {
        write_log(0, "Multipart: Verificando existencia de directorio: %s", dir_path);
    }

    int stat_result = stat(dir_path, &st);
    if (g_logging_enabled) {
        write_log(0, "Multipart: Resultado de stat para directorio %s: %d (errno: %d, mensaje: %s)",
                  dir_path, stat_result, errno, errno != 0 ? strerror(errno) : "OK");
    }

    if (stat_result == -1) {
        if (g_logging_enabled) {
            write_log(0, "Multipart: Directorio %s no existe, creando...", dir_path);
        }

        // Crear directorio con permisos adecuados: lectura/escritura/ejecución para propietario,
        // y lectura/ejecución para grupo y otros
        int mkdir_result = mkdir(dir_path, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH);
        if (mkdir_result == -1) {
            if (g_logging_enabled) {
                write_log(3, "Multipart: Error creando directorio temporal: %s", strerror(errno));
            }
            return -1;
        } else {
            if (g_logging_enabled) {
                write_log(1, "Multipart: Directorio temporal creado exitosamente: %s", dir_path);
            }
        }
    } else {
        if (g_logging_enabled) {
            write_log(0, "Multipart: Directorio %s ya existe", dir_path);
        }

        // Verificar que es realmente un directorio
        if (!S_ISDIR(st.st_mode)) {
            if (g_logging_enabled) {
                write_log(2, "Multipart: La ruta %s existe pero no es un directorio", dir_path);
            }
            return -1;
        } else {
            if (g_logging_enabled) {
                write_log(0, "Multipart: Ruta %s es un directorio existente", dir_path);
            }
        }
    }

    if (g_logging_enabled) {
        write_log(0, "Multipart: Directorio %s verificación completada exitosamente", dir_path);
    }

    return 0;
}

// Función para generar un nombre de archivo temporal seguro
static int generate_temp_filename(const char* original_filename, char* output_path, size_t output_size) {
    char temp_dir[1024];
    strncpy(temp_dir, g_multipart_config.temp_dir, sizeof(temp_dir) - 1);
    temp_dir[sizeof(temp_dir) - 1] = '\0';

    // Asegurar que el directorio existe
    if (ensure_directory_exists(temp_dir) != 0) {
        return -1;
    }

    // Generar nombre único basado en timestamp y PID
    time_t now = time(NULL);
    pid_t pid = getpid();
    unsigned int rand_val = (unsigned int)(now * pid);

    char safe_filename[256];
    const char* base_name = strrchr(original_filename, '/');
    if (!base_name) {
        base_name = strrchr(original_filename, '\\');
    }
    if (!base_name) {
        base_name = original_filename;
    } else {
        base_name++; // Saltar el separador
    }

    // Limpiar nombre de archivo de caracteres potencialmente peligrosos
    size_t i, j;
    for (i = 0, j = 0; base_name[i] != '\0' && j < sizeof(safe_filename) - 1; i++) {
        if ((base_name[i] >= 'a' && base_name[i] <= 'z') ||
            (base_name[i] >= 'A' && base_name[i] <= 'Z') ||
            (base_name[i] >= '0' && base_name[i] <= '9') ||
            base_name[i] == '.' || base_name[i] == '_' || base_name[i] == '-') {
            safe_filename[j++] = base_name[i];
        }
    }
    safe_filename[j] = '\0';

    snprintf(output_path, output_size, "%s/%s_%u_%u.tmp", temp_dir, safe_filename, (unsigned int)now, rand_val);

    // Verificar que la ruta sea segura
    if (!is_safe_path(output_path)) {
        if (g_logging_enabled) {
            write_log(3, "Multipart: Ruta de archivo temporal insegura: %s", output_path);
        }
        return -1;
    }

    return 0;
}

// Función para inicializar el almacén de archivos temporales
int init_temp_file_store(void) {
    g_temp_files.files = calloc(10, sizeof(temp_file_info_t)); // Inicializar con 10 espacios
    if (!g_temp_files.files) {
        if (g_logging_enabled) {
            write_log(3, "Multipart: Error al inicializar almacén de archivos temporales");
        }
        return -1;
    }

    g_temp_files.capacity = 10;
    g_temp_files.count = 0;

    if (pthread_mutex_init(&g_temp_files.mutex, NULL) != 0) {
        if (g_logging_enabled) {
            write_log(3, "Multipart: Error al inicializar mutex del almacén de archivos temporales");
        }
        free(g_temp_files.files);
        return -1;
    }

    if (g_logging_enabled) {
        write_log(1, "Multipart: Almacén de archivos temporales inicializado");
    }
    return 0;
}

// Función para limpiar el almacén de archivos temporales
int cleanup_temp_file_store(void) {
    if (g_temp_files.files) {
        // Eliminar todos los archivos temporales según configuración
        for (int i = 0; i < g_temp_files.count; i++) {
            if (g_temp_files.files[i].temp_path[0] != '\0') {
                // Solo eliminar si no está configurado para preservar
                if (!g_multipart_config.preserve_temp_files) {
                    unlink(g_temp_files.files[i].temp_path);
                }
            }
        }
        free(g_temp_files.files);
        g_temp_files.files = NULL;
    }

    pthread_mutex_destroy(&g_temp_files.mutex);
    g_temp_files.capacity = 0;
    g_temp_files.count = 0;

    if (g_logging_enabled) {
        write_log(1, "Multipart: Almacén de archivos temporales limpiado");
    }
    return 0;
}

// Función para añadir un archivo temporal al almacén
int add_temp_file(const char* filename, const char* temp_path, size_t size, const char* content_type, int ttl_seconds) {
    pthread_mutex_lock(&g_temp_files.mutex);

    // Verificar si necesitamos más espacio
    if (g_temp_files.count >= g_temp_files.capacity) {
        temp_file_info_t *new_files = realloc(g_temp_files.files,
                                             (g_temp_files.capacity * 2) * sizeof(temp_file_info_t));
        if (!new_files) {
            pthread_mutex_unlock(&g_temp_files.mutex);
            if (g_logging_enabled) {
                write_log(3, "Multipart: Error al expandir almacén de archivos temporales");
            }
            return -1;
        }
        g_temp_files.files = new_files;
        g_temp_files.capacity *= 2;
        if (g_logging_enabled) {
            write_log(0, "Multipart: Almacén de archivos temporales expandido a %d entradas", g_temp_files.capacity);
        }
    }

    int index = g_temp_files.count;

    // Llenar la información del archivo
    strncpy(g_temp_files.files[index].filename, filename, sizeof(g_temp_files.files[index].filename) - 1);
    g_temp_files.files[index].filename[sizeof(g_temp_files.files[index].filename) - 1] = '\0';

    strncpy(g_temp_files.files[index].temp_path, temp_path, sizeof(g_temp_files.files[index].temp_path) - 1);
    g_temp_files.files[index].temp_path[sizeof(g_temp_files.files[index].temp_path) - 1] = '\0';

    // Llenar content_type si está disponible
    if (content_type) {
        strncpy(g_temp_files.files[index].content_type, content_type, sizeof(g_temp_files.files[index].content_type) - 1);
        g_temp_files.files[index].content_type[sizeof(g_temp_files.files[index].content_type) - 1] = '\0';
    } else {
        strcpy(g_temp_files.files[index].content_type, "application/octet-stream");
    }

    g_temp_files.files[index].size = size;
    g_temp_files.files[index].created_time = time(NULL);
    g_temp_files.files[index].ttl_time = g_temp_files.files[index].created_time + ttl_seconds;
    g_temp_files.files[index].in_use = 1; // Inicialmente en uso

    g_temp_files.count++;

    pthread_mutex_unlock(&g_temp_files.mutex);

    if (g_logging_enabled) {
        write_log(0, "Multipart: Archivo temporal añadido - %s (tamaño: %zu, TTL: %ld, tipo: %s)",
                  filename, size, g_temp_files.files[index].ttl_time, g_temp_files.files[index].content_type);
    }

    return index;
}

// Función para remover un archivo temporal del almacén
int remove_temp_file(const char* temp_path) {
    pthread_mutex_lock(&g_temp_files.mutex);

    for (int i = 0; i < g_temp_files.count; i++) {
        if (strcmp(g_temp_files.files[i].temp_path, temp_path) == 0) {
            // Eliminar el archivo físico solo si no está configurado para preservar
            if (!g_multipart_config.preserve_temp_files) {
                unlink(g_temp_files.files[i].temp_path);
            }

            // Mover el último elemento a esta posición (orden no importa)
            if (i != g_temp_files.count - 1) {
                g_temp_files.files[i] = g_temp_files.files[g_temp_files.count - 1];
            }

            g_temp_files.count--;

            pthread_mutex_unlock(&g_temp_files.mutex);

            if (g_logging_enabled) {
                write_log(0, "Multipart: Archivo temporal removido - %s", temp_path);
            }
            return 0;
        }
    }

    pthread_mutex_unlock(&g_temp_files.mutex);
    return -1; // No encontrado
}

// Función para limpiar archivos expirados
int cleanup_expired_files(void) {
    pthread_mutex_lock(&g_temp_files.mutex);

    time_t now = time(NULL);
    int cleaned_count = 0;

    // Si está configurado para preservar archivos temporales, solo reducir el conteo de uso
    if (g_multipart_config.preserve_temp_files) {
        for (int i = 0; i < g_temp_files.count; i++) {
            // Marcar como no en uso pero no eliminar físicamente
            if (now > g_temp_files.files[i].ttl_time && g_temp_files.files[i].in_use == 1) {
                g_temp_files.files[i].in_use = 0;  // Marcar como no en uso pero no eliminar
            }
        }
    } else {
        // Comportamiento normal: eliminar archivos expirados que no están en uso
        for (int i = 0; i < g_temp_files.count; ) {
            if (now > g_temp_files.files[i].ttl_time && g_temp_files.files[i].in_use == 0) {
                // El archivo ha expirado y no está en uso, eliminarlo
                unlink(g_temp_files.files[i].temp_path);

                if (g_logging_enabled) {
                    write_log(1, "Multipart: Archivo temporal expirado eliminado - %s", g_temp_files.files[i].temp_path);
                }

                // Mover el último elemento a esta posición
                if (i != g_temp_files.count - 1) {
                    g_temp_files.files[i] = g_temp_files.files[g_temp_files.count - 1];
                }

                g_temp_files.count--;
                cleaned_count++;
            } else {
                i++;
            }
        }
    }

    pthread_mutex_unlock(&g_temp_files.mutex);

    if (g_logging_enabled && cleaned_count > 0) {
        write_log(1, "Multipart: %d archivos temporales expirados eliminados", cleaned_count);
    }

    return cleaned_count;
}

// Función para el hilo de limpieza
void* cleanup_thread_func(void* arg) {
    (void)arg; // Evitar warning de parámetro no usado

    while (g_cleanup_running) {
        sleep(g_multipart_config.cleanup_interval);
        if (g_cleanup_running) {
            cleanup_expired_files();
        }
    }

    return NULL;
}

// Función para iniciar el scheduler de limpieza
int start_cleanup_scheduler(void) {
    g_cleanup_running = 1;

    if (pthread_create(&g_cleanup_thread, NULL, cleanup_thread_func, NULL) != 0) {
        if (g_logging_enabled) {
            write_log(3, "Multipart: Error al crear hilo de limpieza automática");
        }
        g_cleanup_running = 0;
        return -1;
    }

    if (g_logging_enabled) {
        write_log(1, "Multipart: Scheduler de limpieza automática iniciado (intervalo: %d segundos)",
                  g_multipart_config.cleanup_interval);
    }

    return 0;
}

// Función para detener el scheduler de limpieza
int stop_cleanup_scheduler(void) {
    if (g_cleanup_running) {
        g_cleanup_running = 0;
        pthread_join(g_cleanup_thread, NULL);
    }

    if (g_logging_enabled) {
        write_log(1, "Multipart: Scheduler de limpieza automática detenido");
    }

    return 0;
}

// Función para eliminar archivos temporales asociados a una solicitud
int cleanup_request_temp_files(void) {
    pthread_mutex_lock(&g_temp_files.mutex);

    // Marcar todos los archivos como no en uso para que puedan ser limpiados por el scheduler
    for (int i = 0; i < g_temp_files.count; i++) {
        g_temp_files.files[i].in_use = 0;
    }

    pthread_mutex_unlock(&g_temp_files.mutex);

    if (g_logging_enabled) {
        write_log(0, "Multipart: Archivos temporales marcados como disponibles para limpieza");
    }

    return 0;
}

// Función para validar si una solicitud es multipart
static int is_multipart_request(const char* request_data) {
    if (!request_data) {
        if (g_logging_enabled) {
            write_log(2, "Multipart: Solicitud nula en is_multipart_request");
        }
        return 0;
    }

    // Buscar Content-Type: multipart/ usando nuestra función específica
    const char* content_type_header = find_content_type_header(request_data);
    if (!content_type_header) {
        if (g_logging_enabled) {
            write_log(1, "Multipart: No se encontró header Content-Type en is_multipart_request");
        }
        return 0;
    }

    if (g_logging_enabled) {
        write_log(0, "Multipart: Header Content-Type encontrado: %.100s", content_type_header);
    }

    // Encontrar el valor del header
    const char* colon_pos = strchr(content_type_header, ':');
    if (!colon_pos) {
        if (g_logging_enabled) {
            write_log(2, "Multipart: No se encontró separador ':' en header Content-Type");
        }
        return 0;
    }

    const char* value_start = colon_pos + 1;
    while (*value_start == ' ' || *value_start == '\t') {
        value_start++;
    }

    if (g_logging_enabled) {
        write_log(0, "Multipart: Valor Content-Type: '%s'", value_start);
    }

    // Verificar si contiene multipart
    if (strncasecmp(value_start, "multipart/", 10) == 0) {
        if (g_logging_enabled) {
            write_log(0, "Multipart: Es una solicitud multipart válida");
        }
        return 1;
    } else {
        if (g_logging_enabled) {
            write_log(1, "Multipart: No contiene 'multipart/', no es solicitud multipart");
        }
        return 0;
    }
}

// Función para validar el tamaño de la solicitud
static int validate_request_size(const char* request_data, size_t request_size) {
    if (request_size > g_multipart_config.max_request_size) {
        if (g_logging_enabled) {
            write_log(2, "Multipart: Solicitud excede el tamaño máximo permitido (%zu > %zu)",
                      request_size, g_multipart_config.max_request_size);
        }
        return -1;
    }

    return 0;
}

// Función para validar la solicitud multipart
int validate_multipart_request(const char* request_data, size_t request_size) {
    if (!g_multipart_config.enabled) {
        if (g_logging_enabled) {
            write_log(1, "Multipart: Plugin deshabilitado");
        }
        return -1; // Plugin deshabilitado
    }

    if (g_logging_enabled) {
        write_log(0, "Multipart: Validando solicitud multipart - tamaño: %zu bytes", request_size);
    }

    if (!is_multipart_request(request_data)) {
        if (g_logging_enabled) {
            write_log(1, "Multipart: No es una solicitud multipart, Content-Type no encontrado o no es multipart");
        }
        return -1; // No es una solicitud multipart
    } else {
        if (g_logging_enabled) {
            write_log(0, "Multipart: Se detectó solicitud multipart válida");
        }
    }

    if (validate_request_size(request_data, request_size) != 0) {
        if (g_logging_enabled) {
            write_log(2, "Multipart: Tamaño de solicitud inválido");
        }
        return -1; // Tamaño de solicitud inválido
    }

    if (g_logging_enabled) {
        write_log(0, "Multipart: Solicitud multipart válida detectada");
    }

    return 0;
}

// Función para extraer el boundary de Content-Type
static int extract_boundary(const char* content_type_header, char* boundary, size_t boundary_size) {
    if (!content_type_header || !boundary) return -1;

    // Encontrar el final de la línea del header (después de "Content-Type:")
    const char* colon_pos = strchr(content_type_header, ':');
    if (!colon_pos) return -1;

    colon_pos++; // Saltar el ':'
    while (*colon_pos == ' ' || *colon_pos == '\t') colon_pos++; // Saltar espacios

    // Buscar boundary en el valor del header
    const char* boundary_pos = find_case_insensitive_substring(colon_pos, "boundary=");
    if (!boundary_pos) return -1;

    boundary_pos += 9; // Longitud de "boundary="
    while (*boundary_pos == ' ' || *boundary_pos == '\t') boundary_pos++;

    const char* start = boundary_pos;
    size_t len = 0;

    // Manejar boundary con o sin comillas
    if (*start == '"') {
        start++;
        const char* end = strchr(start, '"');
        if (!end) return -1;
        len = end - start;
    } else {
        // Buscar hasta separador
        while (start[len] != '\0' && start[len] != ';' && start[len] != ' ' && start[len] != '\t' &&
               start[len] != '\r' && start[len] != '\n') {
            len++;
        }
    }

    if (len >= boundary_size) return -1;

    strncpy(boundary, start, len);
    boundary[len] = '\0';

    return 0;
}

// Función para procesar el cuerpo multipart y extraer archivos
int process_multipart_data(const char* request_data, char** processed_request) {
    if (!request_data || !processed_request) {
        if (g_logging_enabled) {
            write_log(3, "Multipart: Parámetros nulos en process_multipart_data");
        }
        return -1;
    }

    if (g_logging_enabled) {
        write_log(0, "Multipart: INICIO - Procesando cuerpo multipart");
        // Registrar el contenido de la solicitud para depuración
        write_log(0, "Multipart: Contenido de solicitud recibido (%zu bytes): %.500s", strlen(request_data), request_data);
    }

    // Buscar Content-Type para obtener el boundary usando nuestra función específica
    const char* content_type_header = find_content_type_header(request_data);
    if (!content_type_header) {
        if (g_logging_enabled) {
            write_log(2, "Multipart: Header Content-Type no encontrado");
        }
        return -1;
    }

    char boundary[256];
    if (extract_boundary(content_type_header, boundary, sizeof(boundary)) != 0) {
        if (g_logging_enabled) {
            write_log(2, "Multipart: No se pudo extraer boundary del Content-Type");
        }
        return -1;
    }

    if (g_logging_enabled) {
        write_log(0, "Multipart: Boundary encontrado: %s", boundary);
    }

    // Buscar el inicio del cuerpo (después de \r\n\r\n)
    const char* body_start = strstr(request_data, "\r\n\r\n");
    if (!body_start) {
        if (g_logging_enabled) {
            write_log(2, "Multipart: No se encontró el inicio del cuerpo (\\r\\n\\r\\n)");
        }
        return -1;
    }
    body_start += 4; // Saltar \r\n\r\n

    if (g_logging_enabled) {
        write_log(0, "Multipart: Body encontrado en posición: %ld bytes desde el inicio", body_start - request_data);
        write_log(0, "Multipart: Contenido del body (primeros 100 chars): %.100s", body_start);
    }

    // Crear el boundary con los prefijos --
    char full_boundary[260];
    snprintf(full_boundary, sizeof(full_boundary), "--%s", boundary);

    // Procesar cada parte del multipart
    const char* part_start = strstr(body_start, full_boundary);
    if (!part_start) {
        if (g_logging_enabled) {
            write_log(2, "Multipart: No se encontraron partes multipart con boundary: %s", full_boundary);
        }
        return -1;
    }

    part_start += strlen(full_boundary);

    // Contador para archivos procesados
    int file_count = 0;

    if (g_logging_enabled) {
        write_log(0, "Multipart: Iniciando procesamiento de partes multipart");
    }

    while (part_start) {
        // Saltar CRLF si está presente
        if (*part_start == '\r' && *(part_start + 1) == '\n') {
            part_start += 2;
        }

        // Buscar el próximo boundary para determinar el final de esta parte
        const char* part_end = strstr(part_start, full_boundary);
        if (!part_end) {
            // Verificar si es el último boundary (termina con --)
            char last_boundary[265];
            snprintf(last_boundary, sizeof(last_boundary), "--%s--", boundary);
            part_end = strstr(part_start, last_boundary);
        }

        if (!part_end) {
            if (g_logging_enabled) {
                write_log(2, "Multipart: No se pudo encontrar el final de la parte");
            }
            break;
        }

        size_t part_length = part_end - part_start;

        if (g_logging_enabled) {
            write_log(0, "Multipart: Parte encontrada de longitud: %zu bytes", part_length);
        }

        // Buscar Content-Disposition para determinar si es un archivo
        char* part_content = strndup(part_start, part_length);
        if (!part_content) {
            if (g_logging_enabled) {
                write_log(3, "Multipart: Error al asignar memoria para parte de multipart");
            }
            break;
        }

        if (g_logging_enabled) {
            write_log(0, "Multipart: Contenido de parte (primeros 200 chars): %.200s", part_content);
        }

        const char* content_disposition = find_case_insensitive_substring(part_content, "Content-Disposition:");
        if (content_disposition) {
            if (g_logging_enabled) {
                write_log(0, "Multipart: Content-Disposition encontrado: %.100s", content_disposition);
            }

            // Buscar el nombre del archivo
            const char* filename_pos = find_case_insensitive_substring(content_disposition, "filename=");
            if (filename_pos) {
                if (g_logging_enabled) {
                    write_log(0, "Multipart: filename encontrado en Content-Disposition: %.50s", filename_pos);
                }

                filename_pos += 9; // Longitud de "filename="
                while (*filename_pos == ' ' || *filename_pos == '\t') filename_pos++;

                char filename[256];
                if (*filename_pos == '"') {
                    filename_pos++; // Saltar comilla inicial
                    const char* end_quote = strchr(filename_pos, '"');
                    if (end_quote) {
                        size_t fn_len = end_quote - filename_pos;
                        if (fn_len >= sizeof(filename)) fn_len = sizeof(filename) - 1;
                        strncpy(filename, filename_pos, fn_len);
                        filename[fn_len] = '\0';
                    } else {
                        if (g_logging_enabled) {
                            write_log(2, "Multipart: No se encontró comilla de cierre para filename");
                        }
                        free(part_content);
                        break;
                    }
                } else {
                    // Nombre sin comillas
                    size_t i;
                    for (i = 0; filename_pos[i] != '\0' && filename_pos[i] != ';' &&
                         filename_pos[i] != ' ' && filename_pos[i] != '\t' &&
                         filename_pos[i] != '\r' && filename_pos[i] != '\n'; i++) {
                        if (i >= sizeof(filename) - 1) break;
                        filename[i] = filename_pos[i];
                    }
                    filename[i] = '\0';
                }

                if (g_logging_enabled) {
                    write_log(0, "Multipart: Nombre de archivo extraído: %s", filename);
                }

                // Buscar Content-Type de la parte
                const char* content_type_part = find_case_insensitive_substring(part_content, "Content-Type:");
                char content_type[128] = "application/octet-stream"; // Valor por defecto
                if (content_type_part) {
                    content_type_part += 13; // Saltar "Content-Type:"
                    while (*content_type_part == ' ' || *content_type_part == '\t') content_type_part++;

                    const char* content_type_start = content_type_part;
                    size_t ct_len = 0;
                    while (content_type_start[ct_len] != '\0' && content_type_start[ct_len] != '\r' &&
                           content_type_start[ct_len] != '\n') {
                        ct_len++;
                    }
                    if (ct_len >= sizeof(content_type)) ct_len = sizeof(content_type) - 1;
                    strncpy(content_type, content_type_start, ct_len);
                    content_type[ct_len] = '\0';
                }

                if (g_logging_enabled) {
                    write_log(0, "Multipart: Content-Type del archivo: %s", content_type);
                }

                // Buscar el inicio de los datos (después de encabezados \r\n\r\n)
                const char* data_start = strstr(part_content, "\r\n\r\n");
                if (data_start) {
                    data_start += 4;
                    size_t data_length = part_content + part_length - data_start;

                    if (g_logging_enabled) {
                        write_log(0, "Multipart: Datos extraídos del archivo: %zu bytes", data_length);
                    }

                    // Crear archivo temporal
                    char temp_path[1024];
                    if (generate_temp_filename(filename, temp_path, sizeof(temp_path)) == 0) {
                        if (g_logging_enabled) {
                            write_log(0, "Multipart: Creando archivo temporal: %s", temp_path);
                        }

                        // Escribir datos al archivo temporal
                        int fd = open(temp_path, O_CREAT | O_WRONLY | O_TRUNC, 0600);
                        if (fd != -1) {
                            ssize_t written = write(fd, data_start, data_length);
                            close(fd);

                            if (written == (ssize_t)data_length) {
                                if (g_logging_enabled) {
                                    write_log(0, "Multipart: Archivo escrito exitosamente: %s (%zu bytes)", temp_path, data_length);
                                }

                                // Registrar el archivo temporal
                                if (add_temp_file(filename, temp_path, data_length, content_type, g_multipart_config.ttl_seconds) == 0) {
                                    if (g_logging_enabled) {
                                        write_log(0, "Multipart: Archivo subido - %s -> %s (tamaño: %zu, tipo: %s)",
                                                  filename, temp_path, data_length, content_type);
                                    }
                                    file_count++;
                                } else {
                                    if (g_logging_enabled) {
                                        write_log(3, "Multipart: Error al registrar archivo temporal");
                                    }
                                    unlink(temp_path); // Eliminar archivo si no se puede registrar
                                }
                            } else {
                                if (g_logging_enabled) {
                                    write_log(3, "Multipart: Error al escribir archivo temporal, escritos: %zd, esperados: %zu", written, data_length);
                                }
                                unlink(temp_path);
                            }
                        } else {
                            if (g_logging_enabled) {
                                write_log(3, "Multipart: Error al crear archivo temporal: %s", strerror(errno));
                            }
                        }
                    } else {
                        if (g_logging_enabled) {
                            write_log(3, "Multipart: Error al generar nombre de archivo temporal");
                        }
                    }
                } else {
                    if (g_logging_enabled) {
                        write_log(1, "Multipart: No se encontró separador \\r\\n\\r\\n en la parte del archivo");
                    }
                }
            } else {
                if (g_logging_enabled) {
                    write_log(1, "Multipart: No se encontró filename en Content-Disposition");
                }
            }
        } else {
            if (g_logging_enabled) {
                write_log(1, "Multipart: No se encontró Content-Disposition en la parte");
            }
        }

        free(part_content);

        // Buscar próximo boundary
        part_start = strstr(part_end, full_boundary);
        if (part_start) {
            part_start += strlen(full_boundary);
        }
    }

    if (g_logging_enabled) {
        write_log(0, "Multipart: Procesamiento de partes completado, %d archivos procesados", file_count);
    }

    // Ahora creamos la solicitud modificada para incluir los headers de archivos subidos
    // Buscar el final de los headers en la solicitud original
    const char* original_headers_end = strstr(request_data, "\r\n\r\n");
    if (!original_headers_end) {
        if (g_logging_enabled) {
            write_log(2, "Multipart: No se encontró el final de los headers en la solicitud original");
        }
        // Mantener la solicitud original para procesamiento posterior
        *processed_request = malloc(strlen(request_data) + 1);
        if (!*processed_request) {
            if (g_logging_enabled) {
                write_log(3, "Multipart: Error al asignar memoria para solicitud procesada");
            }
            return -1;
        }

        strcpy(*processed_request, request_data);
        return 0;
    }

    // Separar headers del body
    size_t headers_size = original_headers_end - request_data;
    const char* body_content = original_headers_end + 4; // Saltar \r\n\r\n

    if (g_logging_enabled) {
        write_log(0, "Multipart: Headers_size: %zu bytes, Body_content (primeros 100 chars): %.100s", headers_size, body_content);
    }

    // Obtener información de los archivos temporales recién procesados
    pthread_mutex_lock(&g_temp_files.mutex);
    temp_file_info_t* current_files = malloc(g_temp_files.count * sizeof(temp_file_info_t));
    if (!current_files) {
        pthread_mutex_unlock(&g_temp_files.mutex);
        if (g_logging_enabled) {
            write_log(3, "Multipart: Error al asignar memoria para current_files");
        }
        return -1;
    }

    // Copiar información de los archivos procesados más recientes
    int recent_file_count = 0;
    time_t current_time = time(NULL);

    // Solo incluir archivos muy recientes (de esta solicitud)
    for (int i = 0; i < g_temp_files.count && recent_file_count < 10; i++) { // Máximo 10 archivos por solicitud
        if (g_temp_files.files[i].created_time == current_time ||
            g_temp_files.files[i].created_time == current_time - 1 ||
            g_temp_files.files[i].created_time == current_time + 1) { // Considerar tolerancia de 1 segundo
            current_files[recent_file_count] = g_temp_files.files[i];
            recent_file_count++;
        }
    }

    if (g_logging_enabled) {
        write_log(0, "Multipart: Archivos recientes encontrados: %d", recent_file_count);
    }

    pthread_mutex_unlock(&g_temp_files.mutex);

    // Construir los headers adicionales para los archivos subidos
    char extra_headers[4096] = {0};  // Aumentamos el tamaño para evitar desbordamiento
    size_t headers_len = 0;
    for (int i = 0; i < recent_file_count; i++) {
        char header_line[1024];  // Aumentamos tamaño para evitar truncamiento
        int written = snprintf(header_line, sizeof(header_line),
                "X-File-Upload-%d: {\"filename\":\"%s\",\"path\":\"%s\",\"size\":%zu,\"content_type\":\"%s\",\"ttl\":%ld}\r\n",
                i + 1, current_files[i].filename, current_files[i].temp_path, current_files[i].size,
                current_files[i].content_type, current_files[i].ttl_time);

        // Verificar que no se haya truncado la línea
        if (written < 0 || (size_t)written >= sizeof(header_line)) {
            if (g_logging_enabled) {
                write_log(2, "Multipart: Error al construir header, línea demasiado larga");
            }
            continue; // Saltar este header
        }

        size_t line_len = strlen(header_line);
        if (headers_len + line_len >= sizeof(extra_headers)) {
            if (g_logging_enabled) {
                write_log(2, "Multipart: No hay suficiente espacio para todos los headers");
            }
            break; // No hay suficiente espacio
        }

        strcpy(extra_headers + headers_len, header_line);
        headers_len += line_len;

        if (g_logging_enabled) {
            write_log(0, "Multipart: Header generado: %s", header_line);
        }
    }

    if (g_logging_enabled) {
        write_log(0, "Multipart: Headers adicionales generados: %zu bytes, cantidad: %d", headers_len, recent_file_count);
    }

    // Buscar el separador \r\n\r\n en la solicitud original para extraer solo los headers
    const char* original_separator = strstr(request_data, "\r\n\r\n");
    if (!original_separator) {
        if (g_logging_enabled) {
            write_log(2, "Multipart: No se encontró separador de headers y body en la solicitud original");
        }
        free(current_files);
        return -1;
    }

    // Calcular la longitud de solo los headers (antes del \r\n\r\n)
    size_t headers_only_length = original_separator - request_data;

    // Calcular el tamaño total de la nueva solicitud
    size_t new_total_size = headers_only_length + headers_len + 4 + strlen(body_content) + 1; // headers + extra_headers + \r\n\r\n + body + \0

    *processed_request = malloc(new_total_size);
    if (!*processed_request) {
        if (g_logging_enabled) {
            write_log(3, "Multipart: Error al asignar memoria para solicitud procesada");
        }
        free(current_files);
        return -1;
    }

    // Construir la nueva solicitud con headers adicionales antes del separador
    // Copiar solo los headers originales (sin el \r\n\r\n)
    memcpy(*processed_request, request_data, headers_only_length);  // Headers originales

    size_t offset = headers_only_length;

    // Comprobar si los headers originales no terminan con \r\n y añadirlo si es necesario
    char* headers_ptr = *processed_request;
    if (headers_only_length >= 2 &&
        !(headers_ptr[offset-2] == '\r' && headers_ptr[offset-1] == '\n')) {
        // Si los headers originales no terminan con \r\n, agregarlo para separar correctamente nuevos headers
        memcpy(*processed_request + offset, "\r\n", 2);
        offset += 2;
    }

    // Añadir los headers adicionales
    if (headers_len > 0) {
        memcpy(*processed_request + offset, extra_headers, headers_len);  // Headers adicionales
        offset += headers_len;

        if (g_logging_enabled) {
            write_log(0, "Multipart: Headers adicionales inyectados a la solicitud");
        }
    }

    // Agregar el separador \r\n\r\n
    memcpy(*processed_request + offset, "\r\n\r\n", 4);  // Separador de headers
    offset += 4;

    // Agregar el cuerpo original
    strcpy(*processed_request + offset, body_content);  // Body original

    free(current_files);

    if (g_logging_enabled) {
        write_log(0, "Multipart: Procesamiento de multipart completado, %zu bytes en solicitud resultante", strlen(*processed_request));
        write_log(0, "Multipart: Contenido de solicitud procesada (primeros 500 chars): %.500s", *processed_request);
    }

    return 0;
}

// Función para añadir información de archivos subidos a headers
int add_uploaded_files_to_headers(char* response_buffer, const temp_file_info_t* files, int file_count) {
    if (!response_buffer || !files || file_count <= 0) {
        return -1;
    }

    // Para esta función, simplemente registramos la operación si está en modo debug
    if (g_logging_enabled) {
        write_log(0, "Multipart: Añadiendo %d archivos a encabezados HTTP", file_count);
    }

    return 0;
}

// Función para leer configuración específica del plugin desde archivo INI
static int read_multipart_config_from_file(const char* config_file_path) {
    FILE *file = fopen(config_file_path, "r");
    if (!file) {
        if (g_logging_enabled) {
            write_log(0, "Multipart: No se pudo abrir archivo de configuración %s, usando valores por defecto", config_file_path);
        }
        return 0; // Devolver 0 para continuar con valores por defecto
    }

    char line[4096];
    int in_uploads_section = 0;
    int in_multipart_section = 0;

    while (fgets(line, sizeof(line), file)) {
        // Eliminar salto de línea
        line[strcspn(line, "\n")] = 0;

        // Saltar comentarios y líneas vacías
        if (line[0] == '#' || line[0] == ';' || strlen(line) == 0) {
            continue;
        }

        // Verificar si estamos entrando en una sección [uploads] o [multipart]
        if (line[0] == '[' && line[strlen(line)-1] == ']') {
            if (strstr(line, "uploads") != NULL || strstr(line, "UPLOADS") != NULL) {
                in_uploads_section = 1;
                in_multipart_section = 0;
                continue;
            } else if (strstr(line, "multipart") != NULL || strstr(line, "MULTIPART") != NULL) {
                in_multipart_section = 1;
                in_uploads_section = 0;
                continue;
            } else {
                in_uploads_section = 0;
                in_multipart_section = 0;
                continue;
            }
        }

        // Parsear solo si estamos en sección de uploads o multipart
        if (in_uploads_section || in_multipart_section) {
            // Hacer una copia de la línea para no dañar la original al usar strtok
            char line_copy[4096];
            size_t len = strlen(line);
            if (len >= sizeof(line_copy)) {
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

                if (strcmp(key, "enabled") == 0) {
                    g_multipart_config.enabled = atoi(value) ? 1 : 0;
                } else if (strcmp(key, "temp_dir") == 0) {
                    size_t value_len = strlen(value);
                    if (value_len >= sizeof(g_multipart_config.temp_dir)) {
                        value_len = sizeof(g_multipart_config.temp_dir) - 1;
                    }
                    memcpy(g_multipart_config.temp_dir, value, value_len);
                    g_multipart_config.temp_dir[value_len] = '\0';

                    // Validar que la ruta sea segura
                    if (!is_safe_path(g_multipart_config.temp_dir)) {
                        if (g_logging_enabled) {
                            write_log(2, "Multipart: Ruta de directorio temporal insegura, usando valor por defecto");
                        }
                        strncpy(g_multipart_config.temp_dir, DEFAULT_TEMP_DIR, sizeof(g_multipart_config.temp_dir) - 1);
                        g_multipart_config.temp_dir[sizeof(g_multipart_config.temp_dir) - 1] = '\0';
                    }
                } else if (strcmp(key, "max_file_size") == 0) {
                    int size = atoi(value);
                    if (size > 0) {
                        g_multipart_config.max_file_size = (size_t)size;
                    }
                } else if (strcmp(key, "max_request_size") == 0) {
                    int size = atoi(value);
                    if (size > 0) {
                        g_multipart_config.max_request_size = (size_t)size;
                    }
                } else if (strcmp(key, "ttl_seconds") == 0) {
                    int ttl = atoi(value);
                    if (ttl > 0) {
                        g_multipart_config.ttl_seconds = ttl;
                    }
                } else if (strcmp(key, "cleanup_interval") == 0) {
                    int interval = atoi(value);
                    if (interval > 0) {
                        g_multipart_config.cleanup_interval = interval;
                    }
                } else if (strcmp(key, "preserve_temp_files") == 0) {
                    g_multipart_config.preserve_temp_files = atoi(value) ? 1 : 0;
                }
            }
        }
    }

    fclose(file);
    return 0;
}

// Implementación de las funciones del plugin
int multipart_plugin_init(void* config) {
    if (g_logging_enabled) {
        write_log(1, "Multipart: Inicializando plugin de multipart uploads");
    }

    // Inicializar configuración con valores por defecto
    g_multipart_config.enabled = DEFAULT_MULTIPART_ENABLED;
    strncpy(g_multipart_config.temp_dir, DEFAULT_TEMP_DIR, sizeof(g_multipart_config.temp_dir) - 1);
    g_multipart_config.temp_dir[sizeof(g_multipart_config.temp_dir) - 1] = '\0';
    g_multipart_config.max_file_size = DEFAULT_MAX_FILE_SIZE;
    g_multipart_config.max_request_size = DEFAULT_MAX_REQUEST_SIZE;
    g_multipart_config.ttl_seconds = DEFAULT_TTL_SECONDS;
    g_multipart_config.cleanup_interval = DEFAULT_CLEANUP_INTERVAL;
    g_multipart_config.preserve_temp_files = DEFAULT_PRESERVE_TEMP_FILES;

    // Sobrescribir con valores del archivo de configuración si existen
    if (g_config_file_path[0] != '\0') {
        read_multipart_config_from_file(g_config_file_path);
    }

    // Inicializar almacén de archivos temporales
    if (init_temp_file_store() != 0) {
        if (g_logging_enabled) {
            write_log(3, "Multipart: Error al inicializar almacén de archivos temporales");
        }
        return -1;
    }

    // Verificar y crear directorio temporal si no existe
    if (g_logging_enabled) {
        write_log(0, "Multipart: Iniciando verificación de directorio temporal: %s", g_multipart_config.temp_dir);
    }

    if (ensure_directory_exists(g_multipart_config.temp_dir) != 0) {
        if (g_logging_enabled) {
            write_log(3, "Multipart: Error al crear directorio temporal: %s", g_multipart_config.temp_dir);
        }
        return -1;
    } else {
        if (g_logging_enabled) {
            write_log(1, "Multipart: Directorio temporal verificado/creado exitosamente: %s", g_multipart_config.temp_dir);
        }
    }

    // Iniciar scheduler de limpieza automática
    if (start_cleanup_scheduler() != 0) {
        if (g_logging_enabled) {
            write_log(3, "Multipart: Error al iniciar scheduler de limpieza automática");
        }
        return -1;
    }

    if (g_logging_enabled) {
        write_log(1, "Multipart: Plugin de multipart uploads inicializado correctamente");
    }

    return 0;
}

int multipart_plugin_process_request(void* request_data, void** response_data) {
    if (!request_data) {
        if (g_logging_enabled) {
            write_log(3, "Multipart: Datos de solicitud nulos");
        }
        return -1;
    }

    // Log detallado de entrada para verificar que recibe los headers
    const char* request_str = (const char*)request_data;
    size_t request_len = strlen(request_str);

    if (g_logging_enabled) {
        write_log(0, "Multipart: INICIO - Procesando solicitud de longitud %zu bytes", request_len);
        write_log(0, "Multipart: Contenido completo recibido: %.500s", request_str);
    }

    // Validar si es una solicitud multipart
    if (validate_multipart_request(request_str, request_len) != 0) {
        if (g_logging_enabled) {
            write_log(1, "Multipart: No es una solicitud multipart o está deshabilitada, no se procesa");
        }
        // No es una solicitud multipart o está deshabilitada, continuar normalmente
        if (response_data) {
            *response_data = NULL; // Indicar que no modificamos la respuesta
        }
        return 0;
    }

    if (g_logging_enabled) {
        write_log(0, "Multipart: Es una solicitud multipart válida, procediendo a procesarla");
    }

    // Procesar los datos multipart
    char* processed_request = NULL;
    if (process_multipart_data(request_str, &processed_request) != 0) {
        if (g_logging_enabled) {
            write_log(3, "Multipart: Error al procesar datos multipart");
        }
        return -1;
    }

    // Actualizar el request_data con la versión procesada que incluye headers adicionales
    if (processed_request && response_data) {
        *response_data = processed_request;
        if (g_logging_enabled) {
            write_log(0, "Multipart: Solicitud multipart procesada y headers añadidos");
            write_log(0, "Multipart: Contenido después de procesamiento: %.500s", (char*)*response_data);
        }
    } else {
        if (g_logging_enabled) {
            write_log(0, "Multipart: No se procesó la solicitud o no hubo cambios");
        }
    }

    return 0;
}

int multipart_plugin_cleanup(void) {
    if (g_logging_enabled) {
        write_log(1, "Multipart: Limpiando plugin de multipart uploads");
    }

    // Detener el scheduler de limpieza
    stop_cleanup_scheduler();

    // Limpiar almacén de archivos temporales
    cleanup_temp_file_store();

    if (g_logging_enabled) {
        write_log(1, "Multipart: Plugin de multipart uploads limpiado correctamente");
    }

    return 0;
}

void* multipart_plugin_get_interface(const char* interface_name) {
    if (strcmp(interface_name, "multipart") == 0) {
        static multipart_plugin_interface_t multipart_iface = {
            .process_multipart_request = process_multipart_data,
            .cleanup_temp_files = cleanup_temp_file_store,
            .add_file_headers = add_uploaded_files_to_headers
        };
        return &multipart_iface;
    }

    return NULL;
}

// Definición de la interfaz del plugin
plugin_interface_t multipart_plugin = {
    .name = "multipart",
    .version = "1.0.0",
    .api_version = PLUGIN_API_VERSION,
    .type = PLUGIN_MISC,
    .init = multipart_plugin_init,
    .process_request = multipart_plugin_process_request,
    .cleanup = multipart_plugin_cleanup,
    .get_interface = multipart_plugin_get_interface
};

// Función para registrar el plugin con el sistema principal
int register_multipart_plugin(server_interface_t* server_iface) {
    if (!server_iface) {
        return -1;
    }

    // Registrar el plugin con el sistema de plugins
    if (register_plugin_interface(&multipart_plugin) != 0) {
        if (g_logging_enabled) {
            write_log(3, "Multipart: Error al registrar el plugin de multipart uploads");
        }
        return -1;
    }

    if (g_logging_enabled) {
        write_log(1, "Multipart: Plugin de multipart uploads registrado en el sistema");
    }

    return 0;
}