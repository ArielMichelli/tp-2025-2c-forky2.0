#include "protocol.h"
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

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

// Master -> Worker: enviar ACK de registro
int protocol_send_worker_register_ack(int fd, uint32_t worker_id) {
    uint8_t op = OP_MASTER_WORKER_REGISTER_ACK;
    uint32_t id_net = htonl(worker_id);
    
    if (send(fd, &op, 1, MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, &id_net, 4, MSG_NOSIGNAL) <= 0) return -1;
    
    return 0;
}

int protocol_send_master_path(int fd, const char* path, uint32_t pc) {
    uint8_t op = OP_MASTER_SEND_PATH;
    uint32_t len = htonl(strlen(path));
    uint32_t pc_net = htonl(pc);

    if (send(fd, &op, 1, MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, &len, 4, MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, path, strlen(path), MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, &pc_net, 4, MSG_NOSIGNAL) <= 0) return -1;

    return 0;
}

int protocol_recv_master_path(int fd, char** out_path, uint32_t* out_pc) {
    uint8_t op;
    uint32_t len_net;
    if (recv(fd, &op, 1, 0) <= 0) return -1;
    if (op != OP_MASTER_SEND_PATH) return -1;
    if (recv(fd, &len_net, 4, 0) <= 0) return -1;

    uint32_t len = ntohl(len_net);
    char* path = malloc(len + 1);
    if (!path) return -1;
    if (recv(fd, path, len, 0) <= 0) { free(path); return -1; }
    path[len] = '\0';
    *out_path = path;
    return 0;
}

int protocol_send_query_result(int fd, uint32_t query_id, const char* result) {
    uint8_t op = OP_QUERY_RESULT;                   
    uint32_t id_net = htonl(query_id);              
    uint32_t result_len = strlen(result);           
    uint32_t result_len_net = htonl(result_len);    

    if (send(fd, &op, sizeof(uint8_t), MSG_NOSIGNAL) <= 0) return -1;       
    if (send(fd, &id_net, sizeof(uint32_t), MSG_NOSIGNAL) <= 0) return -1;   
    if (send(fd, &result_len_net, sizeof(uint32_t), MSG_NOSIGNAL) <= 0) return -1; 
    if (send(fd, result, result_len, MSG_NOSIGNAL) <= 0) return -1;         

    return 0; 
}

int protocol_recv_query_result(int fd, uint32_t* out_query_id, char** out_result) {
    uint32_t id_net;
    if (recv(fd, &id_net, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t)) {
        return -1; 
    }
    *out_query_id = ntohl(id_net);

    uint32_t result_size_net;
    if (recv(fd, &result_size_net, sizeof(uint32_t), MSG_WAITALL) != sizeof(uint32_t)) {
        return -1; 
    }
    uint32_t result_size = ntohl(result_size_net); 

    *out_result = malloc(result_size + 1); 
    if (recv(fd, *out_result, result_size, MSG_WAITALL) != result_size) {
        free(*out_result); 
        return -1;
    }
    (*out_result)[result_size] = '\0';
    
    return 1;
}


int protocol_send_storage_delete(int fd, const char* file_tag) {
    uint8_t op = OP_STORAGE_DELETE;
    uint32_t len = strlen(file_tag);
    uint32_t len_net = htonl(len);

    if (send(fd, &op, sizeof(uint8_t), 0) <= 0) return -1;
    if (send(fd, &len_net, sizeof(uint32_t), 0) <= 0) return -1;
    if (send(fd, file_tag, len, 0) <= 0) return -1;

    return 0;
}

int protocol_send_storage_tag(int fd, const char* origen, const char* destino) {
    uint8_t op = OP_STORAGE_TAG;
    
    uint32_t origen_len = strlen(origen);
    uint32_t origen_len_net = htonl(origen_len);
    
    uint32_t destino_len = strlen(destino);
    uint32_t destino_len_net = htonl(destino_len);

    if (send(fd, &op, sizeof(uint8_t), 0) <= 0) return -1;
    if (send(fd, &origen_len_net, sizeof(uint32_t), 0) <= 0) return -1;
    if (send(fd, origen, origen_len, 0) <= 0) return -1;
    if (send(fd, &destino_len_net, sizeof(uint32_t), 0) <= 0) return -1;
    if (send(fd, destino, destino_len, 0) <= 0) return -1;

    return 0;
}

// espera una respuesta OK o ERROR de Storage
int protocol_recv_storage_response(int fd) {
    uint8_t op_code;
    if (recv(fd, &op_code, sizeof(uint8_t), MSG_WAITALL) != sizeof(uint8_t)) {
        return -1; 
    }
    return op_code; 
}

int protocol_send_worker_create(int fd, const char *file, const char *tag, uint32_t size)
{
    uint8_t  op   = OP_WORKER_SEND_CREATE;
    uint32_t f_len = htonl(strlen(file));
    uint32_t t_len = htonl(strlen(tag));
    uint32_t size_net = htonl(size);

    if (send(fd, &op,       1, MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, &f_len,    4, MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, file, strlen(file), MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, &t_len,    4, MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, tag,  strlen(tag),  MSG_NOSIGNAL) <= 0) return -1;
    if (send(fd, &size_net, 4, MSG_NOSIGNAL) <= 0) return -1;

    return 0;
}

int protocol_recv_worker_create(int fd, char **out_file, char **out_tag, uint32_t *out_size)
{
    uint8_t  op;
    uint32_t f_len_net, t_len_net, size_net;

    if (recv(fd, &op, 1, 0) <= 0) return -1;
    if (op != OP_WORKER_SEND_CREATE) return -1;

    /* file */
    if (recv(fd, &f_len_net, 4, 0) <= 0) return -1;
    uint32_t f_len = ntohl(f_len_net);
    char *file = malloc(f_len + 1);
    if (!file) return -1;
    if (recv(fd, file, f_len, 0) <= 0) { free(file); return -1; }
    file[f_len] = '\0';
    *out_file = file;

    /* tag */
    if (recv(fd, &t_len_net, 4, 0) <= 0) { free(file); return -1; }
    uint32_t t_len = ntohl(t_len_net);
    char *tag = malloc(t_len + 1);
    if (!tag) { free(file); return -1; }
    if (recv(fd, tag, t_len, 0) <= 0) { free(file); free(tag); return -1; }
    tag[t_len] = '\0';
    *out_tag = tag;

    /* size */
    if (recv(fd, &size_net, 4, 0) <= 0) { free(file); free(tag); return -1; }
    *out_size = ntohl(size_net);

    return 0;
}