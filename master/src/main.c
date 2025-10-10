#include "./main.h"
#include "./connections/connections.h"
#include <utils/protocol.h>

#define MODULE_NAME "Master"
#define CONFIG_PATH "./master.config"
#define TOTAL_ARGS 1 // allow at most 1 parameter: [archivo_config]
#define MAX_QUERIES 100

int main(int argc, char *argv[])
{
    // Validar que se pase como máximo 1 parámetro opcional: [archivo_config]
    if (!valid_max_params(argc, TOTAL_ARGS))
    {
        error_show("No se respeto el formato: ./bin/master [archivo_config]");
        return EXIT_FAILURE;
    }

    // Determinar ruta de configuración (por defecto o pasada por argv)
    char *config_path = (argc > 1) ? argv[1] : CONFIG_PATH;

    // Cargar configuración
    t_config_master *config = cargar_configuracion(config_path);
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

    // Lista de query sessions y mutex para protegerla
    t_list *query_sessions = list_create();
    pthread_mutex_t query_sessions_mutex = PTHREAD_MUTEX_INITIALIZER;

    // Contador para client IDs (usado por accept_clients)
    int client_next_id = 0;

    // Contador autoincremental para IDs de query y su mutex
    uint32_t query_next_id = 0;
    pthread_mutex_t query_next_id_mutex = PTHREAD_MUTEX_INITIALIZER;

    // Contador de workers activos (para nivel de multiprocesamiento)
    int worker_count = 0;
    pthread_mutex_t worker_count_mutex = PTHREAD_MUTEX_INITIALIZER;


    launch_check_connections_thread(logger, clientes, &worker_count, &worker_count_mutex);

    while (true)
    {
    t_client_connection *nuevo_cliente = accept_clients(logger, server_socket, clientes, &client_next_id);
        if (nuevo_cliente) {
            // Procesar el cliente en un hilo separado para mantener conexión persistente
            pthread_t client_thread;
            t_client_handler_args *args = malloc(sizeof(t_client_handler_args));
            args->logger = logger;
            args->client = nuevo_cliente;
            args->query_sessions = query_sessions;
            args->next_query_id = &query_next_id;
            args->query_sessions_mutex = &query_sessions_mutex;
            args->next_id_mutex = &query_next_id_mutex;
            args->worker_count = &worker_count;
            args->worker_count_mutex = &worker_count_mutex;
            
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

    // Peek the first byte (opcode) to decide if this is a QueryControl submit or Worker register
    uint8_t op = 0;
    int peeked = recv(client->socket_conn, &op, 1, MSG_PEEK);
    if (peeked > 0 && op == OP_QUERY_SUBMIT) {
        // It's a QueryControl submit
        char* query_path = NULL;
        uint32_t priority = 0;
        int recv_res = protocol_recv_query_submit(client->socket_conn, &query_path, &priority);
        if (recv_res == 0 && query_path) {
        // Asignar ID al Query respetando el mutex
        uint32_t assigned_id = 0;
        if (args->next_id_mutex && args->next_query_id) {
            pthread_mutex_lock(args->next_id_mutex);
            assigned_id = *args->next_query_id;
            (*args->next_query_id)++;
            pthread_mutex_unlock(args->next_id_mutex);
        }

        // Crear el t_query_session
        t_query_session* session = malloc(sizeof(t_query_session));
        session->query_id = assigned_id;
        session->querycontrol_socket = client->socket_conn;
        session->worker_socket = -1;
        session->query_path = string_duplicate(query_path);
        session->priority = priority;
        session->is_active = false;

        // Agregar a query_sessions protegido por mutex
        if (args->query_sessions && args->query_sessions_mutex) {
            pthread_mutex_lock(args->query_sessions_mutex);
            list_add(args->query_sessions, session);
            pthread_mutex_unlock(args->query_sessions_mutex);
        }

        // Enviar confirmación al QueryControl
        if (protocol_send_query_confirm(client->socket_conn, assigned_id) < 0) {
            t_metadata* m = metadata_create(LOG_CORE);
            metadata_add(m, "QueryID", string_from_format("%u", assigned_id));
            logger_error(logger, "Fallo al enviar confirmacion al QueryControl.", m);
            metadata_clear(m);
            // Cleanup: remover session
            if (args->query_sessions && args->query_sessions_mutex) {
                pthread_mutex_lock(args->query_sessions_mutex);
                // Buscar el índice del elemento y removerlo por índice
                for (int _i = 0; _i < list_size(args->query_sessions); _i++) {
                    void* _elem = list_get(args->query_sessions, _i);
                    if (_elem == (void*)session) {
                        list_remove(args->query_sessions, _i);
                        break;
                    }
                }
                pthread_mutex_unlock(args->query_sessions_mutex);
            }
            free(session->query_path);
            free(session);
            free(query_path);
            free(args);
            return NULL;
        }

        // Logs obligatorios: Conexión de Query Control
        t_metadata* mlog = metadata_create(LOG_CORE);
        metadata_add(mlog, "QueryPath", string_from_format("%s", session->query_path));
        metadata_add(mlog, "Prioridad", string_from_format("%u", session->priority));
        metadata_add(mlog, "QueryID", string_from_format("%u", session->query_id));
        // Nivel multiprocesamiento: cantidad de workers activos
        int current_workers = 0;
        if (args->worker_count && args->worker_count_mutex) {
            pthread_mutex_lock(args->worker_count_mutex);
            current_workers = *args->worker_count;
            pthread_mutex_unlock(args->worker_count_mutex);
        }
        metadata_add(mlog, "NivelMultiprocesamiento", string_from_format("%d", current_workers));
        logger_info(logger, "## Se conecta un Query Control para ejecutar la Query", mlog);
        metadata_clear(mlog);

            free(query_path);
        }
    } else if (peeked > 0 && op == OP_MASTER_WORKER_REGISTER) {
        // Es un Worker registrándose
        uint32_t worker_id = 0;
        if (protocol_recv_worker_register(client->socket_conn, &worker_id) == 0) {
            // Marcar este cliente como Worker
            client->type = CLIENT_TYPE_WORKER;
            client->worker_id = worker_id;
            
            // Incrementar contador de workers de forma segura
            int workers_after_increment = 0;
            if (args->worker_count && args->worker_count_mutex) {
                pthread_mutex_lock(args->worker_count_mutex);
                (*args->worker_count)++;
                workers_after_increment = *args->worker_count;
                pthread_mutex_unlock(args->worker_count_mutex);
            }
            
            // Enviar ACK al Worker
            if (protocol_send_worker_register_ack(client->socket_conn, worker_id) == 0) {
                // Log obligatorio: Conexión de Worker
                t_metadata* m = metadata_create(LOG_CORE);
                metadata_add(m, "WorkerID", string_from_format("%u", worker_id));
                metadata_add(m, "Cantidad", string_from_format("%d", workers_after_increment));
                logger_info(logger, "## Se conecta el Worker", m);
                metadata_clear(m);
            }
        }
    }


    // Mantener conexión activa hasta que la query termine
    while (is_connection_active(logger, client->socket_conn)) {
        // TODO: Procesar mensajes del cliente (lecturas, resultados, etc.)
        usleep(200000); // 200ms para no saturar CPU
    }

    meta = metadata_create(LOG_SOCKET);
    metadata_add(meta, "client_id", string_from_format("%d", client->client_id));
    logger_warning(logger, "Cliente desconectado, finalizando hilo.", meta);
    metadata_clear(meta);

    free(args);
    return NULL;
}