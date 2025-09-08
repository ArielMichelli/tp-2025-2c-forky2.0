#ifndef WORKER_H
#define WORKER_H

#include <utils/include.h>
#include <utils/parameters.h>
#include <utils/logger.h>
#include <utils/metadata.h>
#include <commons/string.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char* ip_master;
    int puerto_master;
    char* ip_storage;
    int puerto_storage;
    int tam_memoria;
    int retardo_memoria;
    char* algoritmo_reemplazo;
    char* path_queries;
    char* log_level;
} t_config_worker;

t_config_worker* cargar_configuracion(char* path_config);

#endif /* WORKER_H */