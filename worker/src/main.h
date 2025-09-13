#ifndef WORKER_H
#define WORKER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h> 
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>

extern t_log* logger;
typedef struct t_config_worker {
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

// t_log_level string_to_log_level(char* level_str);
t_config_worker* cargar_configuracion(char* path_config);
// void liberar_configuracion(t_config_worker* config);
// void procesar_query(char* query_path);

uint32_t parse_worker_id(const char* arg);

#endif /* WORKER_H */
