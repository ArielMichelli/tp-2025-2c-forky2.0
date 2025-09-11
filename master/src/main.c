#include "./main.h"
#include "./connections/connections.h"

#define MODULE_NAME "Master"
#define CONFIG_PATH "./master.config"
#define TOTAL_ARGS 0
#define MAX_QUERIES 100

int main(int argc, char *argv[])
{
    // Validar que no haya parámetros
    if (!valid_max_params(argc, TOTAL_ARGS))
    {
        error_show("No se respeto el formato: Master NO recibe parametros");
        return EXIT_FAILURE;
    }

    // Cargar configuración
    t_config_master *config = cargar_configuracion(CONFIG_PATH);
    if (!config)
    {
        error_show("La configuración fue NULA.");
        return EXIT_FAILURE;
    }

    // Inicializar logger
    t_log *logger = logger_create("master.log", "master", log_level_from_string(config->log_level));
    t_metadata *meta_core = metadata_create(LOG_CORE);

    metadata_add(meta_core, "Planning", string_from_format("%s", config->algoritmo_planning));
    metadata_add(meta_core, "tAging", string_from_format("%dms", config->tiempo_aging));
    logger_info(logger, "Mod OK.", meta_core);
    metadata_clear(meta_core);

    // Crear servidor de query controls
    int server_socket = create_server(logger, config);
    if (server_socket < 0)
    {
        log_error(logger, "No se pudo iniciar el servidor de query_controls.");
        return EXIT_FAILURE;
    }

    // Lista de clientes
    t_list *clientes = list_create();
    int next_id = 0;

    launch_check_connections_thread(logger, clientes);

    while (true)
    {
        t_client_connection *nuevo_cliente = accept_clients(logger, server_socket, clientes, &next_id);
        if (nuevo_cliente) {
            // Cliente conectado exitosamente, el logging ya se hace en accept_clients
        }
        usleep(1000000);
    }

    return EXIT_SUCCESS;
}
