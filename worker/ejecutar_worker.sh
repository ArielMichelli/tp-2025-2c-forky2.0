#!/bin/bash

# Script para ejecutar el Worker con parámetros predefinidos

# Parámetros predefinidos
CONFIG_FILE="worker.config"
WORKER_ID="001"

# Verificar si se pasaron argumentos opcionales
if [ $# -eq 2 ]; then
    CONFIG_FILE=$1
    WORKER_ID=$2
elif [ $# -eq 1 ]; then
    WORKER_ID=$1
elif [ $# -gt 2 ]; then
    echo "Uso: $0 [ID_Worker] [archivo_config]"
    echo "O simplemente: $0 (usa worker.config y W001 por defecto)"
    echo "Ejemplo: $0 W002"
    echo "Ejemplo: $0 W003 worker.config"
    exit 1
fi

echo "Iniciando Worker..."
echo "Archivo de configuración: $CONFIG_FILE"
echo "Worker ID: $WORKER_ID"

# Verificar que existe el archivo de configuración
if [ ! -f "$CONFIG_FILE" ]; then
    echo "Error: No se encontró el archivo de configuración: $CONFIG_FILE"
    exit 1
fi

# Verificar que existe el binario
if [ ! -f "./bin/worker" ]; then
    echo "Error: No se encontró el binario ./bin/worker"
    echo "Ejecuta 'make' primero para compilar el proyecto"
    exit 1
fi

# Ejecutar el Worker
./bin/worker "$CONFIG_FILE" "$WORKER_ID"
