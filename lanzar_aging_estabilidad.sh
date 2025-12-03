#!/bin/bash

# Lanzar 25 instancias en segundo plano de cada AGING con prioridad 20

SCRIPTS_DIR="/home/utnso/tp-2025-2c-Forky-2.0/scripts"
LOG_DIR="/tmp/aging_logs"
mkdir -p "$LOG_DIR"

echo "=========================================="
echo " LANZANDO 25 INSTANCIAS DE CADA AGING"
echo " PRIORIDAD = 20"
echo " TOTAL = 100 QUERIES"
echo "=========================================="
echo ""

for script in AGING_1 AGING_2 AGING_3 AGING_4
do
    echo ">>> Lanzando 25 instancias de $script..."

    for i in $(seq 1 25)
    do
        ./query.sh "$SCRIPTS_DIR/$script" 20 \
            > "$LOG_DIR/${script}_${i}.log" 2>&1 &
    done
done

echo ""
echo "✓ Las 100 queries fueron lanzadas en segundo plano."
echo "Logs en: $LOG_DIR/"
echo ""
