#!/bin/bash

# Script de pruebas para el sistema de control de subida de archivos

echo "=== Iniciando pruebas de subida de archivos para RiverD ==="
echo

# Test 1: Solicitud GET normal
echo "Test 1: Solicitud GET normal"
curl -s -o /tmp/test_response.txt -w "Status: %{http_code}\n" "http://localhost:7072/status"
echo "Respuesta: $(head -c 200 /tmp/test_response.txt)"
echo

# Test 2: Subida de archivo pequeño
echo "Test 2: Subida de archivo pequeño (dentro de límites)"
echo "Creando archivo de prueba pequeño..."
echo "Este es un archivo de prueba pequeño." > /tmp/small_test.txt
curl -s -o /tmp/test_response.txt -w "Status: %{http_code}\n" -X POST -F "file=@/tmp/small_test.txt" "http://localhost:7072/upload"
echo "Respuesta: $(head -c 200 /tmp/test_response.txt)"
echo

# Test 3: Subida de archivo grande (dentro del límite)
echo "Test 3: Subida de archivo grande (dentro del límite de 2MB)"
echo "Creando archivo de prueba grande (~1MB)..."
dd if=/dev/zero of=/tmp/big_test.txt bs=1M count=1 2>/dev/null
curl -s -o /tmp/test_response.txt -w "Status: %{http_code}\n" -X POST -F "file=@/tmp/big_test.txt" "http://localhost:7072/upload"
echo "Respuesta: $(head -c 200 /tmp/test_response.txt)"
echo

# Test 4: Subida de archivo que excede el límite
echo "Test 4: Subida de archivo que excede el límite de 2MB"
echo "Creando archivo de prueba muy grande (~3MB)..."
dd if=/dev/zero of=/tmp/very_big_test.txt bs=1M count=3 2>/dev/null
echo "Enviando solicitud (debería ser rechazada por el servidor)..."
curl -s -o /tmp/test_response.txt -w "Status: %{http_code}\n" -X POST -F "file=@/tmp/very_big_test.txt" "http://localhost:7072/upload"
echo "Respuesta: $(head -c 200 /tmp/test_response.txt)"
echo

# Test 5: Subida múltiple de archivos dentro de los límites
echo "Test 5: Subida múltiple de archivos (dentro de límite de 3 archivos)"
echo "Creando archivos de prueba..."
echo "Primer archivo" > /tmp/multi1.txt
echo "Segundo archivo" > /tmp/multi2.txt
echo "Tercer archivo" > /tmp/multi3.txt
curl -s -o /tmp/test_response.txt -w "Status: %{http_code}\n" -X POST \
  -F "file1=@/tmp/multi1.txt" \
  -F "file2=@/tmp/multi2.txt" \
  -F "file3=@/tmp/multi3.txt" \
  "http://localhost:7072/upload"
echo "Respuesta: $(head -c 200 /tmp/test_response.txt)"
echo

# Test 6: Subida múltiple de archivos excediendo el límite
echo "Test 6: Subida múltiple de archivos (excediendo límite de 3 archivos)"
echo "Creando archivos de prueba..."
echo "Primer archivo" > /tmp/over1.txt
echo "Segundo archivo" > /tmp/over2.txt
echo "Tercer archivo" > /tmp/over3.txt
echo "Cuarto archivo" > /tmp/over4.txt
curl -s -o /tmp/test_response.txt -w "Status: %{http_code}\n" -X POST \
  -F "file1=@/tmp/over1.txt" \
  -F "file2=@/tmp/over2.txt" \
  -F "file3=@/tmp/over3.txt" \
  -F "file4=@/tmp/over4.txt" \
  "http://localhost:7072/upload"
echo "Respuesta: $(head -c 200 /tmp/test_response.txt)"
echo

# Test 7: Subida de archivo con tipo no permitido
echo "Test 7: Subida de archivo con tipo no permitido (.exe)"
echo "Creando archivo .exe de prueba..."
echo "Archivo ejecutable falso para prueba" > /tmp/malicious.exe
curl -s -o /tmp/test_response.txt -w "Status: %{http_code}\n" -X POST -F "file=@/tmp/malicious.exe" "http://localhost:7072/upload"
echo "Respuesta: $(head -c 200 /tmp/test_response.txt)"
echo

# Limpiar archivos de prueba
rm -f /tmp/small_test.txt /tmp/big_test.txt /tmp/very_big_test.txt
rm -f /tmp/multi*.txt /tmp/over*.txt /tmp/malicious.exe /tmp/test_response.txt

echo "=== Pruebas completadas ==="