#include "instructions.h"

void execute_create(const char *instruccion, t_log *logger, int storage_fd)
{
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    char *token = strtok(copia, " ");
    if (!token || strcmp(token, "CREATE") != 0) return;

    char *file_tag = strtok(NULL, " ");
    if (!file_tag) return;

    char *colon = strchr(file_tag, ':');
    if (!colon) return;

    *colon = '\0';
    const char *file = file_tag;
    const char *tag  = colon + 1;

    t_metadata *meta = metadata_create(LOG_PROCESS);
    metadata_add(meta, "file", file);
    metadata_add(meta, "tag",  tag);
    logger_info(logger, "[[MOCK]] Ejecutando instrucción de tipo: '\x1b[36mCREATE\x1b[0m'.", meta);
    // printf("La instrucción CREATE solicitará al módulo Storage la creación de un nuevo File con el Tag recibido por parámetro y con tamaño 0.\n");
    metadata_clear(meta);
}