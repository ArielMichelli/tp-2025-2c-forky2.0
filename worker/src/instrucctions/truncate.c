#include "instructions.h"
#include <string.h>
#include <stdio.h>

void execute_truncate(const char *instruccion, t_log *logger, int storage_fd)
{
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    /* 1. split "TRUNCATE file:tag tamaño" */
    char *token = strtok(copia, " ");
    if (!token || strcmp(token, "TRUNCATE") != 0)
        return;

    char *file_tag = strtok(NULL, " ");
    if (!file_tag)
        return;

    char *size_str = strtok(NULL, " ");
    if (!size_str)
        return;

    /* 2. split file:tag */
    char *colon = strchr(file_tag, ':');
    if (!colon)
        return;
    *colon = '\0';
    const char *file = file_tag;
    const char *tag = colon + 1;

    uint32_t new_size = (uint32_t)atoi(size_str);

    /* 3. log */
    t_metadata *meta = metadata_create(LOG_PROCESS);
    metadata_add(meta, "file", file);
    metadata_add(meta, "tag", tag);
    metadata_add(meta, "size", string_from_format("%u", new_size));
    // printf("La instrucción TRUNCATE solicitará al módulo Storage la modificación del tamaño del File y Tag indicados, asignando el tamaño recibido por parámetro (deberá ser múltiplo del tamaño de bloque).\n");
    metadata_clear(meta);

    if (protocol_send_worker_truncate(storage_fd, file, tag, new_size) < 0)
    {
        logger_error(logger, "[[TRUNCATE]] Fallo al enviar a Storage", meta);
    }
    else
    {
        /* esperar respuesta (1 byte: ST_OK / ST_ERROR) */
        uint8_t resp;
        if (recv(storage_fd, &resp, 1, 0) <= 0)
        {
            logger_error(logger, "[[TRUNCATE]] Sin respuesta de Storage", meta);
        }
        else if (resp == ST_OK)
        {
            logger_info(logger, "[[TRUNCATE]] Storage confirmó truncado", meta);
        }
        else
        {
            logger_error(logger, "[[TRUNCATE]] Storage rechazó truncado", meta);
        }
    }

    metadata_clear(meta);
}