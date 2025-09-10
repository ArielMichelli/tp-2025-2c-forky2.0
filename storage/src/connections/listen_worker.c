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

// Dejo helpers (Si se crean los wrappers en utils, utilizarlos)
static int send_u8 (int fd, uint8_t v){ return send(fd,&v,1,MSG_NOSIGNAL)<=0?-1:0; }
static int send_u32(int fd, uint32_t v){ uint32_t n=htonl(v); return send(fd,&n,4,MSG_NOSIGNAL)<=0?-1:0; }
static int recv_u8 (int fd, uint8_t* v){ return recv(fd,v,1,0)<=0?-1:0; }
static int recv_u32(int fd, uint32_t* v){ uint32_t n; ssize_t r=recv(fd,&n,4,0); if(r<=0) return -1; *v=ntohl(n); return 0; }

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
        uint8_t  op = 0;
        uint32_t worker_id = 0;

        if (recv_u8(fd, &op) < 0 || op != OP_WORKER_HANDSHAKE) { close(fd); continue; }
        if (recv_u32(fd, &worker_id) < 0) { close(fd); continue; }

        workers_conectados++;
        log_info(STORAGE_LOG, "##Se conecta el Worker %u - Cantidad de Workers: %d",
                 worker_id, workers_conectados);

        //respuesta OK + BLOCK_SIZE
        if (send_u8(fd, OP_STORAGE_HANDSHAKE_OK) == 0) {
            (void) send_u32(fd, block_size);
        }
        sleep(5);
        close(fd);
        log_info(STORAGE_LOG, "##Se desconecta el Worker %u - Cantidad de Workers: %d",
                 worker_id, workers_conectados - 1);
        workers_conectados--;
    }
}