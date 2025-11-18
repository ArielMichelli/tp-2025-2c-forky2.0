#include "instructions.h"

void execute_create(const char *instruccion, t_log *logger, int storage_fd)
{
    // Parseo de instrucción
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    char *token = strtok(copia, " ");
    if (!token || strcmp(token, "CREATE") != 0)
        return;

    char *file_tag = strtok(NULL, " ");
    if (!file_tag)
    {
        log_error(logger, "[CREATE] [WORKER] Error de sintaxis — Falta parámetro <File:Tag>");
        return;
    }

    char *colon = strchr(file_tag, ':');
    if (!colon)
    {
        log_error(logger, "[CREATE] [WORKER] Error de sintaxis — Formato esperado <File:Tag>");
        return;
    }

    *colon = '\0';
    const char *file = file_tag;
    const char *tag = colon + 1;

    // Ejecución de CREATE
    if (protocol_send_worker_create(storage_fd, file, tag, 0) < 0)
    {
        log_error(logger, "[CREATE] Error al enviar — File=%s Tag=%s", file, tag);
        return;
    }

    // Esperar respuesta
    uint8_t resp;
    ssize_t recv_status = recv(storage_fd, &resp, 1, 0);

    if (recv_status <= 0)
    {
        log_error(logger, "[CREATE] No se recibió respuesta — File=%s Tag=%s", file, tag);
    }
    else if (resp != ST_OK)
    {
        log_error(logger, "[CREATE] Error en creación — File=%s Tag=%s", file, tag);
    }
}
