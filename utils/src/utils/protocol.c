#include "protocol.h"
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

// Worker -> Storage
int protocol_send_worker_handshake(int fd, uint32_t worker_id) {
    uint8_t op = OP_WORKER_HANDSHAKE;
    uint32_t id_net = htonl(worker_id);
    if (send(fd, &op, 1, MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, &id_net, 4, MSG_NOSIGNAL) <= 0) return -1;
    return 0;
}

int protocol_recv_worker_handshake(int fd, uint32_t* out_worker_id) {
    uint8_t op = 0;
    uint32_t id_net = 0;
    if (recv(fd, &op, 1, 0) <= 0) return -1;
    if (op != OP_WORKER_HANDSHAKE) return -1;
    if (recv(fd, &id_net, 4, 0) <= 0) return -1;
    if (out_worker_id) *out_worker_id = ntohl(id_net);
    return 0;
}

// Storage -> Worker
int protocol_recv_storage_handshake_ok(int fd, uint32_t* out_block_size) {
    uint8_t op = 0;
    uint32_t bs_net = 0;
    if (recv(fd, &op, 1, 0) <= 0) return -1;
    if (op != OP_STORAGE_HANDSHAKE_OK) return -1;
    if (recv(fd, &bs_net, 4, 0) <= 0) return -1;
    if (out_block_size) *out_block_size = ntohl(bs_net);
    return 0;
}

int protocol_send_storage_handshake_ok(int fd, uint32_t block_size) {
    uint8_t op = OP_STORAGE_HANDSHAKE_OK;
    uint32_t bs_net = htonl(block_size);
    if (send(fd, &op, 1, MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, &bs_net, 4, MSG_NOSIGNAL) <= 0) return -1;
    return 0;
}

// Worker -> Master: envia su ID
int protocol_send_worker_register_master(int fd, uint32_t worker_id) {
    uint8_t  op     = OP_WORKER_REGISTER;
    uint32_t id_net = htonl(worker_id);
    if (send(fd, &op, 1, MSG_NOSIGNAL)     <= 0) return -1;
    if (send(fd, &id_net, 4, MSG_NOSIGNAL) <= 0) return -1;
    return 0;
}

// Master: recibe el ID (worker_id)
int protocol_recv_worker_register(int fd, uint32_t* out_worker_id) {
    uint8_t  op = 0;
    uint32_t id_net = 0;

    if (recv(fd, &op, 1, 0) <= 0) return -1;
    if (op != OP_WORKER_REGISTER) return -1;

    if (recv(fd, &id_net, 4, 0) <= 0) return -1;
    if (out_worker_id) *out_worker_id = ntohl(id_net);
    return 0;
}