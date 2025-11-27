#!/bin/bash

# Script para analizar los logs de las queries AGING y detectar problemas

# Colores para output
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
MAGENTA='\033[0;35m'
NC='\033[0m' # No Color

echo -e "${BLUE}╔════════════════════════════════════════════════════════════════════╗${NC}"
echo -e "${BLUE}║              ANÁLISIS DE LOGS - QUERIES AGING                      ║${NC}"
echo -e "${BLUE}╚════════════════════════════════════════════════════════════════════╝${NC}\n"

# Buscar logs más recientes
WORKER1_LOG=$(ls -t worker/worker.log 2>/dev/null | head -1)
WORKER2_LOG=$(ls -t worker/worker2.log 2>/dev/null | head -1)
MASTER_LOG=$(ls -t master/master.log 2>/dev/null | head -1)
STORAGE_LOG=$(ls -t storage/storage.log 2>/dev/null | head -1)

if [ ! -f "$WORKER1_LOG" ]; then
    WORKER1_LOG="worker/worker.log"
fi

echo -e "${CYAN}📂 Logs a analizar:${NC}"
echo -e "   Worker 1: ${YELLOW}$WORKER1_LOG${NC}"
echo -e "   Worker 2: ${YELLOW}$WORKER2_LOG${NC}"
echo -e "   Master: ${YELLOW}$MASTER_LOG${NC}"
echo -e "   Storage: ${YELLOW}$STORAGE_LOG${NC}\n"

# Verificar qué archivos se están leyendo
echo -e "${MAGENTA}╔════════════════════════════════════════════════════════════════════╗${NC}"
echo -e "${MAGENTA}║           ARCHIVOS LEÍDOS (últimos 100 READs en Workers)          ║${NC}"
echo -e "${MAGENTA}╚════════════════════════════════════════════════════════════════════╝${NC}\n"

if [ -f "$WORKER1_LOG" ]; then
    echo -e "${CYAN}Worker 1:${NC}"
    grep -i "READ.*:V1" "$WORKER1_LOG" 2>/dev/null | tail -100 | \
        sed 's/.*File=\([^ ]*\).*/  \1/' | sort | uniq -c | sort -rn
fi

echo ""

if [ -f "$WORKER2_LOG" ]; then
    echo -e "${CYAN}Worker 2:${NC}"
    grep -i "READ.*:V1" "$WORKER2_LOG" 2>/dev/null | tail -100 | \
        sed 's/.*File=\([^ ]*\).*/  \1/' | sort | uniq -c | sort -rn
fi

echo ""

# Verificar queries recibidas por el Master
echo -e "${MAGENTA}╔════════════════════════════════════════════════════════════════════╗${NC}"
echo -e "${MAGENTA}║              QUERIES RECIBIDAS POR EL MASTER                       ║${NC}"
echo -e "${MAGENTA}╚════════════════════════════════════════════════════════════════════╝${NC}\n"

if [ -f "$MASTER_LOG" ]; then
    echo -e "${CYAN}Últimas 10 queries recibidas:${NC}"
    grep "Solicitud de ejecución de Query" "$MASTER_LOG" 2>/dev/null | tail -10 | \
        sed 's/.*Query: \([^,]*\), prioridad: \([0-9]*\).*/  Query: \1 (prioridad \2)/'
fi

echo ""

# Verificar asignaciones de Workers
echo -e "${MAGENTA}╔════════════════════════════════════════════════════════════════════╗${NC}"
echo -e "${MAGENTA}║           ASIGNACIONES DE QUERIES A WORKERS                        ║${NC}"
echo -e "${MAGENTA}╚════════════════════════════════════════════════════════════════════╝${NC}\n"

if [ -f "$MASTER_LOG" ]; then
    echo -e "${CYAN}Últimas 10 asignaciones:${NC}"
    grep "Se asignó la Query" "$MASTER_LOG" 2>/dev/null | tail -10 | \
        sed 's/.*Query \([0-9]*\).*Worker \([0-9]*\).*/  Query \1 → Worker \2/'
fi

echo ""

# Verificar archivos en Storage
echo -e "${MAGENTA}╔════════════════════════════════════════════════════════════════════╗${NC}"
echo -e "${MAGENTA}║              ARCHIVOS LEÍDOS EN STORAGE                            ║${NC}"
echo -e "${MAGENTA}╚════════════════════════════════════════════════════════════════════╝${NC}\n"

if [ -f "$STORAGE_LOG" ]; then
    echo -e "${CYAN}Últimos 100 READs procesados:${NC}"
    grep "READ:.*/" "$STORAGE_LOG" 2>/dev/null | tail -100 | \
        sed 's/.*READ: \([^ ]*\).*/  \1/' | sort | uniq -c | sort -rn
fi

echo ""

# Verificar si hay errores
echo -e "${MAGENTA}╔════════════════════════════════════════════════════════════════════╗${NC}"
echo -e "${MAGENTA}║                    ERRORES DETECTADOS                              ║${NC}"
echo -e "${MAGENTA}╚════════════════════════════════════════════════════════════════════╝${NC}\n"

ERRORES_ENCONTRADOS=0

for log in "$WORKER1_LOG" "$WORKER2_LOG" "$MASTER_LOG" "$STORAGE_LOG"; do
    if [ -f "$log" ]; then
        ERRORES=$(grep -i "error\|ERROR" "$log" 2>/dev/null | tail -5)
        if [ ! -z "$ERRORES" ]; then
            echo -e "${YELLOW}En $log:${NC}"
            echo "$ERRORES" | head -3
            echo ""
            ERRORES_ENCONTRADOS=1
        fi
    fi
done

if [ $ERRORES_ENCONTRADOS -eq 0 ]; then
    echo -e "${GREEN}✓ No se encontraron errores recientes${NC}\n"
fi

# Resumen
echo -e "${BLUE}╔════════════════════════════════════════════════════════════════════╗${NC}"
echo -e "${BLUE}║                         DIAGNÓSTICO                                ║${NC}"
echo -e "${BLUE}╚════════════════════════════════════════════════════════════════════╝${NC}\n"

# Contar archivos únicos leídos
ARCHIVOS_UNICOS=0
if [ -f "$WORKER1_LOG" ] && [ -f "$WORKER2_LOG" ]; then
    ARCHIVOS_UNICOS=$(grep -h "READ.*File=" "$WORKER1_LOG" "$WORKER2_LOG" 2>/dev/null | \
        sed 's/.*File=\([^ ]*\).*/\1/' | sort -u | wc -l)
fi

echo -e "${CYAN}Archivos únicos leídos:${NC} $ARCHIVOS_UNICOS"

if [ $ARCHIVOS_UNICOS -eq 1 ]; then
    echo -e "${RED}⚠️  PROBLEMA DETECTADO: Solo se está leyendo de 1 archivo${NC}"
    echo -e "${YELLOW}   Esto indica que las queries no se están diferenciando correctamente${NC}"
elif [ $ARCHIVOS_UNICOS -ge 4 ]; then
    echo -e "${GREEN}✓ Se están leyendo múltiples archivos (esperado: 4)${NC}"
else
    echo -e "${YELLOW}⚠️  Se están leyendo $ARCHIVOS_UNICOS archivos (esperado: 4)${NC}"
fi

echo ""
