#include "connections.h"
#include <commons/string.h>
#include "../main.h"

int connect_storage_server(t_log *logger, t_config_worker *config)
{
    if (!logger || !config) {
        log_error(logger, "Logger o config nulos en connect_storage_server");
        return -1;
    }

    char *puerto_str = string_from_format("%d", config->puerto_storage);
    int server = create_connection(logger, puerto_str, config->ip_storage);
    free(puerto_str);

    if (server < 0) {
        log_error(logger, "Error al conectar con Storage en %s:%d", config->ip_storage, config->puerto_storage);
        return -1;
    }

    log_info(logger, "Conectado exitosamente al Storage en %s:%d", config->ip_storage, config->puerto_storage);
    return server;
}

void disconnect_storage_server(t_log *logger, int storage_conn)
{
    if (storage_conn < 0) {
        log_warning(logger, " (STORAGE): Conexión inválida o ya cerrada.");
        return;
    }

    destroy_connection(logger, &storage_conn);
    log_info(logger, "Desconectado del Storage");
}

int is_storage_server_active(t_log *logger, int storage_conn)
{
    if (storage_conn < 0) {
        return 0;
    }
    // Falta completar la funcionalidad real 
    return 1;
}
