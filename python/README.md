# PyBlack Framework - Estructura del Proyecto

## Directorios

- `pyblack/` - Componentes principales del framework
- `python/` - Workers de ejemplo y archivos de configuración

## Componentes del Framework (`pyblack/`)

- `advanced_core.py` - Clase principal WorkerFramework con soporte para modos efímero/persistente
- `request_response.py` - Clases Request y Response con abstracciones completas
- `router.py` - Sistema de routing avanzado con soporte para parámetros tipados
- `middleware.py` - Sistema de middleware para procesamiento previo de solicitudes
- `__init__.py` - Archivo de inicialización del paquete

## Workers de Ejemplo (`python/`)

### 1. Worker Efímero Avanzado
- **Archivo**: `advanced_ephemeral_worker.py`
- **Descripción**: Procesa una sola solicitud y termina
- **Configuración**: `advanced_ephemeral_config.ini`

### 2. Worker Persistente Avanzado  
- **Archivo**: `advanced_persistent_worker.py`
- **Descripción**: Mantiene el proceso activo y procesa múltiples solicitudes
- **Configuración**: `advanced_persistent_config.ini`

### 3. Ejemplo de API REST
- **Archivo**: `rest_api_example.py`
- **Descripción**: Ejemplo completo de API REST con CRUD de usuarios y posts
- **Configuración**: `rest_api_config.ini`

## Archivos de Configuración

### Configuraciones Específicas
- `advanced_ephemeral_config.ini` - Configuración para worker efímero
- `advanced_persistent_config.ini` - Configuración para worker persistente
- `rest_api_config.ini` - Configuración para ejemplo de API REST

### Configuración Genérica
- `pyblack_config.ini` - Archivo de ejemplo genérico que puede usarse como base

## Uso con RiverD

Para usar cualquiera de los workers con RiverD:

```bash
./riverd -c python/advanced_ephemeral_config.ini
# o
./riverd -c python/advanced_persistent_config.ini
# o  
./riverd -c python/rest_api_config.ini
```

## Características del Framework

- **Abstracciones completas**: Clases `Request` y `Response` con métodos útiles
- **Sistema de routing avanzado**: Soporte para rutas con parámetros y diferentes métodos HTTP
- **Middleware**: Sistema de middleware para procesamiento previo de solicitudes
- **Parámetros de ruta**: Soporte para rutas con parámetros tipados (por ejemplo, `{user_id:int}`)
- **Gestión de contenido**: Soporte para JSON, formularios y otros tipos de contenido
- **Manejo de errores robusto**: Sistema de manejo de errores integrado