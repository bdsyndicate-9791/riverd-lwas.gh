#!/bin/bash
# valgrind_analysis.sh
# Script para ejecutar RiverD con Valgrind y analizar el módulo multipart

echo "=== Análisis con Valgrind - Módulo Multipart ==="
echo

# Verificar que Valgrind esté instalado
if ! command -v valgrind &> /dev/null; then
    echo "ERROR: Valgrind no está instalado"
    exit 1
fi

# Crear directorio para reports
mkdir -p testings-worker/reports

# Asegurar que no hay procesos anteriores
pkill -f "riverd" 2>/dev/null || true
sleep 1

# Nombre del archivo de reporte
REPORT_FILE="testings-worker/reports/valgrind_report_$(date +%Y%m%d_%H%M%S).log"

echo "Ejecutando RiverD con Valgrind..."
echo "Reporte se guardará en: $REPORT_FILE"
echo

# Ejecutar RiverD con Valgrind para detectar errores de memoria
valgrind \
    --tool=memcheck \
    --leak-check=full \
    --show-leak-kinds=all \
    --track-origins=yes \
    --verbose \
    --log-file="$REPORT_FILE" \
    ./riverd -c testings-worker/server_config_valgrind.ini &
    
SERVER_PID=$!
echo "Servidor RiverD con Valgrind iniciado con PID: $SERVER_PID"

# Esperar a que el servidor esté listo (tiempo mayor porque Valgrind ralentiza la ejecución)
sleep 10

# Verificar que esté corriendo
if kill -0 $SERVER_PID 2>/dev/null; then
    echo "✓ Servidor con Valgrind corriendo"
else
    echo "✗ Servidor con Valgrind no corriendo"
    # Ver el reporte para ver qué pasó
    if [ -f "$REPORT_FILE" ]; then
        echo "Contenido del reporte:"
        tail -50 "$REPORT_FILE"
    fi
    exit 1
fi

# Realizar una operación simple para provocar el uso del módulo multipart
echo "Realizando solicitud multipart para probar el módulo..."
curl -X POST \
  -F "file=@testings-worker/uploads/test_file_1.txt" \
  -F "descripcion=Prueba con Valgrind" \
  http://localhost:8080/upload \
  --max-time 15

CURL_RESULT=$?
echo "Resultado de curl: $CURL_RESULT"

# Esperar un poco para que el procesamiento se complete
sleep 3

# Detener el servidor
echo "Deteniendo servidor con Valgrind..."
kill $SERVER_PID 2>/dev/null

# Esperar a que se detenga
sleep 3

# Verificar que se detuvo
if kill -0 $SERVER_PID 2>/dev/null; then
    kill -9 $SERVER_PID 2>/dev/null
    echo "Servidor detenido forzosamente"
else
    echo "Servidor detenido correctamente"
fi

# Esperar un momento para que Valgrind termine de generar el reporte
sleep 2

# Mostrar el tamaño del reporte
if [ -f "$REPORT_FILE" ]; then
    echo "Reporte de Valgrind generado con éxito:"
    ls -la "$REPORT_FILE"
    
    # Mostrar las últimas líneas relevantes del reporte
    echo "Resumen del reporte de Valgrind:"
    echo "=================="
    grep -A 10 -B 10 "definitely lost\|possibly lost\|still reachable\|ERROR SUMMARY" "$REPORT_FILE" || echo "No se encontraron errores de memoria"
    echo "=================="
else
    echo "No se generó el reporte de Valgrind"
fi

echo
echo "Análisis con Valgrind completado"
echo "Reporte completo en: $REPORT_FILE"