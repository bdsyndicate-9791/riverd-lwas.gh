#ifndef WORKER_MANAGER_H
#define WORKER_MANAGER_H

#include "types.h"

// Funciones principales
int init_worker_pool(worker_pool_t *pool, int num_workers);
int create_worker(worker_pool_t *pool, int index);
int destroy_worker(worker_pool_t *pool, int index);
int recreate_worker(worker_pool_t *pool, int index);
int check_worker_status(worker_pool_t *pool, int index);
int monitor_worker_pool(worker_pool_t *pool);
int cleanup_worker_pool(worker_pool_t *pool);
int check_and_recreate_dead_workers(app_server_t *server);

// Funciones auxiliares
pid_t spawn_worker_process(int server_socket);

#endif