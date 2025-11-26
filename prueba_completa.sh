#!/bin/bash

# ============================================================================
# PRUEBA COMPLETA DE PLANIFICACIÓN
# ============================================================================
# Parte 1: FIFO (con FRESH_START=TRUE)
# Parte 2: PRIORIDADES con AGING (con FRESH_START=FALSE)
# ============================================================================

# Colores
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
MAGENTA='\033[0;35m'
NC='\033[0m'

ROOT_DIR="/home/utnso/tp-2025-2c-Forky-2.0"

echo -e "${MAGENTA}╔════════════════════════════════════════════════════════════╗${NC}"
echo -e "${MAGENTA}║                                                            ║${NC}"
echo -e "${MAGENTA}║        PRUEBA COMPLETA DE PLANIFICACIÓN - TP               ║${NC}"
echo -e "${MAGENTA}║                                                            ║${NC}"
echo -e "${MAGENTA}╚════════════════════════════════════════════════════════════╝${NC}"

echo -e "\n${BLUE}════════════════════════════════════════════════════════════${NC}"
echo -e "${BLUE}                    PARTE 1: FIFO                           ${NC}"
echo -e "${BLUE}════════════════════════════════════════════════════════════${NC}"

echo -e "\n${YELLOW}📋 Configuración Parte 1:${NC}"
echo -e "   • Master: ALGORITMO_PLANIFICACION=FIFO"
echo -e "   • Storage: FRESH_START=TRUE (borra todo y empieza limpio)"
echo -e "   • Workers: 2 Workers (LRU y CLOCK-M)"
echo -e "   • Queries: FIFO_1, FIFO_2, FIFO_3, FIFO_4"

echo -e "\n${CYAN}🔧 Paso 1.1: Configurar Master con FIFO${NC}"
cat > "$ROOT_DIR/master/master.config" << EOF
PUERTO_ESCUCHA=9001
IP_ESCUCHA=127.0.0.1
ALGORITMO_PLANIFICACION=FIFO
TIEMPO_AGING=5000
LOG_LEVEL=INFO
EOF
echo -e "${GREEN}✅ Master configurado con FIFO${NC}"

echo -e "\n${CYAN}🔧 Paso 1.2: Configurar Storage con FRESH_START=TRUE${NC}"
cat > "$ROOT_DIR/storage/storage.config" << EOF
PUERTO_ESCUCHA=9002
FRESH_START=TRUE
PUNTO_MONTAJE=$ROOT_DIR/storage
RETARDO_OPERACION=250
RETARDO_ACCESO_BLOQUE=250
LOG_LEVEL=INFO
EOF
echo -e "${GREEN}✅ Storage configurado con FRESH_START=TRUE${NC}"

echo -e "\n${YELLOW}⚠️  IMPORTANTE: Ahora debes ejecutar manualmente:${NC}"
echo -e "${CYAN}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
echo -e "\n${BLUE}Terminal 1:${NC} ./master.sh"
echo -e "${BLUE}Terminal 2:${NC} ./storage.sh"
echo -e "${BLUE}Terminal 3:${NC} ./worker.sh 001"
echo -e "${BLUE}Terminal 4:${NC} ./worker2.sh 002"
echo -e "\n${YELLOW}Espera que todos los módulos estén listos y conectados${NC}"
echo -e "\n${BLUE}Terminal 5:${NC} ./query_control.sh FIFO_1 4"
echo -e "${BLUE}Terminal 6:${NC} ./query_control.sh FIFO_2 3"
echo -e "${BLUE}Terminal 7:${NC} ./query_control.sh FIFO_3 5"
echo -e "${BLUE}Terminal 8:${NC} ./query_control.sh FIFO_4 1"

echo -e "\n${CYAN}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
echo -e "${YELLOW}📊 Espera que las 4 queries FIFO terminen...${NC}"
echo -e "${CYAN}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"

echo -e "\n${RED}Presiona ENTER cuando las 4 queries FIFO hayan terminado...${NC}"
read -p ""

echo -e "\n${CYAN}🛑 Paso 1.3: Detener todos los módulos${NC}"
echo -e "${YELLOW}Presiona Ctrl+C en cada terminal para detener:${NC}"
echo -e "   1. Master (Terminal 1)"
echo -e "   2. Storage (Terminal 2)"
echo -e "   3. Worker 1 (Terminal 3)"
echo -e "   4. Worker 2 (Terminal 4)"

echo -e "\n${RED}Presiona ENTER cuando hayas detenido todos los módulos...${NC}"
read -p ""

echo -e "\n${BLUE}════════════════════════════════════════════════════════════${NC}"
echo -e "${BLUE}            PARTE 2: PRIORIDADES + AGING                   ${NC}"
echo -e "${BLUE}════════════════════════════════════════════════════════════${NC}"

echo -e "\n${YELLOW}📋 Configuración Parte 2:${NC}"
echo -e "   • Master: ALGORITMO_PLANIFICACION=PRIORIDADES"
echo -e "   • Storage: FRESH_START=FALSE (mantiene archivos creados)"
echo -e "   • Workers: 2 Workers (LRU y CLOCK-M)"
echo -e "   • Queries: AGING_1, AGING_2, AGING_3, AGING_4"
echo -e "   • Comportamiento esperado: Desalojos por aging"

echo -e "\n${CYAN}🔧 Paso 2.1: Configurar Master con PRIORIDADES${NC}"
cat > "$ROOT_DIR/master/master.config" << EOF
PUERTO_ESCUCHA=9001
IP_ESCUCHA=127.0.0.1
ALGORITMO_PLANIFICACION=PRIORIDADES
TIEMPO_AGING=5000
LOG_LEVEL=INFO
EOF
echo -e "${GREEN}✅ Master configurado con PRIORIDADES${NC}"

echo -e "\n${CYAN}🔧 Paso 2.2: Configurar Storage con FRESH_START=FALSE${NC}"
cat > "$ROOT_DIR/storage/storage.config" << EOF
PUERTO_ESCUCHA=9002
FRESH_START=FALSE
PUNTO_MONTAJE=$ROOT_DIR/storage
RETARDO_OPERACION=250
RETARDO_ACCESO_BLOQUE=250
LOG_LEVEL=INFO
EOF
echo -e "${GREEN}✅ Storage configurado con FRESH_START=FALSE${NC}"

echo -e "\n${YELLOW}⚠️  IMPORTANTE: Ahora debes ejecutar manualmente:${NC}"
echo -e "${CYAN}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
echo -e "\n${BLUE}Terminal 1:${NC} ./master.sh"
echo -e "${BLUE}Terminal 2:${NC} ./storage.sh"
echo -e "${BLUE}Terminal 3:${NC} ./worker.sh 001"
echo -e "${BLUE}Terminal 4:${NC} ./worker2.sh 002"
echo -e "\n${YELLOW}Espera que todos los módulos estén listos y conectados${NC}"
echo -e "\n${MAGENTA}🔥 EJECUTAR LAS 4 QUERIES SIMULTÁNEAMENTE:${NC}"
echo -e "${BLUE}Terminal 5:${NC} ./query_control.sh AGING_1 4"
echo -e "${BLUE}Terminal 6:${NC} ./query_control.sh AGING_2 3"
echo -e "${BLUE}Terminal 7:${NC} ./query_control.sh AGING_3 5"
echo -e "${BLUE}Terminal 8:${NC} ./query_control.sh AGING_4 1"

echo -e "\n${CYAN}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
echo -e "${YELLOW}📊 Orden de ejecución esperado (por prioridad):${NC}"
echo -e "   ${GREEN}1º AGING_4 (prioridad 1) - MÁS ALTA${NC}"
echo -e "   ${CYAN}2º AGING_2 (prioridad 3)${NC}"
echo -e "   ${CYAN}3º AGING_1 (prioridad 4)${NC}"
echo -e "   ${YELLOW}4º AGING_3 (prioridad 5) - MÁS BAJA${NC}"
echo -e "\n${MAGENTA}🔄 Con AGING cada 5 segundos:${NC}"
echo -e "   • Queries que esperan mucho → aumentan prioridad"
echo -e "   • Pueden desalojar queries en ejecución"
echo -e "   • Observar desalojos en logs de Master"
echo -e "${CYAN}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"

echo -e "\n${GREEN}⏱️  Tiempo estimado: 10-15 minutos${NC}"
echo -e "${YELLOW}💡 Tip: Observa los logs de Master para ver:${NC}"
echo -e "   • Asignación de queries a Workers"
echo -e "   • Desalojos por prioridad (\"Se desaloja la Query...\")"
echo -e "   • Cambios de prioridad por aging (\"Cambio de prioridad...\")"

echo -e "\n${MAGENTA}╔════════════════════════════════════════════════════════════╗${NC}"
echo -e "${MAGENTA}║                                                            ║${NC}"
echo -e "${MAGENTA}║              CONFIGURACIÓN LISTA - ¡ADELANTE!              ║${NC}"
echo -e "${MAGENTA}║                                                            ║${NC}"
echo -e "${MAGENTA}╚════════════════════════════════════════════════════════════╝${NC}"
