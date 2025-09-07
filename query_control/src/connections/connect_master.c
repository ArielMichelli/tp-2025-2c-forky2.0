#include "./connections.h"

int connect_master_server(t_log *logger, t_config_query_control *config)
{
    if (!logger || !config)
    {
        error_show("Logger o config nulos en connect_master_server");
        return -1;
    }

    char *puerto_str = string_from_format("%d", config->puerto_master);
    int server = create_connection(logger, puerto_str, config->ip_master);
    free(puerto_str);

    if (server < 0)
    {
        return -1;
    }

    return server;
}

// Ahora recibe int, no puntero
void disconnect_master_server(t_log *logger, t_metadata *meta_socket, int master_conn)
{
    if (master_conn < 0) {
        log_warning(logger, " (MASTER): Conexión inválida o ya cerrada.");
        return;
    }

    destroy_connection(logger, &master_conn); // acá sí paso dirección porque destroy cierra y pone -1
}

bool is_master_server_active(t_log *logger, int master_conn)
{
    return is_connection_active(logger, master_conn);
}