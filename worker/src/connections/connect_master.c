#include "connections.h"
#include <commons/string.h>
#include "../main.h"
#include <utils/protocol.h>

int connect_master_server(t_log *logger, t_config_worker *config, int worker_id)
{
    if (!logger || !config)
    {
        t_metadata *meta = metadata_create_full(LOG_SOCKET, __FILE__, __LINE__);
        logger_error(logger, "(MASTER) Logger o config nulos en connect_master_server", meta);
        metadata_destroy(meta);
        return -1;
    }

    // Crear conexión TCP con el Master
    char *puerto_str = string_from_format("%d", config->puerto_master);
    int server = create_connection(logger, puerto_str, config->ip_master);
    free(puerto_str);

    if (server < 0)
    {
        t_metadata *meta = metadata_create_full(LOG_SOCKET, __FILE__, __LINE__);
        metadata_add(meta, "ip_master", config->ip_master);
        char puerto[16];
        snprintf(puerto, sizeof(puerto), "%d", config->puerto_master);
        metadata_add(meta, "puerto_master", puerto);

        logger_error(logger, "(MASTER) Error al conectar con Master", meta);
        metadata_destroy(meta);
        return -1;
    }

    // Log conexión establecida
    t_metadata *meta = metadata_create_full(LOG_SOCKET, __FILE__, __LINE__);
    metadata_add(meta, "ip_master", config->ip_master);
    char puerto[16];
    snprintf(puerto, sizeof(puerto), "%d", config->puerto_master);
    metadata_add(meta, "puerto_master", puerto);
    logger_info(logger, "Conectado exitosamente al 'master'.", meta);
    metadata_destroy(meta);

    // ==========================================================
    // ⚙️ Registro del Worker en el Master
    // ==========================================================
    t_metadata *meta_reg = metadata_create_full(LOG_CORE, __FILE__, __LINE__);
    metadata_add(meta_reg, "WorkerID", string_from_format("%u", worker_id));
    logger_info(logger, "Enviando registro al Master...", meta_reg);
    metadata_destroy(meta_reg);

    // Enviar registro
    if (protocol_send_worker_register_master(server, worker_id) == 0)
    {
        uint32_t ack_id = 0;
        if (protocol_recv_worker_register_ack(server, &ack_id) == 0)
        {
            t_metadata *meta_ack = metadata_create_full(LOG_CORE, __FILE__, __LINE__);
            metadata_add(meta_ack, "WorkerID", string_from_format("%u", ack_id));
            logger_info(logger, "Registro confirmado por el Master ✅", meta_ack);
            metadata_destroy(meta_ack);
        }
        else
        {
            t_metadata *meta_fail_ack = metadata_create_full(LOG_CORE, __FILE__, __LINE__);
            logger_error(logger, "No se recibió ACK del Master tras el registro ❌", meta_fail_ack);
            metadata_destroy(meta_fail_ack);
        }
    }
    else
    {
        t_metadata *meta_fail_send = metadata_create_full(LOG_CORE, __FILE__, __LINE__);
        logger_error(logger, "Error al enviar registro del Worker al Master ❌", meta_fail_send);
        metadata_destroy(meta_fail_send);
        close(server);
        return -1;
    }

    return server;
}

void disconnect_master_server(t_log *logger, int master_conn)
{
    if (master_conn < 0)
    {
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
    if (master_conn < 0)
        return 0;
    // TODO: implementar verificación real del estado del socket
    return 1;
}
