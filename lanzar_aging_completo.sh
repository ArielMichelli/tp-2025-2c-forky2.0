#!/bin/bash

# Script para lanzar las 4 querys AGING simultáneamente con logs separados

echo "=========================================="
echo "LANZANDO 4 QUERYS AGING EN SIMULTÁNEO"
echo "=========================================="
echo ""
echo "Archivos de log que se generarán:"
echo "  - /tmp/aging_1_output.log (AGING_1 - OST_NFSMW:V1 - Prioridad 4)"
echo "  - /tmp/aging_2_output.log (AGING_2 - METROID_SERIES:V1 - Prioridad 3)"
echo "  - /tmp/aging_3_output.log (AGING_3 - YAKUZA_SERIES:V1 - Prioridad 5)"
echo "  - /tmp/aging_4_output.log (AGING_4 - ZELDA_SERIES:V1 - Prioridad 1 MÁXIMA)"
echo ""

# Limpiamos logs anteriores
rm -f /tmp/aging_*_output.log 2>/dev/null

# Lanzamos las 4 querys en background
echo "Lanzando AGING_1..."
./aging_1_con_log.sh &
PID1=$!

echo "Lanzando AGING_2..."
./aging_2_con_log.sh &
PID2=$!

echo "Lanzando AGING_3..."
./aging_3_con_log.sh &
PID3=$!

echo "Lanzando AGING_4..."
./aging_4_con_log.sh &
PID4=$!

echo ""
echo "✓ Las 4 querys están ejecutándose en background"
echo "  PIDs: $PID1, $PID2, $PID3, $PID4"
echo ""
echo "Esperando a que todas finalicen..."
echo "(Esto puede tomar varios minutos dependiendo del RETARDO_OPERACION)"
echo ""

# Esperamos a que todas terminen
wait $PID1
wait $PID2
wait $PID3
wait $PID4

echo ""
echo "=========================================="
echo "✓ TODAS LAS QUERYS FINALIZARON"
echo "=========================================="
echo ""
echo "Para ver los resultados, usa uno de estos comandos:"
echo ""
echo "  # Ver un log específico:"
echo "  cat /tmp/aging_1_output.log"
echo "  cat /tmp/aging_2_output.log"
echo "  cat /tmp/aging_3_output.log"
echo "  cat /tmp/aging_4_output.log"
echo ""
echo "  # Ver los últimos 20 READs de cada archivo:"
echo "  grep 'READ' /tmp/aging_1_output.log | tail -20"
echo "  grep 'READ' /tmp/aging_2_output.log | tail -20"
echo "  grep 'READ' /tmp/aging_3_output.log | tail -20"
echo "  grep 'READ' /tmp/aging_4_output.log | tail -20"
echo ""
echo "  # Ver archivo leído en cada query:"
echo "  for i in {1..4}; do echo \"=== AGING_\$i ===\"; grep -m1 'READ' /tmp/aging_\${i}_output.log; done"
echo ""
echo "  # O ejecuta el script de análisis completo:"
echo "  ./analizar_logs_aging.sh"
echo ""
