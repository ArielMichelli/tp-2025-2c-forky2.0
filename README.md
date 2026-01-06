# 🚀 TP Forky 2.0 - Sistema Distribuido de Gestión de Archivos

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![C](https://img.shields.io/badge/Language-C-blue.svg)](https://en.wikipedia.org/wiki/C_(programming_language))
[![UTN FRBA](https://img.shields.io/badge/University-UTN%20FRBA-red.svg)](https://www.frba.utn.edu.ar/)

> **Sistema operativo distribuido desarrollado en C que simula un entorno de procesamiento distribuido con gestión de memoria, almacenamiento y planificación de procesos.**

## 📋 Tabla de Contenidos

- [🎯 Descripción General](#-descripción-general)
- [🏗️ Arquitectura del Sistema](#️-arquitectura-del-sistema)
- [🧩 Módulos del Sistema](#-módulos-del-sistema)
- [🛠️ Tecnologías y Herramientas](#️-tecnologías-y-herramientas)
- [⚙️ Configuración e Instalación](#️-configuración-e-instalación)
- [🚀 Compilación y Ejecución](#-compilación-y-ejecución)
- [📊 Scripts de Automatización](#-scripts-de-automatización)
- [🧪 Testing y Validación](#-testing-y-validación)
- [🐳 Entorno Docker](#-entorno-docker)
- [📁 Estructura del Proyecto](#-estructura-del-proyecto)
- [🔧 Troubleshooting](#-troubleshooting)

## 🎯 Descripción General

**TP Forky 2.0** es un sistema operativo distribuido que implementa:

- **Sistema de archivos distribuido** con deduplicación de bloques
- **Gestión de memoria virtual** con algoritmos LRU y Clock
- **Planificador de procesos** con algoritmos FIFO y por prioridades
- **Workers distribuidos** que ejecutan instrucciones en paralelo
- **Comunicación via sockets** entre todos los módulos
- **Sistema de logs** completo para monitoreo y debugging

### 🎭 Funcionalidades Principales

- ✅ **Gestión de Archivos**: Creación, lectura, escritura y eliminación con versionado
- ✅ **Memoria Virtual**: Paginación con algoritmos de reemplazo inteligentes
- ✅ **Planificación**: Distribución de cargas con prioridades y aging
- ✅ **Concurrencia**: Manejo seguro de recursos compartidos
- ✅ **Tolerancia a Fallos**: Detección y manejo de errores de red y memoria
- ✅ **Monitoreo**: Logs detallados y métricas de rendimiento

## 🏗️ Arquitectura del Sistema

```
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│  QUERY_CONTROL  │    │  QUERY_CONTROL  │    │  QUERY_CONTROL  │
│    (Cliente)    │    │    (Cliente)    │    │    (Cliente)    │
└─────────┬───────┘    └─────────┬───────┘    └─────────┬───────┘
          │                      │                      │
          └──────────────────────┼──────────────────────┘
                                 │
                    ┌────────────▼────────────┐
                    │        MASTER           │
                    │   (Planificador)        │
                    │  • Algoritmos FIFO      │
                    │  • Prioridades + Aging  │
                    │  • Gestión de Workers   │
                    └────────────┬────────────┘
                                 │
          ┌──────────────────────┼──────────────────────┐
          │                      │                      │
    ┌─────▼─────┐        ┌──────▼──────┐        ┌─────▼─────┐
    │  WORKER   │        │   WORKER    │        │  WORKER   │
    │  • CPU    │◄──────►│  • Memoria  │◄──────►│ • Storage │
    │  • Exec   │        │  • LRU/CLK  │        │ • I/O     │
    └─────┬─────┘        └─────────────┘        └─────┬─────┘
          │                                           │
          │              ┌─────────────┐              │
          └─────────────►│   STORAGE   │◄─────────────┘
                         │ • FileSystem│
                         │ • Dedup     │
                         │ • Bitmap    │
                         └─────────────┘
```

## 🧩 Módulos del Sistema

### 1. 🎮 **MASTER** - Coordinador Principal

**Responsabilidades:**
- 📋 **Planificación de procesos** con algoritmos FIFO y Prioridades
- 🔄 **Aging** para evitar starvation en prioridades
- 🌐 **Gestión de Workers** distribuidos
- 📊 **Balanceamiento de carga** entre recursos
- 🔒 **Control de concurrencia** y sincronización

**Algoritmos implementados:**
- `FIFO`: First In, First Out para ejecución secuencial
- `PRIORIDADES`: Ejecución basada en prioridad con aging configurable

**Configuración:**
```ini
PUERTO_ESCUCHA=9001
IP_ESCUCHA=127.0.0.1
LOG_LEVEL=INFO
ALGORITMO_PLANIFICACION=PRIORIDADES
TIEMPO_AGING=5000
```

### 2. 🏃‍♂️ **WORKER** - Ejecutor de Tareas

**Tipos de Workers:**
- **Worker CPU**: Procesamiento computacional intensivo
- **Worker Memoria**: Gestión de memoria virtual y paginación
- **Worker Storage**: Operaciones de E/S de archivos

**Funcionalidades:**
- 🧮 **Ejecución de instrucciones** con diferentes tipos
- 💾 **Gestión de memoria interna** con algoritmos LRU y Clock
- 🔌 **Comunicación bidireccional** con Master y Storage
- ⏱️ **Control de timeouts** y retardos configurables
- 📈 **Métricas de rendimiento** en tiempo real

**Algoritmos de Memoria:**
- **LRU (Least Recently Used)**: Reemplazo por uso menos reciente
- **Clock**: Algoritmo circular con bits de referencia

### 3. 💾 **STORAGE** - Sistema de Archivos

**Características:**
- 🗃️ **Sistema de archivos distribuido** con deduplicación
- 🔗 **Hash Index** para optimización de accesos
- 📦 **Versionado de archivos** con tags temporales
- 🗜️ **Compresión y deduplicación** de bloques
- 🗂️ **Bitmap de bloques libres** para gestión eficiente

**Operaciones soportadas:**
- `CREATE_FILE`: Creación de archivos con metadatos
- `READ_FILE`: Lectura con offsets y tamaños variables
- `WRITE_FILE`: Escritura con deduplicación automática
- `DELETE_FILE`: Eliminación segura con liberación de bloques

**Estructura de almacenamiento:**
```
storage/
├── superblock.config          # Configuración del filesystem
├── bitmap.dat                 # Bitmap de bloques libres
├── hash_index/               # Índices de deduplicación
├── physical_blocks/          # Bloques físicos de datos
└── files/                    # Metadatos de archivos
    └── archivo.txt/
        ├── metadata.config
        └── v1_timestamp/
            └── logical_blocks/
```

### 4. 🎯 **QUERY_CONTROL** - Cliente de Consultas

**Funcionalidades:**
- 📝 **Parsing de archivos** de instrucciones (.query)
- 🚀 **Envío de procesos** al Master con prioridades
- ⏳ **Monitoreo de ejecución** en tiempo real
- 📊 **Reporte de resultados** y estadísticas

**Formato de instrucciones soportadas:**
```
CREATE_FILE archivo.txt 1024
WRITE_FILE archivo.txt 0 "Contenido de ejemplo"
READ_FILE archivo.txt 0 100
DELETE_FILE archivo.txt
```

### 5. 🛠️ **UTILS** - Librería Compartida

**Componentes:**
- 🔌 **Protocol**: Definición de mensajes entre módulos
- 🌐 **Sockets**: Gestión de conexiones TCP/IP
- ⚙️ **Config**: Parsing de archivos de configuración
- 📝 **Logging**: Sistema unificado de logs
- 🧵 **Threading**: Utilities para concurrencia

## 🛠️ Tecnologías y Herramientas

### **Lenguajes y Frameworks**
- ![C](https://img.shields.io/badge/C-A8B9CC?style=flat&logo=c&logoColor=white) **C (ANSI C99)**: Lenguaje principal del sistema
- ![Make](https://img.shields.io/badge/Make-427819?style=flat&logo=gnu&logoColor=white) **GNU Make**: Sistema de build automatizado
- ![Bash](https://img.shields.io/badge/Bash-4EAA25?style=flat&logo=gnubash&logoColor=white) **Bash Scripts**: Automatización y testing

### **Librerías Principales**
- **so-commons-library**: Librería de la cátedra para estructuras de datos
- **pthread**: Threading y concurrencia POSIX
- **readline**: Interfaz de línea de comandos interactiva
- **crypto**: Funciones criptográficas para hashing

### **Herramientas de Desarrollo**
- ![Docker](https://img.shields.io/badge/Docker-2496ED?style=flat&logo=docker&logoColor=white) **Docker**: Containerización del entorno
- ![Valgrind](https://img.shields.io/badge/Valgrind-FF6B6B?style=flat&logo=valgrind&logoColor=white) **Valgrind**: Detección de memory leaks
- ![GDB](https://img.shields.io/badge/GDB-FE7A16?style=flat&logo=gnu&logoColor=white) **GDB**: Debugging avanzado
- ![VS Code](https://img.shields.io/badge/VS%20Code-0078d4?style=flat&logo=visual-studio-code&logoColor=white) **Visual Studio Code**: IDE con workspace configurado

### **Tecnologías de Red**
- **TCP/IP Sockets**: Comunicación entre procesos distribuidos
- **Protocol Buffers**: Serialización de mensajes estructurados
- **Heartbeat**: Monitoreo de conectividad entre módulos

## ⚙️ Configuración e Instalación

### **Pre-requisitos del Sistema**

```bash
# Ubuntu/Debian
sudo apt update
sudo apt install build-essential gcc make gdb valgrind
sudo apt install git docker.io docker-compose

# CentOS/RHEL
sudo yum groupinstall "Development Tools"
sudo yum install gcc make gdb valgrind git docker docker-compose
```

### **Instalación de so-commons-library**

```bash
# Clonar e instalar la librería de la cátedra
git clone https://github.com/sisoputnfrba/so-commons-library
cd so-commons-library
make debug
sudo make install

# Actualizar cache de librerías
sudo ldconfig
```

### **Clonar el Proyecto**

```bash
# Clonar desde tu repositorio personal
git clone https://github.com/ArielMichelli/tp-2025-2c-forky2.0.git
cd tp-2025-2c-forky2.0

# Dar permisos de ejecución a scripts
chmod +x *.sh
```

## 🚀 Compilación y Ejecución

### **Compilación Modular**

```bash
# Compilar todos los módulos
./compilar_todo.sh

# O compilar individualmente
cd master && make debug
cd ../worker && make debug
cd ../storage && make debug
cd ../query_control && make debug
cd ../utils && make debug
```

### **Ejecución del Sistema Completo**

```bash
# Opción 1: Script automatizado (recomendado)
./ejecutar_sistema_completo.sh

# Opción 2: Manual (para debugging)
# Terminal 1: Iniciar Storage
cd storage && ./bin/storage

# Terminal 2: Iniciar Master
cd master && ./bin/master

# Terminal 3: Iniciar Worker(s)
cd worker && ./bin/worker Worker1.config WORKER_1

# Terminal 4: Enviar consultas
cd query_control && ./bin/query_control query.config STORAGE_1 1
```

### **Configuración de IPs y Puertos**

```bash
# Configurar automáticamente las IPs
./configurar_ips.sh

# Configuración manual en archivos .config
# master/master.config
PUERTO_ESCUCHA=9001
IP_ESCUCHA=127.0.0.1

# storage/storage.config
PUERTO_ESCUCHA=9002
IP_ESCUCHA=127.0.0.1

# worker/Worker1.config
IP_MASTER=127.0.0.1
PUERTO_MASTER=9001
IP_STORAGE=127.0.0.1
PUERTO_STORAGE=9002
```

## 📊 Scripts de Automatización

El proyecto incluye más de 30 scripts especializados para diferentes escenarios:

### **Scripts de Ejecución**
```bash
./master.sh              # Lanza Master con configuración por defecto
./worker1.sh              # Lanza Worker 1 especializado
./worker2.sh              # Lanza Worker 2 con configuración diferente
./storage.sh              # Inicia sistema de Storage
./ejecutar_sistema_completo.sh  # Sistema completo automatizado
```

### **Scripts de Testing**
```bash
# Tests de funcionalidades específicas
./test_st1.sh             # Test básico de Storage
./test_st2.sh             # Test de concurrencia
./test_st3.sh             # Test de deduplicación
./test_st4.sh             # Test de versionado
./test_st5.sh             # Test de validación final

# Tests de algoritmos de memoria
./memoria_worker1.sh       # Test de memoria con Worker 1
./memoria_worker2.sh       # Test de memoria con Worker 2
./workerMemoriaLRU.sh     # Test específico de LRU
./workerMemoriaClock.sh   # Test específico de Clock

# Tests de planificación
./fifo_1.sh               # Test de algoritmo FIFO
./fifo_2.sh               # Test FIFO con múltiples procesos
./aging_1.sh              # Test de aging básico
./aging_2.sh              # Test de aging con starvation
```

### **Scripts de Monitoreo**
```bash
./monitorear_memoria.sh   # Monitoreo de uso de memoria
./limpiar_logs.sh         # Limpieza de logs antiguos
./analizar_leaks.sh       # Análisis de memory leaks con Valgrind
```

### **Scripts de Validación**
```bash
./tests_errores.sh        # Test de manejo de errores
./pruebaEstabilidadGeneral.sh  # Test de estabilidad del sistema
./ejecutar_tests_completo.sh   # Suite completa de tests
```

## 🧪 Testing y Validación

### **Niveles de Testing**

**1. Unit Tests**
```bash
cd utils && make test    # Tests unitarios de utilidades
```

**2. Integration Tests**
```bash
./test_st1.sh           # Integración Storage básica
./fifo_1.sh             # Integración planificador FIFO
./memoria_worker1.sh    # Integración gestión de memoria
```

**3. Stress Tests**
```bash
./pruebaEstabilidadGeneral.sh  # Test de carga y estabilidad
./aging_4.sh                   # Test de aging bajo carga
```

**4. Error Handling Tests**
```bash
./tests_errores.sh            # Simulación de fallos de red
./workerErrores.sh            # Test de recovery de Workers
./lectura_fuera_del_limite.sh # Test de boundary conditions
```

### **Análisis de Memory Leaks**

```bash
# Análisis automático con Valgrind
./analizar_leaks.sh

# Análisis manual
valgrind --leak-check=full --show-leak-kinds=all ./bin/master

# Análisis de concurrencia
valgrind --tool=helgrind ./bin/worker Worker1.config WORKER_1
```

### **Debugging Avanzado**

```bash
# Compilar con símbolos de debug
make debug

# GDB con múltiples procesos
gdb --args ./bin/master
(gdb) set follow-fork-mode child
(gdb) set detach-on-fork off

# Logs detallados
export LOG_LEVEL=DEBUG
./bin/master master.config
```

## 🐳 Entorno Docker

### **Dockerfile Multi-Stage**
```dockerfile
FROM gcc:latest as builder
WORKDIR /app
COPY . .
RUN make all

FROM ubuntu:20.04 as runtime
RUN apt-get update && apt-get install -y libreadline8
COPY --from=builder /app/bin/* /usr/local/bin/
```

### **Docker Compose**
```yaml
version: "3.9"
services:
  machine-utn:
    build: .
    container_name: machine-utn
    volumes:
      - ./:/app
    tty: true
    ports:
      - "9001-9010:9001-9010"
```

### **Ejecución en Docker**
```bash
# Construir imagen
docker-compose build

# Ejecutar contenedor
docker-compose up -d

# Acceder al contenedor
docker exec -it machine-utn bash

# Ejecutar sistema dentro del contenedor
cd /app && ./ejecutar_sistema_completo.sh
```

## 📁 Estructura del Proyecto

```
tp-2025-2c-Forky-2.0/
├── 📁 master/                    # Módulo coordinador principal
│   ├── 📁 src/
│   │   ├── main.c               # Punto de entrada del Master
│   │   ├── 📁 config/           # Gestión de configuraciones
│   │   └── 📁 connections/      # Manejo de conexiones TCP
│   ├── master.config            # Configuración del Master
│   └── Makefile                 # Build del Master
│
├── 📁 worker/                    # Módulo ejecutor de tareas
│   ├── 📁 src/
│   │   ├── main.c               # Worker principal
│   │   ├── memoria_interna.c    # Gestión de memoria virtual
│   │   ├── 📁 instrucctions/    # Procesador de instrucciones
│   │   └── 📁 connections/      # Conexiones con Master/Storage
│   ├── Worker1.config           # Config Worker 1
│   ├── Worker2.config           # Config Worker 2
│   ├── WorkerMemoriaLRU.config  # Config para tests LRU
│   └── WorkerMemoriaClock.config # Config para tests Clock
│
├── 📁 storage/                   # Sistema de archivos distribuido
│   ├── 📁 src/
│   │   ├── main.c               # Storage principal
│   │   ├── 📁 bitmap/           # Gestión bitmap de bloques
│   │   ├── 📁 file_metadata/    # Metadatos de archivos
│   │   ├── 📁 hash_index/       # Índices de deduplicación
│   │   ├── 📁 operations/       # Operaciones CRUD
│   │   └── 📁 fs_init/          # Inicialización del filesystem
│   ├── storage.config           # Configuración Storage
│   ├── superblock.config        # Configuración del superbloque
│   └── 📁 files/                # Directorio de archivos
│
├── 📁 query_control/             # Cliente de consultas
│   ├── 📁 src/
│   │   ├── main.c               # Query Control principal
│   │   └── 📁 connections/      # Conexión con Master
│   ├── query.config             # Configuración cliente
│   ├── STORAGE_1                # Archivo de instrucciones 1
│   ├── STORAGE_2                # Archivo de instrucciones 2
│   ├── FIFO_1                   # Test FIFO básico
│   ├── AGING_1                  # Test aging básico
│   └── MEMORIA_WORKER           # Test memoria
│
├── 📁 utils/                     # Librería compartida
│   └── 📁 src/utils/
│       ├── protocol.h           # Protocolo de comunicación
│       ├── sockets.h            # Utilidades de red
│       ├── config.h             # Gestión de configuraciones
│       └── parameters.h         # Validación de parámetros
│
├── 🐳 docker-compose.yml        # Configuración Docker
├── 🐳 dockerfile               # Imagen Docker
├── 🔧 tp.code-workspace         # Workspace de VS Code
│
├── 🚀 Scripts de Ejecución (20+)
├── 🧪 Scripts de Testing (15+)
├── 🔧 Scripts de Utilidades (10+)
└── 📚 README_COMPLETO.md        # Esta documentación
```

## 🔧 Troubleshooting

### **Problemas Comunes y Soluciones**

**1. Error de compilación: "so-commons-library not found"**
```bash
# Solución
sudo ldconfig
export LD_LIBRARY_PATH=/usr/local/lib:$LD_LIBRARY_PATH
```

**2. Error de conexión: "Connection refused"**
```bash
# Verificar puertos
netstat -tulpn | grep :9001

# Verificar configuración de IPs
./configurar_ips.sh
```

**3. Memory leaks detectados**
```bash
# Análisis detallado
./analizar_leaks.sh

# Debug específico
valgrind --leak-check=full --track-origins=yes ./bin/master
```

**4. Workers no se conectan al Master**
```bash
# Verificar orden de inicio
1. Storage
2. Master
3. Workers
4. Query_Control

# Verificar configuraciones
cat master/master.config
cat worker/Worker1.config
```

**5. Storage no inicializa correctamente**
```bash
# Limpiar datos anteriores
rm -rf storage/physical_blocks/*
rm -rf storage/files/*
rm -f storage/bitmap.dat

# Reinicializar
cd storage && ./bin/storage
```

### **Comandos de Debug Útiles**

```bash
# Ver procesos activos
ps aux | grep -E "(master|worker|storage|query)"

# Ver conexiones de red
ss -tulpn | grep :900

# Monitoreo de memoria en tiempo real
watch -n 1 'ps aux --sort=-%mem | head -10'

# Logs en tiempo real
tail -f master/master.log &
tail -f worker/worker.log &
tail -f storage/storage.log &

# Limpiar todo para restart completo
./limpiar_logs.sh
pkill -f "bin/"
```

### **Configuraciones de Performance**

```bash
# Para sistemas con poca memoria
export MALLOC_ARENA_MAX=2

# Para debugging intensivo
export LOG_LEVEL=DEBUG
export VALGRIND_OPTS="--leak-check=full"

# Para tests de stress
export MAX_WORKERS=10
export TIMEOUT_CONNECTION=30000
```

---

## 📞 Contacto y Contribución

**Desarrollado por:** Ariel Michelli  
**Universidad:** UTN FRBA - Sistemas Operativos  
**Año:** 2025

### 🤝 Contribuir

1. Fork el proyecto
2. Crea una feature branch (`git checkout -b feature/nueva-funcionalidad`)
3. Commit tus cambios (`git commit -am 'Agregar nueva funcionalidad'`)
4. Push a la branch (`git push origin feature/nueva-funcionalidad`)
5. Abre un Pull Request

### 📋 Reportar Issues

Si encuentras algún problema:
1. Verifica que no esté en la sección Troubleshooting
2. Reproduce el error con logs en DEBUG
3. Incluye información del sistema operativo
4. Adjunta logs relevantes

---

**¡Gracias por usar TP Forky 2.0! 🚀**

*Este proyecto es parte del trabajo práctico de la materia Sistemas Operativos de la UTN FRBA.*