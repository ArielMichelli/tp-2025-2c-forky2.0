#include "connections.h"
#include <commons/log.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <utils/sockets.h>     
#include <utils/protocol.h> 

extern t_log* STORAGE_LOG;

static int workers_conectados = 0;

void loop_aceptar_workers(int server_fd, uint32_t block_size){
    while (1){
        //aceptar próximo Worker
        int fd = listen_server(STORAGE_LOG, server_fd, (char*)"Worker");
        if (fd < 0) {
            log_error(STORAGE_LOG, "listen_server fallo: %s", strerror(errno));
            continue;
        }

        //handshake: espera OP_WORKER_HANDSHAKE + worker_id
        uint32_t worker_id = 0;

        if (protocol_recv_worker_handshake(fd, &worker_id) < 0) { 
            log_warning(STORAGE_LOG, "Handshake inválido de Worker");
            close(fd); 
            continue; 
        }

        workers_conectados++;
        log_info(STORAGE_LOG, "##Se conecta el Worker %u - Cantidad de Workers: %d",
                 worker_id, workers_conectados);

        //respuesta OK + BLOCK_SIZE
        if (protocol_send_storage_handshake_ok(fd, block_size) < 0) {
            log_error(STORAGE_LOG, "Error enviando handshake OK al Worker %u", worker_id);
            close(fd);
            workers_conectados--;
            continue;
        }

        log_info(STORAGE_LOG, "Handshake OK enviado al Worker %u", worker_id);
        
        // TODO: Aquí debería mantener la conexión abierta para operaciones futuras
        // Por ahora cerramos después de un tiempo para testing
        sleep(10); // ESPERO 10 SEGUNDOS COMO LO QUE DURA EL WORKER
        close(fd);
        log_info(STORAGE_LOG, "##Se desconecta el Worker %u - Cantidad de Workers: %d",
                 worker_id, workers_conectados - 1);
        workers_conectados--;
    }
}