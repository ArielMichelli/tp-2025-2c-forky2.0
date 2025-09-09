#pragma once
#include <stdint.h>

enum {
    OP_WORKER_HANDSHAKE      = 0x01,
    OP_STORAGE_HANDSHAKE_OK  = 0x02
};

// Lado Worker
int protocol_send_worker_handshake(int fd, uint32_t worker_id);
int protocol_recv_storage_handshake_ok(int fd, uint32_t* out_block_size);

// Lado Storage
int protocol_recv_worker_handshake(int fd, uint32_t* out_worker_id);
int protocol_send_storage_handshake_ok(int fd, uint32_t block_size);