#include "instructions.h"
#include <string.h>
#include <stdio.h>

void execute_write(const char *instruccion, t_log *logger)
{
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    /* 1. split "WRITE file:tag dir_base contenido" */
    char *token = strtok(copia, " ");
    if (!token || strcmp(token, "WRITE") != 0) return;

    char *file_tag = strtok(NULL, " ");
    if (!file_tag) return;

    char *dir_str = strtok(NULL, " ");
    if (!dir_str) return;

    char *contenido = strtok(NULL, "");   /* el resto de la línea */
    if (!contenido) return;

    /* 2. split file:tag */
    char *colon = strchr(file_tag, ':');
    if (!colon) return;
    *colon = '\0';
    const char *file = file_tag;
    const char *tag  = colon + 1;

    uint32_t dir_base = (uint32_t)atoi(dir_str);

    /* 3. log */
    t_metadata *meta = metadata_create(LOG_PROCESS);
    metadata_add(meta, "file", file);
    metadata_add(meta, "tag",  tag);
    metadata_add(meta, "dir",  string_from_format("%u", dir_base));
    metadata_add(meta, "contenido", contenido);
    logger_info(logger, "[[MOCK]] Ejecutando instrucción de tipo: '\x1b[36mWRITE\x1b[0m'.", meta);
    // printf("La instrucción WRITE escribirá en la Memoria Interna los bytes correspondientes a partir de la dirección base del File:Tag. "
    //        "En caso de que la Memoria Interna no cuente con todas las páginas necesarias para satisfacer la operación, "
    //        "deberá solicitar el contenido faltante al módulo Storage.\n");
    metadata_clear(meta);

    /* TODO: protocol_send_write(file, tag, dir_base, contenido, strlen(contenido)); */
}