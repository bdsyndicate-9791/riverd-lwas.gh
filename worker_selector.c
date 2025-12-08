#include "worker_selector.h"
#include "logging.h"
#include "utils.h"

int init_worker_selector(worker_selector_t* selector, int total_workers) {
    if (!selector) {
        return -1;
    }

    selector->current_worker = 0;
    selector->total_workers = total_workers;

    // Registrar en modo debug que se ha inicializado el selector de workers
    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Capa de selección de workers inicializada: total_workers=%d", total_workers);
    }

    return 0;
}


// Nueva función específica para worker_info_t
int select_next_worker_info(worker_selector_t* selector, worker_info_t* workers, int num_workers) {
    if (!selector || !workers || num_workers <= 0) {
        return -1;
    }

    // Buscar el siguiente worker activo en round-robin
    for (int i = 0; i < num_workers; i++) {
        int worker_idx = (selector->current_worker + i) % num_workers;

        if (workers[worker_idx].active) {
            selector->current_worker = (worker_idx + 1) % num_workers;
            return worker_idx;
        }
    }

    // No se encontraron workers activos
    if (g_logging_enabled) {
        write_log(2, "No se encontraron workers activos disponibles");
    }

    return -1;
}

// Función genérica para obtener un worker por índice
void* get_worker_by_index_generic(void* workers, int worker_index, size_t worker_size) {
    if (!workers || worker_index < 0 || worker_size == 0) {
        return NULL;
    }

    char* worker_ptr = (char*)workers;
    return (void*)(worker_ptr + worker_index * worker_size);
}

// Función específica para worker_info_t
worker_info_t* get_worker_info_by_index(worker_info_t* workers, int worker_index) {
    if (!workers || worker_index < 0) {
        return NULL;
    }

    return &workers[worker_index];
}

