#include "protocol.h"
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdlib.h>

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
    uint8_t  op     = OP_MASTER_WORKER_REGISTER;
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
    if (op != OP_MASTER_WORKER_REGISTER) return -1;

    if (recv(fd, &id_net, 4, 0) <= 0) return -1;
    if (out_worker_id) *out_worker_id = ntohl(id_net);
    return 0;
}

// QueryControl -> Master
int protocol_send_query_submit(int fd, const char* query_path, uint32_t priority) {
    uint8_t op = OP_QUERY_SUBMIT;
    uint32_t path_len = htonl(strlen(query_path));
    uint32_t priority_net = htonl(priority);

    if (send(fd, &op, 1, MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, &path_len, 4, MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, query_path, strlen(query_path), MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, &priority_net, 4, MSG_NOSIGNAL) <= 0) return -1;

    return 0;
}

// Master -> QueryControl
int protocol_recv_query_submit(int fd, char** out_query_path, uint32_t* out_priority) {
    uint8_t op = 0;
    uint32_t path_len_net = 0;
    uint32_t priority_net = 0;

    
    if (recv(fd, &op, 1, 0) <= 0) return -1;
    if (op != OP_QUERY_SUBMIT) return -1;

    if (recv(fd, &path_len_net, 4, 0) <= 0) return -1;
    uint32_t path_len = ntohl(path_len_net);

    // Esto lo deberia hacer storage? asignar memoria
    char* path = malloc(path_len + 1);
    if (!path) return -1;
    if (recv(fd, path, path_len, 0) <= 0) {
        free(path);
        return -1;
    }
    path[path_len] = '\0'; 

    
    if (recv(fd, &priority_net, 4, 0) <= 0) {
        free(path);
        return -1;
    }

    if (out_query_path) *out_query_path = path;
    if (out_priority) *out_priority = ntohl(priority_net);

    return 0;
}


// Master -> QueryControl
int protocol_recv_query_confirm(int fd, uint32_t* out_query_id) {
    uint8_t op = 0;
    uint32_t query_id_net = 0;

    if (recv(fd, &op, 1, 0) <= 0) return -1;
    if (op != OP_QUERY_CONFIRM) return -1;
    if (recv(fd, &query_id_net, 4, 0) <= 0) return -1;

    if (out_query_id) *out_query_id = ntohl(query_id_net);
    return 0;
}

int protocol_send_query_confirm(int fd, uint32_t query_id) {
    uint8_t op = OP_QUERY_CONFIRM;
    uint32_t query_id_net = htonl(query_id);

    if (send(fd, &op, 1, MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, &query_id_net, 4, MSG_NOSIGNAL) <= 0) return -1;

    return 0;
}
