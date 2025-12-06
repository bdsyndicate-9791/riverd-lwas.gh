# Riverd LWAS - Linux WEB Application Server

Riverd LWAS es un servidor de aplicaciones web multi-lenguaje con workers persistentes y efímeros, escrito en C. Permite manejar solicitudes HTTP de manera eficiente mediante un sistema de workers que pueden ejecutar diferentes lenguajes de programación.

![Riverd LWAS Arquitectura](LWAS/riverdLWAS2.png)

[![Licencia](https://img.shields.io/badge/Licencia-Apache%202.0-blue.svg)](https://opensource.org/licenses/Apache-2.0)
[![C](https://img.shields.io/badge/Hecho%20con-C-blue.svg)](https://en.wikipedia.org/wiki/C_(programming_language))
[![PHP](https://img.shields.io/badge/Hecho%20para-PHP-blue.svg)](https://www.php.net/)
[![Python](https://img.shields.io/badge/Hecho%20para-Python-blue.svg)](https://www.python.org/)

## Características principales

- **Soporte multi-lenguaje**: Puede ejecutar workers en cualquier lenguaje que implemente el protocolo de comunicación definido
- **Workers persistentes y efímeros**: El sistema puede gestionar ambos tipos de workers para diferentes escenarios de uso
- **Workers persistentes**: Los workers se mantienen en ejecución para procesar múltiples solicitudes, reduciendo el overhead de creación de procesos
- **Workers efímeros**: Workers que se ejecutan por una sola solicitud y luego se cierran, útil para aplicaciones que no necesitan persistencia
- **Gestión automática de workers**: El servidor monitorea y recrea workers si fallan o se cierran inesperadamente
- **Soporte para HTTP/1.1 y HTTP/2**: Puede manejar solicitudes de diferentes versiones del protocolo HTTP
- **Sistema de logging configurable**: Permite registrar eventos, errores y solicitudes en diferentes niveles
- **Configuración flexible**: Se puede configurar mediante archivo INI o parámetros de línea de comandos
- **Límites de recursos**: Control de conexiones simultáneas y por IP, timeouts configurables

## Arquitectura

El sistema está compuesto por:

- **Servidor maestro (riverd.c)**: Coordina la creación de workers, acepta conexiones de clientes y distribuye las solicitudes entre los workers disponibles
- **Workers**: Procesos secundarios que ejecutan la lógica de la aplicación y procesan las solicitudes HTTP
- **Capa de comunicación**: Gestiona la comunicación entre el servidor maestro y los workers mediante socketpairs
- **Sistema de protocolos**: Maneja el enrutamiento y adaptación de solicitudes/responses HTTP
- **Sistema de logging**: Registra eventos del sistema
- **Sistema de control de recursos**: Gestiona límites de conexión y otros recursos

## Instalación y compilación

Para compilar Riverd LWAS:

```bash
make
```

O usando el script de compilación:

```bash
./build.sh
```

## Uso

### Opciones de ejecución

El servidor puede iniciarse con diferentes configuraciones:

```bash
./riverd [-c config_file] [puerto] [ruta_worker] [num_workers]
```

Donde:
- `-c config_file`: Ruta al archivo de configuración (por defecto: server_config.ini)
- `puerto`: Puerto para escuchar (por defecto: 8080)
- `ruta_worker`: Ruta al script del worker (por defecto: simple_php_worker.php)
- `num_workers`: Número de workers a usar ('auto' para núcleos del sistema, por defecto: auto)

### Ejemplos de uso

```bash
# Puerto 8080, worker por defecto, workers automáticos
./riverd

# Puerto 8080, worker por defecto, workers automáticos, con config personalizado
./riverd -c my_config.ini

# Puerto 9000, worker por defecto, workers automáticos
./riverd 9000

# Puerto 9000, worker personalizado, workers automáticos
./riverd 9000 my_app_worker.php

# Puerto 9000, worker personalizado, 8 workers
./riverd 9000 my_app_worker.php 8

# Puerto 9000, worker personalizado, workers según núcleos
./riverd 9000 my_app_worker.php auto

# Puerto 9000, worker personalizado, 8 workers, con config personalizado
./riverd -c my_config.ini 9000 my_app_worker.php 8
```

## Configuración

El sistema puede configurarse mediante un archivo INI con las siguientes secciones:

### Sección [server]
- `port`: Puerto en el que escuchará el servidor

### Sección [workers]
- `num_workers`: Número de workers a crear (0 para usar número de núcleos del sistema)
- `binary_path`: Ruta al binario del lenguaje (por ejemplo, `/usr/bin/php`)
- `worker_path`: Ruta al archivo del worker (por ejemplo, `simple_php_worker.php`)
- `binary_flags`: Flags adicionales para el binario del lenguaje

### Sección [logging]
- `enabled`: 1 para habilitar logging, 0 para deshabilitar
- `log_file`: Ruta al archivo de log (por defecto: `/tmp/phpwkd.log`)
- `level`: Nivel de logging (debug, info, warn, error)

### Sección [limits]
- `max_connections`: Número máximo de conexiones simultáneas (0 para ilimitado)
- `client_timeout`: Timeout en segundos para conexiones de clientes (por defecto: 30)
- `connections_per_ip`: Máximo número de conexiones por IP (0 para ilimitado)

### Sección [http]
- `supported_versions`: Versiones HTTP soportadas (por ejemplo, "1.1,2.0")
- `keep_alive`: 1 para habilitar keep-alive, 0 para deshabilitar
- `max_requests_per_connection`: Número máximo de solicitudes por conexión keep-alive

## Protocolo de comunicación

El servidor comunica con los workers usando socketpairs de Unix. Los workers deben implementar el protocolo de comunicación para recibir solicitudes HTTP y devolver respuestas HTTP válidas.

## Ejemplos de configuración y workers efímeros

En el directorio `ephemeral/**` se encuentran ejemplos de configuración y workers efímeros en Python y PHP:

- `ephemeral/`: Contiene archivos de configuración para workers efímeros
  - `ephemeral_config.ini`: Configuración de ejemplo para un worker efímero en PHP
  - `ephemeral_python_config.ini`: Configuración de ejemplo para un worker efímero en Python
- `ephemeral/worker/`: Contiene los archivos de worker efímeros
  - `ephemeral_worker.php`: Worker efímero de ejemplo en PHP
  - `ephemeral_python_worker.py`: Worker efímero de ejemplo en Python

Estos ejemplos muestran cómo implementar workers efímeros que se ejecutan una sola vez por solicitud y luego se cierran, lo cual es útil para aplicaciones que no necesitan persistencia y requieren un aislamiento total entre solicitudes.

## Framework BlackCoffee para Riverd LWAS

El directorio `framework/**` contiene el framework BlackCoffee, un framework PHP de alto rendimiento diseñado específicamente para trabajar con Riverd LWAS. Este framework permite crear aplicaciones web de alto rendimiento aprovechando workers PHP persistentes.

### Características del Framework

- **Enrutamiento flexible**: Soporta rutas con parámetros y restricciones
- **Middleware**: Sistema de middlewares para autenticación, logging, etc.
- **Controladores**: Estructura basada en controladores para organizar lógica de negocio
- **Gestión de solicitudes/responses**: API completa para manipular solicitudes HTTP y respuestas
- **Alto rendimiento**: Aprovecha workers persistentes del servidor C
- **Seguridad mejorada**: Validación y sanitización de entradas para prevenir inyección de cabeceras, XSS y otros ataques
- **Limpieza de estado**: Previene fugas de información entre solicitudes en workers persistentes

### Estructura del Framework

- `framework/Core/`: Contiene las clases principales del framework
  - `Server.php`: Clase principal del servidor
  - `Controller.php`: Clase base para controladores
- `framework/Http/`: Clases para manejo de solicitudes y respuestas HTTP
  - `HttpRequest.php`: Clase para manejar solicitudes HTTP
  - `HttpResponse.php`: Clase para manejar respuestas HTTP
- `framework/Routing/`: Sistema de enrutamiento
  - `Router.php`: Sistema de enrutamiento con soporte para rutas con parámetros
- `framework/Middleware/`: Componentes de middleware
  - `Middleware.php`: Clase base para middlewares
  - `AuthMiddleware.php`: Ejemplo de middleware de autenticación
- `framework/docs/`: Documentación detallada del framework
  - `Routing.md`: Documentación del módulo de enrutamiento
  - `HttpRequest_HttpResponse.md`: Documentación de solicitudes y respuestas
- `framework/`: Archivos principales
  - `PHPPWKF.php`: Archivo principal del framework (renombrado como BlackCoffee)
  - `composer.json`: Configuración para el manejo de dependencias
  - `CHANGELOG.md`: Registro de cambios y evolución del framework

El framework BlackCoffee es ideal para crear aplicaciones PHP de alto rendimiento que se integren con Riverd LWAS, permitiendo aprovechar al máximo la arquitectura de workers persistentes y efímeros del servidor.

## Seguridad

- El sistema incluye validación de rutas seguras para prevenir directory traversal
- Se verifica la validez de las solicitudes HTTP antes de procesarlas
- Control de recursos para prevenir consumo excesivo

## Autor

Benjamin Sanchez Cardenas  
Email: bsanchezcardenas@gmail.com

## Licencia

Apache 2.0