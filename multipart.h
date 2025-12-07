#ifndef MULTIPART_H
#define MULTIPART_H

#include "types.h"
#include <string.h>

// Estructura para representar una parte de una solicitud multipart
typedef struct {
    char* headers;      // Headers de la parte
    char* content;      // Contenido de la parte
    size_t content_len; // Longitud del contenido
    char* name;         // Nombre del campo (si es un campo de formulario)
    char* filename;     // Nombre del archivo (si es un archivo)
    char* content_type; // Tipo de contenido
} multipart_part_t;

// Estructura para representar una solicitud multipart completa
typedef struct {
    multipart_part_t* parts;  // Array de partes
    int part_count;          // Número de partes
    char* boundary;          // Delimitador multipart
} multipart_request_t;

// Prototipos de funciones
int is_multipart_request(const char* content_type);
multipart_request_t* parse_multipart_request(const char* request_data, size_t request_len, const char* content_type);
void free_multipart_request(multipart_request_t* multipart_req);
int validate_multipart_request(const multipart_request_t* multipart_req);

#endif