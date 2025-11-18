#include "instructions.h"
#include <string.h>
#include <stdio.h>

void execute_commit(const char *instruccion, t_log *logger, int storage_fd)
{
    // Parseo de instrucción
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    strtok(copia, " "); // Consumir "COMMIT"
    char *file_tag = strtok(NULL, " ");
    if (!file_tag) {
        log_error(logger, "[COMMIT] [WORKER] Error de sintaxis — Falta parámetro <File:Tag>");
        return;
    }

    char *file = strtok(file_tag, ":");
    char *tag  = strtok(NULL, ":");
    if (!file || !tag) {
        log_error(logger, "[COMMIT] [WORKER] Error de sintaxis — Formato esperado <File:Tag>");
        return;
    }

    // Ejecución
    // Ejecutar flush implícito
    execute_flush(instruccion, logger, storage_fd);

    // Enviar al Storage
    if (protocol_send_worker_commit(storage_fd, file, tag) < 0) {
        log_error(logger, "[COMMIT] Error al enviar — File=%s Tag=%s", file, tag);
        return;
    }

    // Esperar respuesta
    int response_code = protocol_recv_storage_response(storage_fd);
    if (response_code != ST_OK) {
        log_error(logger, "[COMMIT] Error en commit — File=%s Tag=%s", file, tag);
    }
}
