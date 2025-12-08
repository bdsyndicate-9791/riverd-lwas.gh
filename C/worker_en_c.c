/*
 * worker_en_c.c - Worker simple en C para probar con dummy interpreter
 * Este worker responde con una página HTML de bienvenida
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>

int main(int argc, char *argv[]) {
    // El primer argumento debe ser el file descriptor del socket
    if (argc < 2) {
        fprintf(stderr, "Error: No se proporcionó el file descriptor del socket\n");
        fprintf(stderr, "Uso: %s <socket_fd>\n", argv[0]);
        return 1;
    }

    int socket_fd = atoi(argv[1]);
    
    // Recibir la solicitud HTTP del cliente (solo para sincronización, no la procesamos)
    char request_buffer[4096];
    ssize_t bytes_received = recv(socket_fd, request_buffer, sizeof(request_buffer) - 1, 0);
    if (bytes_received <= 0) {
        close(socket_fd);
        return 1;
    }
    request_buffer[bytes_received] = '\0';

    // Crear una respuesta HTTP con contenido HTML
    const char *response = 
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/html; charset=UTF-8\r\n"
        "Content-Length: 201\r\n"
        "Connection: close\r\n"
        "\r\n"
        "<!DOCTYPE html>\n"
        "<html>\n"
        "<head><title>WebASM - Verdadero WebAssembly</title></head>\n"
        "<body>\n"
        "  <h1>///// WEB-C /////</h1>\n"
        "  <p>Verdadero Web C - Código C puro ejecutándose en el servidor</p>\n"
        "  <p><em>Potenciado por RiverD LWAS + C Directo</em></p>\n"
        "</body>\n"
        "</html>\n";

    // Enviar la respuesta al cliente
    send(socket_fd, response, strlen(response), 0);

    close(socket_fd);
    return 0;
}