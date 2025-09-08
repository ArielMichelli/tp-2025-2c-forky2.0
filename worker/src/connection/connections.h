#ifndef WORKER_CONNECTIONS_H
#define WORKER_CONNECTIONS_H

#include <utils/sockets.h>
#include "../main.h"

int connect_master_server(t_log *logger, t_config_worker *config);
void disconnect_master_server(t_log *logger, t_metadata *meta_socket, int master_conn);
bool is_master_server_active(t_log *logger, int master_conn);

#endif /* WORKER_CONNECTIONS_H */