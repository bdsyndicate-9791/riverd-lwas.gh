#!/bin/bash
# valgrind_setup.sh
# Script para configurar y ejecutar RiverD con Valgrind para analizar el módulo multipart

echo "Configurando entorno para Valgrind..."
echo

# Crear directorios necesarios
mkdir -p testings-worker/logs
mkdir -p testings-worker/reports
mkdir -p testings-worker/temp

# Verificar si Valgrind está instalado
if ! command -v valgrind &> /dev/null; then
    echo "ERROR: Valgrind no está instalado."
    echo "Instale valgrind con: sudo apt-get install valgrind"
    exit 1
else
    echo "✓ Valgrind está instalado"
fi

# Verificar si el binario riverd existe
if [ ! -f "./riverd" ]; then
    echo "ERROR: No se encuentra el binario riverd"
    exit 1
else
    echo "✓ Binario riverd encontrado"
fi

# Mostrar información de compilación de valgrind
echo "Versión de Valgrind:"
valgrind --version
echo

echo "Configuración completa para pruebas con Valgrind"
echo "Archivos de reporte se guardarán en: testings-worker/reports/"
echo