#ifndef WORKER_SELECTOR_H
#define WORKER_SELECTOR_H

#include "types.h"

/**
 * @brief Estructura para manejar la selección de workers
 */
typedef struct {
    int current_worker;        // Índice del worker actual en round-robin
    int total_workers;         // Número total de workers
} worker_selector_t;

/**
 * @brief Inicializa el selector de workers
 * 
 * @param selector Puntero al selector
 * @param total_workers Número total de workers disponibles
 * @return 0 en éxito, -1 en error
 */
int init_worker_selector(worker_selector_t* selector, int total_workers);

/**
 * @brief Selecciona el siguiente worker disponible usando round-robin
 *
 * @param selector Puntero al selector
 * @param workers Array de workers
 * @param num_workers Número de workers en el array
 * @return Índice del worker seleccionado, -1 si no hay workers activos
 */

/**
 * @brief Selecciona el siguiente worker_info disponible usando round-robin
 *
 * @param selector Puntero al selector
 * @param workers Array de workers_info
 * @param num_workers Número de workers en el array
 * @return Índice del worker seleccionado, -1 si no hay workers activos
 */
int select_next_worker_info(worker_selector_t* selector, worker_info_t* workers, int num_workers);


/**
 * @brief Obtiene el worker_info correspondiente al índice
 *
 * @param workers Array de worker_info
 * @param worker_index Índice del worker
 * @return Puntero al worker_info, NULL si el índice es inválido
 */
worker_info_t* get_worker_info_by_index(worker_info_t* workers, int worker_index);

#endif