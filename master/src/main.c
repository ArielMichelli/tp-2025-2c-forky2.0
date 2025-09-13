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
            // Procesar el cliente en un hilo separado para mantener conexión persistente
            pthread_t client_thread;
            t_client_handler_args *args = malloc(sizeof(t_client_handler_args));
            args->logger = logger;
            args->client = nuevo_cliente;
            args->query_sessions = NULL;  // Simplificado por ahora
            args->next_query_id = NULL;   // Simplificado por ahora
            
            pthread_create(&client_thread, NULL, handle_client_thread, args);
            pthread_detach(client_thread);
        }
        // usleep(100000); // 100ms
    }

    return EXIT_SUCCESS;
}

void* handle_client_thread(void* arg) {
    t_client_handler_args* args = (t_client_handler_args*)arg;
    
    if (!args) {
        return NULL;
    }
    
    t_log* logger = args->logger;
    t_client_connection* client = args->client;
    
    if (!logger || !client) {
        free(args);
        return NULL;
    }

    t_metadata *meta = metadata_create(LOG_SOCKET);
    metadata_add(meta, "client_id", string_from_format("%d", client->client_id));
    metadata_add(meta, "socket", string_from_format("%d", client->socket_conn));
    logger_info(logger, "↳ Iniciando hilo para cliente persistente.", meta);
    metadata_clear(meta);

    // Mantener conexión activa hasta que la query termine
    while (is_connection_active(logger, client->socket_conn)) {
        // TODO: Procesar mensajes del cliente
        // - Si es QueryControl: recibir query, crear sesión, mantener conexión
        // - Si es Worker: registrar worker, asignar queries, reenviar resultados
        
        // usleep(500000); // 500ms
    }

    meta = metadata_create(LOG_SOCKET);
    metadata_add(meta, "client_id", string_from_format("%d", client->client_id));
    logger_warning(logger, "Cliente desconectado, finalizando hilo.", meta);
    metadata_clear(meta);

    free(args);
    return NULL;
}