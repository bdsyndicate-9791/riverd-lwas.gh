#!/bin/bash
# script de prueba para subida de archivos multipart

# Crear archivo de prueba
echo "Archivo de prueba para subida multipart" > /tmp/test_file_for_upload.txt

# Hacer una solicitud multipart
curl -X POST \
  -F "file=@/tmp/test_file_for_upload.txt" \
  -F "description=Prueba de funcionalidad multipart" \
  -F "category=testing" \
  http://localhost:8080/upload

# Mostrar directorio temporal para ver si se crearon archivos
echo ""
echo "Contenido del directorio temporal (si fue creado):"
ls -la testings-worker/temp_uploads/ 2>/dev/null || echo "No existe directorio temporal o no tiene archivos"