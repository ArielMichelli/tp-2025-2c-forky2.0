#ifndef MASTER_CONNECTIONS_H
#define MASTER_CONNECTIONS_H

#include <utils/sockets.h>
#include "../main.h"

int* create_query_controls_server(t_log *logger, t_config_master *config);
int accept_query_controls_client(t_log *logger, int *conn);

#endif /* MASTER_CONNECTIONS_H */