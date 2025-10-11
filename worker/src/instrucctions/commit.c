#include "instructions.h"
#include <string.h>
#include <stdio.h>

void execute_commit(const char *instruccion, t_log *logger, int storage_fd)
{
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    /* ---- parsear "COMMIT file:tag" ---- */
    char *token = strtok(copia, " ");
    if (!token || strcmp(token, "COMMIT") != 0)
    return;

    char *file_tag = strtok(NULL, " ");
    if (!file_tag)
    return;

    /* ---- split file:tag ---- */
    char *colon = strchr(file_tag, ':');
    if (!colon)
    return;

    *colon = '\0';
    const char *file = file_tag;
    const char *tag  = colon + 1;

    /* ---- log inicio ---- */
    t_metadata *meta = metadata_create(LOG_PROCESS);
    metadata_add(meta, "file", file);
    metadata_add(meta, "tag",  tag);
    logger_info(logger, "Ejecutando instrucción de tipo: 'COMMIT'", meta);

    char flush_instruction[256];
    snprintf(flush_instruction, sizeof(flush_instruction), "FLUSH %s", file_tag);
    execute_flush(flush_instruction, logger, storage_fd);

 
    if (protocol_send_worker_commit(storage_fd, file, tag) < 0) {
        logger_error(logger, "COMMIT: fallo al enviar la solicitud a Storage", meta);
        metadata_destroy(meta);
        return;
    }

    uint8_t resp;
    if (recv(storage_fd, &resp, sizeof(uint8_t), 0) <= 0) {
        logger_error(logger, "[[COMMIT]] No se recibió respuesta de Storage", meta);
    } else if (resp == ST_OK) {
        logger_info(logger, "[[COMMIT]] Storage confirmó la operación", meta);
        t_tabla_paginas* tabla = memoria_buscar_tabla_paginas(file);
        if (tabla) {
        for (int i = 0; i < list_size(tabla->paginas); i++) {
            t_pagina* pagina = list_get(tabla->paginas, i);
            if (pagina->presente) {
                memoria_descargar_pagina(pagina);
            }
    }
    log_info(logger, "Páginas de %s descargadas de memoria tras COMMIT.", file);
}
    } else {
        logger_error(logger, "[[COMMIT]] Storage rechazó la operación", meta);
    }


    metadata_clear(meta);
}

   
