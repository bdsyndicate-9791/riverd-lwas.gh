# Changelog

Todas las modificaciones notables a este proyecto se documentarán en este archivo.

El formato está basado en [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
y este proyecto adhiere al [Versionado Semántico](https://semver.org/spec/v2.0.0.html).

## [No publicado]

### Agregado

- Renombrado el framework de PHPPWKF a BlackCoffee
- Directorio `docs` con documentación del módulo de rutas
- Documentación detallada para HttpRequest y HttpResponse
- Método `cleanRequestState()` en HttpRequest para limpieza de estado
- Método `cleanResponseState()` en HttpResponse para limpieza de estado
- Método `namedGroup()` en Router para grupos de rutas con prefijos de nombre
- Método `cleanRouteParams()` en Router para limpieza de parámetros de ruta

### Cambiado

- Cambiado el nombre del framework a BlackCoffee
- Actualizada la licencia a GPL-3.0
- Mejorada la seguridad en HttpRequest con sanitización de entradas y validación de métodos HTTP
- Mejorada la seguridad en HttpResponse con sanitización de headers, cookies y rutas de redirección
- Mejorado el enrutador con validaciones adicionales y limpieza de estado entre solicitudes
- Actualizado el enrutador para evitar fugas de información entre solicitudes
- Mejorada la estructura de documentación del framework

### Arreglado

- Fugas de información entre solicitudes en HttpRequest
- Fugas de información entre solicitudes en HttpResponse
- Vulnerabilidades de inyección de cabeceras en HttpRequest y HttpResponse
- Vulnerabilidades de directory traversal en HttpRequest
- Vulnerabilidades de open redirect en HttpResponse
- Validación insuficiente de entradas en el enrutador

## [1.1.0] - 2025-02-03

### Agregado

- Soporte para rutas con restricciones de parámetros (ej. `{id:\d+}`)
- Soporte para grupos de rutas con prefijo
- Sistema de rutas nombradas con generación de URLs
- Middleware base y ejemplo de middleware de autenticación
- Soporte para controladores
- Funciones de utilidad en HttpRequest y HttpResponse para JSON, text, xml, etc.

### Cambiado

- Refactorización del enrutamiento para soportar parámetros y rutas dinámicas
- Mejor estructura de directorios para el framework

## [1.0.0] - 2025-02-03

### Agregado

- Versión inicial del framework BlackCoffee
- Sistema básico de enrutamiento
- Clases HttpRequest y HttpResponse
- Servidor HTTP básico
- Soporte para PHP workers persistentes