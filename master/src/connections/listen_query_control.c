#include "./connections.h"

int* create_query_controls_server(t_log *logger, t_config_master *config) {
    if (!logger || !config) {
        error_show("Logger o config nulos en create_query_controls_server");
        return NULL;
    }

    char *puerto_str = string_from_format("%d", config->puerto_master);
    int *server = start_server(logger, config->ip_master, puerto_str);
    free(puerto_str);

    if (!server) {
        logger_error(logger, "No se pudo crear el servidor de query_controls.", metadata_create(LOG_SOCKET));
        return NULL;
    }

    return server;
}

int accept_query_controls_client(t_log *logger, int *conn) {
    if (!logger || !conn) {
        error_show("Logger o server nulos en accept_query_controls_client");
        return -1;
    }

    int client_fd = listen_server(logger, conn, "query_control");
    // if (client_fd < 0) {
    //     logger_warning(logger, "Error aceptando cliente de query_controls.", metadata_create(LOG_SOCKET));
    // } else {
    //     t_metadata *meta = metadata_create(LOG_SOCKET);
    //     metadata_add(meta, "ClientFD", string_from_format("%d", client_fd));
    //     logger_info(logger, "Cliente conectado a query_controls.", meta);
    //     metadata_clear(meta);
    // }

    // return client_fd;
}
