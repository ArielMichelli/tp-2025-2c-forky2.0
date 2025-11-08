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
    log_info(logger, "[COMMIT] [WORKER → STORAGE] Iniciando commit de File=%s Tag=%s", file, tag);

    // Ejecutar flush implícito
    log_info(logger, "[COMMIT] [WORKER] Ejecutando flush implícito antes de enviar commit");
    execute_flush(instruccion, logger, storage_fd);

    // Enviar al Storage
    if (protocol_send_worker_commit(storage_fd, file, tag) < 0) {
        log_error(logger, "[COMMIT] [WORKER → STORAGE] Fallo al enviar solicitud de commit — File=%s Tag=%s", file, tag);
        return;
    }

    log_info(logger, "[COMMIT] [WORKER → STORAGE] Solicitud de commit enviada correctamente — Esperando respuesta");

    // Esperar respuesta
    int response_code = protocol_recv_storage_response(storage_fd);
    if (response_code == ST_OK) {
        log_info(logger, "[COMMIT] [STORAGE → WORKER] Commit confirmado — File=%s Tag=%s", file, tag);
    } else {
        log_error(logger, "[COMMIT] [STORAGE → WORKER] Commit rechazado o con error — File=%s Tag=%s", file, tag);
    }
}
