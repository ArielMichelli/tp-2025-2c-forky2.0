#include "instructions.h"
#include <string.h>
#include <stdio.h>
#include <commons/collections/list.h>
#include <arpa/inet.h>
#include <sys/socket.h>

extern t_memoria_interna *memoria_worker;
extern uint32_t current_query_id;

void execute_flush(const char *instruccion, t_log *logger, int storage_fd)
{
    // Formato: FLUSH ARCHIVO:TAG
    char file_tag[256];
    
    if (sscanf(instruccion, "FLUSH %255s", file_tag) != 1) {
        log_error(logger, "[FLUSH] Formato inválido de instrucción: %s", instruccion);
        return;
    }
    
    log_info(logger, "[FLUSH] Persistiendo modificaciones de %s en Storage...", file_tag);
    
    // Obtener lista de páginas modificadas para este File:Tag
    t_list* paginas_modificadas = memoria_get_paginas_modificadas(file_tag);
    
    if (list_is_empty(paginas_modificadas)) {
        log_info(logger, "[FLUSH] No hay páginas modificadas para %s", file_tag);
        list_destroy(paginas_modificadas);
        return;
    }
    
    int paginas_escritas = 0;
    int paginas_fallidas = 0;
    
    // Iterar sobre todas las páginas modificadas y escribirlas a Storage
    for (int i = 0; i < list_size(paginas_modificadas); i++) {
        t_pagina* pagina = list_get(paginas_modificadas, i);
        
        if (!pagina->presente) {
            // La página no está en memoria, saltar
            continue;
        }
        
        // Obtener datos de la página desde memoria
        void* datos_pagina = memoria_get_datos_pagina(pagina->marco);
        if (!datos_pagina) {
            log_warning(logger, "[FLUSH] No se pudieron obtener datos de página %u", pagina->numero_pagina);
            paginas_fallidas++;
            continue;
        }
        
        // Preparar solicitud de escritura a Storage
        uint32_t offset = pagina->numero_pagina * memoria_worker->tamanio_pagina;
        uint32_t size = memoria_worker->tamanio_pagina;
        
        uint8_t op = OP_STORAGE_WRITE;
        uint32_t name_len = strlen(file_tag);
        uint32_t name_len_net = htonl(name_len);
        uint32_t offset_net = htonl(offset);
        uint32_t size_net = htonl(size);
        
        // Enviar solicitud de escritura a Storage
        if (send(storage_fd, &op, 1, MSG_NOSIGNAL) > 0 &&
            send(storage_fd, &name_len_net, 4, MSG_NOSIGNAL) > 0 &&
            send(storage_fd, file_tag, name_len, MSG_NOSIGNAL) > 0 &&
            send(storage_fd, &offset_net, 4, MSG_NOSIGNAL) > 0 &&
            send(storage_fd, &size_net, 4, MSG_NOSIGNAL) > 0 &&
            send(storage_fd, datos_pagina, size, MSG_NOSIGNAL) > 0) {
            
            // Esperar confirmación del Storage
            uint8_t response;
            if (recv(storage_fd, &response, 1, MSG_WAITALL) == 1) {
                if (response == ST_OK) {
                    // Marcar página como no modificada después de escribirla
                    pagina->modificada = false;
                    paginas_escritas++;
                    log_debug(logger, "[FLUSH] Página %s/%u escrita exitosamente a Storage", 
                              file_tag, pagina->numero_pagina);
                } else {
                    log_warning(logger, "[FLUSH] Storage reportó error al escribir página %s/%u", 
                                file_tag, pagina->numero_pagina);
                    paginas_fallidas++;
                }
            } else {
                log_warning(logger, "[FLUSH] Error al recibir confirmación de Storage para página %s/%u", 
                            file_tag, pagina->numero_pagina);
                paginas_fallidas++;
            }
        } else {
            log_warning(logger, "[FLUSH] Error al enviar página %s/%u a Storage", 
                        file_tag, pagina->numero_pagina);
            paginas_fallidas++;
        }
    }
    
    list_destroy(paginas_modificadas);
    
    if (paginas_fallidas > 0) {
        log_warning(logger, "[FLUSH] %s: %d páginas escritas, %d fallidas", 
                    file_tag, paginas_escritas, paginas_fallidas);
    } else {
        log_info(logger, "[FLUSH] %s: %d páginas persistidas exitosamente en Storage", 
                 file_tag, paginas_escritas);
    }
}

void flush_all_modified_pages(t_log *logger, int storage_fd)
{
    if (!memoria_worker || !memoria_worker->tablas_paginas) {
        log_debug(logger, "[FLUSH] No hay memoria inicializada o tablas de páginas");
        return;
    }
    
    log_info(logger, "[FLUSH] Persistiendo todas las páginas modificadas antes del desalojo...");
    
    int tablas_procesadas = 0;
    int total_paginas_escritas = 0;
    
    // Iterar sobre todas las tablas de páginas
    for (int i = 0; i < list_size(memoria_worker->tablas_paginas); i++) {
        t_tabla_paginas* tabla = list_get(memoria_worker->tablas_paginas, i);
        
        if (!tabla || !tabla->file_tag) {
            continue;
        }
        
        // Obtener páginas modificadas de esta tabla
        t_list* paginas_modificadas = memoria_get_paginas_modificadas(tabla->file_tag);
        
        if (list_is_empty(paginas_modificadas)) {
            list_destroy(paginas_modificadas);
            continue;
        }
        
        tablas_procesadas++;
        log_debug(logger, "[FLUSH] Procesando %s con %d páginas modificadas", 
                  tabla->file_tag, list_size(paginas_modificadas));
        
        // Escribir cada página modificada
        for (int j = 0; j < list_size(paginas_modificadas); j++) {
            t_pagina* pagina = list_get(paginas_modificadas, j);
            
            if (!pagina->presente) {
                continue;
            }
            
            // Obtener datos de la página desde memoria
            void* datos_pagina = memoria_get_datos_pagina(pagina->marco);
            if (!datos_pagina) {
                log_warning(logger, "[FLUSH] No se pudieron obtener datos de página %u", pagina->numero_pagina);
                continue;
            }
            
            // Preparar solicitud de escritura a Storage
            uint32_t offset = pagina->numero_pagina * memoria_worker->tamanio_pagina;
            uint32_t size = memoria_worker->tamanio_pagina;
            
            uint8_t op = OP_STORAGE_WRITE;
            uint32_t name_len = strlen(tabla->file_tag);
            uint32_t name_len_net = htonl(name_len);
            uint32_t offset_net = htonl(offset);
            uint32_t size_net = htonl(size);
            
            // Enviar solicitud de escritura a Storage
            if (send(storage_fd, &op, 1, MSG_NOSIGNAL) > 0 &&
                send(storage_fd, &name_len_net, 4, MSG_NOSIGNAL) > 0 &&
                send(storage_fd, tabla->file_tag, name_len, MSG_NOSIGNAL) > 0 &&
                send(storage_fd, &offset_net, 4, MSG_NOSIGNAL) > 0 &&
                send(storage_fd, &size_net, 4, MSG_NOSIGNAL) > 0 &&
                send(storage_fd, datos_pagina, size, MSG_NOSIGNAL) > 0) {
                
                // Esperar confirmación del Storage
                uint8_t response;
                if (recv(storage_fd, &response, 1, MSG_WAITALL) == 1 && response == ST_OK) {
                    // Marcar página como no modificada después de escribirla
                    pagina->modificada = false;
                    total_paginas_escritas++;
                    log_debug(logger, "[FLUSH] Página %s/%u persistida exitosamente", 
                              tabla->file_tag, pagina->numero_pagina);
                }
            }
        }
        
        list_destroy(paginas_modificadas);
    }
    
    if (total_paginas_escritas > 0) {
        log_info(logger, "[FLUSH] %d páginas persistidas de %d File:Tags antes del desalojo", 
                 total_paginas_escritas, tablas_procesadas);
    } else {
        log_debug(logger, "[FLUSH] No había páginas modificadas para persistir");
    }
}