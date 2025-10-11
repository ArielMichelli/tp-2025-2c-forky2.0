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

    // Lista de workers idle (disponibles para asignar queries)
    t_list *workers_idle = list_create();
    pthread_mutex_t workers_idle_mutex = PTHREAD_MUTEX_INITIALIZER;

    launch_check_connections_thread(logger, clientes, &worker_count, &worker_count_mutex, workers_idle, &workers_idle_mutex);

    // Lanzar thread del scheduler FIFO
    pthread_t scheduler_tid;
    t_scheduler_args *scheduler_args = malloc(sizeof(t_scheduler_args));
    scheduler_args->logger = logger;
    scheduler_args->query_sessions = query_sessions;
    scheduler_args->query_sessions_mutex = &query_sessions_mutex;
    scheduler_args->workers_idle = workers_idle;
    scheduler_args->workers_idle_mutex = &workers_idle_mutex;
    pthread_create(&scheduler_tid, NULL, scheduler_thread, scheduler_args);
    pthread_detach(scheduler_tid);

    while (true)
    {
        t_client_connection *nuevo_cliente = accept_clients(logger, server_socket, clientes, &client_next_id);
        if (nuevo_cliente)
        {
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
            args->workers_idle = workers_idle;
            args->workers_idle_mutex = &workers_idle_mutex;

            pthread_create(&client_thread, NULL, handle_client_thread, args);
            pthread_detach(client_thread);
        }
        // usleep(100000); // 100ms
    }

    return EXIT_SUCCESS;
}

void *handle_client_thread(void *arg)
{
    t_client_handler_args *args = (t_client_handler_args *)arg;

    if (!args)
    {
        return NULL;
    }

    t_log *logger = args->logger;
    t_client_connection *client = args->client;

    if (!logger || !client)
    {
        free(args);
        return NULL;
    }

    t_metadata *meta = metadata_create(LOG_SOCKET);
    metadata_add(meta, "client_id", string_from_format("%d", client->client_id));
    metadata_add(meta, "socket", string_from_format("%d", client->socket_conn));
    logger_info(logger, "Iniciando hilo para cliente persistente.", meta);
    metadata_clear(meta);

    // Peek the first byte (opcode) to decide if this is a QueryControl submit or Worker register
    uint8_t op = 0;
    int peeked = recv(client->socket_conn, &op, 1, MSG_PEEK);
    if (peeked > 0 && op == OP_QUERY_SUBMIT)
    {
        // It's a QueryControl submit
        char *query_path = NULL;
        uint32_t priority = 0;
        int recv_res = protocol_recv_query_submit(client->socket_conn, &query_path, &priority);
        if (recv_res == 0 && query_path)
        {
            // Asignar ID al Query respetando el mutex
            uint32_t assigned_id = 0;
            if (args->next_id_mutex && args->next_query_id)
            {
                pthread_mutex_lock(args->next_id_mutex);
                assigned_id = *args->next_query_id;
                (*args->next_query_id)++;
                pthread_mutex_unlock(args->next_id_mutex);
            }

            // Crear el t_query_session
            t_query_session *session = malloc(sizeof(t_query_session));
            session->query_id = assigned_id;
            session->querycontrol_socket = client->socket_conn;
            session->worker_socket = -1;
            session->query_path = string_duplicate(query_path);
            session->priority = priority;
            session->is_active = false;

            // Agregar a query_sessions protegido por mutex
            if (args->query_sessions && args->query_sessions_mutex)
            {
                pthread_mutex_lock(args->query_sessions_mutex);
                list_add(args->query_sessions, session);
                pthread_mutex_unlock(args->query_sessions_mutex);
            }

            // Enviar confirmación al QueryControl
            if (protocol_send_query_confirm(client->socket_conn, assigned_id) < 0)
            {
                t_metadata *m = metadata_create(LOG_CORE);
                metadata_add(m, "QueryID", string_from_format("%u", assigned_id));
                logger_error(logger, "Fallo al enviar confirmacion al QueryControl.", m);
                metadata_clear(m);
                // Cleanup: remover session
                if (args->query_sessions && args->query_sessions_mutex)
                {
                    pthread_mutex_lock(args->query_sessions_mutex);
                    // Buscar el índice del elemento y removerlo por índice
                    for (int _i = 0; _i < list_size(args->query_sessions); _i++)
                    {
                        void *_elem = list_get(args->query_sessions, _i);
                        if (_elem == (void *)session)
                        {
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
            t_metadata *mlog = metadata_create(LOG_CORE);
            metadata_add(mlog, "QueryPath", string_from_format("%s", session->query_path));
            metadata_add(mlog, "Prioridad", string_from_format("%u", session->priority));
            metadata_add(mlog, "QueryID", string_from_format("%u", session->query_id));
            // Nivel multiprocesamiento: cantidad de workers activos
            int current_workers = 0;
            if (args->worker_count && args->worker_count_mutex)
            {
                pthread_mutex_lock(args->worker_count_mutex);
                current_workers = *args->worker_count;
                pthread_mutex_unlock(args->worker_count_mutex);
            }
            metadata_add(mlog, "NivelMultiprocesamiento", string_from_format("%d", current_workers));
            logger_info(logger, "## Se conecta un Query Control para ejecutar la Query", mlog);
            metadata_clear(mlog);

            free(query_path);
        }
    }
    else if (peeked > 0 && op == OP_MASTER_WORKER_REGISTER)
    {
        // Es un Worker registrándose
        uint32_t worker_id = 0;
        if (protocol_recv_worker_register(client->socket_conn, &worker_id) == 0)
        {
            // Marcar este cliente como Worker
            client->type = CLIENT_TYPE_WORKER;
            client->worker_id = worker_id;

            // Incrementar contador de workers de forma segura
            int workers_after_increment = 0;
            if (args->worker_count && args->worker_count_mutex)
            {
                pthread_mutex_lock(args->worker_count_mutex);
                (*args->worker_count)++;
                workers_after_increment = *args->worker_count;
                pthread_mutex_unlock(args->worker_count_mutex);
            }

            // Enviar ACK al Worker
            if (protocol_send_worker_register_ack(client->socket_conn, worker_id) == 0)
            {
                // Log obligatorio: Conexión de Worker
                t_metadata *m = metadata_create(LOG_CORE);
                metadata_add(m, "WorkerID", string_from_format("%u", worker_id));
                metadata_add(m, "Cantidad", string_from_format("%d", workers_after_increment));
                logger_info(logger, "## Se conecta el Worker", m);
                metadata_clear(m);

                // Agregar worker a lista de workers idle (disponible para asignación)
                t_worker_info *worker_info = malloc(sizeof(t_worker_info));
                worker_info->worker_id = worker_id;
                worker_info->socket_conn = client->socket_conn;
                worker_info->is_busy = false;

                if (args->workers_idle && args->workers_idle_mutex)
                {
                    pthread_mutex_lock(args->workers_idle_mutex);
                    list_add(args->workers_idle, worker_info);
                    pthread_mutex_unlock(args->workers_idle_mutex);
                }
            }
        }
    }

    // Mantener conexión activa hasta que la query termine
    while (is_connection_active(logger, client->socket_conn))
    {
        // Procesar mensajes del cliente
        // Si es Worker, puede recibir query complete
        if (client->type == CLIENT_TYPE_WORKER)
        {
            // Peek para ver si hay mensaje
            uint8_t op_peek = 0;
            int peek_res = recv(client->socket_conn, &op_peek, 1, MSG_PEEK | MSG_DONTWAIT);

            if (peek_res > 0 && op_peek == OP_MASTER_QUERY_COMPLETE)
            {
                // Worker completó una query
                uint32_t completed_query_id = 0;
                char *result = NULL;

                if (protocol_recv_query_complete(client->socket_conn, &completed_query_id, &result) == 0)
                {
                    // Buscar la session correspondiente
                    t_query_session *completed_session = NULL;

                    if (args->query_sessions && args->query_sessions_mutex)
                    {
                        pthread_mutex_lock(args->query_sessions_mutex);
                        for (int i = 0; i < list_size(args->query_sessions); i++)
                        {
                            t_query_session *sess = list_get(args->query_sessions, i);
                            if (sess->query_id == completed_query_id)
                            {
                                completed_session = sess;
                                break;
                            }
                        }
                        pthread_mutex_unlock(args->query_sessions_mutex);
                    }

                    if (completed_session && result)
                    {
                        // Enviar resultado al QueryControl
                        if (protocol_send_query_result(completed_session->querycontrol_socket,
                                                       completed_query_id, result) == 0)
                        {
                            // Log obligatorio: Query completada
                            t_metadata *m = metadata_create(LOG_CORE);
                            metadata_add(m, "QueryID", string_from_format("%u", completed_query_id));
                            metadata_add(m, "WorkerID", string_from_format("%u", client->worker_id));
                            logger_info(logger, "## Query completada y resultado enviado", m);
                            metadata_clear(m);
                        }

                        // Marcar worker como disponible nuevamente
                        if (args->workers_idle && args->workers_idle_mutex)
                        {
                            pthread_mutex_lock(args->workers_idle_mutex);
                            for (int i = 0; i < list_size(args->workers_idle); i++)
                            {
                                t_worker_info *winfo = list_get(args->workers_idle, i);
                                if (winfo->socket_conn == client->socket_conn)
                                {
                                    winfo->is_busy = false;
                                    break;
                                }
                            }
                            pthread_mutex_unlock(args->workers_idle_mutex);
                        }

                        // Marcar session como inactiva o removerla
                        if (args->query_sessions && args->query_sessions_mutex)
                        {
                            pthread_mutex_lock(args->query_sessions_mutex);
                            completed_session->is_active = false;
                            pthread_mutex_unlock(args->query_sessions_mutex);
                        }
                    }

                    if (result)
                        free(result);
                }
            }
        }

        usleep(200000); // 200ms para no saturar CPU
    }

    meta = metadata_create(LOG_SOCKET);
    metadata_add(meta, "client_id", string_from_format("%d", client->client_id));
    logger_warning(logger, "Cliente desconectado, finalizando hilo.", meta);
    metadata_clear(meta);

    free(args);
    return NULL;
}

void *scheduler_thread(void *arg)
{
    t_scheduler_args *args = (t_scheduler_args *)arg;

    if (!args)
    {
        return NULL;
    }

    t_log *logger = args->logger;
    t_list *query_sessions = args->query_sessions;
    pthread_mutex_t *query_sessions_mutex = args->query_sessions_mutex;
    t_list *workers_idle = args->workers_idle;
    pthread_mutex_t *workers_idle_mutex = args->workers_idle_mutex;

    t_metadata *meta = metadata_create(LOG_CORE);
    logger_info(logger, "## Scheduler FIFO iniciado", meta);
    metadata_clear(meta);

    while (true)
    {
        usleep(100000); // 100ms - revisar cada 0.1 segundos

        // Buscar una query pendiente (is_active=false)
        t_query_session *pending_query = NULL;

        if (query_sessions && query_sessions_mutex)
        {
            pthread_mutex_lock(query_sessions_mutex);
            for (int i = 0; i < list_size(query_sessions); i++)
            {
                t_query_session *sess = list_get(query_sessions, i);
                if (sess && !sess->is_active)
                {
                    pending_query = sess;
                    break; // FIFO: tomamos la primera pendiente
                }
            }
            pthread_mutex_unlock(query_sessions_mutex);
        }

        // Si hay query pendiente, buscar worker disponible
        if (pending_query)
        {
            t_worker_info *available_worker = NULL;

            if (workers_idle && workers_idle_mutex)
            {
                pthread_mutex_lock(workers_idle_mutex);
                for (int i = 0; i < list_size(workers_idle); i++)
                {
                    t_worker_info *winfo = list_get(workers_idle, i);
                    if (winfo && !winfo->is_busy)
                    {
                        available_worker = winfo;
                        winfo->is_busy = true; // Marcar como ocupado
                        break;                 // FIFO: tomamos el primer worker disponible
                    }
                }
                pthread_mutex_unlock(workers_idle_mutex);
            }

            // Si hay worker disponible, asignar la query
            if (available_worker)
            {
                // Asignar query al worker
                if (protocol_send_master_path(available_worker->socket_conn,
                                              pending_query->query_path,
                                              pending_query->query_id) == 0)
                {
                    // Marcar query como activa
                    pthread_mutex_lock(query_sessions_mutex);
                    pending_query->is_active = true;
                    pending_query->worker_socket = available_worker->socket_conn;
                    pthread_mutex_unlock(query_sessions_mutex);

                    // Log obligatorio: Asignación de query
                    t_metadata *m = metadata_create(LOG_CORE);
                    metadata_add(m, "QueryID", string_from_format("%u", pending_query->query_id));
                    metadata_add(m, "WorkerID", string_from_format("%u", available_worker->worker_id));
                    metadata_add(m, "QueryPath", string_from_format("%s", pending_query->query_path));
                    logger_info(logger, "## Query asignada a Worker (FIFO)", m);
                    metadata_clear(m);
                }
                else
                {
                    // Si falla el envío, liberar el worker
                    pthread_mutex_lock(workers_idle_mutex);
                    available_worker->is_busy = false;
                    pthread_mutex_unlock(workers_idle_mutex);
                }
            }
        }
    }

    return NULL;
}