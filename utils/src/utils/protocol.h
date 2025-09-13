#pragma once
#include <stdint.h>

enum {
    OP_WORKER_HANDSHAKE      = 0x01,
    OP_STORAGE_HANDSHAKE_OK  = 0x02
};

/* MASTER - QUERY_CONTROL */
enum {
    OP_QUERY_SUBMIT          = 0x10,  // QueryControl -> Master: enviar query con prioridad
    OP_QUERY_CONFIRM         = 0x11,  // Master -> QueryControl: confirmar recepción
    OP_QUERY_RESULT          = 0x12,  // Master -> QueryControl: resultado de query
};

/* MASTER - WORKER */
enum {
    OP_MASTER_WORKER_REGISTER     = 0x20,  // Worker -> Master: enviar ID
    OP_MASTER_WORKER_REGISTER_ACK = 0x21,  // Master -> Worker: confirmar registro
    OP_MASTER_QUERY_ASSIGN        = 0x22,  // Master -> Worker: asignar query
    OP_MASTER_QUERY_COMPLETE      = 0x23,  // Worker -> Master: query completada
};

// Worker -> Storage
int protocol_send_worker_handshake(int fd, uint32_t worker_id);
int protocol_recv_storage_handshake_ok(int fd, uint32_t* out_block_size);

// Storage -> Worker
int protocol_recv_worker_handshake(int fd, uint32_t* out_worker_id);
int protocol_send_storage_handshake_ok(int fd, uint32_t block_size);

// Master - QueryControl Protocol
int protocol_recv_query_submit(int fd, char** out_query_path, uint32_t* out_priority);
int protocol_send_query_confirm(int fd, uint32_t query_id);
int protocol_send_query_result(int fd, uint32_t query_id, char* result);

// Master - Worker Protocol  
int protocol_recv_worker_register(int fd, uint32_t* out_worker_id);
int protocol_send_worker_register_ack(int fd, uint32_t worker_id);
int protocol_send_query_assign(int fd, uint32_t query_id, char* query_path);
int protocol_recv_query_complete(int fd, uint32_t* out_query_id, char** out_result);

// Worker -> Master: envía su ID al Master
int protocol_send_worker_register_master(int fd, uint32_t worker_id);

