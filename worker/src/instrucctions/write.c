#include "instructions.h"
#include "../main.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

void execute_write(const char *instruccion, t_log *logger)
{
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    /* 1. split "WRITE file:tag dir_base contenido" */
    char *token = strtok(copia, " ");
    if (!token || strcmp(token, "WRITE") != 0)
        return;

    char *file_tag = strtok(NULL, " ");
    if (!file_tag)
        return;

    char *dir_str = strtok(NULL, " ");
    if (!dir_str)
        return;

    char *contenido = strtok(NULL, ""); /* el resto de la línea */
    if (!contenido)
        return;

    /* 2. split file:tag */
    char *colon = strchr(file_tag, ':');
    if (!colon)
        return;
    *colon = '\0';
    const char *file = file_tag;
    const char *tag = colon + 1;

    uint32_t dir_base = (uint32_t)atoi(dir_str);
    uint32_t len = strlen(contenido);

    /* 3. log */
    t_metadata *meta = metadata_create(LOG_PROCESS);
    metadata_add(meta, "file", file);
    metadata_add(meta, "tag", tag);
    metadata_add(meta, "dir", string_from_format("%u", dir_base));
    metadata_add(meta, "len", string_from_format("%u", len));
    metadata_add(meta, "tipo", "WRITE");
    logger_info(logger, "Ejecutando instrucción...", meta);

    /* 4. escribimos en la Memoria Interna (trae páginas si hace falta) */
    char full_tag[256];
    /* ---- convertimos dir_base → página + offset ---- */
    uint32_t pagina = dir_base / memoria_worker->tamanio_pagina;
    uint32_t offset = dir_base % memoria_worker->tamanio_pagina;

    /* ---- escribimos ---- */
    if (memoria_escribir_pagina(full_tag, pagina, offset, contenido, len) < 0)
        logger_error(logger, "[[WRITE]] Falló escritura en memoria", meta);
    else
        logger_info(logger, "[[WRITE]] OK (%u bytes)", meta);

    metadata_clear(meta);
}