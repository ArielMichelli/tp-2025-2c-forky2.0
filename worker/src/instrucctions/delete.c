#include "instructions.h"
#include <string.h>
#include <stdio.h>

void execute_delete(const char *instruccion, t_log *logger, int storage_fd)
{
    // Parseo de instrucción
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    strtok(copia, " "); // Consumir "DELETE"
    char *file_tag = strtok(NULL, " ");
    if (!file_tag) {
        log_error(logger, "[DELETE] [WORKER] Error de sintaxis — Falta parámetro <File:Tag>");
        return;
    }

    // Ejecución de DELETE
    if (protocol_send_storage_delete(storage_fd, file_tag) < 0) {
        log_error(logger, "[DELETE] Error al enviar solicitud — File:Tag=%s", file_tag);
        return;
    }

    // Esperar respuesta
    int response_code = protocol_recv_storage_response(storage_fd);
    if (response_code != ST_OK) {
        log_error(logger, "[DELETE] Error al eliminar — File:Tag=%s", file_tag);
    }
}
