#include "instructions.h"
#include <string.h>
#include <stdio.h>
#include <commons/collections/list.h> 

void execute_flush(const char *instruccion, t_log *logger, int storage_fd)
{
    log_warning(logger, "[[FLUSH]] No implementado! RETURN VOID");
    // char copia[256];
    // strncpy(copia, instruccion, sizeof(copia) - 1);
    // copia[sizeof(copia) - 1] = '\0';

    // char *token = strtok(copia, " "); 
    // char *file_tag = strtok(NULL, " ");
    // if (!file_tag) {
    //     log_error(logger, "Error de sintaxis en FLUSH: falta File:Tag.");
    //     return;
    // }

    // logger_info(logger, "Ejecutando FLUSH para %s.", file_tag);

    // t_list* paginas_sucias = memoria_get_paginas_modificadas(file_tag);

    // if (list_is_empty(paginas_sucias)) {
    //     log_info(logger, "No se encontraron páginas modificadas para %s.", file_tag);
    //     list_destroy(paginas_sucias);
    //     return;
    // }

    // log_info(logger, "Se encontraron %d páginas modificadas. Enviando a Storage...", list_size(paginas_sucias));

    // for (int i = 0; i < list_size(paginas_sucias); i++) {
    //     t_pagina* pagina = list_get(paginas_sucias, i);
        
    //     void* datos_pagina = memoria_get_datos_pagina(pagina->marco);
        
    //     log_info(logger, "Enviando página %d de %s a Storage.", pagina->numero_pagina, file_tag);

    //     if (protocol_send_storage_write(storage_fd, file_tag, pagina->numero_pagina, datos_pagina, memoria_worker->tamanio_pagina) < 0) {
    //         log_error(logger, "Fallo al enviar la página %d a Storage.", pagina->numero_pagina);
    //         continue; 
    //     }

    //     int response_code = protocol_recv_storage_response(storage_fd);
    //     if (response_code == ST_OK) {

    //         pagina->modificada = false;
    //         log_info(logger, "Storage confirmó la escritura de la página %d.", pagina->numero_pagina);
    //     } else {
    //         log_error(logger, "Storage reportó un error al escribir la página %d.", pagina->numero_pagina);
    //     }
    // }
    
    // list_destroy(paginas_sucias);
    // logger_info(logger, "FLUSH para %s finalizado.", file_tag);
}