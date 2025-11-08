#include "./connections.h"


void process_result(t_log* logger, int socket_fd, uint8_t op_code, char** out_final_reason);

int connect_master_server(t_log *logger, t_config_query_control *config)
{
    if (!logger)
    {
        fprintf(stderr, "[SYSTEM] Logger no inicializado.\n");
        return -1;
    }

    if (!config)
    {
        log_error(logger, "[SYSTEM] No se recibió una configuración válida para conectar al Master.");
        return -1;
    }

    char *puerto_str = string_from_format("%d", config->puerto_master);
    int server = create_connection(logger, puerto_str, config->ip_master);
    free(puerto_str);

    if (server < 0)
    {
        log_error(logger, "[SYSTEM] Fallo al intentar conectar con el Master. IP: <%s>, Puerto: <%d>", config->ip_master, config->puerto_master);
        return -1;
    }

    log_info(logger, "## Conexión al Master exitosa. IP: %s, Puerto: %d", config->ip_master, config->puerto_master);
    return server;
}


void listen_to_master(t_log* logger, int socket_fd, char** out_final_reason) {
    *out_final_reason = NULL; 

    while (true) {
        uint8_t op_code; 
        int bytes_received = recv(socket_fd, &op_code, sizeof(uint8_t), 0);

        if (bytes_received <= 0) {
            if (*out_final_reason == NULL) {
                *out_final_reason = strdup("Se perdió la conexión con el Master.");
            }
            break;
        }
        process_result(logger, socket_fd, op_code, out_final_reason);
    }
}
void process_result(t_log* logger, int socket_fd, uint8_t op_code, char** out_final_reason) {
    uint32_t query_id;
    char* file_tag = NULL;   
    char* contenido = NULL;

    switch (op_code) {
        case OP_QUERY_RESULT:
            if (protocol_recv_query_result(socket_fd, &query_id, &contenido) > 0) {
                // El contenido puede incluir el file:tag al inicio si es un resultado de READ
                // Formato esperado: "FILE:TAG|CONTENIDO" o solo mensaje de finalización
                
                log_info(logger, "## Lectura realizada: File %s, contenido: %s", 
                         "RESULTADO", contenido);
                
                // Si es un mensaje de finalización, guardarlo como motivo
                if (strstr(contenido, "Finalizada") || strstr(contenido, "Error") || 
                    strstr(contenido, "Completada")) {
                    *out_final_reason = strdup(contenido);
                }

                free(contenido);
            } else {
                log_error(logger, "Error al procesar OP_QUERY_RESULT.");
            }
            break;

        default:
            log_warning(logger, "Se recibió una operación desconocida del Master: %d", op_code);
            break;
    }
}

void disconnect_master_server(t_log *logger, int master_conn)
{
    if (master_conn < 0) {
        log_warning(logger, " (MASTER): Conexión inválida o ya cerrada.");
        return;
    }
    destroy_connection(logger, &master_conn);
}
/*
bool is_master_server_active(t_log *logger, int master_conn)
{
    return is_connection_active(logger, master_conn);
}*/