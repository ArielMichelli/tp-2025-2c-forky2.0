#!/bin/bash

# =====================================================
# Script para lanzar el sistema en TMUX (4 paneles)
# Divide la pantalla en 4 cuadrantes perfectos
# =====================================================

# Colores
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m'

# Directorio base
BASE_DIR="/home/utnso/tp-2025-2c-Forky-2.0"

# Nombre de la sesión tmux
SESSION_NAME="tp-forky"

echo -e "${CYAN}=========================================${NC}"
echo -e "${CYAN}  LANZANDO SISTEMA EN TMUX (4 PANELES) ${NC}"
echo -e "${CYAN}=========================================${NC}"

# Verificar si tmux está instalado
if ! command -v tmux &> /dev/null; then
    echo -e "${RED}❌ Error: tmux no está instalado${NC}"
    echo -e "${YELLOW}💡 Instala tmux:${NC}"
    echo -e "   ${BLUE}sudo apt install tmux${NC}  (Ubuntu/Debian)"
    echo -e "   ${BLUE}sudo yum install tmux${NC}  (CentOS/RHEL)"
    exit 1
fi

# Matar sesión anterior si existe
tmux has-session -t "$SESSION_NAME" 2>/dev/null
if [ $? -eq 0 ]; then
    echo -e "${YELLOW}⚠️  Cerrando sesión tmux anterior...${NC}"
    tmux kill-session -t "$SESSION_NAME"
    sleep 1
fi

echo -e "${GREEN}✓ Creando sesión tmux: $SESSION_NAME${NC}"

# Crear nueva sesión tmux y dividir en 4 paneles
tmux new-session -d -s "$SESSION_NAME" -n "TP-Forky"

# Dividir verticalmente (izquierda | derecha)
tmux split-window -h -t "$SESSION_NAME"

# Dividir el panel izquierdo horizontalmente (arriba / abajo)
tmux select-pane -t 0
tmux split-window -v -t "$SESSION_NAME"

# Dividir el panel derecho horizontalmente (arriba / abajo)
tmux select-pane -t 2
tmux split-window -v -t "$SESSION_NAME"

# Ahora tenemos 4 paneles:
# Panel 0: Arriba Izquierda    → STORAGE
# Panel 2: Arriba Derecha      → MASTER
# Panel 1: Abajo Izquierda     → WORKER 1
# Panel 3: Abajo Derecha       → WORKER 2

echo -e "${BLUE}[1/4]${NC} Iniciando ${YELLOW}Storage${NC} (Panel Superior Izquierdo)..."
tmux send-keys -t "$SESSION_NAME:0.0" "cd $BASE_DIR/storage && echo -e '\033[1;35m=== STORAGE ===' && ./bin/storage storage.config" C-m

sleep 2

echo -e "${BLUE}[2/4]${NC} Iniciando ${YELLOW}Master${NC} (Panel Superior Derecho)..."
tmux send-keys -t "$SESSION_NAME:0.2" "cd $BASE_DIR/master && echo -e '\033[1;32m=== MASTER ===' && ./bin/master master.config" C-m

sleep 2

echo -e "${BLUE}[3/4]${NC} Iniciando ${YELLOW}Worker 1${NC} (Panel Inferior Izquierdo)..."
tmux send-keys -t "$SESSION_NAME:0.1" "cd $BASE_DIR/worker && echo -e '\033[1;36m=== WORKER 1 ===' && ./bin/worker Worker1.config 1" C-m

sleep 1

echo -e "${BLUE}[4/4]${NC} Iniciando ${YELLOW}Worker 2${NC} (Panel Inferior Derecho)..."
tmux send-keys -t "$SESSION_NAME:0.3" "cd $BASE_DIR/worker && echo -e '\033[1;33m=== WORKER 2 ===' && ./bin/worker Worker2.config 2" C-m

echo -e "${CYAN}=========================================${NC}"
echo -e "${GREEN}✓ Sistema lanzado en tmux${NC}"
echo -e "${CYAN}=========================================${NC}"
echo -e "Distribución de paneles:"
echo -e "  ${YELLOW}┌─────────────┬─────────────┐${NC}"
echo -e "  ${YELLOW}│${NC}   STORAGE   ${YELLOW}│${NC}    MASTER    ${YELLOW}│${NC}"
echo -e "  ${YELLOW}│${NC} (Panel 0)   ${YELLOW}│${NC} (Panel 2)    ${YELLOW}│${NC}"
echo -e "  ${YELLOW}├─────────────┼─────────────┤${NC}"
echo -e "  ${YELLOW}│${NC}  WORKER-1   ${YELLOW}│${NC}  WORKER-2   ${YELLOW}│${NC}"
echo -e "  ${YELLOW}│${NC} (Panel 1)   ${YELLOW}│${NC} (Panel 3)    ${YELLOW}│${NC}"
echo -e "  ${YELLOW}└─────────────┴─────────────┘${NC}"
echo -e "${CYAN}=========================================${NC}"
echo -e "${BLUE}Comandos útiles de tmux:${NC}"
echo -e "  ${GREEN}tmux attach -t $SESSION_NAME${NC}  - Conectar a la sesión"
echo -e "  ${GREEN}Ctrl+B, luego flechas${NC}        - Navegar entre paneles"
echo -e "  ${GREEN}Ctrl+B, luego d${NC}              - Desconectar (sin cerrar)"
echo -e "  ${GREEN}Ctrl+B, luego x${NC}              - Cerrar panel actual"
echo -e "  ${GREEN}tmux kill-session -t $SESSION_NAME${NC} - Cerrar sesión"
echo -e "${CYAN}=========================================${NC}"

# Conectar automáticamente a la sesión
echo -e "${YELLOW}Conectando a la sesión tmux en 2 segundos...${NC}"
sleep 2
tmux attach -t "$SESSION_NAME"
