#include "connections.h"
#include <commons/string.h>
#include "../main.h"

int connect_master_server(t_log *logger, t_config_worker *config)
{
    if (!logger || !config) {
        t_metadata *meta = metadata_create_full(LOG_SOCKET, __FILE__, __LINE__);
        logger_error(logger, "(MASTER) Logger o config nulos en connect_master_server", meta);
        metadata_destroy(meta);
        return -1;
    }

    char *puerto_str = string_from_format("%d", config->puerto_master);
    int server = create_connection(logger, puerto_str, config->ip_master);
    free(puerto_str);

    if (server < 0) {
        t_metadata *meta = metadata_create_full(LOG_SOCKET, __FILE__, __LINE__);
        metadata_add(meta, "ip_master", config->ip_master);
        char puerto[16];
        snprintf(puerto, sizeof(puerto), "%d", config->puerto_master);
        metadata_add(meta, "puerto_master", puerto);

        logger_error(logger, "(MASTER) Error al conectar con Master", meta);
        metadata_destroy(meta);
        return -1;
    }

    t_metadata *meta = metadata_create_full(LOG_SOCKET, __FILE__, __LINE__);
    metadata_add(meta, "ip_master", config->ip_master);
    char puerto[16];
    snprintf(puerto, sizeof(puerto), "%d", config->puerto_master);
    metadata_add(meta, "puerto_master", puerto);

    logger_info(logger, "\x1b[36m ↳ Conectado exitosamente al 'master'.\x1b[0m", meta);
    metadata_destroy(meta);

    return server;
}

void disconnect_master_server(t_log *logger, int master_conn)
{
    if (master_conn < 0) {
        t_metadata *meta = metadata_create_full(LOG_SOCKET, __FILE__, __LINE__);
        metadata_add(meta, "master_conn", "-1");
        logger_warning(logger, "(MASTER) Conexión inválida o ya cerrada", meta);
        metadata_destroy(meta);
        return;
    }

    destroy_connection(logger, &master_conn);

    t_metadata *meta = metadata_create_full(LOG_SOCKET, __FILE__, __LINE__);
    char conn_str[16];
    snprintf(conn_str, sizeof(conn_str), "%d", master_conn);
    metadata_add(meta, "master_conn", conn_str);

    logger_info(logger, "(MASTER) Desconectado", meta);
    metadata_destroy(meta);
}

int is_master_server_active(t_log *logger, int master_conn)
{
    (void)logger;
    if (master_conn < 0) return 0;
    // Falta completar la funcionalidad real 
    return 1;
}
