#include "./main.h"
#include <stdio.h>
#include <unistd.h>
#include <utils/protocol.h>
#include <utils/parameters.h>
#include "connections/connections.h"

#define MODULE_NAME "Worker"
#define MIN_ARGS 2
#define MAX_ARGS 2

int main(int argc, char *argv[])
{
    if (!valid_range_params(argc, MIN_ARGS, MAX_ARGS))
    {
        error_show("\x1b[31m[[Abortar!]]\x1b[0m No se respetó el formato: [archivo_config] [ID Worker].");
        abort();
    }

    char *archivo_config = argv[1];
    char *id_worker = argv[2];

    // === Cargar configuración ===
    t_config_worker *config = cargar_configuracion(archivo_config);
    if (config == NULL)
    {
        error_show("\x1b[31m[[Abortar!]]\x1b[0m La configuración fue NULA.");
        abort();
    }

    // === Logger ===
    t_log *logger = logger_create("worker.log", "WORKER", log_level_from_string(config->log_level));
    t_metadata *meta_core = metadata_create(LOG_CORE);
    t_metadata *meta_socket = metadata_create(LOG_SOCKET);

    metadata_add(meta_core, "cfg", string_from_format("%s", archivo_config));
    metadata_add(meta_core, "id", string_from_format("%s", id_worker));
    logger_info(logger, "Mod Ok.", meta_core);
    metadata_clear(meta_core);

    // === Conexión al Storage ===
    int storage_conn = connect_storage_server(logger, config);
    if (storage_conn < 0)
    {
        error_show("\x1b[31m[[Abortar!]]\x1b[0m No se pudo conectar al módulo Storage.");
        abort();
    }

    // Worker -> Storage: Handshake
    uint32_t worker_id = (uint32_t)atoi(id_worker); // convierte ID numérico
    if (protocol_send_worker_handshake(storage_conn, worker_id) < 0)
    {
        error_show("Error - Falló el envío de handshake al Storage.");
        disconnect_storage_server(logger, storage_conn);
        abort();
    }

    // Storage -> Worker: Handshake OK
    uint32_t block_size = 0;
    if (protocol_recv_storage_handshake_ok(storage_conn, &block_size) < 0)
    {
        error_show("Error - Handshake inválido desde Storage.");
        disconnect_storage_server(logger, storage_conn);
        abort();
    }

    metadata_add(meta_socket, "block_size", string_from_format("%u bytes", block_size));
    metadata_add(meta_socket, "id", string_from_format("%s", id_worker));
    logger_info(logger, "\x1b[36m↳ Handshake exitosamente con 'storage'.\x1b[0m", meta_socket);
    metadata_clear(meta_socket);

    // === Conexión al Master ===
    int master_conn = connect_master_server(logger, config);
    if (master_conn < 0)
    {
        error_show("\x1b[31m[[Abortar!]]\x1b[0m No se pudo conectar al módulo Master.");
        disconnect_storage_server(logger, storage_conn);
        abort();
    }

    // === Loop principal ===
    while (is_master_server_active(logger, master_conn))
    {
        // TODO:
        // - Esperar asignaciones del Master
        // - Ejecutar queries en Storage
        // - Manejar desconexiones
        usleep(1000000); // 1 segundo para no quemar CPU
    }

    // === Desconexiones y cleanup ===
    disconnect_master_server(logger, master_conn);
    disconnect_storage_server(logger, storage_conn);

    logger_info(logger, "Worker finalizado.", NULL);

    return EXIT_SUCCESS;
}
