#include "instructions.h"
#include "../main.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

void execute_write(const char *instruccion, t_log *logger)
{
    // Parseo de instrucción
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    // Formato esperado: WRITE file:tag dir_base contenido
    strtok(copia, " "); // Consumir "WRITE"
    char *file_tag = strtok(NULL, " ");
    char *dir_str = strtok(NULL, " ");
    char *contenido = strtok(NULL, ""); // El resto de la línea

    if (!file_tag || !dir_str || !contenido)
    {
        log_error(logger, "[WRITE] [WORKER] Error de sintaxis — Formato esperado: WRITE <file:tag> <dir_base> <contenido>");
        return;
    }

    // Parseo de parámetros
    char file_tag_original[256];
    strncpy(file_tag_original, file_tag, sizeof(file_tag_original) - 1);
    file_tag_original[sizeof(file_tag_original) - 1] = '\0';

    char *colon = strchr(file_tag, ':');
    if (!colon)
    {
        log_error(logger, "[WRITE] [WORKER] Error de sintaxis — Faltante ':' en parámetro '%s'", file_tag);
        return;
    }

    *colon = '\0';
    const char *file = file_tag;
    const char *tag = colon + 1;

    uint32_t dir_base = (uint32_t)atoi(dir_str);
    uint32_t len = strlen(contenido);

    log_info(logger, "[WRITE] [WORKER] Iniciando escritura — File=%s Tag=%s DirBase=%u Tamaño=%u bytes", file, tag, dir_base, len);

    // Escritura en memoria interna
    uint32_t pagina = dir_base / memoria_worker->tamanio_pagina;
    uint32_t offset = dir_base % memoria_worker->tamanio_pagina;

    log_info(logger, "[WRITE] [WORKER] Resolviendo página=%u offset=%u", pagina, offset);

    int resultado = memoria_escribir_pagina(file_tag_original, pagina, offset, contenido, len);

    if (resultado < 0)
    {
        log_error(logger, "[WRITE] [WORKER] Falló escritura — File=%s Tag=%s DirBase=%u", file, tag, dir_base);
        return;
    }

    log_info(logger, "[WRITE] [WORKER] Escritura completada correctamente — %u bytes escritos en memoria", len);
}
