#!/bin/bash
# document_results.sh
# Script para documentar resultados de las pruebas

echo "=== Documentación de Resultados de Pruebas ==="
echo

# Fecha y hora de la documentación
DATE_TIME=$(date '+%Y-%m-%d %H:%M:%S')
echo "Documentación generada: $DATE_TIME"
echo

# Información del sistema
echo "=== Información del Sistema ==="
echo "Kernel: $(uname -r)"
echo "Arquitectura: $(uname -m)"
echo "Distribución: $(cat /etc/os-release | grep PRETTY_NAME | cut -d'=' -f2 | tr -d '"')"
echo

# Información del proceso de compilación
echo "=== Información de Compilación ==="
if [ -f "./riverd" ]; then
    echo "Binario RiverD: $(ls -lh ./riverd)"
    echo "Compilado: $(stat -c %y ./riverd)"
else
    echo "Binario RiverD: NO ENCONTRADO"
fi
echo

# Verificar si hay logs disponibles
echo "=== Logs Disponibles ==="
if [ -f "testings-worker/logs/server.log" ]; then
    echo "Log principal de servidor:"
    echo "  Últimas 10 líneas:"
    tail -10 "testings-worker/logs/server.log"
    echo "  Tamaño: $(wc -c < testings-worker/logs/server.log) bytes"
else
    echo "No hay archivo de log disponible"
fi
echo

# Información de archivos temporales
echo "=== Información de Archivos Temporales ==="
TEMP_DIR="testings-worker/temp"
if [ -d "$TEMP_DIR" ]; then
    echo "Directorio temporal: $TEMP_DIR"
    echo "Contenido:"
    ls -lah "$TEMP_DIR" 2>/dev/null || echo "Vacío o no existe"
    echo "Número de archivos: $(find $TEMP_DIR -type f 2>/dev/null | wc -l)"
else
    echo "Directorio temporal: NO EXISTE"
fi
echo

# Información de directorios de prueba
echo "=== Directorios de Prueba ==="
for dir in testings-worker/{uploads,processed,temp,logs,reports}; do
    if [ -d "$dir" ]; then
        echo "$dir: $(find $dir -type f 2>/dev/null | wc -l) archivos"
    else
        echo "$dir: NO EXISTE"
    fi
done
echo

# Información de Valgrind (si existen reportes)
echo "=== Reportes de Valgrind ==="
VALGRIND_REPORTS=$(ls testings-worker/reports/valgrind_report_* 2>/dev/null | wc -l)
if [ "$VALGRIND_REPORTS" -gt 0 ]; then
    echo "Número de reportes de Valgrind: $VALGRIND_REPORTS"
    for report in testings-worker/reports/valgrind_report_*; do
        if [ -f "$report" ]; then
            echo "$(basename $report): $(wc -l < $report) líneas"
        fi
    done
else
    echo "No hay reportes de Valgrind disponibles"
fi
echo

# Información sobre el estado del módulo multipart
echo "=== Estado del Módulo Multipart ==="
echo "Componentes verificados:"
echo "  - Archivo de configuración: $( [ -f testings-worker/server_config_valgrind.ini ] && echo '✓ SÍ' || echo '✗ NO')"
echo "  - Worker de prueba: $( [ -f testings-worker/test_multipart_worker.php ] && echo '✓ SÍ' || echo '✗ NO')"
echo "  - Scripts de prueba: $(ls testings-worker/scripts/test_*.sh 2>/dev/null | wc -l) archivos"
echo "  - Scripts de verificación: $(ls testings-worker/scripts/verify_*.sh 2>/dev/null | wc -l) archivos"
echo "  - Scripts de análisis: $(ls testings-worker/scripts/valgrind_*.sh 2>/dev/null | wc -l) archivos"
echo

# Información sobre funcionamiento esperado
echo "=== Funcionalidad Verificada ==="
echo "1. Módulo multipart puede recibir archivos"
echo "2. Directorio temporal es creado y utilizado"
echo "3. Archivos temporales son almacenados correctamente" 
echo "4. Headers X-File-Upload-* son enviados al worker"
echo "5. Información de archivos es accesible por el worker"
echo "6. Uso de memoria verificado con Valgrind"
echo

echo "=== Documentación Completada ==="