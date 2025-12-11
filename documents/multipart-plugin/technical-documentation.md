# Documentación Técnica del Plugin Multipart para RiverD LWAS

## 1. Descripción General

El Plugin Multipart es un componente esencial de RiverD LWAS que permite el procesamiento de solicitudes HTTP con formato `multipart/form-data`. Este plugin intercepta las solicitudes antes de ser enviadas a los workers y:

- Parsea las partes multipart para extraer archivos adjuntos
- Almacena archivos en un directorio temporal con nombres seguros
- Añade headers HTTP especiales con información de los archivos subidos
- Inyecta estos headers en la solicitud antes de enviarla al worker

## 2. Arquitectura de Integración

### 2.1 Flujo de Operación

1. Servidor RiverD recibe solicitud HTTP
2. Se determina si es una solicitud multipart analizando `Content-Type`
3. El plugin multipart es invocado para procesar la solicitud
4. El plugin extrae archivos y los guarda en directorio temporal
5. El plugin crea headers X-File-Upload-{n} con información de archivos
6. El plugin modifica la solicitud original incluyendo los nuevos headers
7. La solicitud modificada se envía al worker

### 2.2 Puntos de Integración

- **Registro**: `register_multipart_plugin()` en `riverd.c` línea ~975
- **Inicialización**: `multipart_plugin_init()` en `multipart_plugin.c` línea ~1000
- **Procesamiento**: `multipart_plugin.process_request()` en `riverd.c` línea ~577
- **Inyección**: En `handle_connections()` antes de enviar al worker

## 3. Funciones Clave

### 3.1 `process_multipart_data()` - multipart_plugin.c:650

Esta es la función principal que procesa solicitudes multipart:

**Entrada**: `const char* request_data` (solicitud HTTP completa)
**Salida**: `char** processed_request` (solicitud modificada con headers adicionales)

**Flujo de ejecución**:
1. Verifica si es solicitud multipart con `is_multipart_request()`
2. Extrae boundary del `Content-Type`
3. Localiza inicio de cuerpo multipart (después de `\r\n\r\n`)
4. Procesa cada parte del multipart buscando archivos
5. Para cada archivo encontrado:
   - Genera nombre temporal seguro
   - Guarda archivo en directorio temporal
   - Registra archivo temporal en `g_temp_files` con TTL
6. Crea headers `X-File-Upload-{n}` con información JSON
7. Construye nueva solicitud con headers originales + nuevos headers + cuerpo original

### 3.2 `is_multipart_request()` - multipart_plugin.c:450

- Localiza header `Content-Type` en solicitud
- Busca presencia de `multipart/` en el valor del header
- Retorna 1 si es multipart, 0 si no

### 3.3 `ensure_directory_exists()` - multipart_plugin.c:293

- Verifica si directorio temporal existe
- Si no existe, lo crea con permisos adecuados: `S_IRUSR | S_IWUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH`
- Retorna 0 si éxito, -1 si error

### 3.4 `generate_temp_filename()` - multipart_plugin.c:332

- Genera nombre de archivo temporal seguro basado en:
  - Nombre original del archivo (limpio de caracteres peligrosos)
  - Timestamp actual
  - PID del proceso
  - Número aleatorio
- Retorna 0 si éxito, -1 si error

## 4. Estructuras de Datos

### 4.1 `multipart_config_t` - multipart_plugin.h:44

```c
typedef struct {
    int enabled;                    // Habilitación del plugin
    char temp_dir[1024];           // Directorio de uploads
    size_t max_file_size;          // Tamaño máximo por archivo
    size_t max_request_size;       // Tamaño máximo total solicitud
    int ttl_seconds;               // Tiempo de vida archivos temporales
    int cleanup_interval;          // Intervalo limpieza automática
    int preserve_temp_files;       // 1=conservar, 0=eliminar archivos temporales
} multipart_config_t;
```

**Variables globales**:
- `g_multipart_config`: Configuración activa del plugin
- `g_temp_files`: Almacén de información de archivos temporales

### 4.2 `temp_file_info_t` - multipart_plugin.h:35

```c
typedef struct {
    char filename[256];            // Nombre original del archivo
    char temp_path[1024];          // Ruta completa archivo temporal
    size_t size;                   // Tamaño en bytes
    char content_type[128];        // Tipo MIME del archivo
    time_t created_time;           // Timestamp de creación
    time_t ttl_time;               // Timestamp de expiración
    int in_use;                    // Flag para indicar si está en uso
} temp_file_info_t;
```

## 5. Sistema de Headers Inyectados

### 5.1 Formato de Headers X-File-Upload-{n}

El plugin genera headers en formato:

```
X-File-Upload-1: {"filename":"example.txt","path":"/tmp/uploads/example.txt_123456789_1234.tmp","size":1024,"content_type":"text/plain","ttl":12345999}
X-File-Upload-2: {"filename":"image.jpg","path":"/tmp/uploads/image.jpg_123456790_5678.tmp","size":2048,"content_type":"image/jpeg","ttl":12345999}
```

### 5.2 Proceso de Inyección de Headers

**Antes de la versión corregida:**
- Los headers se insertaban después del separador `\r\n\r\n`, como parte del cuerpo
- El worker no podía leerlos porque solo parseaba headers ANTES del separador

**Después de la corrección:**
- Los headers se insertan como parte adicional de la sección de headers
- Se extraen los headers originales (antes de `\r\n\r\n`)
- Se añaden headers `X-File-Upload-{n}` a esta sección
- Luego se pone el separador `\r\n\r\n` y el cuerpo original
- El worker ahora recibe la solicitud completa con los headers X-File-Upload-{n} accesibles

## 6. Configuración mediante archivo INI

### 6.1 Sección [uploads] en server_config.ini

```ini
[uploads]  # Sección específica para configuración multipart
enabled=1
temp_dir=/tmp/riverd_uploads
max_file_size=10485760    # 10MB
max_request_size=52428800  # 50MB
ttl_seconds=3600          # 1 hora
cleanup_interval=300      # 5 minutos
preserve_temp_files=0     # 0=destruir archivos, 1=preservar para pruebas
```

### 6.2 Procesamiento de Configuración

- `read_multipart_config_from_file()` - multipart_plugin.c:1040
- Lee la sección `[uploads]` o `[multipart]` del archivo INI
- Sobreescribe valores por defecto si se encuentra configuración específica
- Aplica validaciones de seguridad a las rutas

## 7. Sistema de Almacenamiento Temporal

### 7.1 Manejo de Archivos Temporales

1. **Creación**: Al detectar archivo en parte multipart
2. **Nombre**: Basado en original + timestamp + PID + número aleatorio
3. **Directorio**: Configurable (por defecto `/tmp/riverd_uploads`)
4. **Registros**: Se almacena en `g_temp_files` con metadatos
5. **Limpieza**: Automática por scheduler o al finalizar solicitud

### 7.2 Funciones de Manejo de Archivos

- `add_temp_file()` - Registra archivo en almacén temporal
- `remove_temp_file()` - Elimina registro de almacén temporal
- `cleanup_expired_files()` - Elimina archivos expirados (usa `unlink()`)
- `cleanup_request_temp_files()` - Marca archivos como disponibles para limpieza

### 7.3 Políticas de Limpieza

- **Temporal**: Archivos eliminados después de `ttl_seconds`
- **Preservación**: Si `preserve_temp_files=1`, archivos no se eliminan al expirar
- **Durante solicitud**: Archivos se marcan como no usados al finalizar solicitud

## 8. Variables y Tipos Importantes

### 8.1 Variables Globales

- `g_multipart_config` (multipart_config_t): Configuración del plugin
- `g_temp_files` (temp_file_store_t): Almacén de archivos temporales
- `g_cleanup_running` (int): Estado del thread de limpieza
- `g_cleanup_thread` (pthread_t): Thread de limpieza automática

### 8.2 Funciones de Callback del Plugin

- `multipart_plugin.process_request` - Procesa solicitudes antes de enviar al worker
- `multipart_plugin.init` - Inicializa el plugin con configuración
- `multipart_plugin.cleanup` - Limpia recursos del plugin
- `multipart_plugin.get_interface` - Provee interfaces específicas del plugin

## 9. Flujo Completo de Procesamiento de Archivo

### 9.1 Paso 1: Detección de Solicitud Multipart

```
File: multipart_plugin.c
Line: 650
Func: process_multipart_data()
Condition: is_multipart_request(request_data) == 1
```

### 9.2 Paso 2: Extracción de Boundary

```
File: multipart_plugin.c  
Line: 680
Func: extract_boundary()
Input: Content-Type header
Return: boundary string (without --)
```

### 9.3 Paso 3: Procesamiento de Partes

```
File: multipart_plugin.c
Line: 720
Loop: while (part_start != NULL)
Process: Busca Content-Disposition: form-data; y filename=
```

### 9.4 Paso 4: Almacenamiento Temporal

```
File: multipart_plugin.c
Line: 780
Func: generate_temp_filename() → mkdir() → open() → write() → close()
```

### 9.5 Paso 5: Registro de Archivo

```
File: multipart_plugin.c
Line: 810
Func: add_temp_file() → Inserta en g_temp_files con TTL
```

### 9.6 Paso 6: Construcción de Headers X-File-Upload-{n}

```
File: multipart_plugin.c
Line: 840
Func: snprintf() para crear JSON con información: filename, path, size, content_type, ttl
```

### 9.7 Paso 7: Reensamblaje de Solicitud

```
File: multipart_plugin.c
Line: 870
Structure:
- Headers originales (sin \r\n\r\n)
- Headers X-File-Upload-{n}
- \r\n\r\n (separador)
- Body original multipart
```

## 10. Validaciones de Seguridad

### 10.1 Validación de Rutas

- `is_safe_path()` - Evita directory traversal (../, ..\) 
- Se aplica a `temp_dir` y rutas generadas
- Rechaza rutas con secuencias peligrosas

### 10.2 Validación de Tamaños

- `validate_request_size()` - Verifica Content-Length no excede límites
- `process_multipart_data()` - Verifica tamaño individual de archivos
- Límites configurables vía archivo INI

### 10.3 Validación de Formato

- `is_multipart_request()` - Verifica Content-Type contiene multipart/form-data
- `extract_boundary()` - Verifica formato válido de boundary
- `find_content_type_header()` - Parsea headers de forma segura

## 11. Logging y Depuración

### 11.1 Niveles de Logging

- **DEBUG (0)**: Información detallada de procesamiento
- **INFO (1)**: Eventos importantes de procesamiento
- **WARNING (2)**: Situaciones no críticas
- **ERROR (3)**: Errores de procesamiento

### 11.2 Mensajes Clave

- `"Multipart: Solicitud multipart detectada"`
- `"Multipart: Archivo subido - {filename} -> {path} (tamaño: {size})"`
- `"Multipart: Headers adicionales inyectados a la solicitud"`
- `"Multipart: Procesamiento de multipart completado"`

## 12. Comportamiento con Workers

### 12.1 Flujo de Comunicación

1. RiverD recibe solicitud multipart
2. Plugin procesa y añade headers X-File-Upload-{n}  
3. Solicitud modificada se envía al worker a través de socketpair
4. Worker recibe solicitud completa con headers de información de archivos
5. Worker puede acceder a información de archivos vía headers
6. Worker procesa solicitud y devuelve respuesta
7. RiverD envía respuesta al cliente

### 12.2 Información Disponible para Workers

Los workers reciben en los headers:

- `X-File-Upload-1`: Información del primer archivo subido
- `X-File-Upload-2`: Información del segundo archivo subido
- etc.

Formato JSON:
```json
{
  "filename": "nombre_original.ext",
  "path": "/ruta/temporal/archivo_temporal.tmp", 
  "size": 1024,
  "content_type": "application/octet-stream",
  "ttl": 1234567890
}
```

## 13. Casos de Uso y Ejemplos

### 13.1 Subida Simple de Archivo

Cliente envía:
```
POST /upload HTTP/1.1
Content-Type: multipart/form-data; boundary=----boundary123
Content-Length: 400

------boundary123
Content-Disposition: form-data; name="file"; filename="document.pdf"
Content-Type: application/pdf

[contenido binario del archivo PDF]
------boundary123--
```

Plugin procesa y envía al worker:
```
POST /upload HTTP/1.1
Content-Type: multipart/form-data; boundary=----boundary123
Content-Length: 550

X-File-Upload-1: {"filename":"document.pdf","path":"/tmp/riverd_uploads/document.pdf_1234567890_1234.tmp","size":1024,"content_type":"application/pdf","ttl":1234571490}
------boundary123
Content-Disposition: form-data; name="file"; filename="document.pdf"
Content-Type: application/pdf

[contenido binario del archivo PDF]
------boundary123--
```

### 13.2 Múltiples Archivos

El plugin puede manejar múltiples archivos en una sola solicitud, generando headers `X-File-Upload-1`, `X-File-Upload-2`, etc.

## 14. Problemas Comunes y Soluciones

### 14.1 Headers No Aparecen en Worker

**Problema**: Headers X-File-Upload no visibles en worker
**Causa**: Versión anterior del plugin insertaba headers después de `\r\n\r\n`
**Solución**: Corrección para insertar headers antes del separador

### 14.2 Archivos No Se Guardan

**Problema**: No se encuentran archivos en directorio temporal
**Verificación**: 
- Permiso de directorio temporal
- Configuración preserve_temp_files
- Existencia del directorio temporal

### 14.3 Limpieza Prematura de Archivos

**Problema**: Archivos eliminados antes de que worker pueda usarlos
**Solución**: Ajustar TTL o usar preserve_temp_files=1 durante pruebas