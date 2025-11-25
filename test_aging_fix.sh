#!/bin/bash

# Script para probar el fix de Workers que no deben morir después del desalojo

echo "========================================="
echo "  TEST: Workers después de desalojo"
echo "========================================="

# Matar procesos anteriores
echo "🔴 Matando procesos anteriores..."
pkill -9 -f "bin/master"
pkill -9 -f "bin/worker"
pkill -9 -f "bin/storage"
pkill -9 -f "bin/query_control"
sleep 1

# Limpiar logs
echo "🧹 Limpiando logs..."
rm -f master/master.log worker/worker.log storage/storage.log query_control/query_control.log
sleep 1

# Iniciar Storage
echo "🟢 Iniciando Storage..."
cd storage
./storage.sh &
STORAGE_PID=$!
cd ..
sleep 2

# Iniciar Master
echo "🟢 Iniciando Master..."
cd master
./master.sh &
MASTER_PID=$!
cd ..
sleep 2

# Iniciar 2 Workers
echo "🟢 Iniciando Worker 1..."
cd worker
./worker.sh 1 &
W1_PID=$!
cd ..
sleep 1

echo "🟢 Iniciando Worker 2..."
cd worker
./worker.sh 2 &
W2_PID=$!
cd ..
sleep 2

echo ""
echo "✅ Sistema iniciado:"
echo "   Storage PID: $STORAGE_PID"
echo "   Master PID: $MASTER_PID"
echo "   Worker 1 PID: $W1_PID"
echo "   Worker 2 PID: $W2_PID"
echo ""

# Esperar a que todo esté listo
sleep 3

echo "🚀 Ejecutando 4 queries AGING (más queries que workers)..."
echo ""

# Ejecutar queries en paralelo
cd query_control

echo "   📝 AGING_1 (prioridad 4)..."
./aging_1.sh &
Q1_PID=$!
sleep 0.5

echo "   📝 AGING_2 (prioridad 3)..."
./aging_2.sh &
Q2_PID=$!
sleep 0.5

echo "   📝 AGING_3 (prioridad 5)..."
./aging_3.sh &
Q3_PID=$!
sleep 0.5

echo "   📝 AGING_4 (prioridad 1 - MÁXIMA)..."
./aging_4.sh &
Q4_PID=$!

cd ..

echo ""
echo "⏳ Esperando a que las queries terminen (timeout: 60 segundos)..."
sleep 60

echo ""
echo "========================================="
echo "  VERIFICANDO ESTADO DE LOS WORKERS"
echo "========================================="

# Verificar si los Workers siguen vivos
if ps -p $W1_PID > /dev/null 2>&1; then
    echo "✅ Worker 1 SIGUE VIVO (PID: $W1_PID)"
else
    echo "❌ Worker 1 MURIÓ"
fi

if ps -p $W2_PID > /dev/null 2>&1; then
    echo "✅ Worker 2 SIGUE VIVO (PID: $W2_PID)"
else
    echo "❌ Worker 2 MURIÓ"
fi

echo ""
echo "📊 Últimos logs del Worker:"
tail -30 worker/worker.log | grep -E "DISPONIBLE|Desalojada|finaliz|Worker finalizado"

echo ""
echo "📊 Últimos logs del Master:"
tail -30 master/master.log | grep -E "desconecta|Worker|Desalojo"

echo ""
echo "========================================="
echo "Presiona Ctrl+C para detener todo"
echo "========================================="

# Mantener el script corriendo
wait
