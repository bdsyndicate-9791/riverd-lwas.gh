# CHANGELOG - Riverd LWAS

Todos los cambios notables en el proyecto `Riverd LWAS` serán documentados en este archivo.

## [Versión 1.0.5] - 2025-12-11

### Added
- **Implementación completa del Plugin Multipart**: Se ha implementado un plugin completo para procesamiento de solicitudes multipart/form-data
  - Nuevo archivo `multipart_plugin.h` con definición de interfaz del plugin
  - Nuevo archivo `multipart_plugin.c` con implementación completa del procesamiento multipart
  - Sistema de detección automática de solicitudes multipart
  - Funcionalidad para parseo y extracción de archivos adjuntos
  - Almacenamiento seguro de archivos en directorio temporal con nombres únicos
  - Sistema de inyección de headers X-File-Upload-{n} con información de archivos subidos
  - Integración completa con el sistema de plugins de RiverD
  - Registro de archivos temporales con TTL (Time To Live)
  - Sistema de limpieza automática de archivos temporales expirados
  - Configuración completa mediante archivo INI con parámetros como temp_dir, max_file_size, etc.
  - Opción para preservar o eliminar archivos temporales tras su procesamiento
  - Sistema de logging detallado para seguimiento del procesamiento multipart
  - Validación de seguridad incluyendo verificación de rutas seguras y límites de tamaño

### Changed
- **Arquitectura de plugins actualizada**: Se ha actualizado el sistema principal para soportar plugins con diferentes niveles de prioridad
  - El plugin multipart se registra con alta prioridad para procesar solicitudes antes que otros plugins
  - Actualización de `riverd.c` para integrar correctamente el plugin multipart en el flujo de solicitudes
  - Modificación del flujo de manejo de conexiones para permitir procesamiento previo de solicitudes por plugins
  - Actualización del archivo `Makefile` para incluir los nuevos módulos multipart
  - Mejoras en la arquitectura para permitir inyección de headers por plugins

### Fixed
- **Corrección de recepción completa de solicitudes multipart**: Se ha corregido el problema de recepción incompleta de cuerpos multipart
  - Actualización del bucle de recepción en `client_connection_handler.c` para recibir completamente solicitudes con Content-Length
  - Ajuste de la lógica de recepción para continuar hasta recibir todos los bytes especificados en Content-Length
  - Corrección del problema donde las solicitudes multipart con cuerpo grande se truncaban prematuramente
  - Asegurar que los workers reciben solicitudes completas con información de archivos subidos
  - Solución definitiva al problema de headers X-File-Upload que no llegaban correctamente al worker
  - Corrección del problema de inserción de headers en la posición incorrecta (antes/después de `\r\n\r\n`)
- **Corrección de bucle infinito durante escaneos de nmap**: Se ha resuelto el problema donde el servidor entraba en bucle durante escaneos de red
  - Sustitución de `continue` por `break` en el bucle de recepción de datos cuando ocurre un error
  - Implementación de control de errores consecutivos para evitar consumo excesivo de CPU
  - Agregada verificación adicional del estado del socket del worker antes de la comunicación
  - Ajuste del tiempo de pausa durante detección de escaneo de 100ms a 500ms
  - Implementación de timeouts variables según el estado de detección de escaneo
  - Asegurada validación del socket del worker en ambos caminos de manejo de conexiones (`riverd.c` y `client_connection_handler.c`)
  - Implementación de control de estado de workers para garantizar comunicación solo con workers válidamente creados
  - Corrección del problema donde el servidor se colgaba y no volvía a recrear workers para conexiones válidas

### Security
- Implementación de validación de rutas seguras para directorios de uploads
- Prevención de ataques de directory traversal en el manejo de archivos temporales
- Validación de tamaño de archivos y solicitudes multipart
- Uso de nombres de archivo temporales seguros y únicos
- Control de permisos de archivos y directorios temporales
- Mejora en la protección contra ataques de escaneo de red que causaban bucles infinitos

### Technical Improvements
- **Auditoría completa del flujo de comunicación**: Se ha realizado una auditoría completa del flujo desde `main()` hasta que el worker retorna respuesta
  - Confirmación de que `request_to_send` contiene correctamente los headers X-File-Upload-{n} cuando hay archivos subidos
  - Garantía de que los headers se insertan en la sección de headers, no en el cuerpo multipart
  - Verificación de que el plugin procesa correctamente la solicitud y devuelve la versión modificada
  - Verificación de que el socket de comunicación con el worker opera correctamente
  - Confirmación de que el directorio temporal se crea con permisos adecuados (rwx para owner, rx para group y otros)
  - Implementación de sistema de logging detallado para seguimiento del procesamiento
- **Mejoras en la gestión de workers**: Se ha mejorado el sistema de validación de workers activos
  - Implementación de verificación adicional del socket del worker antes de la comunicación
  - Validación de que los workers estén en estado funcional antes de enviar solicitudes
  - Asegurado que solo se comuniquen con workers válidamente creados y funcionales

## [Versión without-multipart.1.0.4] - 2025-12-09

### Removed
- **Eliminación completa de la funcionalidad multipart/form-data**: Se ha removido por completo la implementación de procesamiento multipart/form-data
  - Eliminación de los archivos `multipart.h` y `multipart.c`
  - Remoción de todas las variables globales relacionadas: `g_max_file_size`, `g_max_files_per_request`, `g_allowed_file_types`, `g_validate_mime_types`
  - Eliminación de todas las funciones de validación y parseo multipart
  - Remoción de la sección `[file_limits]` del sistema de configuración
  - Actualización del `Makefile` para excluir los módulos de multipart
  - Eliminación de todas las referencias a multipart en los archivos de documentación (READMEs, CHANGELOG, etc.)

### Changed
- **Reestructuración de la arquitectura para futura implementación de nueva funcionalidad de subida de archivos**:
  - La eliminación se realizó para preparar el terreno para una nueva arquitectura de subida de archivos de forma completamente reescrita
  - La nueva arquitectura se implementará con un enfoque más seguro, eficiente y modular
  - Se mantienen los límites generales de tamaño de solicitud (`g_max_request_size`) como medida de protección básica
  - Se han actualizado todos los módulos afectados para no depender de la funcionalidad eliminada

### Motivación
- La funcionalidad multipart original fue removida para permitir una reimplemetación completa de la subida de archivos con una arquitectura más moderna, segura y eficiente
- Se prepara el terreno para implementar una nueva solución con mejores prácticas de seguridad y rendimiento

## [Versión 1.0.4] - 2025-12-09

### Added
- Nuevos módulos `response_handler` y `client_connection_handler` para modularizar la lógica de manejo de conexiones
  - Funciones para crear respuestas de error según el protocolo HTTP
  - Lógica para enviar respuestas al cliente usando la implementación correcta según el protocolo
  - Estructura modular preparada para inyección de plugins de protocolo

### Changed
- Eliminación del hardcodeo de protocolo HTTP/1.1
  - Reemplazo de mensajes de error hardcodeados por funciones genéricas
  - Implementación de lógica para enviar respuestas según el protocolo detectado
  - Modularización completa de la función `handle_connections` en funciones especializadas
- Actualización del Makefile para incluir nuevos módulos
- Reorganización de la lógica de manejo de solicitudes para preparar soporte a múltiples protocolos HTTP
- Mejoras en la arquitectura para permitir futura extensibilidad con plugins de protocolo

## [Versión 1.0.3] - 2025-12-08

### Added
- Nuevo módulo `worker_manager` para la gestión de workers persistentes
  - Funciones para creación, destrucción, recreación y monitoreo de workers
  - Definición de estructuras `worker_info_t` y `worker_pool_t`
- Nuevas estructuras de datos centralizadas en `types.h` para gestión de workers

### Changed
- Modularización del sistema de gestión de workers
  - Separación de responsabilidades entre creación/recreación de workers y comunicación
  - Actualización de `app_server_t` para usar `worker_pool_t` en lugar de estructura antigua
  - Refactorización de funciones `init_workers`, `create_new_worker`, `check_and_recreate_dead_workers`
  - Actualización de la lógica de selección de workers para usar nuevo tipo de datos
- Actualización del Makefile para incluir nuevos módulos
- Mejoras en la gestión de memoria y recursos

### Documentation
- Archivo `diagramas/Comunicacion_Workers_Flujo.txt` (renombrado de `Diarama.txt`) que contiene diagrama de flujo ASCII detallando el camino de comunicación con workers usando SOCKETPAIR
  - Incluye referencias específicas a archivos y líneas de código
  - Muestra el flujo desde recepción de solicitud hasta ejecución de `send_request_to_worker()` y `receive_response_from_worker_dynamic()`
  - Representa la arquitectura actual del sistema
- Archivo `diagramas/Spawn_Worker_Proceso.txt` (renombrado de `Diarama_SWP.txt`) que detalla el proceso de creación y ejecución de workers persistentes
  - Muestra el flujo completo desde `main()` hasta `execv()` donde se ejecuta el archivo del worker
  - Incluye detalles de archivos, funciones y números de línea específicos
  - Documenta cómo se pasan el archivo del worker y el socket como argumentos al proceso
- Archivo `diagramas/Communication_Protocol_Flow_Comparison.txt` que muestra el flujo completo de comunicación comparando SOCKETPAIR y FASTCGI
  - Diagrama que detalla la bifurcación entre protocolos de comunicación
  - Muestra las diferencias arquitectónicas entre SOCKETPAIR y FASTCGI
  - Propuesta en estudio para implementación de protocolo dual configurable
- Archivo `diagramas/KCGLIB_Integration_Flow.txt` que detalla la integración del protocolo CGI con kcgi
  - Muestra cómo se podría implementar CGI como alternativa configurable
  - Representa una propuesta en estudio para soporte de protocolo CGI
- Archivo `diagramas/KCGLIB_Source_Code_Integration_Flow.txt` que detalla la integración del código fuente de kcgi
  - Presenta cómo integrar directamente el código de kcgi en RiverD
  - Propuesta en estudio para implementación más profunda de protocolos CGI/FastCGI
- Archivo `diagramas/FASTCGI_KCGLIB_Implementation_Flow.txt` que detalla la implementación específica de FastCGI con kcgi
  - Muestra la arquitectura para implementar FastCGI usando la funcionalidad de kcgi
  - Representa una propuesta en estudio para workers persistentes con FastCGI

### Fixed
- Eliminación de duplicación de código en la gestión de workers
- Resolución de problemas de dependencias circulares
- Mejora de la estabilidad del sistema de gestión de workers

### Removed
- Funciones duplicadas de gestión de workers en `riverd.c`
- Dependencia redundante de tipos antiguos en módulos de selección

## [Versión 1.0.2] - 2025-12-07

Feature: Introducción del dummy_interpreter



Prioridad: Alta

Complejidad: Media

Cambios realizados:



Implementación del dummy_interpreter

Creación de dummy_interpreter.c como componente para ejecutar workers binarios arbitrarios
Soporte para workers escritos en lenguajes compilados a binario (ASM, C, C++, Pascal, Rust, etc.)
Implementación de capa de abstracción entre RiverD y workers binarios



Funcionalidad del dummy_interpreter

Recepción de path al binario real y file descriptor del socket como argumentos
Uso de execv() para reemplazar su proceso con el worker binario real
Transmisión del file descriptor del socket como argumento al worker real
Permitir comunicación directa entre worker binario y cliente a través del socket



Beneficios del dummy_interpreter

Flexibilidad para usar lenguajes compilados directamente como workers
Mayor rendimiento de workers binarios en comparación con interpretados
Aislamiento de la ejecución del worker manteniendo control en RiverD
Portabilidad con cualquier binario que se comporte como worker válido



Integración con RiverD

Configuración con binary_path = /ruta/a/dummy_interpreter

Configuración con worker_path = /ruta/a/worker_compilado.bin

RiverD pasa file descriptor del socket como argumento al dummy interpreter



Archivos relacionados:



dummy_interpreter/dummy_interpreter.c: Implementación del dummy interpreter

dummy_interpreter/Makefile: Sistema de compilación para dummy interpreter

dummy_interpreter/README.md: Documentación del dummy interpreter

dummy_interpreter/dummy_interpreter: Binario compilado del dummy interpreter

Resultados:


Soporte para workers binarios arbitrarios en lenguajes compilados
Mayor versatilidad del servidor para ejecutar workers en múltiples lenguajes
Rendimiento mejorado para workers que requieren ejecución nativa
Mantenimiento de la arquitectura de comunicación estándar con RiverD

## [Versión 1.0.1] - 2025-12-06

### Optimización 1: Validación y Seguridad de Solicitudes
- **Prioridad:** Alta
- **Complejidad:** Baja

#### Cambios realizados:

1. **Verificación de tamaño en recv() en la función handle_connections**
   - Implementado un sistema de recepción incremental de datos en lugar de una sola llamada a recv()
   - Agregado control de tamaño total de la solicitud para no exceder el límite configurado
   - Verificación continua del tamaño acumulado durante la recepción de datos

2. **Límites configurables para el tamaño de solicitudes**
   - Uso de la variable global `g_max_request_size` para controlar el tamaño máximo de solicitud
   - Establecido un límite por defecto de 1MB (heredado del código existente)
   - Verificación para asegurar que el tamaño no exceda el buffer disponible
   - Límites configurables basados en la variable `g_max_request_size` del archivo http_protocol.h

3. **Validación de Content-Length antes de leer el cuerpo**
   - Implementada la detección del encabezado `Content-Length` en los headers HTTP
   - Agregada validación para asegurar que el valor de `Content-Length` no exceda el límite configurado
   - Añadida comprobación de consistencia entre el tamaño declarado y el tamaño real recibido
   - Parseo del valor de Content-Length para comparación con límites configurados
   - Validación del tamaño total (headers + cuerpo) contra el límite configurado

4. **Respuesta adecuada a solicitudes grandes**
   - En lugar de procesar solicitudes que exceden el límite, ahora se responde con `HTTP 413 Payload Too Large`
   - Implementación de cierre seguro de conexión liberando recursos adecuadamente
   - Envío de respuesta HTTP estándar para notificar al cliente del error

5. **Mejora de seguridad**
   - Prevención de ataques de denegación de servicio basados en solicitudes de gran tamaño
   - Implementación de límites estrictos para prevenir desbordamientos de buffer
   - Protección contra ataques de tipo "Slowloris" al controlar el tamaño de las solicitudes entrantes

#### Archivos modificados:
- `riverd.c`: Función `handle_connections` modificada para incluir todas las validaciones de tamaño y seguridad
- `communication_layer.h`: Se agregó prototipo para la función wrapper pública `strcasestr_public`
- `communication_layer.c`: Se implementó la función wrapper `strcasestr_public` que reutiliza la función existente `strcasestr_custom`

#### Resultados:
- Mejor protección contra ataques de denegación de servicio por solicitudes grandes
- Incremento en la seguridad y estabilidad del servidor
- Cumplimiento del objetivo de establecer límites estrictos en el tamaño máximo de solicitudes HTTP
- Reutilización de código existente mediante función wrapper para evitar duplicación
- Resolución de warnings relacionados con comparaciones entre tipos con diferente signo

### Optimización 2: Gestión de Recursos y Memoria
- **Prioridad:** Alta
- **Complejidad:** Baja

#### Cambios realizados:

1. **Validación de tamaño antes de copiar datos en logging**
   - Implementada verificación del tamaño de respuesta antes de la asignación de memoria
   - Limitación del tamaño copiado al valor máximo configurado a través de `g_max_request_size`
   - Uso seguro de `strncpy` con tamaño controlado para prevenir buffer overflows

2. **Prevenir desbordamientos de buffer**
   - Asegurar que el tamaño copiado no exceda el tamaño del buffer destino
   - Verificación explícita de límites configurados para protección adicional

#### Archivos modificados:
- `riverd.c`: Sección de logging de respuesta en la función `handle_connections` modificada para incluir validaciones de tamaño y copia segura

#### Resultados:
- Prevención de posibles buffer overflows en la sección de logging
- Mejora en la seguridad y estabilidad del servidor
- Cumplimiento del objetivo de validar los tamaños antes de copiar datos
- Implementación segura de operaciones de copia de cadenas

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
