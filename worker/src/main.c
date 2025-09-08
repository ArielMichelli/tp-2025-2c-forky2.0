#include "./main.h"
#include <stdio.h>


#define MODULE_NAME "Worker"
#define MIN_ARGS 2
#define MAX_ARGS 2

int main(int argc, char *argv[])
{
    if (!valid_range_params(argc, MIN_ARGS, MAX_ARGS))
    {
        error_show("Abortar! - No se respeto el formato: [archivo_config] [ID Worker].");
        abort();
    }
    
    char *archivo_config = argv[1];
    char *id_worker = argv[2];
    
    t_config_worker *config = cargar_configuracion(archivo_config);
    if (config == NULL)
    {
        error_show("Abortar! - La configuración fue NULA.");
        abort();
    }

    t_log *logger = logger_create("worker.log", "worker", log_level_from_string(config->log_level));
    t_metadata *meta_core = metadata_create(LOG_CORE);
    t_metadata *meta_socket = metadata_create(LOG_SOCKET);

    metadata_add(meta_core, "cfg", string_from_format("%s", archivo_config));
    metadata_add(meta_core, "id", string_from_format("%s", id_worker));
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
