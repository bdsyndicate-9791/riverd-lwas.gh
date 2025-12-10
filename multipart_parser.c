#include "multipart_plugin.h"
#include "logging.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <ctype.h>

// Función para extraer el boundary de Content-Type
static int extract_boundary(const char* content_type_header, char* boundary, size_t boundary_size) {
    if (!content_type_header || !boundary) return -1;

    const char* boundary_pos = strcasestr_public(content_type_header, "boundary=");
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
        return -1;
    }

    if (g_logging_enabled) {
        write_log(0, "Multipart: Procesando cuerpo multipart");
    }

    // Buscar Content-Type para obtener el boundary
    const char* content_type_header = strcasestr_public(request_data, "Content-Type:");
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

    // Buscar el inicio del cuerpo (después de \r\n\r\n)
    const char* body_start = strstr(request_data, "\r\n\r\n");
    if (!body_start) {
        if (g_logging_enabled) {
            write_log(2, "Multipart: No se encontró el inicio del cuerpo");
        }
        return -1;
    }
    body_start += 4; // Saltar \r\n\r\n

    // Crear el boundary con los prefijos --
    char full_boundary[260];
    snprintf(full_boundary, sizeof(full_boundary), "--%s", boundary);

    // Procesar cada parte del multipart
    const char* part_start = strstr(body_start, full_boundary);
    if (!part_start) {
        if (g_logging_enabled) {
            write_log(2, "Multipart: No se encontraron partes multipart");
        }
        return -1;
    }

    part_start += strlen(full_boundary);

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

        // Buscar Content-Disposition para determinar si es un archivo
        char* part_content = strndup(part_start, part_length);
        if (!part_content) {
            if (g_logging_enabled) {
                write_log(3, "Multipart: Error al asignar memoria para parte de multipart");
            }
            break;
        }

        const char* content_disposition = strcasestr_public(part_content, "Content-Disposition:");
        if (content_disposition) {
            // Buscar el nombre del archivo
            const char* filename_pos = strcasestr_public(content_disposition, "filename=");
            if (filename_pos) {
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

                // Buscar el inicio de los datos (después de encabezados \r\n\r\n)
                const char* data_start = strstr(part_content, "\r\n\r\n");
                if (data_start) {
                    data_start += 4;
                    size_t data_length = part_content + part_length - data_start;

                    // Crear archivo temporal
                    char temp_path[1024];
                    if (generate_temp_filename(filename, temp_path, sizeof(temp_path)) == 0) {
                        // Escribir datos al archivo temporal
                        int fd = open(temp_path, O_CREAT | O_WRONLY | O_TRUNC, 0600);
                        if (fd != -1) {
                            ssize_t written = write(fd, data_start, data_length);
                            close(fd);

                            if (written == (ssize_t)data_length) {
                                // Registrar el archivo temporal
                                if (add_temp_file(filename, temp_path, data_length, g_multipart_config.ttl_seconds) == 0) {
                                    if (g_logging_enabled) {
                                        write_log(1, "Multipart: Archivo subido - %s -> %s (tamaño: %zu)", 
                                                  filename, temp_path, data_length);
                                    }
                                } else {
                                    if (g_logging_enabled) {
                                        write_log(3, "Multipart: Error al registrar archivo temporal");
                                    }
                                    unlink(temp_path); // Eliminar archivo si no se puede registrar
                                }
                            } else {
                                if (g_logging_enabled) {
                                    write_log(3, "Multipart: Error al escribir archivo temporal");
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
                }
            }
        }

        free(part_content);

        // Buscar próximo boundary
        part_start = strstr(part_end, full_boundary);
        if (part_start) {
            part_start += strlen(full_boundary);
        }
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

    if (g_logging_enabled) {
        write_log(0, "Multipart: Procesamiento de multipart completado");
    }

    return 0;
}

// Función para generar nombre de archivo temporal seguro
int generate_temp_filename(const char* original_filename, char* output_path, size_t output_size) {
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

// Función para crear directorio si no existe
int ensure_directory_exists(const char* dir_path) {
    struct stat st = {0};
    
    if (stat(dir_path, &st) == -1) {
        if (mkdir(dir_path, 0700) == -1) {
            if (g_logging_enabled) {
                write_log(3, "Multipart: Error creando directorio temporal: %s", strerror(errno));
            }
            return -1;
        }
        if (g_logging_enabled) {
            write_log(1, "Multipart: Directorio temporal creado: %s", dir_path);
        }
    }
    return 0;
}