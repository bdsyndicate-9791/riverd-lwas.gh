#!/bin/bash
# test_acceptance.sh
# Script para probar la aceptación de archivos por el módulo multipart

echo "=== Prueba de Aceptación de Archivos Multipart ==="
echo

# Crear archivos de prueba
echo "Creando archivos de prueba..."
echo "Contenido del archivo de prueba 1" > testings-worker/uploads/test_file_1.txt
echo "Contenido del archivo de prueba 2" > testings-worker/uploads/test_file_2.txt
echo '{"nombre": "archivo de prueba", "valor": 123}' > testings-worker/uploads/test_json.json

echo "Archivos de prueba creados:"
ls -la testings-worker/uploads/
echo

# Asegurar que no hay procesos anteriores del servidor
pkill -f "riverd" 2>/dev/null || true
sleep 1

# Iniciar el servidor RiverD
echo "Iniciando servidor RiverD..."
./riverd -c testings-worker/server_config_valgrind.ini &
SERVER_PID=$!
echo "Servidor iniciado con PID: $SERVER_PID"

# Esperar a que el servidor esté listo
sleep 3

# Verificar que el servidor está corriendo
if kill -0 $SERVER_PID 2>/dev/null; then
    echo "✓ Servidor corriendo en el puerto 8080"
else
    echo "✗ Servidor no está corriendo"
    exit 1
fi

# Verificar que el directorio temporal existe
if [ -d "testings-worker/temp" ]; then
    echo "✓ Directorio temporal existe"
else
    echo "✗ Directorio temporal no existe"
fi

# Realizar solicitud multipart con archivos
echo "Realizando solicitud multipart con archivos de prueba..."
curl -X POST \
  -F "file1=@testings-worker/uploads/test_file_1.txt" \
  -F "file2=@testings-worker/uploads/test_file_2.txt" \
  -F "metadata=@testings-worker/uploads/test_json.json" \
  -F "descripcion=Prueba de módulo multipart" \
  -F "categoria=documentos" \
  http://localhost:8080/upload \
  -H "User-Agent: Multipart-Test-Client/1.0" \
  -H "Accept: application/json" \
  --max-time 10

CURL_RESULT=$?
echo "Código de retorno de curl: $CURL_RESULT"

# Esperar un momento para que el servidor procese la solicitud
sleep 2

# Verificar directorio temporal para ver si archivos se almacenaron
echo "Contenido del directorio temporal:"
ls -la testings-worker/temp/ 2>/dev/null || echo "Directorio temporal vacío o no existe"

# Verificar contenido de logs
echo "Contenido de logs (últimas 20 líneas):"
tail -20 testings-worker/logs/server.log 2>/dev/null || echo "No hay logs aún o no existe archivo de log"

# Detener el servidor
echo "Deteniendo servidor..."
kill $SERVER_PID 2>/dev/null

# Esperar para que se detenga
sleep 2

# Verificar que proceso se detuvo
if kill -0 $SERVER_PID 2>/dev/null; then
    kill -9 $SERVER_PID 2>/dev/null
    echo "Servidor finalizado forzosamente"
else
    echo "Servidor detenido correctamente"
fi

echo
echo "=== Prueba de Aceptación Completada ==="