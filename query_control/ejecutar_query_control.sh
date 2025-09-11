#!/bin/bash

# Script para ejecutar Query Control con parámetros predefinidos

# Parámetros predefinidos
CONFIG_FILE="query.config"
QUERY_FILE="query_instrucciones.txt"
PRIORIDAD="1"

# Verificar argumentos opcionales
if [ $# -eq 3 ]; then
    CONFIG_FILE=$1
    QUERY_FILE=$2
    PRIORIDAD=$3
elif [ $# -eq 2 ]; then
    QUERY_FILE=$1
    PRIORIDAD=$2
elif [ $# -eq 1 ]; then
    PRIORIDAD=$1
elif [ $# -gt 3 ]; then
    echo "Uso: $0 [prioridad] [query_file] [config_file]"
    echo "O simplemente: $0 (usa query.config, query_instrucciones.txt y prioridad 1 por defecto)"
    echo ""
    echo "Ejemplos:"
    echo "  $0                              # Usa valores por defecto"
    echo "  $0 5                            # Solo cambia prioridad"
    echo "  $0 mi_query.txt 3              # Cambia query file y prioridad"
    echo "  $0 query.config mi_query.txt 2 # Especifica todos los parámetros"
    exit 1
fi

echo "========================================="
echo "       EJECUTANDO QUERY CONTROL"
echo "========================================="
echo "Archivo de configuración: $CONFIG_FILE"
echo "Archivo de query: $QUERY_FILE"
echo "Prioridad: $PRIORIDAD"
echo "========================================="

# Verificar que existe el archivo de configuración
if [ ! -f "$CONFIG_FILE" ]; then
    echo "❌ Error: No se encontró el archivo de configuración: $CONFIG_FILE"
    exit 1
fi

# Verificar que existe el archivo de query
if [ ! -f "$QUERY_FILE" ]; then
    echo "❌ Error: No se encontró el archivo de query: $QUERY_FILE"
    exit 1
fi

# Verificar que la prioridad es un número válido
if ! [[ "$PRIORIDAD" =~ ^[0-9]+$ ]]; then
    echo "❌ Error: La prioridad debe ser un número entero positivo"
    exit 1
fi

# Verificar que existe el binario
if [ ! -f "./bin/query_control" ]; then
    echo "❌ Error: No se encontró el binario ./bin/query_control"
    echo "💡 Ejecuta primero: ../compilar_todo.sh"
    exit 1
fi

echo "🚀 Iniciando Query Control..."
echo ""

# Ejecutar el Query Control
./bin/query_control "$CONFIG_FILE" "$QUERY_FILE" "$PRIORIDAD"

echo ""
echo "========================================="
echo "     QUERY CONTROL FINALIZADO"
echo "========================================="
