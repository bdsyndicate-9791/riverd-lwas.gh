#ifndef COMMUNICATION_LAYER_H
#define COMMUNICATION_LAYER_H

#include "types.h"

/**
 * @brief Estructura para encapsular el resultado de una operación de comunicación
 */
typedef struct {
    int success;                    // 1 si fue exitosa, 0 en caso contrario
    ssize_t bytes_transferred;     // Cantidad de bytes transferidos
    char* error_message;           // Mensaje de error si falló
} communication_result_t;

/**
 * @brief Envía una solicitud HTTP a un worker específico
 *
 * @param worker_socket Descriptor del socket del worker
 * @param request_buffer Buffer con la solicitud HTTP
 * @param request_len Longitud de la solicitud
 * @return communication_result_t Resultado de la operación
 */
communication_result_t send_request_to_worker(int worker_socket, const char* request_buffer, ssize_t request_len);

/**
 * @brief Recibe una respuesta de un worker con buffer fijo
 *
 * @param worker_socket Descriptor del socket del worker
 * @param response_buffer Buffer para almacenar la respuesta
 * @param buffer_size Tamaño del buffer
 * @return communication_result_t Resultado de la operación
 */
communication_result_t receive_response_from_worker(int worker_socket, char* response_buffer, size_t buffer_size);

/**
 * @brief Recibe una respuesta de un worker con buffer dinámico
 *
 * @param worker_socket Descriptor del socket del worker
 * @param dynamic_buffer Puntero al buffer dinámico
 * @return communication_result_t Resultado de la operación
 */
communication_result_t receive_response_from_worker_dynamic(int worker_socket, dynamic_buffer_t* dynamic_buffer);

/**
 * @brief Envía una solicitud a un worker y recibe su respuesta con buffer dinámico
 *
 * @param worker_socket Descriptor del socket del worker
 * @param request_buffer Buffer con la solicitud HTTP
 * @param request_len Longitud de la solicitud
 * @param dynamic_buffer Puntero al buffer dinámico para la respuesta
 * @return communication_result_t Resultado de la operación
 */
communication_result_t communicate_with_worker_dynamic(int worker_socket,
                                                      const char* request_buffer,
                                                      ssize_t request_len,
                                                      dynamic_buffer_t* dynamic_buffer);

/**
 * @brief Envía una solicitud a un worker y recibe su respuesta
 *
 * @param worker_socket Descriptor del socket del worker
 * @param request_buffer Buffer con la solicitud HTTP
 * @param request_len Longitud de la solicitud
 * @param response_buffer Buffer para almacenar la respuesta
 * @param buffer_size Tamaño del buffer de respuesta
 * @return communication_result_t Resultado de la operación
 */
communication_result_t communicate_with_worker(int worker_socket,
                                              const char* request_buffer,
                                              ssize_t request_len,
                                              char* response_buffer,
                                              size_t buffer_size);

/**
 * @brief Libera recursos asociados a un resultado de comunicación
 *
 * @param result Puntero al resultado de comunicación
 */
void free_communication_result(communication_result_t* result);

/**
 * @brief Inicializa la capa de comunicación (registra mensajes de debug si están habilitados)
 */
void init_communication_layer();

/**
 * @brief Función wrapper pública para buscar una subcadena sin distinguir mayúsculas/minúsculas
 * @param haystack Cadena donde buscar
 * @param needle Subcadena a buscar
 * @return Puntero a la posición encontrada o NULL si no se encuentra
 */
char* strcasestr_public(const char* haystack, const char* needle);

#endif