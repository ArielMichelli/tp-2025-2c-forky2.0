#include "instructions.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>

void execute_truncate(const char *instruccion, t_log *logger, int storage_fd)
{
    // Parseo de instrucción
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    // Formato esperado: TRUNCATE file:tag tamaño
    strtok(copia, " "); // Consumir "TRUNCATE"
    char *file_tag = strtok(NULL, " ");
    char *size_str = strtok(NULL, " ");

    if (!file_tag || !size_str)
    {
        log_error(logger, "[TRUNCATE] [WORKER] Error de sintaxis — Formato esperado: TRUNCATE <archivo:tag> <tamaño>");
        return;
    }

    // Separar file:tag
    char *colon = strchr(file_tag, ':');
    if (!colon)
    {
        log_error(logger, "[TRUNCATE] [WORKER] Error de sintaxis — Faltante ':' en parámetro '%s'", file_tag);
        return;
    }

    *colon = '\0';
    const char *file = file_tag;
    const char *tag = colon + 1;
    uint32_t new_size = (uint32_t)atoi(size_str);

    log_info(logger, "[TRUNCATE] [WORKER] Iniciando truncado: file='%s', tag='%s', nuevo_tamaño=%u", file, tag, new_size);

    // Envío al Storage
    log_info(logger, "[TRUNCATE] [WORKER → STORAGE] Solicitando truncado de '%s:%s' a tamaño %u", file, tag, new_size);

    if (protocol_send_worker_truncate(storage_fd, file, tag, new_size) < 0)
    {
        log_error(logger, "[TRUNCATE] [WORKER → STORAGE] Error al enviar solicitud (file='%s', tag='%s', size=%u)", 
                  file, tag, new_size);
        return;
    }

    log_debug(logger, "[TRUNCATE] [WORKER → STORAGE] Solicitud enviada correctamente, esperando respuesta...");

    // Recepción de respuesta
    uint8_t resp;
    ssize_t recv_status = recv(storage_fd, &resp, 1, 0);

    if (recv_status <= 0)
    {
        log_error(logger, "[TRUNCATE] [STORAGE → WORKER] No se recibió respuesta (file='%s', tag='%s')", file, tag);
        return;
    }

    if (resp == ST_OK)
    {
        log_info(logger, "[TRUNCATE] [STORAGE → WORKER] Confirmación recibida — Truncado exitoso en '%s:%s'", file, tag);
    }
    else
    {
        log_error(logger, "[TRUNCATE] [STORAGE → WORKER] Error en truncado — Código de estado: %u (file='%s', tag='%s')", 
                  resp, file, tag);
    }
}
