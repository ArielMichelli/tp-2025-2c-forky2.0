#include "instructions.h"
#include <string.h>
#include <stdio.h>
#include "../main.h"

void execute_delete(const char *instruccion, t_log *logger, int storage_fd)
{
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    char *token = strtok(copia, " "); 
    if (!token || strcmp(token, "DELETE") != 0)
        return;

    char *file_tag = strtok(NULL, " ");
    if (!file_tag)
        return;

    t_metadata *meta = metadata_create(LOG_PROCESS);
    metadata_add(meta, "file_tag", file_tag);
    logger_info(logger, "Ejecutando instrucción de tipo: 'DELETE'.", meta);
    
    if (protocol_send_storage_delete(storage_fd, file_tag) < 0) {
        log_error(logger, "Fallo al enviar la solicitud DELETE a Storage.", meta);
        metadata_destroy(meta);
        return;
    } 

    uint8_t resp;
    if (recv(storage_fd, &resp, sizeof(uint8_t), 0) <= 0) {
        log_error(logger, "[[DELETE]] No se recibió respuesta de Storage.", meta);
    } else if (resp == ST_OK) {
        logger_info(logger, "[[DELETE]] Storage confirmó la eliminación. Procediendo a limpiar la memoria interna.", meta);

        t_tabla_paginas* tabla = memoria_buscar_tabla_paginas(file_tag);
        
        if (tabla) {
            for (int i = 0; i < list_size(tabla->paginas); i++) {
                t_pagina* pagina = list_get(tabla->paginas, i);
                if (pagina->presente) {
                    memoria_descargar_pagina(pagina);
                }
            }
            memoria_destruir_tabla_paginas(tabla);
            logger_info(logger, "[[DELETE]] Páginas invalidadas y tabla de páginas eliminada de la memoria del Worker.", meta);
        } else {
            logger_warning(logger, "[[DELETE]] No se encontró la tabla de páginas para %s en memoria.", file_tag);
        }

    } else {
        logger_error(logger, "[[DELETE]] Storage reportó un error al intentar eliminar.", meta);
    }
    
    metadata_destroy(meta);
}