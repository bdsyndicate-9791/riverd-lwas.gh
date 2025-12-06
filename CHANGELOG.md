# CHANGELOG - Riverd LWAS

Todos los cambios notables en el proyecto `Riverd LWAS` serán documentados en este archivo.


## [Versión 1.0.0] - 2025-12-05

### Características principales
- Primera versión estable del servidor de aplicaciones RiverD LWAS
- Implementación completa de servidor de aplicaciones web multi-lenguaje
- Soporte para workers persistentes y efímeros
- Gestión automática de workers con reinicio en caso de fallos
- Soporte para protocolos HTTP/1.1 y HTTP/2
- Sistema de logging configurable y detallado
- Sistema de control de recursos con límites configurables
- Arquitectura modular con sistema de plugins
- Configuración flexible mediante archivo INI o parámetros de línea de comandos
- Compatibilidad con múltiples lenguajes de programación a través del protocolo de comunicación estándar
- Alta disponibilidad y tolerancia a fallos
- 
## [Versión 2.0.1-Beta] - 2025-12-05

### Correcciones importantes
- Implementación de manejo adecuado de la señal SIGPIPE para evitar caídas inesperadas del servidor
- El servidor ahora ignora la señal SIGPIPE cuando un worker cierra la conexión inesperadamente
- Mejora en la robustez del servidor bajo condiciones de alta carga concurrente
- El servidor ahora puede manejar adecuadamente situaciones donde workers mueren durante la comunicación

### Cambios importantes
- Actualización de `setup_signal_handlers()` en utils.c para ignorar SIGPIPE
- Prevención de cierre inesperado del servidor al escribir en sockets cerrados por workers
- Se mantiene la estabilidad del servidor principal incluso durante alta concurrencia

## [Versión 2.0.0-Beta] - 2025-11-08

### Características nuevas
- Implementación de sistema de autorestart de workers cuando mueren o terminan inesperadamente
- Función `check_and_recreate_dead_workers` para detectar y recrear workers muertos
- Función `create_new_worker` para crear nuevos workers con nuevos PID y socketpair
- Sistema de verificación activa de procesos workers usando `kill(pid, 0)` y `errno == ESRCH`
- Limpieza automática de procesos zombies con `waitpid(-1, &status, WNOHANG)`
- Monitoreo constante de workers cada segundo en el bucle principal usando timeout en accept()
- Verificación de existencia de procesos antes de intentar comunicación con workers
- Respuesta HTTP 503 Service Unavailable cuando no se puede comunicar con workers activos

### Cambios importantes
- Separación de la lógica de creación y reinicio de workers en funciones independientes
- Actualización de `monitor_workers` para usar la nueva lógica de verificación y recreación
- Mejora de la función `handle_connections` para verificar workers antes de seleccionarlos
- Implementación de timeout en `accept()` para permitir verificación regular de workers
- Reemplazo de `restart_worker` por `create_new_worker` para clarificar proceso de creación
- Actualización del manejo de errores de comunicación para activar recreación de workers
- El proceso principal ahora se mantiene activo incluso cuando todos los workers mueren
- Asociación correcta de nuevos socketpairs con nuevos PID de workers recreados

### Seguridad
- Implementación de protección adicional contra procesos zombies
- Validación adicional de estado de workers antes de cada comunicación

## [Versión 1.3.0-Beta] - 2025-09-25

### Características nuevas
- Implementación de buffer dinámico para respuestas de workers
- Soporte para manejo de solicitudes y respuestas bulk de gran tamaño
- Estructura `dynamic_buffer_t` para manejo de buffers de tamaño variable
- Funciones `receive_response_from_worker_dynamic` y `communicate_with_worker_dynamic`
- Soporte para protocolo HTTP chunked (Transfer-Encoding: chunked)
- Límites de seguridad para prevenir abusos (máximo 100MB por respuesta)
- Implementación de expansión automática de buffers según sea necesario

### Cambios importantes
- Actualización de `handle_connections` para usar buffers dinámicos en lugar de fijos
- Reemplazo del buffer estático de 8192 bytes por buffer dinámico en la comunicación con workers
- Mejora del sistema de comunicación para manejar respuestas de cualquier tamaño
- Adición de función auxiliar `strcasestr_custom` para búsquedas sin distinción de mayúsculas/minúsculas
- Implementación de detección de finalización de respuestas HTTP basada en Content-Length y headers

## [Versión 1.2.0-Beta] - 2025-08-12

### Características nuevas
- Soporte para manejo de protocolos HTTP/1.1 y HTTP/2 en la comunicación con workers
- Módulo de enrutamiento de protocolos (protocol_router.h/c) para identificar y adaptar protocolos
- Capacidad de detectar automáticamente la versión del protocolo HTTP en solicitudes entrantes
- Adaptación de solicitudes y respuestas según el protocolo original del cliente
- Logs detallados de debug e info para el flujo de procesamiento de protocolos

## [Versión 1.1.1-Beta] - 2025-06-30

### Características nuevas
- Separación de responsabilidades en capa de comunicación servidor-worker
- Módulo de comunicación independiente (communication_layer.h/c)
- Módulo de selección de workers independiente (worker_selector.h/c)
- Mensajes de log en modo debug para indicar carga de nuevas capas de responsabilidad
- Manejo de errores más robusto en comunicación con workers

### Cambios importantes
- Refactorización completa de handle_connections() para usar módulos independientes
- Mejora en la estructura de inclusión de archivos para soportar nueva arquitectura
- Separación clara de responsabilidades: comunicación, selección de workers y manejo de conexiones

## [Versión 1.1.0-Beta] - 2025-05-18

### Características nuevas
- Sistema de plugins modular para extensibilidad del servidor
- Interfaz estándar para plugins (plugin_interface.h)
- Sistema de gestión de plugins con carga, registro y descarga
- Primer plugin implementado: soporte para HTTP/2 (http2_plugin)
- Arquitectura basada en plugins para nuevas funcionalidades
- Sistema de configuración para versiones HTTP soportadas (sección [http] en server_config.ini)
- Soporte para múltiples versiones de HTTP (1.1, 2) configurables
- Módulo de selección de protocolo (protocol_selector.h/c) para implementar separación de responsabilidades
- Separación de responsabilidad de protocolo HTTP en módulo dedicado http_protocol
- Creación de módulos http_protocol.h y http_protocol.c
- Implementación de parser HTTP RFC 7230-7237 con estructuras de datos específicas
- Definición de tipos para métodos HTTP, versiones y estructuras de solicitud/responsas
- Implementada la flag `-c` para especificar archivo de configuración personalizado
- Añadida variable global `g_config_file_path` para almacenar la ruta del archivo de configuración
- Actualizada la función `print_usage()` para mostrar la nueva opción `-c`
- Implementada validación de seguridad para el archivo de configuración

### Cambios importantes
- Implementación de plugin_manager.h/c para gestión de plugins
- Integración del sistema de plugins con el servidor principal
- Preparación de la arquitectura para expansión futura mediante plugins
- Nuevo sistema de interfaces para comunicación entre servidor y plugins
- Adición de sección [http] al archivo server_config.ini
- Actualización de config.c para leer configuración de versiones HTTP
- Integración del selector de protocolo en el flujo principal del servidor
- Actualización del sistema de inicialización y limpieza para incluir protocolos
- Migración de funciones de validación y parsing HTTP desde utils.c a http_protocol.c
- Actualización del Makefile para incluir el nuevo módulo de protocolo
- Actualización de phpwkd.c para usar el nuevo módulo de procesamiento HTTP
- Actualización de tipos de datos para límites de protocolo usando size_t

### Seguridad
- Implementación de validación de solicitudes HTTP para prevenir inyección de código
- Agregada protección contra ataques de directory traversal (../, ..\)
- Validación de rutas de archivos en configuración e inputs
- Verificación de formato HTTP mínimo antes de procesamiento

## [Versión 1.0.0-Beta] - 2025-03-22

### Características nuevas
- Separación de responsabilidades: código modularizado en múltiples archivos
- Sistema de control de concurrencia y recursos con límites configurables
- Sistema de logging detallado con registro de IP cliente, ruta solicitada y headers
- Sistema de logging configurable a través de archivo server_config.ini
- Configuración de logging con sección [logging] (enabled, log_file, level)
- Implementación del número variable de workers mediante línea de comandos o archivo de configuración
- Soporte para configuración automática del número de workers según núcleos del sistema
- Nuevo parámetro num_workers en la línea de comandos
- Nuevo parámetro num_workers en el archivo server_config.ini

### Cambios importantes
- Refactorización completa de la estructura del servidor para soportar workers dinámicos
- Cambio de array fijo a puntero dinámico para almacenar workers
- Implementación de detección automática del número de núcleos del sistema

### Seguridad
- Implementación de validación de solicitudes HTTP para prevenir inyección de código
- Agregada protección contra ataques de directory traversal (../, ..\)
- Validación de rutas de archivos en configuración e inputs
- Verificación de formato HTTP mínimo antes de procesamiento

### Correcciones
- Corrección de buffer overflows potenciales en múltiples funciones:
  - `read_config_file`: Aumento del buffer de 512 a 4096 bytes y validación de longitudes
  - `main`: Reemplazo de `strncpy` por `memcpy` con verificación de longitud
  - `spawn_php_worker`: Reemplazo de `sprintf` por `snprintf` con verificación de rango
  - `handle_connections`: Validación de tamaño de buffers y terminación correcta de cadenas
- Arreglo del manejo de memoria dinámica para los workers
- Implementación completa de liberación de recursos al salir

## [Versión 0.1.0-Beta] - 2025-01-15

### Características
- Servidor maestro que gestiona workers PHP persistentes
- Manejo de solicitudes HTTP a través de workers PHP
- Configuración básica vía archivo INI
- Soporte para 3 workers fijos por defecto
