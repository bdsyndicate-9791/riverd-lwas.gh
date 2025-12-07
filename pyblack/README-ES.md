# Manual Completo del Framework PyBlack

> **Nota Importante:** Este framework se encuentra en fase de desarrollo activo y es considerado beta. Se agradece cualquier feedback, sugerencias o reportes de bugs para seguir mejorando su funcionalidad y estabilidad.

## Tabla de Contenidos
1. [Introducción](#introducción)
2. [Instalación](#instalación)
3. [Componentes Principales](#componentes-principales)
4. [Modos de Operación](#modos-de-operación)
5. [Sistema de Routing](#sistema-de-routing)
6. [Middleware](#middleware)
7. [Solicitud y Respuesta](#solicitud-y-respuesta)
8. [Motor de Plantillas](#motor-de-plantillas)
9. [Limitaciones Conocidas](#limitaciones-conocidas)
10. [Cómo Construir una Aplicación Efímera](#cómo-construir-una-aplicación-efímera)
11. [Cómo Crear un Servicio Persistente](#cómo-crear-un-servicio-persistente)

## Introducción

PyBlack es un framework para crear workers efímeros y persistentes en el servidor RiverD, con soporte completo para routing, middleware, y abstracciones avanzadas. Permite a los desarrolladores crear aplicaciones web y servicios API de alta calidad con una arquitectura limpia y separación de responsabilidades.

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

## Componentes Principales

### WorkerFramework
Clase principal que gestiona el ciclo de vida del worker. Permite crear workers efímeros o persistentes que se comunican con RiverD.

### Request
Representa la solicitud HTTP entrante. Proporciona métodos para acceder a parámetros de consulta, headers, cuerpo de la solicitud y más.

### Response
Representa la respuesta HTTP saliente. Permite construir respuestas JSON, HTML, texto y otros formatos.

### Router
Sistema de enrutamiento para mapear URLs a handlers. Permite definir rutas con parámetros y diferentes métodos HTTP.

### Middleware
Sistema para procesamiento previo de solicitudes. Permite implementar funcionalidades como logging, autenticación, manejo de CORS, etc.

## Modos de Operación

PyBlack soporta dos modos de operación:

### Efímero
- El worker procesa una sola solicitud y luego termina su ejecución
- Ideal para tareas simples que no requieren mantener estado entre solicitudes
- Utiliza menos recursos ya que no mantiene un proceso activo

### Persistente
- El worker mantiene su proceso activo y puede procesar múltiples solicitudes
- Ideal para aplicaciones que necesitan mantener estado o conexiones activas
- Mantiene datos en memoria entre solicitudes

## Sistema de Routing

El sistema de routing permite definir rutas HTTP mediante decoradores o métodos manuales:

### Decoradores disponibles
- `@get(path)`: Define una ruta GET
- `@post(path)`: Define una ruta POST
- `@put(path)`: Define una ruta PUT
- `@delete(path)`: Define una ruta DELETE
- `@patch(path)`: Define una ruta PATCH

### Parámetros de Ruta
El sistema soporta parámetros tipados en rutas:
- `{id:int}` - Parámetro entero
- `{name:string}` - Parámetro de texto
- `{uuid:uuid}` - Parámetro UUID (formato estándar)

### Limitaciones del Router
- El router utiliza expresiones regulares para coincidencia de rutas, lo que puede resultar en problemas con rutas complejas o anidadas
- No hay un sistema explícito para detectar rutas duplicadas o ambíguas
- Las rutas con parámetros deben definirse con tipos específicos, de lo contrario se asume como 'string'

## Middleware

El sistema de middleware permite procesar solicitudes antes de que lleguen a los handlers, permitiendo funcionalidades como logging, autenticación, manejo de CORS, etc.

### Tipos de Middleware
- Middleware como función: Función que recibe una solicitud y devuelve una respuesta o None
- Middleware como clase: Clase que implementa el método `__call__` con la lógica de procesamiento

### Cómo Crear Middleware como Función
```python
def timing_middleware(request):
    import time
    start = time.time()
    request.start_time = start  # Almacenar información en la solicitud
    return None  # Continuar con la cadena de middlewares

def auth_middleware(request):
    # Verificar autenticación
    auth_header = request.get_header("authorization")
    if not auth_header:
        # Si no hay autorización, devolver respuesta directamente
        return Response().text("No autorizado", 401)
    return None  # Continuar con la cadena de middlewares
```

### Cómo Crear Middleware como Clase
```python
class LoggerMiddleware:
    def __call__(self, request):
        start_time = time.time()
        print(f"[{time.strftime('%Y-%m-%d %H:%M:%S')}] {request.method} {request.path}")
        request.processing_start_time = start_time
        return None  # No interrumpir la cadena
```

### Cómo Agregar Middlewares a un Worker
```python
# Para middleware como función
worker.add_middleware(timing_middleware)
worker.add_middleware(auth_middleware)

# El middleware se puede agregar en cualquier momento antes de iniciar el worker
```

### Funciones Disponibles
- `add_middleware(middleware)`: Añade un middleware al worker
- Ejecución en orden FIFO (el primero añadido es el primero en ejecutarse)

### Limitaciones del Middleware
- Los middlewares se ejecutan secuencialmente y pueden afectar el rendimiento si no están optimizados
- Si un middleware devuelve una respuesta, se interrumpe la cadena de middlewares
- Los middlewares no pueden modificar la solicitud original de manera persistente para todos los middlewares posteriores más allá de añadir propiedades al objeto Request

## Solicitud y Respuesta

### Clase Request
Proporciona métodos para acceder a:
- Headers HTTP: `get_header(nombre, default)`
- Parámetros de consulta: `get_query_param(nombre, default)`
- Cuerpo como JSON: `get_body_json()`
- Datos de formulario: `get_form_data()`

### Clase Response
Ofrece métodos para construir respuestas:
- `json(data, status_code)`: Construye respuesta JSON
- `text(text, status_code)`: Construye respuesta de texto
- `html(html, status_code)`: Construye respuesta HTML

### Limitaciones de Request/Response
- El parsing de JSON y formularios es sencillo y no tiene soporte para validación automática
- No hay soporte para streaming de datos
- Las cookies se manejan de forma básica, sin funcionalidades avanzadas de seguridad

## Motor de Plantillas

PyBlack incluye un motor de plantillas que soporta:
- Variables: `{{variable}}`
- Variables con filtros: `{{variable|filtro}}`
- Condicionales: `{% if condición %}...{% endif %}`
- Bucles: `{% for item in lista %}...{% endfor %}`
- Bucles con else: `{% for item in lista %}...{% else %}...{% endfor %}`

### Filtros Disponibles
- `join`: Une elementos de una lista con un separador
- `upper`/`lower`: Convierte a mayúsculas/minúsculas
- `json`: Convierte a formato JSON
- `default`: Valor por defecto si la variable es falsa
- `length`: Obtiene la longitud de una lista o string
- `type`: Obtiene el tipo de la variable

### Limitaciones del Motor de Plantillas
- No soporta todas las características avanzadas de motores como Jinja2 o Django Templates
- Las expresiones regulares usadas para procesamiento pueden tener problemas con estructuras muy anidadas
- No hay soporte para plantillas heredadas ni bloques extendibles
- El sistema puede tener problemas con cadenas de caracteres especiales o anidamiento complejo
- El procesamiento de bucles anidados puede tener comportamientos inesperados en ciertos casos

## Limitaciones Conocidas

### Limitaciones Generales
- No hay soporte para WebSocket o protocolos diferentes de HTTP
- El framework no incluye funcionalidades ORM para bases de datos
- No hay sistema de autenticación integrado más allá de middleware básico
- El manejo de errores es simple y no incluye trazabilidad avanzada

### Limitaciones del Enrutador
- Las expresiones regulares pueden fallar con caracteres especiales en rutas
- No hay soporte para rutas con expresiones complejas
- El orden de definición de rutas puede afectar la coincidencia

### Limitaciones del Motor de Plantillas
- El sistema no ha sido completamente probado con estructuras anidadas complejas
- Puede tener problemas con bucles anidados y condicionales dentro de bucles
- No hay soporte para plantillas inclusivas o imports

## Cómo Construir una Aplicación Efímera

Las aplicaciones efímeras procesan una única solicitud y terminan su ejecución. Son ideales para tareas simples o que no requieren mantener estado.

### Ejemplo Básico

```python
import sys
import time

# Añadir el directorio pyblack al path para importar módulos
sys.path.append('/ruta/a/pyblack')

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

    # Iniciar el worker
    worker.run()

if __name__ == '__main__':
    main()
```

### Características de las Aplicaciones Efímeras
- Cada solicitud crea una nueva instancia del worker
- No hay persistencia de datos entre solicitudes
- Ideal para operaciones simples y rápidas
- Uso eficiente de recursos para aplicaciones livianas

## Cómo Crear un Servicio Persistente

Los servicios persistentes mantienen su proceso activo y pueden procesar múltiples solicitudes, manteniendo datos en memoria entre peticiones.

### Ejemplo Básico

```python
import sys
import time

# Añadir el directorio pyblack al path para importar módulos
sys.path.append('/ruta/a/pyblack')

from advanced_core import WorkerFramework
from request_response import Response
from router import get, post
from middleware import logging_middleware

# Datos persistentes para la API
API_DATA = {
    "products": [
        {"id": 1, "name": "Producto 1", "price": 100.0, "stock": 10},
        {"id": 2, "name": "Producto 2", "price": 200.0, "stock": 5}
    ],
    "users": [
        {"id": 1, "name": "Usuario 1", "email": "user@example.com"}
    ]
}

@get("/api/status")
def status_handler(request):
    """Endpoint para verificar el estado del servicio"""
    return Response().json({
        "status": "ok",
        "timestamp": time.time(),
        "mode": "persistent",
        "service": "Servicio PyBlack Persistente"
    })

@get("/api/products")
def get_products(request):
    """Obtener todos los productos"""
    return Response().json(API_DATA["products"])

@post("/api/products")
def create_product(request):
    """Crear un nuevo producto"""
    json_data = request.get_body_json()
    
    # Generar nuevo ID
    new_id = max([p["id"] for p in API_DATA["products"]], default=0) + 1
    
    new_product = {
        "id": new_id,
        "name": json_data["name"],
        "price": float(json_data["price"]),
        "stock": int(json_data["stock"])
    }
    
    API_DATA["products"].append(new_product)
    
    return Response().json(new_product, status_code=201)

def main():
    socket_fd = int(sys.argv[1]) if len(sys.argv) > 1 else None
    worker = WorkerFramework(mode='persistent', socket_fd=socket_fd)

    # Añadir middleware de logging
    worker.add_middleware(logging_middleware)

    worker.run()

if __name__ == '__main__':
    main()
```

### Características de los Servicios Persistentes
- El proceso se mantiene activo y puede procesar múltiples solicitudes
- Debido a que el proceso se mantiene activo, pueden mantener datos en memoria entre solicitudes
- Ideal para APIs que requieren operaciones complejas o mantenimiento de estado
- Más eficientes para aplicaciones con alta concurrencia
- Python gestiona automáticamente la memoria, por lo que no hay necesidad de control manual de la misma

### Consideraciones Especiales para Servicios Persistentes
- Es importante gestionar adecuadamente el ciclo de vida del servicio
- El framework incluye manejo de señales para apagado limpio
- Se recomienda incluir middleware de logging y monitoreo
- El manejo de errores debe ser robusto para evitar la caída del servicio