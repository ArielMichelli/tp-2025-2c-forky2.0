#!/bin/bash

# =====================================================
# Script para lanzar el sistema completo en 4 terminales
# Cada terminal en un cuadrante de la pantalla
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

# Obtener resolución de pantalla
SCREEN_WIDTH=$(xdpyinfo | grep dimensions | awk '{print $2}' | cut -d'x' -f1)
SCREEN_HEIGHT=$(xdpyinfo | grep dimensions | awk '{print $2}' | cut -d'x' -f2)

# Calcular tamaño de cada cuadrante (mitad de pantalla)
HALF_WIDTH=$((SCREEN_WIDTH / 2))
HALF_HEIGHT=$((SCREEN_HEIGHT / 2))

# Posiciones para cada cuadrante
POS_TOP_LEFT="0,0"
POS_TOP_RIGHT="${HALF_WIDTH},0"
POS_BOTTOM_LEFT="0,${HALF_HEIGHT}"
POS_BOTTOM_RIGHT="${HALF_WIDTH},${HALF_HEIGHT}"

echo -e "${CYAN}=========================================${NC}"
echo -e "${CYAN}  LANZANDO SISTEMA EN 4 TERMINALES     ${NC}"
echo -e "${CYAN}=========================================${NC}"

# Detectar el emulador de terminal disponible
if command -v gnome-terminal &> /dev/null; then
    TERMINAL="gnome-terminal"
    echo -e "${GREEN}✓ Usando: gnome-terminal${NC}"
elif command -v xfce4-terminal &> /dev/null; then
    TERMINAL="xfce4-terminal"
    echo -e "${GREEN}✓ Usando: xfce4-terminal${NC}"
elif command -v konsole &> /dev/null; then
    TERMINAL="konsole"
    echo -e "${GREEN}✓ Usando: konsole${NC}"
elif command -v xterm &> /dev/null; then
    TERMINAL="xterm"
    echo -e "${GREEN}✓ Usando: xterm${NC}"
else
    echo -e "${RED}❌ Error: No se encontró ningún emulador de terminal compatible${NC}"
    echo -e "${YELLOW}💡 Instala: gnome-terminal, xfce4-terminal, konsole o xterm${NC}"
    exit 1
fi

# Función para lanzar terminal según el tipo
launch_terminal() {
    local title="$1"
    local command="$2"
    local geometry="$3"  # Formato: WIDTHxHEIGHT+X+Y
    
    case "$TERMINAL" in
        "gnome-terminal")
            gnome-terminal --title="$title" --geometry="${geometry}" -- bash -c "$command; exec bash" &
            ;;
        "xfce4-terminal")
            xfce4-terminal --title="$title" --geometry="${geometry}" -e "bash -c '$command; exec bash'" &
            ;;
        "konsole")
            konsole --new-tab -p tabtitle="$title" -e bash -c "$command; exec bash" &
            ;;
        "xterm")
            xterm -T "$title" -geometry "${geometry}" -e bash -c "$command; exec bash" &
            ;;
    esac
    
    # Guardar el PID de la última terminal lanzada
    LAST_PID=$!
    sleep 0.5
}

# Calcular geometría para cada terminal (80 columnas x 24 filas es estándar)
GEOM_TOP_LEFT="80x24+0+0"
GEOM_TOP_RIGHT="80x24+${HALF_WIDTH}+0"
GEOM_BOTTOM_LEFT="80x24+0+${HALF_HEIGHT}"
GEOM_BOTTOM_RIGHT="80x24+${HALF_WIDTH}+${HALF_HEIGHT}"

# Lanzar Storage (debe iniciarse primero) - ARRIBA IZQUIERDA
echo -e "${BLUE}[1/4]${NC} Lanzando ${YELLOW}Storage${NC} en terminal 'STORAGE' (Arriba Izquierda)..."
launch_terminal "STORAGE" "cd $BASE_DIR/storage && echo -e '\033[1;35m=== STORAGE ===' && ./bin/storage storage.config" "$GEOM_TOP_LEFT"
sleep 2

# Lanzar Master (debe iniciarse segundo) - ARRIBA DERECHA
echo -e "${BLUE}[2/4]${NC} Lanzando ${YELLOW}Master${NC} en terminal 'MASTER' (Arriba Derecha)..."
launch_terminal "MASTER" "cd $BASE_DIR/master && echo -e '\033[1;32m=== MASTER ===' && ./bin/master master.config" "$GEOM_TOP_RIGHT"
sleep 2

# Lanzar Worker 1 - ABAJO IZQUIERDA
echo -e "${BLUE}[3/4]${NC} Lanzando ${YELLOW}Worker 1${NC} en terminal 'WORKER-1' (Abajo Izquierda)..."
launch_terminal "WORKER-1" "cd $BASE_DIR/worker && echo -e '\033[1;36m=== WORKER 1 ===' && ./bin/worker Worker1.config 1" "$GEOM_BOTTOM_LEFT"
sleep 1

# Lanzar Worker 2 - ABAJO DERECHA
echo -e "${BLUE}[4/4]${NC} Lanzando ${YELLOW}Worker 2${NC} en terminal 'WORKER-2' (Abajo Derecha)..."
launch_terminal "WORKER-2" "cd $BASE_DIR/worker && echo -e '\033[1;33m=== WORKER 2 ===' && ./bin/worker Worker2.config 2" "$GEOM_BOTTOM_RIGHT"

echo -e "${CYAN}=========================================${NC}"
echo -e "${GREEN}✓ Sistema lanzado correctamente${NC}"
echo -e "${CYAN}=========================================${NC}"
echo -e "Distribución de pantalla:"
echo -e "  ${YELLOW}┌─────────────┬─────────────┐${NC}"
echo -e "  ${YELLOW}│${NC}   STORAGE   ${YELLOW}│${NC}    MASTER    ${YELLOW}│${NC}"
echo -e "  ${YELLOW}│${NC} (Puerto 9002)${YELLOW}│${NC} (Puerto 9001)${YELLOW}│${NC}"
echo -e "  ${YELLOW}├─────────────┼─────────────┤${NC}"
echo -e "  ${YELLOW}│${NC}  WORKER-1   ${YELLOW}│${NC}  WORKER-2   ${YELLOW}│${NC}"
echo -e "  ${YELLOW}│${NC}             ${YELLOW}│${NC}             ${YELLOW}│${NC}"
echo -e "  ${YELLOW}└─────────────┴─────────────┘${NC}"
echo -e "${CYAN}=========================================${NC}"
echo -e "${BLUE}💡 Para enviar queries, usa:${NC}"
echo -e "   ./query.sh"
echo -e "${CYAN}=========================================${NC}"
