#ifndef WORKER_CONNECTIONS_H
#define WORKER_CONNECTIONS_H

#include <utils/sockets.h>
#include "../main.h"

// Conexiones con Master
int connect_master_server(t_log *logger, t_config_worker *config);
void disconnect_master_server(t_log *logger, int master_conn);
bool is_master_server_active(t_log *logger, int master_conn);

// Conexiones con Storage (básicas)
int connect_storage_server(t_log *logger, t_config_worker *config);
void disconnect_storage_server(t_log *logger, int storage_conn);
bool is_storage_server_active(t_log *logger, int storage_conn);

#endif /* WORKER_CONNECTIONS_H */
