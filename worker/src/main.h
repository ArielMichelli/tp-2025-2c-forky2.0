#ifndef WORKER_H
#define WORKER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>

// Variables globales
extern t_log* logger;

// Estructura para la configuración del Worker
typedef struct {
    char* ip_master;
    int puerto_master;
    char* ip_storage;
    int puerto_storage;
    int tam_memoria;
    int retardo_memoria;
    char* algoritmo_reemplazo;
    char* path_scripts;
    char* log_level;
} t_config_worker;

// Declaraciones de funciones
t_log_level string_to_log_level(char* level_str);
t_config_worker* cargar_configuracion(char* path_config);
void liberar_configuracion(t_config_worker* config);
void procesar_query(char* query_path);

// Incluir funciones de conexión
#include "connections/connections.h"

#endif /* WORKER_H */
