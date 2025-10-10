#include "instructions.h"
#include <string.h>
#include <stdio.h>

void execute_commit(const char *instruccion, t_log *logger, int storage_fd)
{
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    char *token = strtok(copia, " "); 
    char *file_tag = strtok(NULL, " ");
    if (!file_tag) {
        log_error(logger, "Error de sintaxis en COMMIT: falta File:Tag.");
        return;
    }

    t_metadata *meta = metadata_create(LOG_PROCESS);
    metadata_add(meta, "file_tag", file_tag);
    logger_info(logger, "Ejecutando instrucción de tipo: 'COMMIT'.", meta);

    log_info(logger, "Ejecutando FLUSH implícito para %s...", file_tag);
    execute_flush(instruccion, logger, storage_fd); 

    if (protocol_send_storage_commit(storage_fd, file_tag) < 0) {
        log_error(logger, "Fallo al enviar la solicitud COMMIT a Storage.", meta);
        metadata_destroy(meta);
        return;
    }

    int response_code = protocol_recv_storage_response(storage_fd);
    if (response_code == OP_STORAGE_OK) {
        logger_info(logger, "Storage confirmó el COMMIT de %s.", file_tag);
    } else {
        log_error(logger, "Storage reportó un error al intentar hacer COMMIT de %s.", file_tag);
    }
    
    metadata_destroy(meta);
}