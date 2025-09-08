#ifndef MASTER_CONNECTIONS_H
#define MASTER_CONNECTIONS_H

#include <utils/sockets.h>
#include <stdbool.h>
#include <stdlib.h>
#include <commons/collections/list.h>
#include "../main.h"

typedef struct {
    t_log* logger;
    t_list* clientes;
} check_conn_args_t;

extern pthread_mutex_t clientes_mutex;

int create_server(t_log *logger, t_config_master *config);
t_client_connection* accept_clients(t_log *logger, int server_socket, t_list *clientes, int *next_id);
void launch_check_connections_thread(t_log* logger, t_list* clientes);

#endif /* MASTER_CONNECTIONS_H */