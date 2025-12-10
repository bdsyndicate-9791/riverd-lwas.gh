#!/bin/bash
# verify_temp_dir.sh
# Script para verificar la creación y funcionamiento del directorio temporal

echo "=== Verificación de Directorio Temporal ==="
echo

# Crear directorio temporal si no existe
mkdir -p testings-worker/temp
echo "Directorio temporal creado: testings-worker/temp"

# Verificar permisos
echo "Permisos del directorio temporal:"
ls -la testings-worker/ | grep temp
echo

# Verificar propiedad del directorio
echo "Información del directorio:"
stat testings-worker/temp/
echo

# Verificar que el directorio es usable
TEST_FILE="testings-worker/temp/test_write_"$$".tmp"
touch "$TEST_FILE"
if [ $? -eq 0 ]; then
    echo "✓ Directorio temporal es escribible"
    rm -f "$TEST_FILE"
else
    echo "✗ Directorio temporal no es escribible"
fi

# Verificar tamaño máximo de ruta para archivos temporales
echo "Ruta absoluta del directorio temporal:"
realpath testings-worker/temp/
echo

echo "=== Verificación de Directorio Temporal Completada ==="