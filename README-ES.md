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
```

## Uso avanzado con Dummy Interpreter

Riverd LWAS incluye un sistema poderoso llamado `dummy_interpreter` que permite ejecutar workers binarios compilados desde diversos lenguajes de programación. Este sistema proporciona la máxima flexibilidad y rendimiento.

### Sistema Dummy Interpreter

El `dummy_interpreter` está ubicado en el directorio `dummy_interpreter/` y actúa como una capa de abstracción entre el servidor Riverd y los workers binarios. Permite al servidor ejecutar workers escritos en:
- C/C++ (binarios compilados)
- Pascal (ejecutables compilados con Free Pascal)
- Assembly (binarios compilados con NASM)
- Cualquier lenguaje que compile a binario nativo

#### Cómo funciona:
1. El dummy interpreter recibe como argumentos la ruta al binario y el descriptor de archivo del socket
2. Ejecuta el worker binario real usando `execv()`, pasando el descriptor de archivo del socket
3. El worker binario se comunica directamente con el cliente a través del socket proporcionado
4. Esto permite el máximo rendimiento ya que el worker se ejecuta como binario nativo

#### Ejemplo de configuración:
```ini
[workers]
binary_path = /home/bds/riverd-lwas/dummy_interpreter/dummy_interpreter
worker_path = /ruta/al/worker_compilado.bin
```

### Workers en Pascal (`pascal-worker/` directorio)

El directorio `pascal-worker/` contiene ejemplos e implementaciones de workers escritos en Pascal y compilados a binarios nativos usando el compilador Free Pascal (FPC).

#### Características:
- **Rendimiento Nativo**: Los workers en Pascal compilan a código máquina eficiente
- **Ejecución Efímera**: Los workers se ejecutan una vez por solicitud y terminan (perfecto para aplicaciones sin estado)
- **Eficiencia de Memoria**: Gestión directa de la memoria sin sobrecarga de interpretación
- **Integración Completa**: Funciona perfectamente con el sistema de manejo de solicitudes de Riverd

#### Archivos incluidos:
- `worker_pascal.pas`: Implementación principal del worker en Pascal
- `pascal_worker_config.ini`: Archivo de configuración para workers en Pascal
- `README.md`: Documentación sobre workers en Pascal

### Workers en C (`C/` directorio)

El directorio `C/` contiene workers en lenguaje C que demuestran implementaciones eficientes de bajo nivel.

#### Características:
- **Máximo Rendimiento**: Los workers en C ofrecen el rendimiento más alto posible
- **Bajo Uso de Recursos**: Mínimo overhead y uso de memoria
- **Acceso Directo al Sistema**: Acceso completo a llamadas al sistema y operaciones de bajo nivel
- **Implementación Robusta**: Estabilidad y eficiencia comprobadas

#### Archivos incluidos:
- `worker_en_c.c`: Implementación del worker en C
- `Makefile`: Sistema de construcción para workers en C
- `worker-c.ini`: Archivo de configuración para workers en C

### Workers en Pascal (`pascal/` directorio)

El directorio `pascal/` contiene ejemplos e implementaciones de workers escritos en Pascal y compilados a binarios nativos usando el compilador Free Pascal (FPC).

#### Características:
- **Rendimiento Nativo**: Los workers en Pascal compilan a código máquina eficiente
- **Ejecución Efímera**: Los workers se ejecutan una vez por solicitud y terminan (perfecto para aplicaciones sin estado)
- **Eficiencia de Memoria**: Gestión directa de la memoria sin sobrecarga de interpretación
- **Integración Completa**: Funciona perfectamente con el sistema de manejo de solicitudes de Riverd

#### Archivos incluidos:
- `worker_pascal.pas`: Implementación principal del worker en Pascal
- `pascal_worker_config.ini`: Archivo de configuración para workers en Pascal
- `README.md`: Documentación sobre workers en Pascal

## Beneficios de los Workers Binarios

Usar el sistema dummy interpreter con workers binarios (C, Pascal) proporciona:

- **Mayor Rendimiento**: Hasta 3x más rápido que lenguajes interpretados
- **Menor Uso de Memoria**: Sin overhead de entorno de ejecución del intérprete
- **Mejor Seguridad**: Superficie de ataque reducida comparado con lenguajes interpretados
- **Flexibilidad**: Soporte para cualquier lenguaje compilado que siga el protocolo de comunicación por socket
- **Eficiencia de Recursos**: Gestión directa de memoria y recursos
- **Control Completo**: Acceso total a los recursos y operaciones del sistema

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

## Frameworks Complementarios

Riverd LWAS puede utilizarse con frameworks especializados que facilitan la creación de workers:

### PyBlack Framework - Framework para Python

PyBlack es un framework para crear workers efímeros y persistentes en el servidor Riverd, con soporte completo para routing, middleware, y abstracciones avanzadas.

#### Características de PyBlack

- **Abstracciones completas**: Clases `Request` y `Response` con métodos útiles
- **Sistema de routing avanzado**: Soporte para rutas con parámetros y diferentes métodos HTTP
- **Middleware**: Sistema de middleware para procesamiento previo de solicitudes
- **Parámetros de ruta**: Soporte para rutas con parámetros tipados (por ejemplo, `{user_id:int}`)
- **Gestión de contenido**: Soporte para JSON, formularios y otros tipos de contenido
- **Manejo de errores robusto**: Sistema de manejo de errores integrado

#### Componentes de PyBlack (`pyblack/`)

- `advanced_core.py` - Clase principal WorkerFramework con soporte para modos efímero/persistente
- `request_response.py` - Clases Request y Response con abstracciones completas
- `router.py` - Sistema de routing avanzado con soporte para parámetros tipados
- `middleware.py` - Sistema de middleware para procesamiento previo de solicitudes
- `__init__.py` - Archivo de inicialización del paquete
- `howto/` - Documentación del uso del framework

### BlackCoffee Framework - Framework para PHP

BlackCoffee es un framework PHP de alto rendimiento diseñado específicamente para trabajar con Riverd LWAS. Este framework permite crear aplicaciones web de alto rendimiento aprovechando workers PHP persistentes.

#### Características del Framework

- **Enrutamiento flexible**: Soporta rutas con parámetros y restricciones
- **Middleware**: Sistema de middlewares para autenticación, logging, etc.
- **Controladores**: Estructura basada en controladores para organizar lógica de negocio
- **Gestión de solicitudes/responses**: API completa para manipular solicitudes HTTP y respuestas
- **Alto rendimiento**: Aprovecha workers persistentes del servidor C
- **Seguridad mejorada**: Validación y sanitización de entradas para prevenir inyección de cabeceras, XSS y otros ataques
- **Limpieza de estado**: Previene fugas de información entre solicitudes en workers persistentes

#### Estructura del Framework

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

## Ejemplos de Workers (`python/`)

En el directorio `python/` se encuentran diferentes ejemplos de workers que demuestran las capacidades del framework:

### Workers de Ejemplo (`python/`)

#### 1. Worker Efímero Avanzado
- **Archivo**: `advanced_ephemeral_worker.py`
- **Descripción**: Procesa una sola solicitud y termina
- **Configuración**: `advanced_ephemeral_config.ini`

#### 2. Worker Persistente Avanzado
- **Archivo**: `advanced_persistent_worker.py`
- **Descripción**: Mantiene el proceso activo y procesa múltiples solicitudes
- **Configuración**: `advanced_persistent_config.ini`

#### 3. Ejemplo de API REST
- **Archivo**: `rest_api_example.py`
- **Descripción**: Ejemplo completo de API REST con CRUD de usuarios y posts
- **Configuración**: `rest_api_config.ini`

#### 4. Servicios Persistentes
- **Archivo**: `persistent_services.py` (versión corregida con responsabilidades separadas)
- **Descripción**: API completa para productos, usuarios y pedidos
- **Configuración**: `persistent_services_fixed_config.ini`

## Ejemplos Avanzados (`python/webExample/`)

El directorio `python/webExample/` contiene ejemplos avanzados que demuestran arquitecturas complejas y buenas prácticas de desarrollo:

### Sitio Web en Modo Efímero con Separación de Responsabilidades

- **Descripción**: Aplicación web completa que consume servicios externos
- **Directorio**: `python/webExample/`
- **Componentes**:
  - **Controladores**: Lógica de coordinación de la solicitud/resuesta
  - **Servicios**: Lógica de negocio y manipulación de datos
  - **Utilidades**: Funciones de apoyo reutilizables
  - **Plantillas**: Lógica de presentación y vistas
  - **Worker Principal**: Enlace de componentes

### Servicios Persistentes con Arquitectura Separada

- **Descripción**: API REST completa con responsabilidades claramente separadas
- **Ubicación**: `python/webExample/persistent_service/`
- **Archivo de configuración**: `python/webExample/persistent_services_config.ini`
- **Componentes**:
  - **Modelos**: Estructura de datos y acceso a datos
  - **Controladores**: Lógica de coordinación entre capas HTTP y servicios
  - **Servicios**: Lógica de negocio y reglas de dominio
  - **Utilidades**: Componentes de apoyo reutilizables

### Sitio Web en Modo Efímero

- **Descripción**: Aplicación web completa que consume servicios externos
- **Ubicación**: `python/webExample/`
- **Archivo de configuración**: `python/webExample/web_example_config.ini`
- **Componentes**:
  - **Controladores**: Lógica de coordinación de la solicitud/resuesta
  - **Servicios**: Lógica de negocio y manipulación de datos
  - **Utilidades**: Funciones de apoyo reutilizables
  - **Plantillas**: Lógica de presentación y vistas
  - **Worker Principal**: Enlace de componentes

### Características de los Ejemplos Avanzados

- **Separación de responsabilidades**: Código bien estructurado y separado por responsabilidades
- **Reutilización**: Componentes reutilizables en diferentes partes
- **Facilidad de testing**: Cada componente puede ser probado individualmente
- **Escalabilidad**: Fácil añadir nuevas funcionalidades
- **Claridad**: Código más legible y estructurado
- **Integración**: Comunicación eficiente entre componentes mediante el backend

## Comunicación entre Aplicaciones de Diferentes Modos

Uno de los aspectos más importantes del framework es su capacidad para permitir la comunicación entre aplicaciones que operan en diferentes modos. El directorio `python/webExample/` demuestra esta característica clave:

- **Sitio web efímero** (`python/webExample/`): Aplicación web que opera en modo efímero
- **Servicios persistentes** (`python/webExample/persistent_service/`): API REST que opera en modo persistente
- **Puertos diferentes**: El sitio web efímero se ejecuta en el puerto 8084 mientras que los servicios persistentes se ejecutan en el puerto 8085
- **Comunicación interna**: El sitio web efímero consume servicios del servicio persistente a través de llamadas HTTP realizadas desde su backend
- **Arquitectura de microservicios**: Demuestra cómo diferentes componentes pueden comunicarse entre sí manteniendo sus propios modos de operación óptimos

Esta arquitectura permite:
- **Eficiencia**: Workers efímeros para aplicaciones de frontend que no necesitan persistencia
- **Rendimiento**: Workers persistentes para servicios que ofrecen datos o lógica de negocio
- **Escalabilidad**: Cada componente puede escalarse independientemente según sus necesidades
- **Flexibilidad**: Diferentes componentes pueden actualizarse o modificarse sin afectar a otros
- **Seguridad**: La comunicación ocurre en el backend, manteniendo URLs de servicios internos ocultas al cliente

### Archivos de Configuración

#### Configuraciones Específicas
- `advanced_ephemeral_config.ini` - Configuración para worker efímero
- `advanced_persistent_config.ini` - Configuración para worker persistente
- `rest_api_config.ini` - Configuración para ejemplo de API REST
- `persistent_services_config.ini` - Configuración para servicios persistentes con responsabilidades separadas

#### Configuración Genérica
- `pyblack_config.ini` - Archivo de ejemplo genérico que puede usarse como base

## Uso con Riverd

Para usar cualquiera de los workers con Riverd:

```bash
./riverd -c python/advanced_ephemeral_config.ini
# o
./riverd -c python/advanced_persistent_config.ini
# o
./riverd -c python/rest_api_config.ini
# o
./riverd -c python/webExample/persistent_services_config.ini
# o
./riverd -c python/webExample/web_example_config.ini
```

## Ejemplos de configuración y workers efímeros

En el directorio `ephemeral/**` se encuentran ejemplos de configuración y workers efímeros en Python y PHP:

- `ephemeral/`: Contiene archivos de configuración para workers efímeros
  - `ephemeral_config.ini`: Configuración de ejemplo para un worker efímero en PHP
  - `ephemeral_python_config.ini`: Configuración de ejemplo para un worker efímero en Python
- `ephemeral/worker/`: Contiene los archivos de worker efímeros
  - `ephemeral_worker.php`: Worker efímero de ejemplo en PHP
  - `ephemeral_python_worker.py`: Worker efímero de ejemplo en Python

Estos ejemplos muestran cómo implementar workers efímeros que se ejecutan una sola vez por solicitud y luego se cierran, lo cual es útil para aplicaciones que no necesitan persistencia y requieren un aislamiento total entre solicitudes.

## Control de Subida de Archivos

- **Límites configurables**: El sistema permite configurar límites para la subida de archivos desde el archivo INI
- **Sección de configuración**: Nueva sección `[file_limits]` para controlar la subida de archivos:
  - `max_file_size`: Tamaño máximo por archivo individual (configurable con sufijos MB/KB)
  - `max_files_per_request`: Número máximo de archivos por solicitud
  - `allowed_file_types`: Tipos de archivos permitidos (separados por comas)
  - `validate_mime_types`: Validar tipos MIME (1 para habilitar, 0 para deshabilitar)
- **Valores por defecto**: El sistema define valores seguros por defecto cuando no se especifican parámetros:
  - `max_file_size`: 10MB
  - `max_files_per_request`: 10 archivos
  - `allowed_file_types`: Todos los tipos permitidos
  - `validate_mime_types`: Deshabilitado
- **Prevención de cuelgues**: El servidor ahora valida ANTES de procesar el cuerpo de la solicitud multipart si excede los límites configurados
- **Respuesta adecuada**: Si una solicitud excede los límites, se responde inmediatamente con código `HTTP 413 Payload Too Large` o `HTTP 400 Bad Request`
- **Verificación de ruta**: El sistema verifica si la ruta objetivo existe antes de procesar el cuerpo de la solicitud

## Seguridad

- El sistema incluye validación de rutas seguras para prevenir directory traversal
- Se verifica la validez de las solicitudes HTTP antes de procesarlas
- Control de recursos para prevenir consumo excesivo
- **Protección contra DoS por subida de archivos**: Los límites configurables previenen ataques de denegación de servicio basados en subida de archivos grandes
- **Validación temprana**: Las solicitudes multipart se validan antes de procesar completamente su contenido
- **Sistema robusto**: El servidor no se cuelga al recibir archivos que exceden los límites configurados

## Autor

Benjamin Sanchez Cardenas
Email: bsanchezcardenas@gmail.com

## Licencia

Apache 2.0