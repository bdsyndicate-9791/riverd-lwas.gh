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
int select_next_worker(worker_selector_t* selector, worker_t* workers, int num_workers);

/**
 * @brief Obtiene el worker correspondiente al índice
 * 
 * @param workers Array de workers
 * @param worker_index Índice del worker
 * @return Puntero al worker, NULL si el índice es inválido
 */
worker_t* get_worker_by_index(worker_t* workers, int worker_index);

#endif