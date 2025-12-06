# Diferencias entre riverd.c y phpwkd.c

## Descripción general
Ambos archivos son servidores de aplicaciones basados en workers persistentes, pero tienen algunos cambios sutiles:

## Diferencias principales:

### 1. Nombre del proyecto y descripción
- **phpwkd.c**: 
  - Nombre: "PHP Worker Daemon - Servidor de aplicaciones PHP con workers persistentes"
  - Licencia: MIT
  - Comentarios indican que es específicamente para PHP

- **riverd.c**:
  - Nombre: "RiverD LWAS - Linux WEB Application Server - Servidor de aplicaciones multi-lenguaje con workers persistentes"
  - Licencia: Apache 2.0
  - Comentarios indican soporte para múltiples lenguajes

### 2. Nombre de la función de creación de workers
- **phpwkd.c**: `spawn_php_worker()`
- **riverd.c**: `spawn_worker()`

### 3. Mensajes de log y consola
- **phpwkd.c**:
  - "Servidor iniciado en puerto %d sin workers inicializados"
  - "Servidor iniciado en puerto %d con %d workers"
  - "Servidor detenido."

- **riverd.c**:
  - "RiverD LWAS - Servidor iniciado en puerto %d sin workers inicializados"
  - "RiverD LWAS - Servidor iniciado en puerto %d con %d workers"
  - "RiverD LWAS - Servidor detenido."

### 4. Mensajes de uso en print_usage()
- **phpwkd.c**: 
  - Parámetros: `ruta_worker_php`
  - Ejemplos mencionan `simple_php_worker.php`

- **riverd.c**:
  - Parámetros: `ruta_worker` (más genérico)
  - Ejemplos mencionan `simple_php_worker.php` pero el parámetro es más genérico

### 5. Logs de inicio y apagado
- **phpwkd.c**:
  - "Servidor iniciado - Leyendo configuración"
  - "Servidor detenido"

- **riverd.c**:
  - "RiverD LWAS - Servidor iniciado - Leyendo configuración"
  - "RiverD LWAS - Servidor detenido"

### 6. Otros mensajes de error
- **phpwkd.c**:
  - "Error: Ruta al worker PHP demasiado larga."
  - "Error: Ruta contiene secuencias de directorio inseguras (../, ..\\, etc.)"

- **riverd.c**:
  - "Error: Ruta al worker demasiado larga." (más genérico)
  - "Error: Ruta contiene secuencias de directorio inseguras (../, ..\\, etc.)"

## Conclusiones
El archivo riverd.c es una evolución de phpwkd.c donde:
- Se hace el código más genérico para soportar múltiples lenguajes
- Se cambia el nombre del proyecto de "PHP Worker Daemon" a "RiverD LWAS"
- Se cambia la licencia de MIT a Apache 2.0
- Se actualizan los mensajes para reflejar la naturaleza multi-lenguaje del servidor
- Se mantienen las mismas funcionalidades centrales pero con una capa de abstracción más general