# Manual de Uso de PyBlack Framework

## Índice

1. [Introducción](#introducción)
2. [Instalación](#instalación)
3. [Conceptos Básicos](#conceptos-básicos)
4. [Creación de Workers Efímeros](#creación-de-workers-efímeros)
5. [Creación de Workers Persistentes](#creación-de-workers-persistentes)
6. [Sistema de Routing](#sistema-de-routing)
7. [Middleware](#middleware)
8. [Manejo de Solicitudes y Respuestas](#manejo-de-solicitudes-y-respuestas)
9. [Configuración con RiverD](#configuración-con-riverd)
10. [Mejores Prácticas](#mejores-prácticas)

## Introducción

PyBlack es un framework para crear workers efímeros y persistentes en el servidor RiverD, con soporte completo para routing, middleware, y abstracciones avanzadas.

### Características principales

- Abstracciones completas: Clases `Request` y `Response` con métodos útiles
- Sistema de routing avanzado: Soporte para rutas con parámetros y diferentes métodos HTTP
- Middleware: Sistema de middleware para procesamiento previo de solicitudes
- Parámetros de ruta: Soporte para rutas con parámetros tipados (por ejemplo, `{user_id:int}`)
- Gestión de contenido: Soporte para JSON, formularios y otros tipos de contenido
- Manejo de errores robusto: Sistema de manejo de errores integrado

## Instalación

PyBlack no requiere instalación externa, sino que se importa directamente en tu proyecto:

```python
import sys
sys.path.append('/ruta/a/pyblack')

from pyblack.advanced_core import WorkerFramework
from pyblack.request_response import Response
from pyblack.router import get, post
from pyblack.middleware import logging_middleware
```

## Conceptos Básicos

### Modos de Operación

PyBlack soporta dos modos de operación:

- **Efímero**: El worker procesa una sola solicitud y luego termina su ejecución
- **Persistente**: El worker mantiene su proceso activo y puede procesar múltiples solicitudes

### Componentes Principales

1. **WorkerFramework**: Clase principal que gestiona el ciclo de vida del worker
2. **Request**: Representa la solicitud HTTP entrante
3. **Response**: Representa la respuesta HTTP saliente
4. **Router**: Sistema de enrutamiento para mapear URLs a handlers
5. **Middleware**: Sistema para procesamiento previo de solicitudes

## Creación de Workers Efímeros

Los workers efímeros procesan una única solicitud y terminan su ejecución. Son ideales para tareas simples o que no requieren mantener estado entre solicitudes.

### Ejemplo básico

```python
import sys
import os
import time

# Añadir el directorio pyblack al path para importar módulos
sys.path.append('/home/bds/ophelia-software/riverd-lwas/pyblack')

from advanced_core import WorkerFramework
from request_response import Response
from router import get, post

@get("/api/status")
def status_handler(request):
    """Endpoint para verificar el estado del servicio"""
    return Response().json({
        "status": "ok",
        "timestamp": time.time(),
        "mode": "ephemeral",
        "message": "Hola desde worker efímero!"
    })

@get("/api/user/{user_id:int}")
def user_handler(request):
    """Endpoint para obtener información de un usuario por ID"""
    user_id = request.route_params.get('user_id')
    return Response().json({
        "user_id": int(user_id),
        "name": f"Usuario {user_id}",
        "type": "ephemeral"
    })

@post("/api/data")
def data_handler(request):
    """Endpoint para recibir datos"""
    json_data = request.get_body_json()
    return Response().json({
        "received_data": json_data,
        "method": "POST",
        "path": "/api/data",
        "processed_by": "ephemeral_worker"
    })

def main():
    # Obtener descriptor de socket del argumento (proporcionado por RiverD)
    if len(sys.argv) > 1:
        try:
            socket_fd = int(sys.argv[1])
        except ValueError:
            print("Error: El argumento debe ser un número de descriptor de socket")
            sys.exit(1)
    else:
        # Para pruebas locales, socket_fd será None
        socket_fd = None

    # Crear instancia del framework en modo efímero
    worker = WorkerFramework(mode='ephemeral', socket_fd=socket_fd)

    # Opcional: Añadir middlewares
    # worker.add_middleware(mi_middleware)

    # Ejecutar el worker
    worker.run()

if __name__ == '__main__':
    main()
```

### Características de los Workers Efímeros

- Procesan una sola solicitud y terminan
- Ideal para operaciones simples y autónomas
- Menos sobrecarga de recursos
- Mayor aislamiento entre solicitudes

## Creación de Workers Persistentes

Los workers persistentes mantienen su proceso activo y pueden procesar múltiples solicitudes, lo que es más eficiente para aplicaciones con alta carga.

### Ejemplo básico

```python
import sys
import os
import time

# Añadir el directorio pyblack al path para importar módulos
sys.path.append('/home/bds/ophelia-software/riverd-lwas/pyblack')

from advanced_core import WorkerFramework
from request_response import Response
from router import get, post, put, delete

# Datos persistentes (solo como ejemplo - en producción usar base de datos)
data_store = {
    "users": [
        {"id": 1, "name": "Alice", "email": "alice@example.com"},
        {"id": 2, "name": "Bob", "email": "bob@example.com"}
    ]
}

@get("/api/status")
def status_handler(request):
    """Endpoint para verificar el estado del servicio"""
    return Response().json({
        "status": "ok",
        "timestamp": time.time(),
        "mode": "persistent",
        "message": "Hola desde worker persistente!",
        "uptime": time.time()
    })

@get("/api/users")
def get_users(request):
    """Obtener todos los usuarios"""
    return Response().json(data_store["users"])

@get("/api/user/{user_id:int}")
def get_user(request):
    """Obtener un usuario por ID"""
    user_id = int(request.route_params.get('user_id'))
    
    user = next((u for u in data_store["users"] if u["id"] == user_id), None)
    if user:
        return Response().json(user)
    else:
        return Response().text("Usuario no encontrado", 404)

@post("/api/user")
def create_user(request):
    """Crear un nuevo usuario"""
    json_data = request.get_body_json()
    
    if not json_data or "name" not in json_data or "email" not in json_data:
        return Response().text("Nombre y email son requeridos", 400)
    
    # Generar nuevo ID
    new_id = max([u["id"] for u in data_store["users"]], default=0) + 1
    
    new_user = {
        "id": new_id,
        "name": json_data["name"],
        "email": json_data["email"]
    }
    
    data_store["users"].append(new_user)
    
    return Response().json(new_user, 201)

def main():
    # Obtener descriptor de socket del argumento (proporcionado por RiverD)
    if len(sys.argv) > 1:
        try:
            socket_fd = int(sys.argv[1])
        except ValueError:
            print("Error: El argumento debe ser un número de descriptor de socket")
            sys.exit(1)
    else:
        # Para pruebas locales, socket_fd será None
        socket_fd = None

    # Crear instancia del framework en modo persistente
    worker = WorkerFramework(mode='persistent', socket_fd=socket_fd)

    # Opcional: Añadir middlewares
    # worker.add_middleware(mi_middleware)

    # Ejecutar el worker
    worker.run()

if __name__ == '__main__':
    main()
```

### Características de los Workers Persistentes

- Procesan múltiples solicitudes durante su ciclo de vida
- Mayor eficiencia para aplicaciones con alta concurrencia
- Pueden mantener estado entre solicitudes (cuidado con la consistencia)
- Requieren manejo adecuado de recursos para evitar fugas

## Sistema de Routing

PyBlack proporciona un sistema de routing avanzado con soporte para parámetros tipados.

### Rutas Básicas

```python
from pyblack.router import get, post, put, delete

@get("/api/hello")
def hello_handler(request):
    return Response().text("Hola Mundo!")

@post("/api/data")
def data_handler(request):
    return Response().json({"message": "Datos recibidos"})
```

### Rutas con Parámetros Tipados

```python
# Parámetro entero
@get("/api/user/{user_id:int}")
def get_user_by_id(request):
    user_id = int(request.route_params.get('user_id'))
    # user_id es garantizado como entero
    return Response().json({"id": user_id, "name": f"Usuario {user_id}"})

# Parámetro string
@get("/api/profile/{username:string}")
def get_profile_by_name(request):
    username = request.route_params.get('username')
    return Response().json({"username": username, "type": "profile"})

# Parámetro UUID (si se implementa)
@get("/api/resource/{resource_id:uuid}")
def get_resource(request):
    resource_id = request.route_params.get('resource_id')
    return Response().json({"id": resource_id})
```

### Métodos HTTP Soportados

PyBlack soporta los principales métodos HTTP:

- `@get(path)`: Para obtener recursos
- `@post(path)`: Para crear recursos
- `@put(path)`: Para actualizar recursos
- `@delete(path)`: Para eliminar recursos
- `@patch(path)`: Para actualizaciones parciales

## Middleware

Los middlewares permiten procesar solicitudes antes de que lleguen a los handlers y respuestas después de ser generadas por los handlers.

### Crear Middleware Personalizado

```python
from pyblack.request_response import Request, Response

def auth_middleware(request):
    """Middleware de autenticación"""
    auth_header = request.get_header("authorization")
    
    # En un caso real, aquí se verificarían tokens, etc.
    # Si se debe interrumpir la cadena, retornar Response
    # Si se continúa, retornar None
    
    if not auth_header and request.path.startswith('/api/secure'):
        return Response().text("No autorizado", 401)
    
    # Continuar con la cadena
    return None

def logging_middleware(request):
    """Middleware de logging"""
    import time
    print(f"[{time.strftime('%Y-%m-%d %H:%M:%S')}] {request.method} {request.path}")
    # Continuar con la cadena
    return None

def timing_middleware(request):
    """Middleware para medir tiempos"""
    import time
    request.start_time = time.time()
    # Continuar con la cadena
    return None

# Uso de middlewares
worker.add_middleware(auth_middleware)
worker.add_middleware(logging_middleware)
worker.add_middleware(timing_middleware)
```

### Middleware Predefinidos

PyBlack incluye algunos middlewares útiles:

- `logging_middleware`: Para registrar solicitudes
- `CorsMiddleware`: Para manejar CORS
- `TimingMiddleware`: Para medir tiempos de procesamiento

## Manejo de Solicitudes y Respuestas

### Clase Request

La clase Request proporciona métodos para acceder a diferentes partes de la solicitud:

```python
def my_handler(request):
    # Información básica
    method = request.method  # GET, POST, etc.
    path = request.path      # /api/users/123
    client_ip = request.client_ip  # IP del cliente
    
    # Headers
    auth = request.get_header("authorization", "default_value")
    content_type = request.headers.get("content-type")
    
    # Parámetros de query
    page = request.get_query_param("page", "1")
    search = request.get_query_param("search", "")
    
    # Cuerpo de la solicitud
    body_text = request.body
    json_data = request.get_body_json()  # Si es JSON
    form_data = request.get_form_data()  # Si es formulario
    
    # Parámetros de ruta (si se definieron en la ruta)
    user_id = request.route_params.get('user_id')
    
    return Response().json({"received": True})
```

### Clase Response

La clase Response facilita la creación de diferentes tipos de respuesta:

```python
def my_handler(request):
    # Respuesta JSON
    return Response().json({"message": "success", "data": []})
    
    # Respuesta de texto
    return Response().text("Operación completada", 200)
    
    # Respuesta HTML
    html_content = "<h1>Hola Mundo</h1>"
    return Response().html(html_content)
    
    # Respuesta con código de estado personalizado
    return Response().text("Recurso no encontrado", 404)
    
    # Respuesta con headers personalizados
    response = Response().json({"data": "value"})
    response.headers["X-Custom-Header"] = "custom_value"
    return response
```

## Configuración con RiverD

Para usar PyBlack con RiverD, necesitas crear un archivo de configuración INI:

### Ejemplo de configuración para worker efímero:

```ini
; Configuración para worker efímero de PyBlack
; ephemeral_config.ini

[server]
port = 8080

[workers]
num_workers = 2
binary_path = /usr/bin/python3
worker_path = /ruta/a/tu/worker_efimero.py

[logging]
enabled = 1
log_file = /tmp/pyblack_ephemeral.log
level = 1

[limits]
max_connections = 50
client_timeout = 30
connections_per_ip = 5
max_request_size = 1048576

[http]
supported_versions = 1.1
keep_alive = 0
max_requests_per_connection = 1
```

### Ejemplo de configuración para worker persistente:

```ini
; Configuración para worker persistente de PyBlack
; persistent_config.ini

[server]
port = 8081

[workers]
num_workers = 4
binary_path = /usr/bin/python3
worker_path = /ruta/a/tu/worker_persistente.py

[logging]
enabled = 1
log_file = /tmp/pyblack_persistent.log
level = 1

[limits]
max_connections = 100
client_timeout = 60
connections_per_ip = 10
max_request_size = 2097152

[http]
supported_versions = 1.1
keep_alive = 1
max_requests_per_connection = 100
```

### Ejecución con RiverD

```bash
./riverd -c ephemeral_config.ini
# o
./riverd -c persistent_config.ini
```

## Mejores Prácticas

### 1. Seguridad

- Siempre validar entradas de usuarios
- Usar middlewares de autenticación para rutas protegidas
- Sanitizar datos antes de procesarlos

### 2. Manejo de Errores

```python
def safe_handler(request):
    try:
        # Lógica del handler
        result = complex_operation()
        return Response().json(result)
    except ValueError as e:
        return Response().text(f"Error de validación: {str(e)}", 400)
    except Exception as e:
        # En producción, no exponer mensajes de error internos
        return Response().text("Error interno del servidor", 500)
```

### 3. Gestión de Recursos

En workers persistentes, especialmente importante:

- Mantener conexiones a bases de datos abiertas durante el ciclo de vida del worker para mejorar el rendimiento
- Liberar memoria de objetos grandes entre solicitudes para evitar fugas de memoria
- Usar context managers cuando sea posible para recursos temporales
- Cerrar conexiones y liberar recursos solo al finalizar el worker

### 4. Logging Adecuado

```python
import logging

def handler_with_logging(request):
    logging.info(f"Procesando solicitud: {request.method} {request.path}")
    
    # Procesar solicitud
    result = process_request(request)
    
    logging.info(f"Solicitud procesada exitosamente: {request.path}")
    return Response().json(result)
```

### 5. Parámetros de Ruta

- Usar tipos específicos en parámetros de ruta para validación automática
- Validar rangos o formatos adicionales según sea necesario

### 6. Desempeño

- Para alta concurrencia, usar workers persistentes
- En workers persistentes, evitar almacenar estado global que no sea thread-safe
- Usar conexiones a base de datos persistentes cuando sea posible