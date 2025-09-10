#pragma once
#include <stdint.h>

enum {
    OP_WORKER_HANDSHAKE      = 0x01,
    OP_STORAGE_HANDSHAKE_OK  = 0x02
};

/* MASTER (Sugeridos) */
enum {
    OP_WORKER_REGISTER       = 0x10,  // Worker -> Master: enviar ID
};

// Worker -> Storage
int protocol_send_worker_handshake(int fd, uint32_t worker_id);
int protocol_recv_storage_handshake_ok(int fd, uint32_t* out_block_size);

// Storage -> Worker
int protocol_recv_worker_handshake(int fd, uint32_t* out_worker_id);
int protocol_send_storage_handshake_ok(int fd, uint32_t block_size);

// Worker -> Master: envía su ID al Master
int protocol_send_worker_register_master(int fd, uint32_t worker_id);

// Master: recibir ID del Worker
int protocol_recv_worker_register(int fd, uint32_t* out_worker_id);

