#!/bin/bash
# main_multipart_test.sh
# Script principal para ejecutar todas las pruebas del módulo multipart

echo "==========================================="
echo "PRUEBA COMPLETA DEL MÓDULO MULTIPART RIVERD"
echo "==========================================="
echo

# Dar permisos de ejecución a todos los scripts
chmod +x testings-worker/scripts/*.sh

# 1. Verificación del entorno
echo "1. VERIFICANDO ENTORNO..."
echo "--------------------------"
bash testings-worker/scripts/valgrind_setup.sh
echo

# 2. Verificación del directorio temporal
echo "2. VERIFICANDO DIRECTORIO TEMPORAL..."
echo "-------------------------------------"
bash testings-worker/scripts/verify_temp_dir.sh
echo

# 3. Verificación de archivos temporales
echo "3. VERIFICANDO ALMACENAMIENTO DE ARCHIVOS TEMPORALES..."
echo "-------------------------------------------------------"
bash testings-worker/scripts/verify_temp_files.sh
echo

# 4. Prueba de aceptación de archivos
echo "4. PRUEBA DE ACEPTACIÓN DE ARCHIVOS..."
echo "----------------------------------------"
bash testings-worker/scripts/test_acceptance.sh
echo

# 5. Verificación de headers al worker
echo "5. VERIFICANDO HEADERS AL WORKER..."
echo "------------------------------------"
bash testings-worker/scripts/verify_worker_headers.sh
echo

# 6. Análisis con Valgrind
echo "6. ANÁLISIS CON VALGRIND..."
echo "-----------------------------"
bash testings-worker/scripts/valgrind_analysis.sh
echo

# 7. Documentación de resultados
echo "7. DOCUMENTANDO RESULTADOS..."
echo "------------------------------"
bash testings-worker/scripts/document_results.sh
echo

echo "==========================================="
echo "PRUEBA COMPLETE DEL MÓDULO MULTIPART FINALIZADA"
echo "==========================================="
echo

# Resumen
echo "RESUMEN DE COMPONENTES:"
echo "- Configuración: testings-worker/server_config_valgrind.ini"
echo "- Worker de prueba: testings-worker/test_multipart_worker.php" 
echo "- Archivos de prueba: testings-worker/uploads/"
echo "- Directorio temporal: testings-worker/temp/"
echo "- Scripts de prueba: testings-worker/scripts/"
echo "- Reportes: testings-worker/reports/"
echo "- Logs: testings-worker/logs/"
echo

echo "¡Prueba completada! Revisa los resultados en los archivos generados."