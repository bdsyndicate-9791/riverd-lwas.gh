# CHANGELOG - Actualización del Plugin Multipart

## Versión 1.0.5 - 2025-12-10

### Características nuevas
- Implementación completa del Plugin Multipart para RiverD LWAS
- Soporte para procesamiento de solicitudes multipart/form-data
- Almacenamiento seguro de archivos subidos en directorio temporal
- Sistema de inyección de headers X-File-Upload-* con información de archivos
- Integración completa con el sistema de plugins de RiverD
- Sistema de limpieza automática de archivos temporales con TTL
- Opción para preservar archivos temporales para propósitos de depuración

### Mejoras
- Corrección crítica en la recepción de solicitudes multipart con Content-Length alto
- Implementación de detección insensible a mayúsculas/minúsculas para headers
- Sistema robusto de manejo de boundaries en solicitudes multipart
- Validación de rutas de directorio seguras
- Soporte de permisos adecuados para directorios de uploads

### Correcciones
- Corrección del bucle de recepción en handle_connections() para procesar completamente solicitudes multipart
- Solución al problema de truncamiento de solicitudes cuando Content-Length > headers
- Implementación correcta de detección de boundaries multipart
- Corrección de problema donde la variable headers_complete impedía recibir completamente el cuerpo
- Solución de permisos del directorio temporal para escritura de archivos

### Documentación
- Documentación completa del funcionamiento del plugin multipart
- Guía de configuración y parámetros disponibles
- Documentación de la arquitectura de inyección de headers
- Manual de integración con workers de RiverD