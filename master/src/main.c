#include "./main.h"

#define MODULE_NAME "Master"
#define CONFIG_PATH "./master.config"

int main(int argc, char *argv[])
{
    // Valido que la cantidad de argumentos sean NINGUNO.
    if (!valid_max_params(argc, 0))
    {
        error_show("No se respeto el formato: Master NO recibe parametros");
        return EXIT_FAILURE;
    }

    // Cargar configuración
    t_config_master *config = cargar_configuracion(CONFIG_PATH);
    if (config == NULL)
    {
        error_show("La configuración fue NULA.");
        return EXIT_FAILURE;
    }

    // Inicializo el logger
    t_log *logger = logger_create("master.log", "master", log_level_from_string(config->log_level));
    t_metadata *meta_core = metadata_create(LOG_CORE);
    t_metadata *meta_socket = metadata_create(LOG_SOCKET);

    // Logeo todo para debugear con "metadata" para mayor facilidad de seguimineto.
    metadata_add(meta_core, "Planning", string_from_format("%s", config->algoritmo_planning));
    metadata_add(meta_core, "tAging", string_from_format("%dms", config->tiempo_aging));
    logger_info(logger, "Mod OK.", meta_core);
    metadata_clear(meta_core);

    // Levanto un servidor para las query controls
    int *query_controls_conn = create_query_controls_server(logger, config);

    // Me mantengo activo, hasta que algo rompa o termine.
    while (true)
    {
        int client_fd = accept_query_controls_client(logger, query_controls_conn);
        if (client_fd >= 0)
        {
            // manejar al cliente
        }
    }

    return EXIT_SUCCESS;
}
