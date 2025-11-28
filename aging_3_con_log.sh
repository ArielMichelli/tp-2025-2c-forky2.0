#!/bin/bash

# Script para ejecutar AGING_3 y redirigir output a archivo log

CONFIG_FILE="query.config"
QUERY_FILE="AGING_3"
PRIORIDAD="5"
LOG_FILE="/tmp/aging_3_output.log"

cd /home/utnso/tp-2025-2c-Forky-2.0/query_control || exit 1

echo "==========================================" > "$LOG_FILE"
echo "EJECUTANDO AGING_3 - Prioridad 5" >> "$LOG_FILE"
echo "Inicio: $(date)" >> "$LOG_FILE"
echo "==========================================" >> "$LOG_FILE"
echo "" >> "$LOG_FILE"

./bin/query_control "$CONFIG_FILE" "$QUERY_FILE" "$PRIORIDAD" >> "$LOG_FILE" 2>&1

echo "" >> "$LOG_FILE"
echo "==========================================" >> "$LOG_FILE"
echo "Fin: $(date)" >> "$LOG_FILE"
echo "==========================================" >> "$LOG_FILE"

echo "✓ AGING_3 completado. Ver log en: $LOG_FILE"
