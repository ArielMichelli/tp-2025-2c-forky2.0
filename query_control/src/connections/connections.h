#ifndef QUERY_CONTROL_CONNECTIONS_H
#define QUERY_CONTROL_CONNECTIONS_H

#include <utils/sockets.h>
#include "../main.h"

int connect_master_server(t_log *logger, t_config_query_control *config);
void disconnect_master_server(t_log *logger, t_metadata *meta_socket, int master_conn);
bool is_master_server_active(t_log *logger, int master_conn);

#endif /* QUERY_CONTROL_CONNECTIONS_H */