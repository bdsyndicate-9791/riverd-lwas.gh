# Ejemplo Práctico: Aplicación Web Efímera y Servicio API Persistente con PyBlack y RiverD

## Introducción

Este documento presenta un ejemplo práctico de cómo construir una aplicación web efímera que se comunica con un servicio API persistente, ambos construidos con el framework PyBlack y gestionados por el servidor RiverD. Esta arquitectura demuestra cómo se pueden crear aplicaciones distribuidas que se comunican entre sí de manera eficiente.

## Arquitectura de la Aplicación

La solución consta de dos componentes principales:

1. **Servicio API Persistente** - Se ejecuta en modo persistente en el puerto 8086
2. **Sitio Web Efímero** - Se ejecuta en modo efímero en el puerto 8084

Ambos componentes utilizan el framework PyBlack y se comunican a través de llamadas HTTP REST.

## Componentes

### Servicio API Persistente (Puerto 8086)

**Ubicación:** `/home/bds/ophelia-software/riverd-lwas/python/webExample/persistent_service/`

**Propósito:** Proporcionar una API REST para la gestión de productos, usuarios y pedidos.

**Características:**
- Modo de operación: Persistente
- Puerto: 8086
- Arquitectura separada por responsabilidades:
  - Modelos (`models/`)
  - Controladores (`controllers/`)
  - Servicios (`services/`)
- Mantiene datos en memoria entre solicitudes
- Procesa múltiples solicitudes manteniendo el estado

**Endpoints principales:**
- `GET /api/status` - Verifica el estado del servicio
- `GET /api/products` - Obtiene todos los productos
- `GET /api/product/{id}` - Obtiene un producto específico
- `GET /api/products/category/{name}` - Obtiene productos por categoría
- `GET /api/users` - Obtiene todos los usuarios
- `GET /api/user/{id}` - Obtiene un usuario específico
- `POST /api/orders` - Crea un nuevo pedido
- `GET /api/orders/user/{user_id}` - Obtiene pedidos de un usuario específico

### Sitio Web Efímero (Puerto 8084)

**Ubicación:** `/home/bds/ophelia-software/riverd-lwas/python/webExample/`

**Propósito:** Interfaz web que consume la API del servicio persistente y presenta la información a través de vistas HTML renderizadas.

**Características:**
- Modo de operación: Efímero
- Puerto: 8084
- Controlador principal en `/controllers/frontend_controller.py`
- Vistas HTML en `/views/`
- Consume la API del servicio persistente en `http://localhost:8086`
- Utiliza motor de plantillas profesional para renderizar vistas

**Páginas disponibles:**
- `/` - Página de inicio con productos destacados
- `/products` - Lista completa de productos
- `/product/{id}` - Vista detallada de un producto
- `/users` - Lista de usuarios
- `/api/status` - Estado del servicio API

## Flujo de Comunicación

1. El cliente web solicita una página al sitio web efímero (puerto 8084)
2. El sitio web efímero procesa la solicitud y hace una llamada HTTP al servicio persistente (puerto 8086)
3. El servicio persistente responde con los datos solicitados
4. El sitio web efímero procesa los datos y renderiza la vista HTML utilizando su motor de plantillas
5. El sitio web efímero devuelve la respuesta HTML al cliente

## Cómo Funciona la Comunicación entre Aplicaciones

La comunicación entre las aplicaciones se realiza a través de llamadas HTTP REST:

```python
def _make_api_request(self, endpoint, method="GET", data=None):
    """Método auxiliar para hacer solicitudes al API persistente"""
    url = f"{self.api_base_url}{endpoint}"
    
    try:
        if method == "POST" and data:
            # Convertir datos a JSON
            json_data = json.dumps(data).encode('utf-8')
            req = urllib.request.Request(url, data=json_data, headers={
                'Content-Type': 'application/json'
            }, method=method)
        else:
            req = urllib.request.Request(url, method=method)
        
        # Hacer la solicitud
        with urllib.request.urlopen(req) as response:
            response_data = response.read().decode('utf-8')
            return json.loads(response_data) if response_data else None
    except HTTPError as e:
        # Manejar errores HTTP
        print(f"HTTP Error {e.code}: {e.reason} for {url}")
        return None
    except URLError as e:
        # Manejar errores de URL
        print(f"URL Error: {e.reason} for {url}")
        return None
    except Exception as e:
        # Manejar otros errores
        print(f"Error making request to {url}: {e}")
        return None
```

## Configuración de RiverD

### Configuración del Servicio Persistente

**Archivo:** `/home/bds/ophelia-software/riverd-lwas/python/webExample/persistent_service/persistence_services_separated_config.ini`

```ini
[server]
port = 8086

[workers]
num_workers = 1
binary_path = /usr/bin/python3
worker_path = /home/bds/ophelia-software/riverd-lwas/python/webExample/persistent_service/persistence_services_separated.py

[logging]
enabled = 1
log_file = /tmp/pyblack_persistence_services_separated.log
level = info
```

### Configuración del Sitio Web Efímero

**Archivo:** `/home/bds/ophelia-software/riverd-lwas/python/webExample/web_frontend_config.ini`

```ini
[server]
port = 8084

[workers]
num_workers = 3
binary_path = /usr/bin/python3
worker_path = /home/bds/ophelia-software/riverd-lwas/python/webExample/web_frontend.py

[logging]
enabled = 1
log_file = /tmp/pyblack_web_frontend.log
level = info
```

## Beneficios de esta Arquitectura

1. **Separación de responsabilidades:** La lógica de negocio reside en el servicio persistente, mientras que la presentación está en el sitio web efímero
2. **Escalabilidad:** El sitio web puede manejar alta concurrencia con workers efímeros, mientras el servicio persistente mantiene datos en memoria
3. **Flexibilidad:** Diferentes clientes pueden consumir la misma API sin afectar la capa de presentación
4. **Mantenimiento:** Cambios en la lógica de negocio solo requieren actualizar el servicio persistente
5. **Eficiencia:** El servicio persistente mantiene datos en memoria, mejorando el rendimiento

## Consideraciones de Desarrollo

### Patrón de Diseño
- El servicio persistente implementa una arquitectura MVC con responsabilidades claras
- El sitio web efímero utiliza un patrón de controlador para consumir la API
- Ambos componentes utilizan el framework PyBlack para abstraer la complejidad del transporte HTTP

### Gestión de Errores
- El sitio web efímero incluye manejo de errores para conexiones fallidas con el servicio persistente
- Ambas aplicaciones registran información importante para troubleshooting

### Seguridad
- Comunicación HTTP directa entre componentes (en producción, se recomienda HTTPS)
- El servicio persistente expone únicamente los endpoints necesarios
- El sitio web efímero actúa como intermediario protegiendo la API de exposición directa

## Conclusión

Este ejemplo práctico demuestra cómo PyBlack y RiverD permiten construir aplicaciones distribuidas con comunicación efectiva entre servicios efímeros y persistentes. La arquitectura mostrada ilustra una separación clara de responsabilidades donde el servicio persistente gestiona la lógica de negocio y el sitio efímero se enfoca en la presentación, todo ello coordinado por el servidor RiverD.