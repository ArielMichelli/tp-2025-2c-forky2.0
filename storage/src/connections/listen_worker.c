#include "connections.h"
#include <commons/log.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdint.h>
#include <utils/sockets.h>     
#include <utils/protocol.h> 

extern t_log* STORAGE_LOG; 

// Dejo helpers (Si se crean los wrappers en utils, utilizarlos)
static int send_u8 (int fd, uint8_t v){ return send(fd,&v,1,MSG_NOSIGNAL)<=0?-1:0; }
static int send_u32(int fd, uint32_t v){ uint32_t n=htonl(v); return send(fd,&n,4,MSG_NOSIGNAL)<=0?-1:0; }
static int recv_u8 (int fd, uint8_t* v){ return recv(fd,v,1,0)<=0?-1:0; }
static int recv_u32(int fd, uint32_t* v){ uint32_t n; ssize_t r=recv(fd,&n,4,0); if(r<=0) return -1; *v=ntohl(n); return 0; }

typedef struct {
    int fd;
    uint32_t block_size;
} t_worker_args;

static void* atender_worker(void* arg){
    t_worker_args* a = (t_worker_args*)arg;
    uint8_t op; uint32_t worker_id;

    if (recv_u8(a->fd, &op) < 0 || op != OP_WORKER_HANDSHAKE) goto end;
    if (recv_u32(a->fd, &worker_id) < 0) goto end;

    log_info(STORAGE_LOG, "##Se conecta el Worker %u", worker_id);

    send_u8(a->fd, OP_STORAGE_HANDSHAKE_OK);
    send_u32(a->fd, a->block_size);

end:
    close(a->fd);
    log_info(STORAGE_LOG, "##Se desconecta el Worker");
    free(a);
    return NULL;
}

void loop_aceptar_workers(int server_fd, uint32_t block_size){
    while (1){
        int fd = listen_server(STORAGE_LOG, server_fd, (char*)"Worker");
        if (fd < 0) continue;
        pthread_t th;
        t_worker_args* a = malloc(sizeof(*a));
        a->fd = fd; a->block_size = block_size;
        pthread_create(&th, NULL, atender_worker, a);
        pthread_detach(th);
    }
}
