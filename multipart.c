#include "multipart.h"
#include "utils.h"
#include "logging.h"
#include "communication_layer.h"  // Para strcasestr_public
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

// Verifica si la solicitud es multipart
int is_multipart_request(const char* content_type) {
    if (!content_type) return 0;

    // Verificar si el Content-Type contiene "multipart/form-data"
    const char* multipart_str = "multipart/form-data";

    const char* pos = strcasestr_public(content_type, multipart_str);
    return pos != NULL;
}

// Extrae el boundary de la cabecera Content-Type
char* extract_boundary(const char* content_type) {
    if (!content_type) return NULL;
    
    const char* boundary_start = strcasestr_public(content_type, "boundary=");
    if (!boundary_start) return NULL;
    
    boundary_start += 7; // Saltar "boundary="
    
    // Saltar espacios en blanco
    while (*boundary_start == ' ' || *boundary_start == '\t') {
        boundary_start++;
    }
    
    // Manejar comillas si están presentes
    int quoted = 0;
    if (*boundary_start == '"') {
        boundary_start++;
        quoted = 1;
    }
    
    const char* boundary_end = boundary_start;
    
    if (quoted) {
        // Buscar comilla de cierre
        while (*boundary_end && *boundary_end != '"') {
            boundary_end++;
        }
    } else {
        // Buscar el siguiente caracter no alfanumérico o punto
        while (*boundary_end && 
               (isalnum(*boundary_end) || 
                *boundary_end == '-' || 
                *boundary_end == '_' || 
                *boundary_end == '.' ||
                *boundary_end == '=')) {
            boundary_end++;
        }
    }
    
    if (boundary_end <= boundary_start) return NULL;
    
    size_t boundary_len = boundary_end - boundary_start;
    char* boundary = malloc(boundary_len + 3); // +3 para "--" al inicio y "\0" al final
    if (!boundary) return NULL;
    
    strcpy(boundary, "--");
    strncat(boundary, boundary_start, boundary_len);
    
    return boundary;
}

// Parsea la solicitud multipart con validación de límites
multipart_request_t* parse_multipart_request(const char* request_data, size_t request_len, const char* content_type) {
    if (!request_data || !content_type || request_len == 0) {
        return NULL;
    }

    // Verificar si es realmente una solicitud multipart
    if (!is_multipart_request(content_type)) {
        return NULL;
    }

    // Extraer el boundary
    char* boundary = extract_boundary(content_type);
    if (!boundary) {
        if (g_logging_enabled) {
            write_log(3, "Error al extraer boundary de la cabecera Content-Type");
        }
        return NULL;
    }

    multipart_request_t* multipart_req = malloc(sizeof(multipart_request_t));
    if (!multipart_req) {
        free(boundary);
        return NULL;
    }

    memset(multipart_req, 0, sizeof(multipart_request_t));
    multipart_req->boundary = boundary;

    // Encontrar el inicio del cuerpo (después de \r\n\r\n)
    const char* body_start = strstr(request_data, "\r\n\r\n");
    if (body_start) {
        body_start += 4; // Saltar \r\n\r\n
    } else {
        // Buscar alternativa \n\n
        body_start = strchr(request_data, '\n');
        if (body_start) {
            const char* temp = body_start + 1;
            if (*temp == '\n') {
                body_start += 2;
            } else {
                body_start = NULL;
            }
        }
    }

    if (!body_start) {
        body_start = request_data;
    }

    size_t body_len = request_len - (body_start - request_data);

    // Contar partes para pre-reservar memoria
    int part_count = 0;
    const char* search_pos = body_start;
    while ((search_pos = strstr(search_pos, boundary)) != NULL) {
        search_pos += strlen(boundary);
        part_count++;
    }

    if (part_count < 2) { // Debe haber al menos una parte y un cierre
        free_multipart_request(multipart_req);
        return NULL;
    }

    // Restar 1 porque la última aparición es el cierre del boundary
    part_count -= 1;

    // Validar cantidad de archivos antes de procesar (previene DoS por muchas partes)
    if (part_count > g_max_files_per_request * 10) { // Factor de seguridad
        if (g_logging_enabled) {
            write_log(2, "Demasiadas partes en solicitud multipart, posible ataque DoS: %d partes", part_count);
        }
        free_multipart_request(multipart_req);
        return NULL;
    }

    multipart_req->parts = malloc(part_count * sizeof(multipart_part_t));
    if (!multipart_req->parts) {
        free_multipart_request(multipart_req);
        return NULL;
    }

    memset(multipart_req->parts, 0, part_count * sizeof(multipart_part_t));
    multipart_req->part_count = 0;

    // Parsear cada parte
    search_pos = body_start;
    while (search_pos && multipart_req->part_count < part_count) {
        const char* part_start = strstr(search_pos, boundary);
        if (!part_start) break;

        part_start += strlen(boundary);

        // Saltar el CRLF si está presente
        if (*part_start == '\r' && *(part_start+1) == '\n') {
            part_start += 2;
        } else if (*part_start == '\n') {
            part_start++;
        }

        // Verificar si es el boundary final
        if (*part_start == '-' && *(part_start+1) == '-') {
            break;
        }

        // Encontrar el final de esta parte (próximo boundary)
        const char* part_end = strstr(part_start, boundary);
        if (!part_end) {
            // Es la última parte
            part_end = body_start + body_len;
        } else {
            // Ajustar para incluir el CRLF antes del boundary
            const char* temp_end = part_end - 2;
            if (temp_end >= part_start && *temp_end == '\r' && *(temp_end+1) == '\n') {
                part_end = temp_end;
            } else if (part_end > body_start && *(part_end-1) == '\n') {
                part_end = part_end - 1;
            }
        }

        if (part_end <= part_start) {
            search_pos = part_end + 1;
            continue;
        }

        size_t part_len = part_end - part_start;
        const char* current_part = part_start;

        // Encontrar el final de los headers (doble CRLF)
        const char* headers_end = strstr(current_part, "\r\n\r\n");
        if (!headers_end) {
            // Buscar alternativa
            headers_end = strstr(current_part, "\n\n");
            if (headers_end) {
                headers_end += 2;
            } else {
                headers_end = NULL;
            }
        }

        if (!headers_end) {
            search_pos = part_end + 1;
            continue;
        }

        size_t headers_len = headers_end - current_part;
        if (headers_end[0] == '\r' && headers_end[1] == '\n') {
            headers_end += 2;
        }

        // Obtener la parte de contenido
        const char* content_start = headers_end;
        size_t content_len = part_len - (headers_end - current_part);

        // Validar tamaño de contenido antes de asignar memoria (previene DoS por archivos grandes)
        if (content_len > g_max_file_size * 10) { // Factor de seguridad
            if (g_logging_enabled) {
                write_log(2, "Parte de multipart excede limite seguro, posible ataque: %zu bytes", content_len);
            }
            search_pos = part_end + 1;
            continue;
        }

        // Asignar memoria para esta parte
        multipart_part_t* part = &multipart_req->parts[multipart_req->part_count];

        // Copiar headers
        part->headers = malloc(headers_len + 1);
        if (!part->headers) {
            search_pos = part_end + 1;
            continue;
        }
        memcpy(part->headers, current_part, headers_len);
        part->headers[headers_len] = '\0';

        // Copiar contenido
        part->content = malloc(content_len + 1);
        if (!part->content) {
            free(part->headers);
            search_pos = part_end + 1;
            continue;
        }
        memcpy(part->content, content_start, content_len);
        part->content[content_len] = '\0';
        part->content_len = content_len;

        // Parsear nombre y filename del Content-Disposition
        const char* disp_start = strcasestr_public(part->headers, "Content-Disposition:");
        if (disp_start) {
            disp_start += 18; // Saltar "Content-Disposition:"
            while (*disp_start == ' ' || *disp_start == '\t') disp_start++;

            // Buscar el nombre del campo
            const char* name_start = strstr(disp_start, "name=\"");
            if (name_start) {
                name_start += 6; // Saltar "name=\""
                const char* name_end = strchr(name_start, '"');
                if (name_end) {
                    size_t name_len = name_end - name_start;
                    part->name = malloc(name_len + 1);
                    if (part->name) {
                        strncpy(part->name, name_start, name_len);
                        part->name[name_len] = '\0';
                    }
                }
            }

            // Buscar el nombre de archivo
            const char* filename_start = strstr(disp_start, "filename=\"");
            if (filename_start) {
                filename_start += 10; // Saltar "filename=\""
                const char* filename_end = strchr(filename_start, '"');
                if (filename_end) {
                    size_t filename_len = filename_end - filename_start;
                    part->filename = malloc(filename_len + 1);
                    if (part->filename) {
                        strncpy(part->filename, filename_start, filename_len);
                        part->filename[filename_len] = '\0';
                    }
                }
            }
        }

        // Buscar Content-Type si existe
        const char* ct_start = strcasestr_public(part->headers, "Content-Type:");
        if (ct_start) {
            ct_start += 13; // Saltar "Content-Type:"
            while (*ct_start == ' ' || *ct_start == '\t') ct_start++;

            const char* ct_end = strchr(ct_start, '\r');
            if (!ct_end) ct_end = strchr(ct_start, '\n');
            if (!ct_end) ct_end = ct_start + strlen(ct_start);

            size_t ct_len = ct_end - ct_start;
            part->content_type = malloc(ct_len + 1);
            if (part->content_type) {
                strncpy(part->content_type, ct_start, ct_len);
                part->content_type[ct_len] = '\0';

                // Eliminar espacios finales
                size_t i = ct_len;
                while (i > 0 && (part->content_type[i-1] == ' ' || part->content_type[i-1] == '\t')) {
                    part->content_type[--i] = '\0';
                }
            }
        }

        multipart_req->part_count++;
        search_pos = part_end;
    }

    if (multipart_req->part_count == 0) {
        free_multipart_request(multipart_req);
        return NULL;
    }

    return multipart_req;
}

// Libera la memoria de una solicitud multipart
void free_multipart_request(multipart_request_t* multipart_req) {
    if (!multipart_req) return;
    
    if (multipart_req->parts) {
        for (int i = 0; i < multipart_req->part_count; i++) {
            multipart_part_t* part = &multipart_req->parts[i];
            if (part->headers) free(part->headers);
            if (part->content) free(part->content);
            if (part->name) free(part->name);
            if (part->filename) free(part->filename);
            if (part->content_type) free(part->content_type);
        }
        free(multipart_req->parts);
    }
    
    if (multipart_req->boundary) free(multipart_req->boundary);
    free(multipart_req);
}

// Valida la solicitud multipart según los límites configurados
int validate_multipart_request(const multipart_request_t* multipart_req) {
    if (!multipart_req) return 0;
    
    // Contar archivos (partes con filename)
    int file_count = 0;
    for (int i = 0; i < multipart_req->part_count; i++) {
        if (multipart_req->parts[i].filename && strlen(multipart_req->parts[i].filename) > 0) {
            file_count++;
            
            // Verificar tamaño del archivo
            if (multipart_req->parts[i].content_len > g_max_file_size) {
                if (g_logging_enabled) {
                    write_log(2, "Archivo '%s' excede el tamaño máximo permitido: %zu bytes > %zu bytes",
                             multipart_req->parts[i].filename, 
                             multipart_req->parts[i].content_len, 
                             g_max_file_size);
                }
                return 0; // Solicitud inválida
            }
            
            // Si se habilita la validación de MIME types, verificar el tipo
            if (g_validate_mime_types && multipart_req->parts[i].content_type) {
                // Verificar si el tipo MIME está permitido
                if (strlen(g_allowed_file_types) > 0) {
                    int type_allowed = 0;
                    char allowed_types_copy[MAX_FILE_TYPES_LENGTH];
                    strcpy(allowed_types_copy, g_allowed_file_types);
                    
                    char* token = strtok(allowed_types_copy, ",");
                    while (token) {
                        while (*token == ' ') token++; // Saltar espacios
                        if (strlen(token) > 0) {
                            // Comparar si el tipo MIME actual contiene el tipo permitido
                            if (strcasestr_public(multipart_req->parts[i].content_type, token)) {
                                type_allowed = 1;
                                break;
                            }
                        }
                        token = strtok(NULL, ",");
                    }
                    
                    if (!type_allowed) {
                        if (g_logging_enabled) {
                            write_log(2, "Tipo de archivo no permitido: %s para archivo %s",
                                     multipart_req->parts[i].content_type, 
                                     multipart_req->parts[i].filename);
                        }
                        return 0; // Solicitud inválida
                    }
                }
            }
        }
    }
    
    // Verificar número total de archivos
    if (file_count > g_max_files_per_request) {
        if (g_logging_enabled) {
            write_log(2, "Número de archivos excede el límite permitido: %d > %d",
                     file_count, g_max_files_per_request);
        }
        return 0; // Solicitud inválida
    }
    
    return 1; // Solicitud válida
}