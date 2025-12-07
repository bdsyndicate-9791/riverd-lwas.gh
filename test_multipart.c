#include "multipart.h"
#include "utils.h"
#include "logging.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Implementación local de strcasestr_custom y strcasestr_public para la prueba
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

// Variables globales para pruebas (mismos nombres que en utils.c)
static size_t test_max_file_size = 10 * 1024 * 1024;  // 10MB
static int test_max_files_per_request = 10;
static char test_allowed_file_types[MAX_FILE_TYPES_LENGTH] = "jpg,jpeg,png,gif,pdf";
static int test_validate_mime_types = 1;
static int test_logging_enabled = 1;

// Macros para usar las variables de prueba en lugar de las globales reales
#define g_max_file_size test_max_file_size
#define g_max_files_per_request test_max_files_per_request
#define g_allowed_file_types test_allowed_file_types
#define g_validate_mime_types test_validate_mime_types
#define g_logging_enabled test_logging_enabled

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

void test_multipart_parsing() {
    printf("=== Prueba de parsing multipart ===\n");
    
    // Ejemplo de solicitud multipart simple
    const char* sample_request = 
        "POST /upload HTTP/1.1\r\n"
        "Host: example.com\r\n"
        "Content-Type: multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
        "Content-Length: 300\r\n"
        "\r\n"
        "------WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
        "Content-Disposition: form-data; name=\"file1\"; filename=\"test.txt\"\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n"
        "Contenido del archivo\r\n"
        "------WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
        "Content-Disposition: form-data; name=\"field1\"\r\n"
        "\r\n"
        "valor1\r\n"
        "------WebKitFormBoundary7MA4YWxkTrZu0gW--\r\n";
    
    multipart_request_t* req = parse_multipart_request(sample_request, strlen(sample_request), "multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW");
    
    if (req) {
        printf("Solicitud multipart parseada correctamente\n");
        printf("Número de partes: %d\n", req->part_count);
        
        for (int i = 0; i < req->part_count; i++) {
            printf("  Parte %d:\n", i+1);
            if (req->parts[i].name) printf("    Nombre: %s\n", req->parts[i].name);
            if (req->parts[i].filename) printf("    Filename: %s\n", req->parts[i].filename);
            if (req->parts[i].content_type) printf("    Content-Type: %s\n", req->parts[i].content_type);
            printf("    Tamaño contenido: %zu bytes\n", req->parts[i].content_len);
        }
        
        // Validar la solicitud
        int is_valid = validate_multipart_request(req);
        printf("Validación de solicitud: %s\n", is_valid ? "VÁLIDA" : "INVÁLIDA");
        
        free_multipart_request(req);
    } else {
        printf("Error al parsear solicitud multipart\n");
    }
    printf("\n");
}

void test_file_size_limit() {
    printf("=== Prueba de límite de tamaño de archivo ===\n");
    
    // Configurar tamaño máximo de archivo más pequeño para la prueba
    g_max_file_size = 100; // 100 bytes
    
    const char* large_file_request = 
        "POST /upload HTTP/1.1\r\n"
        "Host: example.com\r\n"
        "Content-Type: multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
        "Content-Length: 250\r\n"
        "\r\n"
        "------WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
        "Content-Disposition: form-data; name=\"largefile\"; filename=\"big.txt\"\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n"
        "Este es un archivo de prueba con contenido que excede el límite configurado de 100 bytes para probar la validación de tamaño de archivo.\r\n"
        "------WebKitFormBoundary7MA4YWxkTrZu0gW--\r\n";
    
    multipart_request_t* req = parse_multipart_request(large_file_request, strlen(large_file_request), "multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW");
    
    if (req) {
        int is_valid = validate_multipart_request(req);
        printf("Validación de archivo grande: %s (debería ser INVÁLIDA)\n", is_valid ? "VÁLIDA" : "INVÁLIDA");
        free_multipart_request(req);
    }
    printf("\n");
    
    // Restaurar tamaño máximo
    g_max_file_size = 10 * 1024 * 1024; // 10MB
}

void test_file_count_limit() {
    printf("=== Prueba de límite de número de archivos ===\n");
    
    // Configurar límite de 1 archivo para la prueba
    g_max_files_per_request = 1;
    
    const char* multi_file_request = 
        "POST /upload HTTP/1.1\r\n"
        "Host: example.com\r\n"
        "Content-Type: multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
        "Content-Length: 400\r\n"
        "\r\n"
        "------WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
        "Content-Disposition: form-data; name=\"file1\"; filename=\"test1.txt\"\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n"
        "Contenido 1\r\n"
        "------WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
        "Content-Disposition: form-data; name=\"file2\"; filename=\"test2.txt\"\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n"
        "Contenido 2\r\n"
        "------WebKitFormBoundary7MA4YWxkTrZu0gW--\r\n";
    
    multipart_request_t* req = parse_multipart_request(multi_file_request, strlen(multi_file_request), "multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW");
    
    if (req) {
        int is_valid = validate_multipart_request(req);
        printf("Validación con múltiples archivos: %s (debería ser INVÁLIDA)\n", is_valid ? "VÁLIDA" : "INVÁLIDA");
        free_multipart_request(req);
    }
    printf("\n");
    
    // Restaurar límite
    g_max_files_per_request = 10;
}

void test_mime_type_validation() {
    printf("=== Prueba de validación de tipo MIME ===\n");
    
    // Configurar validación de MIME types
    g_validate_mime_types = 1;
    
    const char* valid_mime_request = 
        "POST /upload HTTP/1.1\r\n"
        "Host: example.com\r\n"
        "Content-Type: multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
        "Content-Length: 250\r\n"
        "\r\n"
        "------WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
        "Content-Disposition: form-data; name=\"file1\"; filename=\"image.jpg\"\r\n"
        "Content-Type: image/jpeg\r\n"
        "\r\n"
        "Contenido de imagen\r\n"
        "------WebKitFormBoundary7MA4YWxkTrZu0gW--\r\n";
    
    multipart_request_t* req = parse_multipart_request(valid_mime_request, strlen(valid_mime_request), "multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW");
    
    if (req) {
        int is_valid = validate_multipart_request(req);
        printf("Validación con MIME type válido: %s\n", is_valid ? "VÁLIDA" : "INVÁLIDA");
        free_multipart_request(req);
    }
    
    const char* invalid_mime_request = 
        "POST /upload HTTP/1.1\r\n"
        "Host: example.com\r\n"
        "Content-Type: multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
        "Content-Length: 250\r\n"
        "\r\n"
        "------WebKitFormBoundary7MA4YWxkTrZu0gW\r\n"
        "Content-Disposition: form-data; name=\"file1\"; filename=\"script.php\"\r\n"
        "Content-Type: application/x-php\r\n"
        "\r\n"
        "<?php echo 'malicious code'; ?>\r\n"
        "------WebKitFormBoundary7MA4YWxkTrZu0gW--\r\n";
    
    req = parse_multipart_request(invalid_mime_request, strlen(invalid_mime_request), "multipart/form-data; boundary=----WebKitFormBoundary7MA4YWxkTrZu0gW");
    
    if (req) {
        int is_valid = validate_multipart_request(req);
        printf("Validación con MIME type inválido: %s (debería ser INVÁLIDA)\n", is_valid ? "VÁLIDA" : "INVÁLIDA");
        free_multipart_request(req);
    }
    printf("\n");
    
    // Restaurar configuración
    g_validate_mime_types = 0;
}

int main() {
    printf("Ejecutando pruebas de validación de subida de archivos\n\n");
    
    test_multipart_parsing();
    test_file_size_limit();
    test_file_count_limit();
    test_mime_type_validation();

    printf("Pruebas completadas.\n");
    return 0;
}