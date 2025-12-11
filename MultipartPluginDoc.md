# Documentación del Plugin Multipart para RiverD LWAS

## Índice
1. [Descripción General](#descripción-general)
2. [Arquitectura](#arquitectura)
3. [Configuración](#configuración)
4. [Funcionamiento Interno](#funcionamiento-interno)
5. [Interacción con Workers](#interacción-con-workers)
6. [Seguridad y Permisos](#seguridad-y-permisos)
7. [Parámetros de Configuración](#parámetros-de-configuración)
8. [Headers Generados](#headers-generados)
9. [Manejo de Archivos Temporales](#manejo-de-archivos-temporales)
10. [Casos de Uso](#casos-de-uso)

## Descripción General

El Plugin Multipart es un componente esencial de RiverD LWAS que permite el procesamiento de solicitudes HTTP con formato `multipart/form-data`. Este plugin se encarga de:

- Parsear solicitudes multipart y extraer archivos adjuntos
- Almacenar archivos en un directorio temporal con nombres seguros
- Inyectar headers con información de los archivos al request antes de enviarlo al worker
- Supervisar el ciclo de vida de los archivos temporales

## Arquitectura

### Componentes Principales

1. **multipart_plugin.c/h** - Lógica principal del plugin
2. **Sistema de comunicación** - Integración con RiverD
3. **Almacén de archivos temporales** - Gestión de archivos en memoria
4. **Sistema de parsing multipart** - Análisis de boundaries y contenido
5. **Gestor de headers** - Inyección de información al request

### Flujo de Ejecución

1. RiverD recibe solicitud HTTP con `Content-Type: multipart/form-data`
2. Plugin verifica si es una solicitud multipart válida
3. Plugin parsea el cuerpo multipart y extrae archivos
4. Plugin guarda archivos en directorio temporal seguro
5. Plugin registra información de archivos en almacén temporal
6. Plugin inyecta headers `X-File-Upload-*` con metadatos
7. Plugin modifica solicitud para incluir headers adicionales
8. RiverD envía solicitud modificada al worker
9. Worker recibe solicitud con información de archivos en headers

## Configuración

El plugin se configura mediante secciones en el archivo de configuración de RiverD:

```ini
[uploads]
enabled=1
temp_dir=/tmp/riverd_uploads
max_file_size=10485760    # 10MB
max_request_size=52428800  # 50MB
ttl_seconds=3600          # 1 hora
cleanup_interval=300      # 5 minutos
preserve_temp_files=0     # 0=destruir, 1=preservar
```

## Funcionamiento Interno

### Detección de Solicitudes Multipart

El plugin detecta solicitudes multipart buscando:
- Header `Content-Type` que contiene `multipart/form-data`
- Presencia de `boundary=` para separar partes
- Cuerpo de solicitud con formato multipart válido

### Parsing del Cuerpo Multipart

El proceso incluye:
1. Extracción del boundary del header Content-Type
2. Separación del cuerpo por cada boundary
3. Identificación de partes con `Content-Disposition: form-data`
4. Extracción de nombre de archivo y metadata
5. Lectura de contenido binario de cada archivo

### Generación de Nombres de Archivo

Los nombres de archivo temporales se generan como:
```
{temp_dir}/{original_filename}_{timestamp}_{random_number}.tmp
```

Esto garantiza unicidad y previene conflictos de seguridad.

## Interacción con Workers

### Inyección de Headers

El plugin inyecta headers con formato JSON en cada archivo subido:

```
X-File-Upload-1: {"filename":"","path":"","size":,"content_type":"","ttl":}
X-File-Upload-2: {"filename":"","path":"","size":,"content_type":"","ttl":}
...
```

### Procesamiento de Requests

1. Solicitudes multipart originales: 192 bytes (solo headers)
2. Solicitudes procesadas por plugin: 1375+ bytes (headers + body + headers adicionales)
3. Workers reciben solicitud completa con información de archivos

## Seguridad y Permisos

### Validación de Rutas

- Prevención de directory traversal (`../`, `..\`)
- Verificación de caracteres peligrosos en nombres de archivo
- Validación de extensiones de archivo si está configurado

### Permisos de Directorio

- Directorio temporal creado con permisos: `rwx` para owner, `rx` para group y others
- Archivos temporales creados con permisos: `rw-` para owner
- Verificación de seguridad de rutas antes de creación

## Parámetros de Configuración

| Parámetro | Descripción | Valor por defecto |
|-----------|-------------|-------------------|
| `enabled` | Habilita/deshabilita el plugin | 1 |
| `temp_dir` | Directorio para archivos temporales | /tmp/riverd_uploads |
| `max_file_size` | Tamaño máximo por archivo | 10MB |
| `max_request_size` | Tamaño máximo total de solicitud | 50MB |
| `ttl_seconds` | Tiempo de vida de archivos temporales | 3600s |
| `cleanup_interval` | Intervalo de limpieza automática | 300s |
| `preserve_temp_files` | Conservar archivos tras TTL | 0 |

## Headers Generados

### Formato de Headers de Archivos

```
X-File-Upload-{n}: {
  "filename": "{original_filename}",
  "path": "{temp_file_path}", 
  "size": {file_size},
  "content_type": "{mime_type}",
  "ttl": {expiration_timestamp}
}
```

### Información Disponible

- Nombre original del archivo
- Ruta completa del archivo temporal
- Tamaño en bytes
- Tipo MIME detectado
- Timestamp de expiración

## Manejo de Archivos Temporales

### Almacenamiento

- Los archivos se almacenan en `{temp_dir}/`
- Nombres generados de forma segura y única
- Verificación de directorio existente o creación segura

### Ciclo de Vida

1. **Creación**: Al procesar solicitud multipart
2. **Registro**: En almacén de archivos temporales en memoria
3. **Uso**: Durante procesamiento normal de solicitud
4. **Expiración**: Después de TTL desde creación
5. **Limpieza**: Automática por scheduler o manual

### Política de Limpieza

- `preserve_temp_files=0`: Elimina archivos al expirar TTL
- `preserve_temp_files=1`: Marca como disponibles pero no elimina físicamente
- Sistema de scheduler con intervalo configurable

## Casos de Uso

### Subida de Archivos

Perfecto para formularios que suben archivos con múltiples campos.

### Procesamiento de Imágenes

Útil para workers que requieren información de imágenes subidas.

### Gestión de Documentos

Ideal para sistemas que requieren subir y procesar documentos.

### API de Subida

Compatible con clientes que utilizan multipart para subidas.