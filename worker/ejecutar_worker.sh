#!/bin/bash

# Script de ejemplo para ejecutar el Worker

# Verificar argumentos
if [ $# -ne 2 ]; then
    echo "Uso: $0 [archivo_config] [ID_Worker]"
    echo "Ejemplo: $0 worker.config W001"
    exit 1
fi

CONFIG_FILE=$1
WORKER_ID=$2

echo "Iniciando Worker..."
echo "Archivo de configuración: $CONFIG_FILE"
echo "Worker ID: $WORKER_ID"

# Ejecutar el Worker
./bin/worker "$CONFIG_FILE" "$WORKER_ID"
