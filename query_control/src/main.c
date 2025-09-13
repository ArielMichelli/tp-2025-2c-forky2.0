#include "./main.h"
#include "./connections/connections.h"
#include <utils/parameters.h>

#define MODULE_NAME "Query control"
#define MIN_ARGS 3
#define MAX_ARGS 3

int main(int argc, char *argv[])
{
    if (!valid_range_params(argc, MIN_ARGS, MAX_ARGS))
    {
        error_show("\x1b[31m[[Abortar!]]\x1b[0m No se respeto el formato: [archivo_config] [archivo_query] [prioridad].");
        abort();
    }

    char *archivo_config = argv[1];
    char *archivo_query = argv[2];
    int prioridad = atoi(argv[3]);

    t_config_query_control *config = cargar_configuracion(archivo_config);
    if (config == NULL)
    {
        error_show("\x1b[31m[[Abortar!]]\x1b[0m La configuración fue NULA.");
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

    char *query_content = read_query_file_content(archivo_query);
    if (!query_content)
    {
        error_show("\x1b[31m[[Abortar!]]\x1b[0m No se pudo leer el archivo de query.");
        disconnect_master_server(logger, NULL, master_conn);
        return EXIT_FAILURE;
    }

    // t_metadata *meta_read = metadata_create(LOG_CORE);
    // metadata_add(meta_read, "File", archivo_query);
    // metadata_add(meta_read, "Tag", "QueryFile");
    // metadata_add(meta_read, "Content", query_content);
    // logger_info(logger, "## Lectura realizada.", meta_read);
    // metadata_clear(meta_read);

    // log_info(logger, "## Lectura realizada: Archivo <%s:%s>, contenido: <%s>", archivo_query, "QueryFile" , query_content );

    char clean[4096];
    int j = 0;

    for (int i = 0; query_content[i] && j < sizeof(clean) - 1; i++)
    {
        if (query_content[i] == '\n')
        {
            clean[j++] = '|';
        }
        else
        {
            clean[j++] = query_content[i];
        }
    }
    clean[j] = '\0';

    log_debug(logger, "## Lectura realizada: Archivo <%s:%s>, contenido: <%s>",
              archivo_query, "QueryFile", clean);

    if (protocol_send_query_submit(master_conn, archivo_query, prioridad) < 0)
    {
        error_show("\x1b[31m[[Abortar!]]\x1b[0m Falló el envío de la query al Master.");
        disconnect_master_server(logger, NULL, master_conn);
        free(query_content);
        return EXIT_FAILURE;
    }

    uint32_t query_id = 0;
    if (protocol_recv_query_confirm(master_conn, &query_id) < 0)
    {
        error_show("\x1b[31m[[Abortar!]]\x1b[0m No se recibió confirmación del Master.");
        disconnect_master_server(logger, NULL, master_conn);
        free(query_content);
        return EXIT_FAILURE;
    }

    t_metadata *meta_confirm = metadata_create(LOG_CORE);
    metadata_add(meta_confirm, "QueryID", string_from_format("%d", query_id));
    logger_info(logger, "Confirmación de recepción del Master recibida.", meta_confirm);
    metadata_clear(meta_confirm);

    free(query_content);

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

    t_metadata *meta_end = metadata_create(LOG_CORE);
    metadata_add(meta_end, "Motivo", "Desconexión del Master");
    logger_info(logger, "## Query Finalizada.", meta_end);
    metadata_clear(meta_end);

    // Me desconecto del modulo master
    disconnect_master_server(logger, meta_socket, master_conn);

    return EXIT_SUCCESS;
}
