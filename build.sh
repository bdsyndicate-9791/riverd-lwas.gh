#!/bin/bash

# Script de compilación para RiverD LWAS (Linux WEB Application Server)

# Colores para la salida
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${YELLOW}Compilando RiverD LWAS (Linux WEB Application Server)...${NC}"

# Verificar si gcc está instalado
if ! command -v gcc &> /dev/null; then
    echo -e "${RED}Error: gcc no está instalado.${NC}"
    echo "Por favor instale gcc antes de continuar."
    exit 1
fi

# Verificar si make está instalado
if ! command -v make &> /dev/null; then
    echo -e "${YELLOW}Advertencia: make no está instalado.${NC}"
    echo "Intentando compilar directamente con gcc..."

    # Compilar el programa directamente con gcc
    gcc -D_GNU_SOURCE -o riverd riverd.c logging.c resource_control.c utils.c config.c -Wall -Wextra -std=c99

    if [ $? -eq 0 ]; then
        echo -e "${GREEN}Compilación directa exitosa!${NC}"
        echo -e "${GREEN}Ejecutable generado: riverd${NC}"
    else
        echo -e "${RED}Error durante la compilación directa.${NC}"
        exit 1
    fi
else
    # Usar make si está disponible
    make

    if [ $? -eq 0 ]; then
        echo -e "${GREEN}Compilación con make exitosa!${NC}"
        echo -e "${GREEN}Ejecutable generado: riverd${NC}"
    else
        echo -e "${RED}Error durante la compilación con make.${NC}"
        exit 1
    fi
fi

# Verificar si el archivo de configuración existe
if [ ! -f "server_config.ini" ]; then
    echo -e "${YELLOW}Advertencia: No se encontró server_config.ini${NC}"
    echo -e "${YELLOW}Se usará la configuración por defecto.${NC}"
fi

echo -e "\n${GREEN}Para ejecutar el servidor:${NC}"
echo -e "${GREEN}  ./riverd [puerto] [ruta_worker] [num_workers]${NC}"
echo -e "\n${GREEN}Ejemplos:${NC}"
echo -e "${GREEN}  ./riverd                    # Puerto 8080, worker por defecto, workers automáticos${NC}"
echo -e "${GREEN}  ./riverd 9000               # Puerto 9000, worker por defecto, workers automáticos${NC}"
echo -e "${GREEN}  ./riverd 9000 worker.py 4   # Puerto 9000, worker Python, 4 workers${NC}"

echo -e "\n${GREEN}Para limpiar archivos compilados:${NC}"
echo -e "${GREEN}  make clean${NC}"

echo -e "\n${GREEN}Para ver más opciones de compilación, consulte COMPILACION.md${NC}"