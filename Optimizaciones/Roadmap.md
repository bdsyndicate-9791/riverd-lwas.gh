# Roadmap para Implementación de Optimizaciones - Riverd LWAS

## Prioridad y Complejidad

Cada optimización se evalúa según su complejidad de implementación (Baja, Media, Alta) y su prioridad (Alta, Media, Baja) basada en impacto en seguridad, rendimiento y estabilidad del sistema.

---

## Fase 1: Optimizaciones de Alta Prioridad y Baja Complejidad

### 1. Validación y Seguridad de Solicitudes
- **Estado:** ✅ COMPLETADO
- **Prioridad:** Alta
- **Complejidad:** Baja
- **Descripción:** Establecer límites estrictos en el tamaño máximo de solicitudes HTTP
- **Objetivo:** Prevenir ataques de denegación de servicio por solicitudes grandes
- **Tareas:**
  - Agregar verificación de tamaño en `recv()` en la función `handle_connections`
  - Implementar límites configurables para el tamaño de solicitudes
  - Validar la longitud del encabezado `Content-Length` antes de leer el cuerpo
- **Implementación:**
  - Recibir datos en bloques con verificación de tamaño total
  - Uso de variable global `g_max_request_size` para límites configurables
  - Validación de `Content-Length` usando función wrapper `strcasestr_public`
  - Responder con `HTTP 413 Payload Too Large` para solicitudes que exceden límites

### 2. Gestión de Recursos y Memoria
- **Estado:** ✅ COMPLETADO
- **Prioridad:** Alta
- **Complejidad:** Baja
- **Descripción:** Validación de tamaños antes de copiar datos en el logging
- **Objetivo:** Prevenir desbordamientos de buffer
- **Tareas:**
  - Revisar todas las operaciones de copia de cadenas en la función `handle_connections`
  - Usar funciones seguras como `strncpy` en lugar de `strcpy`
  - Validar los tamaños de buffers antes de la copia de datos
- **Implementación:**
  - Verificación del tamaño de respuesta antes de la asignación de memoria
  - Limitación del tamaño copiado al valor máximo configurado (g_max_request_size)
  - Uso seguro de strncpy con tamaño controlado

---

## Fase 2: Optimizaciones de Media Prioridad y Baja a Media Complejidad

### 3. Sistema de Logging
- **Prioridad:** Media
- **Complejidad:** Baja
- **Descripción:** Filtrar información sensible antes de registrarla
- **Objetivo:** Aumentar la seguridad de la información registrada
- **Tareas:**
  - Implementar filtros para encabezados HTTP que contengan información sensible (tokens, contraseñas)
  - Agregar configuración para excluir ciertos tipos de datos del logging

### 4. Comunicación con Workers
- **Prioridad:** Media
- **Complejidad:** Media
- **Descripción:** Agregar mecanismos para detectar workers inactivos o lentos
- **Objetivo:** Prevenir bloqueos causados por workers inactivos
- **Tareas:**
  - Implementar timeouts configurables para la comunicación con workers
  - Agregar mecanismos de detección de workers lentos
  - Implementar lógica para aislar workers que no responden

---

## Fase 3: Optimizaciones de Alta Prioridad y Media a Alta Complejidad

### 5. Uso de select/epoll en lugar de accept con timeout
- **Prioridad:** Alta
- **Complejidad:** Alta
- **Descripción:** Implementar sistema basado en `epoll` para manejar múltiples conexiones
- **Objetivo:** Mejorar la escalabilidad del servidor
- **Tareas:**
  - Reescribir la función `handle_connections` para usar `epoll`
  - Implementar manejo de múltiples descriptores de archivo
  - Adaptar el código para sistemas no Linux (kqueue, select)
  - Probar la implementación con alta carga de conexiones

### 6. Manejo de Workers Inactivos
- **Prioridad:** Media
- **Complejidad:** Media
- **Descripción:** Implementar sistema de eventos/colas para notificar la muerte de workers
- **Objetivo:** Reducir la sobrecarga en el hilo principal
- **Tareas:**
  - Crear una cola de eventos para notificaciones de workers
  - Implementar hilo separado para recreación de workers
  - Actualizar la lógica de monitoreo para usar estructuras concurrentes

---

## Fase 4: Optimizaciones de Media Prioridad y Alta Complejidad

### 7. Gestión de Procesos Workers
- **Prioridad:** Media
- **Complejidad:** Alta
- **Descripción:** Implementar algoritmo de selección de workers más eficiente
- **Objetivo:** Distribuir la carga de trabajo de manera más equilibrada
- **Tareas:**
  - Implementar un sistema de conteo de solicitudes por worker
  - Desarrollar algoritmo de asignación basado en la carga actual
  - Agregar sistema de creación de workers por lotes bajo demanda

### 8. Logging Asíncrono
- **Prioridad:** Baja
- **Complejidad:** Media
- **Descripción:** Implementar logging asíncrono en una cola separada
- **Objetivo:** Desacoplar el logging del hilo principal de conexión
- **Tareas:**
  - Crear una cola circular para mensajes de log
  - Implementar hilo dedicado para escritura de logs
  - Asegurar consistencia en la escritura bajo alta carga

---

## Timeline Estimado

### Fase 1 (Semana 1-2)
- ✅ Validación y Seguridad de Solicitudes [COMPLETADO]
- ✅ Gestión de Recursos y Memoria [COMPLETADO]

### Fase 2 (Semana 3-4)
- Sistema de Logging
- Comunicación con Workers

### Fase 3 (Semana 5-8)
- Uso de select/epoll
- Manejo de Workers Inactivos

### Fase 4 (Semana 9-12)
- Gestión de Procesos Workers
- Logging Asíncrono

---

## Consideraciones Adicionales

- Cada fase debe ser probada exhaustivamente antes de pasar a la siguiente
- Se recomienda implementar pruebas de rendimiento y carga después de cada fase
- Es importante mantener la compatibilidad con versiones anteriores durante la implementación
- Se debe documentar cada cambio para facilitar la integración y mantenimiento