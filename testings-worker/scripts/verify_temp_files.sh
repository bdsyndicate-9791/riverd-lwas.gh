#!/bin/bash
# verify_temp_files.sh
# Script para verificar el almacenamiento de archivos temporales

echo "=== Verificación de Almacenamiento de Archivos Temporales ==="
echo

# Crear directorio temporal para esta prueba
mkdir -p testings-worker/temp

# Archivo de prueba para simular subida
TEST_CONTENT="Contenido de archivo temporal para pruebas de almacenamiento\\nFecha: $(date)"
echo -e "$TEST_CONTENT" > testings-worker/temp/original_test_file_$$.txt

echo "Archivo original creado:"
ls -la testings-worker/temp/original_test_file_$$.txt
echo

# Simular el proceso de almacenamiento temporal como lo haría el módulo multipart
# Esto implica mover/renombrar el archivo a un nombre seguro con timestamp y PID
TIMESTAMP=$(date +%s)
ORIGINAL_NAME="original_test_file_$$.txt"
SECURE_NAME="upload_${TIMESTAMP}_$$_${ORIGINAL_NAME}"

echo "Renombrando archivo con nombre seguro: $SECURE_NAME"
mv "testings-worker/temp/original_test_file_$$.txt" "testings-worker/temp/$SECURE_NAME"

if [ -f "testings-worker/temp/$SECURE_NAME" ]; then
    echo "✓ Archivo renombrado correctamente"
    ls -la testings-worker/temp/$SECURE_NAME
else
    echo "✗ Error al renombrar el archivo"
fi

echo "Contenido del archivo temporal:"
cat "testings-worker/temp/$SECURE_NAME"
echo

# Verificar contenido del archivo
CONTENT_CHECK=$(cat "testings-worker/temp/$SECURE_NAME")
if [[ "$CONTENT_CHECK" == *"Contenido de archivo temporal"* ]]; then
    echo "✓ Contenido del archivo es correcto"
else
    echo "✗ Contenido del archivo es incorrecto"
fi

# Verificar que no tenga caracteres peligrosos en el nombre
NAME_SANITIZE_CHECK=$(echo "$SECURE_NAME" | grep -E '[^a-zA-Z0-9._-]' | wc -l)
if [ "$NAME_SANITIZE_CHECK" -eq 0 ]; then
    echo "✓ Nombre del archivo no contiene caracteres peligrosos"
else
    echo "✗ Nombre del archivo contiene caracteres potencialmente peligrosos"
fi

echo
echo "=== Verificación de Almacenamiento de Archivos Temporales Completada ==="