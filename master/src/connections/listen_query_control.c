#include "./connections.h"
#include <fcntl.h>

int create_query_controls_server(t_log *logger, t_config_master *config) {
    if (!logger || !config) return -1;

    char *puerto_str = string_from_format("%d", config->puerto_master);
    int server_socket = start_server(logger, config->ip_master, puerto_str);
    free(puerto_str);

    if (server_socket < 0) {
        logger_error(logger, "No se pudo crear el servidor de query_controls.", metadata_create(LOG_SOCKET));
        return -1;
    }

    return server_socket;
}

t_client_connection* accept_query_controls_client(t_log *logger, int server_socket, t_list *clientes, int *next_id)
{
    if (!logger || !clientes || !next_id || server_socket < 0) return NULL;

    // Non-blocking accept
    struct sockaddr_in dir_cliente;
    socklen_t tam_dir = sizeof(dir_cliente);
    int client_fd = accept(server_socket, (struct sockaddr*)&dir_cliente, &tam_dir);
    if (client_fd < 0) {
        return NULL; // No hay cliente nuevo
    }

    // Crear estructura de cliente
    t_client_connection *cliente = malloc(sizeof(t_client_connection));
    cliente->client_id = (*next_id)++;
    cliente->socket_conn = client_fd;

    // Agregar a lista de clientes
    list_add(clientes, cliente);

    t_metadata *meta = metadata_create(LOG_SOCKET);
    metadata_add(meta, "client_id", string_from_format("%d", cliente->client_id));
    metadata_add(meta, "client_socket", string_from_format("%d", cliente->socket_conn));
    logger_info(logger, "Cliente conectado a query_controls.", meta);
    metadata_clear(meta);

    return cliente;
}

void check_queries_connections(t_log *logger, t_metadata *meta_socket, t_list *clientes) {
    if (!logger || !clientes) return;

    t_list *clientes_a_eliminar = list_create();

    for (int i = 0; i < list_size(clientes); i++) {
        t_client_connection *cliente = list_get(clientes, i);
        if (!cliente) continue;

        if (!is_connection_active(logger, cliente->socket_conn)) {
            t_metadata *meta = metadata_create(LOG_SOCKET);
            metadata_add(meta, "client_id", string_from_format("%d", cliente->client_id));
            metadata_add(meta, "client_socket", string_from_format("%d", cliente->socket_conn));
            logger_warning(logger, "Se desconecto un cliente.", meta);
            metadata_clear(meta);
            destroy_connection(logger, &cliente->socket_conn);
            list_add(clientes_a_eliminar, cliente);
        }
    }

    for (int i = 0; i < list_size(clientes_a_eliminar); i++) {
        t_client_connection *c = list_get(clientes_a_eliminar, i);
        list_remove_element(clientes, c);
        free(c);
    }

    list_destroy(clientes_a_eliminar);
}
