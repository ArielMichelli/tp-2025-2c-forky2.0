#ifndef MASTER_CONNECTIONS_H
#define MASTER_CONNECTIONS_H

#include <utils/sockets.h>
#include <stdbool.h>
#include <stdlib.h>
#include <commons/collections/list.h>
#include "../main.h"

int create_query_controls_server(t_log *logger, t_config_master *config);
t_client_connection* accept_query_controls_client(t_log *logger, int server_socket, t_list *clientes, int *next_id);
void check_queries_connections(t_log *logger, t_metadata *meta_socket, t_list *clientes);

#endif /* MASTER_CONNECTIONS_H */