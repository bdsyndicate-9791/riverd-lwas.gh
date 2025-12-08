/*
 * dummy_interpreter.c
 * Intérprete genérico para workers binarios arbitrarios (ASM, C, C++, etc.)
 * Este archivo sirve como capa de comunicación entre RiverD y workers binarios
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <errno.h>

int main(int argc, char *argv[]) {
    // Verificar número de argumentos (el fd del socket debería ser pasado como argumento)
    if (argc < 3) {
        fprintf(stderr, "Error: No se proporcionó el path al binario y/o el file descriptor del socket\n");
        fprintf(stderr, "Uso: %s <path_to_binary> <socket_fd>\n", argv[0]);
        return 1;
    }

    // Argumentos: argv[1] = path al binario, argv[2] = fd del socket
    char *binary_path = argv[1];
    int socket_fd = atoi(argv[2]);

    // Verificar que el fd sea válido
    if (socket_fd < 3) {  // 0, 1, 2 son stdin, stdout, stderr
        fprintf(stderr, "Error: File descriptor inválido: %d\n", socket_fd);
        return 1;
    }

    // Preparar argumentos para execv:
    // El binario recibirá como argumento el fd del socket
    char socket_fd_str[16];
    snprintf(socket_fd_str, sizeof(socket_fd_str), "%d", socket_fd);

    char *child_argv[3];
    child_argv[0] = binary_path;  // Nombre del programa (el binario a ejecutar)
    child_argv[1] = socket_fd_str;  // fd del socket
    child_argv[2] = NULL;  // Terminador NULL

    // Ejecutar el binario con el fd del socket como argumento
    execv(binary_path, child_argv);

    // Si execv retorna, hubo un error
    perror("execv failed");
    return 1;
}