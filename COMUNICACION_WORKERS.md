# Comunicación entre RiverD y Workers

## Descripción general

La comunicación entre riverd y los workers se implementa mediante una arquitectura de proceso maestro-esclavo usando sockets Unix para la comunicación interprocesal. El sistema está diseñado para ser eficiente, seguro y robusto.

## Arquitectura de comunicación

### 1. Método de comunicación
- Se utilizan sockets Unix creados con la función `socketpair()`, que genera un par de sockets conectados bidireccionalmente.

### 2. Creación de workers
- Se crea un socketpair para cada worker: `socketpair(AF_UNIX, SOCK_STREAM, 0, worker_socket)`
- El proceso se divide con `fork()`
- El extremo del socketpair se asigna al proceso hijo (worker) y al padre (riverd)

### 3. Gestión de procesos
- Cada worker se ejecuta como un proceso hijo independiente
- Riverd mantiene un array de estructuras `worker_t` con información de cada worker
- Se implementa un sistema de monitoreo para detectar y recrear workers caídos

### 4. Distribución de carga
- Se utiliza un algoritmo round-robin para distribuir solicitudes entre workers
- La selección se implementa en `worker_selector.c`

### 5. Protocolo de comunicación
- Las solicitudes HTTP del cliente se adaptan al formato esperado por los workers
- Se envían a través de la función `send_request_to_worker()`
- El worker procesa la solicitud y devuelve una respuesta
- Riverd recibe la respuesta con `receive_response_from_worker_dynamic()`
- La respuesta se adapta al protocolo original y se envía al cliente

### 6. Manejo de recursos y seguridad
- Se implementan límites de tamaño para prevenir ataques DoS
- Soporte para respuestas HTTP chunked
- Validación de solicitudes y respuestas
- Control de conexiones por IP

### 7. Robustez
- Recreación automática de workers que fallan
- Manejo de procesos zombies
- Sistema de logging para diagnóstico
- Recuperación automática de errores de comunicación

## Componentes involucrados

### Archivos principales
- `riverd.c`: Contiene la lógica principal de creación y manejo de workers
- `communication_layer.c`: Implementa la capa de comunicación con funciones de envío y recepción
- `worker_selector.c`: Gestiona la selección de workers usando round-robin
- `types.h`: Define las estructuras de datos como `worker_t` y `app_server_t`

### Estructuras de datos
```c
typedef struct {
    int socket_fd;     // Socket para comunicación con el worker
    pid_t process_id;  // PID del proceso hijo
    int active;        // Indicador de estado activo
} worker_t;

typedef struct {
    int success;                   // 1 si fue exitosa, 0 en caso contrario
    ssize_t bytes_transferred;     // Cantidad de bytes transferidos
    char* error_message;          // Mensaje de error si falló
} communication_result_t;
```

## Flujo de comunicación

1. **Solicitud del cliente**: Riverd recibe una solicitud HTTP del cliente
2. **Selección de worker**: Selecciona un worker disponible usando round-robin
3. **Preparación de la solicitud**: La solicitud HTTP se adapta al formato esperado por el worker
4. **Envío al worker**: Se envía la solicitud al worker a través del socket
5. **Procesamiento en worker**: El worker procesa la solicitud y genera una respuesta
6. **Envío de respuesta**: El worker envía la respuesta de vuelta a riverd
7. **Recepción de respuesta**: Riverd recibe la respuesta del worker
8. **Adaptación de respuesta**: La respuesta se adapta al protocolo original del cliente
9. **Envío al cliente**: Riverd envía la respuesta al cliente original

## Ventajas del enfoque

- **Aislamiento**: Cada worker se ejecuta en su propio proceso
- **Estabilidad**: Un error en un worker no afecta a otros workers ni al servidor principal
- **Flexibilidad**: Pueden ejecutar diferentes lenguajes de programación
- **Recuperación automática**: Los workers caídos se recrean automáticamente
- **Eficiencia**: No requiere comunicación a través de la red (incluso si es local)
- **Seguridad**: La comunicación ocurre completamente dentro del sistema
- **Fiabilidad**: Los sockets Unix proporcionan entrega garantizada de datos

## Detalles técnicos de socketpair()

### ¿Qué es socketpair()?

`socketpair()` es una función POSIX que crea un par de sockets conectados entre sí. Ambos sockets son idénticos y se pueden usar para comunicación bidireccional. La firma de la función es:

```c
int socketpair(int domain, int type, int protocol, int sv[2]);
```

### Uso en riverd

En el contexto de riverd, `socketpair()` se utiliza en la función `init_workers()`:

```c
int worker_socket[2];
if (socketpair(AF_UNIX, SOCK_STREAM, 0, worker_socket) == -1) {
    // manejo de error
}
```

Los parámetros utilizados son:
1. `AF_UNIX`: Dominio para comunicación entre procesos en el mismo sistema
2. `SOCK_STREAM`: Tipo de socket para flujo de datos confiable (TCP-like)
3. `0`: Protocolo predeterminado (normalmente PF_UNIX para este dominio)

### Flujo de comunicación

1. **Creación del socketpair**: Se crean dos descriptores de archivo conectados
   - `worker_socket[0]` y `worker_socket[1]` son ambos sockets válidos

2. **Asignación de sockets**:
   - `worker_socket[0]` se pasa al proceso hijo (worker) como argumento
   - `worker_socket[1]` se asigna a `server->workers[i].socket_fd` en el padre (riverd)

3. **Cierre de socket redundante**:
   ```c
   close(worker_socket[0]); // Cerrar extremo del worker en el servidor
   ```
   Esto ocurre en el proceso padre después de hacer fork, para evitar confusiones.

4. **Comunicación bidireccional**:
   - RiverD: Envía solicitudes HTTP al worker usando `send()` en `worker_socket[1]`
   - RiverD: Recibe respuestas del worker usando `recv()` en `worker_socket[1]`
   - Worker: Recibe solicitudes de riverd usando `recv()` en `worker_socket[0]`
   - Worker: Envía respuestas a riverd usando `send()` en `worker_socket[0]`

Este enfoque tiene ventajas significativas:
- **Eficiencia**: No requiere comunicación a través de la red (incluso si es local)
- **Seguridad**: La comunicación ocurre completamente dentro del sistema
- **Fiabilidad**: Los sockets Unix proporcionan entrega garantizada de datos
- **Simplicidad**: No requiere configuración de puertos o servicios de red

### Comparación con otras formas de IPC

A diferencia de otros métodos de comunicación entre procesos:
- **Tuberías con nombre (named pipes)**: Más complejos de configurar y no ofrecen la misma flexibilidad
- **Colas de mensajes**: Mayor overhead para comunicación continua HTTP
- **Memoria compartida**: Requiere manejo adicional de sincronización
- **Sockets TCP locales**: Más overhead y complejidad que los sockets Unix

El uso de `socketpair()` es por lo tanto una elección arquitectónica sólida para este sistema de workers persistentes.

## Análisis detallado de la gestión de procesos forked

### Proceso de creación de workers

La creación de workers se hace en dos funciones principales:

1. `spawn_worker()` en `riverd.c` - Crea el proceso hijo
2. `create_new_worker()` - Crea un único worker, usado tanto en la inicialización como para reemplazar workers muertos

### Función spawn_worker()

```c
int spawn_worker(int server_socket) {
    pid_t pid = fork();

    if (pid == 0) {
        // Proceso hijo - worker multi-lenguaje
        char socket_fd_str[16];
        int n = snprintf(socket_fd_str, sizeof(socket_fd_str), "%d", server_socket);
        if (n < 0 || (size_t)n >= sizeof(socket_fd_str)) {
            fprintf(stderr, "Error: Formateo de descriptor de archivo fallido\n");
            exit(EXIT_FAILURE);
        }

        // Crear array de argumentos con espacio suficiente
        char *args[MAX_PATH_LENGTH / 2]; // Tamaño suficientemente grande
        int args_count = 0;

        // Agregar el nombre del binario del lenguaje
        args[args_count++] = g_binary_path;  // Por ejemplo "/usr/bin/php"

        args[args_count++] = g_worker_path;  // Ruta del script del worker
        args[args_count++] = socket_fd_str;  // Descriptor de socket
        args[args_count] = NULL;             // NULL terminador

        execv(g_binary_path, args);
        perror("execv failed");
        exit(EXIT_FAILURE);
    } else if (pid > 0) {
        return pid;  // Proceso padre
    } else {
        perror("fork failed");
        return -1;
    }
}
```

### Flujo de creación

1. **fork()**: Crea un nuevo proceso hijo idéntico al padre
2. **Proceso hijo (pid == 0)**:
   - Prepara argumentos para `execv()`
   - El socket que se pasó a `spawn_worker()` es el extremo del socketpair que el worker usará
   - Ejecuta `execv()` para reemplazar la imagen del proceso con el interprete (por ejemplo PHP)
   - El script del worker recibe el descriptor de socket como argumento
3. **Proceso padre (pid > 0)**:
   - Devuelve el PID del proceso hijo para su seguimiento

### Gestión de procesos

1. **Almacenamiento**: Cada worker se almacena en la estructura `worker_t`:
```c
typedef struct {
    int socket_fd;     // Socket para comunicación con el worker
    pid_t process_id;  // PID del proceso hijo
    int active;        // Indicador de estado activo
} worker_t;
```

2. **Monitoreo de workers**:
```c
int check_and_recreate_dead_workers(app_server_t *server) {
    // Verifica si los procesos workers siguen existiendo usando kill()
    // Si un proceso no existe (ESRCH), lo recrea
    if (kill(worker->process_id, 0) == -1 && errno == ESRCH) {
        // El proceso no existe, recrear
        create_new_worker(server, i);
    }
}
```

3. **Manejo de procesos zombies**:
```c
void monitor_workers(app_server_t *server) {
    // Limpia cualquier proceso zombie existente
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        // Marca el worker correspondiente como inactivo
        for (int i = 0; i < server->num_workers; i++) {
            if (server->workers[i].process_id == pid) {
                server->workers[i].active = 0;
                break;
            }
        }
    }
}
```

4. **Ciclo de vida de workers**:
   - Se crean en `init_workers()` o cuando se detecta un worker muerto
   - Se usan para procesar solicitudes HTTP
   - Se monitorean regularmente para detectar fallas
   - Se recrean automáticamente si mueren

### Técnicas de manejo de procesos

1. **Round-robin**: Distribución equitativa de solicitudes entre workers activos
2. **Recreación automática**: Si un worker falla, se crea uno nuevo
3. **Control de recursos**: Limitación de conexiones por IP
4. **Gestión de procesos zombies**: Limpieza regular de procesos finalizados

### Ventajas del enfoque

1. **Aislamiento**: Cada worker se ejecuta en su propio proceso
2. **Estabilidad**: Un error en un worker no afecta a otros workers ni al servidor principal
3. **Flexibilidad**: Pueden ejecutar diferentes lenguajes de programación
4. **Recuperación automática**: Los workers caídos se recrean automáticamente

## Análisis detallado del proceso de envío y recepción de mensajes

### Capa de comunicación

La capa de comunicación está implementada en `communication_layer.c` y `communication_layer.h`, proporcionando funciones específicas para el envío y recepción de mensajes.

### Envío de solicitudes de riverd al worker

Cuando llega una solicitud HTTP del cliente, riverd la procesa y la envía a un worker usando la función `send_request_to_worker()`:

```c
communication_result_t send_request_to_worker(int worker_socket, const char* request_buffer, ssize_t request_len) {
    // Registrar envío en modo DEBUG
    if (g_logging_enabled && g_log_level == 0) {  // DEBUG
        write_log(0, "Enviando solicitud al worker (socket_fd: %d), tamaño: %zd bytes", worker_socket, request_len);
    }

    ssize_t sent_bytes = send(worker_socket, request_buffer, request_len, 0);
    if (sent_bytes <= 0) {
        // Manejo de error
        result.success = 0;
        result.bytes_transferred = 0;
        // Crear mensaje de error
        // ...
    } else {
        result.success = 1;
        result.bytes_transferred = sent_bytes;
        result.error_message = NULL;
    }

    return result;
}
```

### Recepción de respuestas del worker

La recepción de respuestas se puede hacer de dos maneras:

1. **Con buffer fijo**: `receive_response_from_worker()`
2. **Con buffer dinámico**: `receive_response_from_worker_dynamic()`

La función con buffer dinámico es más sofisticada y maneja diferentes tipos de respuestas HTTP:

```c
communication_result_t receive_response_from_worker_dynamic(int worker_socket, dynamic_buffer_t* dynamic_buffer) {
    // Recibir datos en bloques
    char temp_buffer[BUFFER_SIZE];
    ssize_t received_bytes;

    // Proceso de recepción con soporte para diferentes tipos de transferencia
    while((received_bytes = recv(worker_socket, temp_buffer, sizeof(temp_buffer) - 1, 0)) > 0) {
        // Expandir buffer dinámico si es necesario
        if (expand_dynamic_buffer(dynamic_buffer, received_bytes) != 0) {
            // Manejo de error
        }

        // Comprobar límites de tamaño para prevención de abuso
        if (dynamic_buffer->size + received_bytes > 100 * 1024 * 1024) {
            // Limitar tamaño máximo (100MB en este caso)
        }

        // Copiar los datos recibidos al buffer dinámico
        memcpy(dynamic_buffer->data + dynamic_buffer->size, temp_buffer, received_bytes);
        dynamic_buffer->size += received_bytes;
        dynamic_buffer->data[dynamic_buffer->size] = '\0';

        // Procesamiento de tipos especiales de respuesta
        if (!is_chunked && dynamic_buffer->size >= 4) {
            char *end_headers = strstr(dynamic_buffer->data, "\r\n\r\n");
            if (end_headers != NULL) {
                // Verificar si es Transfer-Encoding: chunked
                if (strcasestr_custom(dynamic_buffer->data, "Transfer-Encoding: chunked") ||
                    strcasestr_custom(dynamic_buffer->data, "Transfer-Encoding:chunked")) {
                    is_chunked = 1;
                    // Procesar chunks
                } else {
                    // Verificar Content-Length
                    char *content_length_header = strcasestr_custom(dynamic_buffer->data, "Content-Length:");
                    if (content_length_header != NULL) {
                        // Extraer valor de Content-Length y verificar si ya tenemos todos los datos
                    }
                }
            }
        }

        // Si es chunked, procesar chunks
        if (is_chunked) {
            // Lógica de procesamiento de chunks
        }

        // Verificar si ya recibimos todos los datos esperados
    }

    return result;
}
```

### Manejo de errores

La capa de comunicación incluye manejo de errores completo:

- Verificación de bytes enviados/recibidos
- Manejo de errores de red (timeouts, conexiones cerradas)
- Límites de tamaño para prevenir abusos
- Verificación de integridad de los datos
- Recreación automática de workers si fallan las comunicaciones

### Seguridad y rendimiento

- **Límites de tamaño**: Se implementan límites para prevenir ataques de denegación de servicio
- **Validación de datos**: Se verifican las solicitudes y respuestas para detectar posibles problemas
- **Buffer dinámico**: Permite manejar respuestas de tamaño variable eficientemente
- **Transferencias chunked**: Soporte para el protocolo HTTP chunked

Esta arquitectura permite que riverd gestione eficientemente workers persistentes en diferentes lenguajes de programación, proporcionando escalabilidad, aislamiento y tolerancia a fallos.