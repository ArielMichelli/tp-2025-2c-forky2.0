#include "instructions.h"
#include <string.h>
#include <stdio.h>

void execute_truncate(const char *instruccion, t_log *logger)
{
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    /* 1. split "TRUNCATE file:tag tamaño" */
    char *token = strtok(copia, " ");
    if (!token || strcmp(token, "TRUNCATE") != 0) return;

    char *file_tag = strtok(NULL, " ");
    if (!file_tag) return;

    char *size_str = strtok(NULL, " ");
    if (!size_str) return;

    /* 2. split file:tag */
    char *colon = strchr(file_tag, ':');
    if (!colon) return;
    *colon = '\0';
    const char *file = file_tag;
    const char *tag  = colon + 1;

    uint32_t new_size = (uint32_t)atoi(size_str);

    /* 3. log */
    t_metadata *meta = metadata_create(LOG_PROCESS);
    metadata_add(meta, "file", file);
    metadata_add(meta, "tag",  tag);
    metadata_add(meta, "size", string_from_format("%u", new_size));
    logger_info(logger, "[[MOCK]] Ejecutando instrucción de tipo: '\x1b[36mTRUNCATE\x1b[0m'.", meta);
    // printf("La instrucción TRUNCATE solicitará al módulo Storage la modificación del tamaño del File y Tag indicados, asignando el tamaño recibido por parámetro (deberá ser múltiplo del tamaño de bloque).\n");
    metadata_clear(meta);

    /* TODO: protocol_send_truncate(file, tag, new_size); */
}