#include "connections.h"
#include <commons/string.h>
#include "../main.h"

int connect_master_server(t_log *logger, t_config_worker *config)
{
    if (!logger || !config) {
        if (logger) log_error(logger, "(MASTER) Logger o config nulos en connect_master_server");
        return -1;
    }

    char *puerto_str = string_from_format("%d", config->puerto_master);
    int server = create_connection(logger, puerto_str, config->ip_master);
    free(puerto_str);

    if (server < 0) {
        log_error(logger, "(MASTER) Error al conectar con %s:%d",
                  config->ip_master, config->puerto_master);
        return -1;
    }

    log_info(logger, "(MASTER) Conectado exitosamente a %s:%d",
             config->ip_master, config->puerto_master);
    return server;
}

void disconnect_master_server(t_log *logger, int master_conn)
{
    if (master_conn < 0) {
        if (logger) log_warning(logger, "(MASTER) Conexión inválida o ya cerrada.");
        return;
    }

    destroy_connection(logger, &master_conn);
    if (logger) log_info(logger, "(MASTER) Desconectado.");
}

int is_master_server_active(t_log *logger, int master_conn)
{
    (void)logger;
    if (master_conn < 0) return 0;
    // Falta completar la funcionalidad real 
    return 1;
}
