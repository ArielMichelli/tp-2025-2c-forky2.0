#!/bin/bash

# Script para ejecutar AGING_4 y redirigir output a archivo log

CONFIG_FILE="query.config"
QUERY_FILE="AGING_4"
PRIORIDAD="1"
LOG_FILE="/tmp/aging_4_output.log"

cd /home/utnso/tp-2025-2c-Forky-2.0/query_control || exit 1

echo "==========================================" > "$LOG_FILE"
echo "EJECUTANDO AGING_4 - Prioridad 1 (MÁXIMA)" >> "$LOG_FILE"
echo "Inicio: $(date)" >> "$LOG_FILE"
echo "==========================================" >> "$LOG_FILE"
echo "" >> "$LOG_FILE"

./bin/query_control "$CONFIG_FILE" "$QUERY_FILE" "$PRIORIDAD" >> "$LOG_FILE" 2>&1

echo "" >> "$LOG_FILE"
echo "==========================================" >> "$LOG_FILE"
echo "Fin: $(date)" >> "$LOG_FILE"
echo "==========================================" >> "$LOG_FILE"

echo "✓ AGING_4 completado. Ver log en: $LOG_FILE"
