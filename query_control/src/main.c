#include "./main.h"
#include "./connections/connections.h"

#define MODULE_NAME "Query control"
#define MIN_ARGS 3
#define MAX_ARGS 3

int main(int argc, char *argv[])
{
    if (!valid_range_params(argc, MIN_ARGS, MAX_ARGS))
    {
        error_show("Abortar! - No se respeto el formato: [archivo_config] [archivo_query] [prioridad].");
        abort();
    }

    char *archivo_config = argv[1];
    char *archivo_query = argv[2];
    int prioridad = atoi(argv[3]);

    t_config_query_control *config = cargar_configuracion(archivo_config);
    if (config == NULL)
    {
        error_show("Abortar! - La configuración fue NULA.");
        abort();
    }

    t_log *logger = logger_create("query.log", "query", log_level_from_string(config->log_level));
    t_metadata *meta_core = metadata_create(LOG_CORE);
    t_metadata *meta_socket = metadata_create(LOG_SOCKET);

    metadata_add(meta_core, "Config", string_from_format("%s", archivo_config));
    metadata_add(meta_core, "Query", string_from_format("%s", archivo_query));
    metadata_add(meta_core, "Prioridad", string_from_format("%d", prioridad));
    logger_info(logger, "Mod OK.", meta_core);
    metadata_clear(meta_core);

    // Me intento conectar al modulo master
    int master_conn = connect_master_server(logger, config);

    if (master_conn < 0)
        return EXIT_FAILURE;

    // Espero respuestas del modulo master
    while (is_master_server_active(logger, master_conn))
    {
        /*
        TODO:
        Dentro de este while valida que la conection con el master este activa
        Si se desactiva es necesario manejar el error.
        - Validar que la desactivación fue porque finalizo el programa exitosamente o no.
        - Agregar el handshake de escucha con el master.
        - Realizar acciones con el master.
        - Cortar la conection manualmente si lo amerita.
        */

        usleep(1000000); // REMOVER: Esto es para no saturar la CPU ;) 1.000.000 microsegundos = 1 segundo
    }

    // Me desconecto del modulo master
    disconnect_master_server(logger, meta_socket, master_conn);

    return EXIT_SUCCESS;
}
