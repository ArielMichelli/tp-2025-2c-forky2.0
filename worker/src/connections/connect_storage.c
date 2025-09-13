#include "connections.h"
#include <commons/string.h>
#include <errno.h>
#include <sys/socket.h>
#include "../main.h"

int connect_storage_server(t_log *logger, t_config_worker *config)
{
    if (!logger || !config) {
        t_metadata *meta = metadata_create_full(LOG_SOCKET, __FILE__, __LINE__);
        logger_error(logger, "Logger o config nulos en connect_storage_server", meta);
        metadata_destroy(meta);
        return -1;
    }

    char *puerto_str = string_from_format("%d", config->puerto_storage);
    int server = create_connection(logger, puerto_str, config->ip_storage);
    free(puerto_str);

    if (server < 0) {
        t_metadata *meta = metadata_create_full(LOG_SOCKET, __FILE__, __LINE__);
        metadata_add(meta, "ip_storage", config->ip_storage);
        char puerto[16];
        snprintf(puerto, sizeof(puerto), "%d", config->puerto_storage);
        metadata_add(meta, "puerto_storage", puerto);

        logger_error(logger, "Error al conectar con Storage", meta);
        metadata_destroy(meta);
        return -1;
    }

    t_metadata *meta = metadata_create_full(LOG_SOCKET, __FILE__, __LINE__);
    char puerto[16];
    snprintf(puerto, sizeof(puerto), "%d", config->puerto_storage);
    metadata_add(meta, "prt", puerto);
    metadata_add(meta, "host", config->ip_storage);

    logger_info(logger, "\x1b[36m↳ Conectado exitosamente al 'storage'.\x1b[0m", meta);
    metadata_destroy(meta);

    return server;
}

void disconnect_storage_server(t_log *logger, int storage_conn)
{
    if (storage_conn < 0) {
        t_metadata *meta = metadata_create_full(LOG_SOCKET, __FILE__, __LINE__);
        metadata_add(meta, "storage_conn", "-1");
        logger_warning(logger, "Conexión inválida o ya cerrada", meta);
        metadata_destroy(meta);
        return;
    }

    destroy_connection(logger, &storage_conn);

    t_metadata *meta = metadata_create_full(LOG_SOCKET, __FILE__, __LINE__);
    char conn_str[16];
    snprintf(conn_str, sizeof(conn_str), "%d", storage_conn);
    metadata_add(meta, "storage_conn", conn_str);

    logger_info(logger, "Desconectado del Storage", meta);
    metadata_destroy(meta);
}

int is_storage_server_active(t_log *logger, int storage_conn)
{
    (void)logger;
    if (storage_conn < 0) {
        return 0;
    }
    
    // TODO: Implementar ping/heartbeat al Storage
    // Por ahora verificamos que el socket esté válido
    char test_byte;
    ssize_t result = recv(storage_conn, &test_byte, 1, MSG_PEEK | MSG_DONTWAIT);
    
    if (result == 0) {
        // Conexión cerrada por el otro extremo
        return 0;
    } else if (result < 0) {
        // Si el error es EAGAIN/EWOULDBLOCK, significa que no hay datos pero la conexión está activa
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 1;
        }
        // Otros errores indican conexión perdida
        return 0;
    }
    
    // Hay datos disponibles, conexión activa
    return 1;
}
