#include "instructions.h"
#include <string.h>
#include <stdio.h>

void execute_tag(const char *instruccion, t_log *logger, int storage_fd)
{
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    char *token = strtok(copia, " "); 
    char *origen_full = strtok(NULL, " ");
    char *destino_full = strtok(NULL, " ");

    if (!origen_full || !destino_full) {
        log_error(logger, "Error de sintaxis en TAG: faltan parámetros.");
        return;
    }

    t_metadata *meta = metadata_create(LOG_PROCESS);
    metadata_add(meta, "origen", origen_full);
    metadata_add(meta, "destino", destino_full);
    logger_info(logger, "Ejecutando instrucción de tipo: 'TAG'.", meta);
    
    if (protocol_send_storage_tag(storage_fd, origen_full, destino_full) < 0) {
        log_error(logger, "Fallo al enviar la solicitud TAG a Storage.", meta);
        metadata_destroy(meta);
        return;
    }

    int response_code = protocol_recv_storage_response(storage_fd);
    if (response_code == OP_STORAGE_OK) {
        logger_info(logger, "Storage confirmó la creación del tag %s.", destino_full);
    } else {
        log_error(logger, "Storage reportó un error al crear el tag %s.", destino_full);
    }
    
    metadata_destroy(meta);
}