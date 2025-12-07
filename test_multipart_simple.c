#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

// Definir constantes necesarias
#define MAX_FILE_TYPES_LENGTH 1024

// Variables para pruebas
size_t g_max_file_size = 10 * 1024 * 1024;  // 10MB
int g_max_files_per_request = 10;
char g_allowed_file_types[MAX_FILE_TYPES_LENGTH] = "jpg,jpeg,png,gif,pdf";
int g_validate_mime_types = 1;
int g_logging_enabled = 1;

// Estructuras simplificadas
typedef struct {
    char* headers;      // Headers de la parte
    char* content;      // Contenido de la parte
    size_t content_len; // Longitud del contenido
    char* name;         // Nombre del campo (si es un campo de formulario)
    char* filename;     // Nombre del archivo (si es un archivo)
    char* content_type; // Tipo de contenido
} multipart_part_t;

typedef struct {
    multipart_part_t* parts;  // Array de partes
    int part_count;          // Número de partes
    char* boundary;          // Delimitador multipart
} multipart_request_t;

// Implementación local de strcasestr_custom y strcasestr_public
static char* strcasestr_custom(const char* haystack, const char* needle) {
    if (!haystack || !needle) return NULL;

    // Convertir needle a minúsculas para comparación
    size_t needle_len = strlen(needle);
    char* needle_lower = malloc(needle_len + 1);
    if (!needle_lower) return NULL;

    for (size_t i = 0; i < needle_len; i++) {
        needle_lower[i] = (char)tolower(needle[i]);
    }
    needle_lower[needle_len] = '\0';

    size_t haystack_len = strlen(haystack);

    for (size_t i = 0; i <= haystack_len - needle_len; i++) {
        // Comparar subcadena en posición i sin distinguir mayúsculas
        int match = 1;
        for (size_t j = 0; j < needle_len; j++) {
            if (tolower(haystack[i + j]) != needle_lower[j]) {
                match = 0;
                break;
            }
        }

        if (match) {
            free(needle_lower);
            return (char*)(haystack + i);
        }
    }

    free(needle_lower);
    return NULL;
}

char* strcasestr_public(const char* haystack, const char* needle) {
    return strcasestr_custom(haystack, needle);
}

// Implementación local simple de write_log para las pruebas
void write_log(int level, const char *format, ...) {
    if (!g_logging_enabled) return;
    
    printf("[LOG %d] ", level);
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

// Función para verificar si la solicitud es multipart
int is_multipart_request(const char* content_type) {
    if (!content_type) return 0;
    
    // Verificar si el Content-Type contiene "multipart/form-data"
    const char* multipart_str = "multipart/form-data";
    
    const char* pos = strcasestr_public(content_type, multipart_str);
    return pos != NULL;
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

void test_multipart_detection() {
    printf("=== Prueba de detección multipart ===\n");
    
    const char* content_type1 = "multipart/form-data; boundary=something";
    const char* content_type2 = "application/json";
    const char* content_type3 = "application/x-www-form-urlencoded";
    
    printf("Content-Type: %s -> Multipart: %s\n", content_type1, 
           is_multipart_request(content_type1) ? "SÍ" : "NO");
    printf("Content-Type: %s -> Multipart: %s\n", content_type2, 
           is_multipart_request(content_type2) ? "SÍ" : "NO");
    printf("Content-Type: %s -> Multipart: %s\n", content_type3, 
           is_multipart_request(content_type3) ? "SÍ" : "NO");
    printf("\n");
}

void test_file_size_validation() {
    printf("=== Prueba de validación de tamaño de archivo ===\n");
    
    // Configurar tamaño máximo de archivo más pequeño para la prueba
    g_max_file_size = 10; // 10 bytes
    
    // Simular una solicitud multipart
    multipart_request_t req = {0};
    req.part_count = 1;
    req.parts = malloc(sizeof(multipart_part_t));
    req.parts[0].filename = "test.txt";
    req.parts[0].content_len = 20; // Mayor que el límite
    req.parts[0].content_type = "text/plain";
    
    int result = validate_multipart_request(&req);
    printf("Validación de archivo grande (20 bytes > 10 bytes): %s (debería ser INVÁLIDA)\n", 
           result ? "VÁLIDA" : "INVÁLIDA");
    
    req.parts[0].content_len = 5; // Menor que el límite
    result = validate_multipart_request(&req);
    printf("Validación de archivo pequeño (5 bytes < 10 bytes): %s\n", 
           result ? "VÁLIDA" : "INVÁLIDA");
    
    free(req.parts);
    
    // Restaurar tamaño máximo
    g_max_file_size = 10 * 1024 * 1024; // 10MB
    printf("\n");
}

void test_file_count_validation() {
    printf("=== Prueba de validación de cantidad de archivos ===\n");
    
    // Configurar límite de 2 archivos para la prueba
    g_max_files_per_request = 2;
    
    // Simular una solicitud multipart con 3 archivos
    multipart_request_t req = {0};
    req.part_count = 3;
    req.parts = malloc(3 * sizeof(multipart_part_t));
    
    // Archivos
    req.parts[0].filename = "file1.txt";
    req.parts[0].content_len = 100;
    req.parts[0].content_type = "text/plain";
    
    req.parts[1].filename = "file2.txt";
    req.parts[1].content_len = 200;
    req.parts[1].content_type = "text/plain";
    
    req.parts[2].filename = "file3.txt";
    req.parts[2].content_len = 300;
    req.parts[2].content_type = "text/plain";
    
    int result = validate_multipart_request(&req);
    printf("Validación de solicitud con 3 archivos (límite 2): %s (debería ser INVÁLIDA)\n", 
           result ? "VÁLIDA" : "INVÁLIDA");
    
    // Reducir el número de archivos a 2 para una validación válida
    req.part_count = 2;
    result = validate_multipart_request(&req);
    printf("Validación de solicitud con 2 archivos (límite 2): %s\n", 
           result ? "VÁLIDA" : "INVÁLIDA");
    
    free(req.parts);
    
    // Restaurar límite
    g_max_files_per_request = 10;
    printf("\n");
}

void test_mime_type_validation() {
    printf("=== Prueba de validación de tipo MIME ===\n");
    
    // Configurar validación de MIME types
    g_validate_mime_types = 1;
    strcpy(g_allowed_file_types, "jpg,jpeg,png,gif,pdf");
    
    // Simular una solicitud multipart
    multipart_request_t req = {0};
    req.part_count = 1;
    req.parts = malloc(sizeof(multipart_part_t));
    req.parts[0].filename = "image.jpg";
    req.parts[0].content_len = 1000;
    req.parts[0].content_type = "image/jpeg";  // Permitido
    
    int result = validate_multipart_request(&req);
    printf("Validación con MIME type permitido (image/jpeg): %s\n", 
           result ? "VÁLIDA" : "INVÁLIDA");
    
    req.parts[0].content_type = "application/x-executable";  // No permitido
    result = validate_multipart_request(&req);
    printf("Validación con MIME type no permitido (application/x-executable): %s (debería ser INVÁLIDA)\n", 
           result ? "VÁLIDA" : "INVÁLIDA");
    
    free(req.parts);
    
    // Restaurar configuración
    g_validate_mime_types = 0;
    printf("\n");
}

int main() {
    printf("Ejecutando pruebas unitarias de validación de subida de archivos\n\n");
    
    test_multipart_detection();
    test_file_size_validation();
    test_file_count_validation();
    test_mime_type_validation();

    printf("Pruebas completadas.\n");
    return 0;
}