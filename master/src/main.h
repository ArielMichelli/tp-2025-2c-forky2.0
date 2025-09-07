#ifndef MASTER_H
#define MASTER_H

#include <utils/include.h>
#include <utils/parameters.h>
#include <utils/logger.h>
#include <utils/metadata.h>
#include <commons/string.h>
#include <utils/sockets.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int puerto_master;
    char* ip_master;
    char* log_level;
    char* algoritmo_planning;
    int tiempo_aging;
} t_config_master;

typedef struct {
    int client_id;
    int socket_conn;
} t_client_connection;

t_config_master* cargar_configuracion(char* path_config);

#endif /* MASTER_H */