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
#include <pthread.h>

// enum { OP_STORAGE_HANDSHAKE = 0, OP_STORAGE_READ = 4, OP_STORAGE_END = 9 };
// enum { ST_OK = 0, ST_ERROR = 255 };
// enum { OP_STORAGE_HANDSHAKE = 0, OP_STORAGE_READ = 4, OP_STORAGE_WRITE = 3, OP_STORAGE_END = 9 };
// enum { OP_STORAGE_HANDSHAKE = 0, OP_STORAGE_CREATE = 1, OP_STORAGE_WRITE = 3, OP_STORAGE_READ = 4, OP_STORAGE_END = 9 };
// enum { OP_STORAGE_HANDSHAKE = 0, OP_STORAGE_CREATE = 1, OP_STORAGE_TRUNCATE = 2, OP_STORAGE_WRITE = 3, OP_STORAGE_READ = 4, OP_STORAGE_END = 9 };
// enum { OP_STORAGE_HANDSHAKE = 0, OP_STORAGE_CREATE = 1, OP_STORAGE_TRUNCATE = 2, OP_STORAGE_WRITE = 3, OP_STORAGE_READ = 4, OP_STORAGE_TAG = 5, OP_STORAGE_COMMIT = 6, OP_STORAGE_FLUSH = 7, OP_STORAGE_DELETE = 8, OP_STORAGE_END = 9 };

extern t_log *STORAGE_LOG;

static int workers_conectados = 0;

static void *worker_thread(void *arg)
{
    worker_data_t *data = (worker_data_t *)arg;
    int fd = data->fd;
    uint32_t worker_id = data->id;
    free(arg); // Importante liberar el malloc de loop_aceptar_workers

    // Ahora tienes acceso al worker_id dentro del hilo

    while (1)
    {

        uint8_t op;
        if (recv(fd, &op, 1, 0) <= 0)
            break;


        if (op == OP_STORAGE_END)
        {
            log_info(STORAGE_LOG, "##Worker envió OP_STORAGE_END -> desconectando");
            break;
        }

        if (op == OP_STORAGE_READ)
        {
            // === estructura esperada: [u8 OP_STORAGE_READ][u32 name_len][name][u32 base][u32 size]
            uint32_t name_len_net, base_net, size_net;
            if (recv(fd, &name_len_net, 4, 0) <= 0)
                break;
            uint32_t name_len = ntohl(name_len_net);

            char *name = malloc(name_len + 1);
            if (!name)
                break;
            if (recv_all(fd, name, name_len) < 0)
            {
                free(name);
                break;
            }
            name[name_len] = '\0';

            if (recv_all(fd, &base_net, 4) < 0 || recv_all(fd, &size_net, 4) < 0)
            {
                free(name);
                break;
            }

            uint32_t base = ntohl(base_net);
            uint32_t size = ntohl(size_net);

            log_info(STORAGE_LOG, "##READ recibido de '%s' base=%u size=%u", name, base, size);

            // === respuesta: [u8 ST_OK][u32 size][bytes 'A']
            if (send(fd, (uint8_t[]){ST_OK}, 1, 0) < 0)
            {
                free(name);
                break;
            }

            uint32_t size_net_resp = htonl(size);
            if (send_all(fd, &size_net_resp, 4) < 0)
            {
                free(name);
                break;
            }

            char *buf = malloc(size);
            if (!buf)
            {
                free(name);
                break;
            }
            memset(buf, 'A', size);
            if (send_all(fd, buf, size) < 0)
            {
                free(buf);
                free(name);
                break;
            }

            free(buf);
            free(name);
        }

        if (op == OP_STORAGE_WRITE)
        {
            // [u8 OP_STORAGE_WRITE][u32 name_len][name][u32 base][u32 size][bytes data]
            uint32_t name_len_net, base_net, size_net;
            if (recv(fd, &name_len_net, 4, 0) <= 0)
                break;
            uint32_t name_len = ntohl(name_len_net);

            char *name = malloc(name_len + 1);
            if (!name)
                break;
            if (recv_all(fd, name, name_len) < 0)
            {
                free(name);
                break;
            }
            name[name_len] = '\0';

            if (recv_all(fd, &base_net, 4) < 0 || recv_all(fd, &size_net, 4) < 0)
            {
                free(name);
                break;
            }

            uint32_t base = ntohl(base_net);
            uint32_t size = ntohl(size_net);

            char *data = malloc(size);
            if (!data)
            {
                free(name);
                break;
            }
            if (recv_all(fd, data, size) < 0)
            {
                free(data);
                free(name);
                break;
            }

            log_info(STORAGE_LOG, "##WRITE '%s' base=%u size=%u -> OK (mock)", name, base, size);

            // responder solo ST_OK
            if (send(fd, (uint8_t[]){ST_OK}, 1, 0) < 0)
            {
                free(data);
                free(name);
                break;
            }

            free(data);
            free(name);
        }

        if (op == OP_STORAGE_CREATE)
        {
            uint32_t f_len_net, t_len_net, size_net;
            if (recv_all(fd, &f_len_net, 4) <= 0)
                break;
            uint32_t f_len = ntohl(f_len_net);
            char *file = malloc(f_len + 1);
            if (!file)
                break;
            if (recv_all(fd, file, f_len) < 0)
            {
                free(file);
                break;
            }
            file[f_len] = '\0';
            if (recv_all(fd, &t_len_net, 4) <= 0)
            {
                free(file);
                break;
            }
            uint32_t t_len = ntohl(t_len_net);
            char *tag = malloc(t_len + 1);
            if (!tag)
            {
                free(file);
                break;
            }
            if (recv_all(fd, tag, t_len) < 0)
            {
                free(file);
                free(tag);
                break;
            }
            tag[t_len] = '\0';
            if (recv_all(fd, &size_net, 4) <= 0)
            {
                free(file);
                free(tag);
                break;
            }
            uint32_t size = ntohl(size_net);
            log_info(STORAGE_LOG, "##CREATE '%s' tag='%s' size=%u -> OK (mock)", file, tag, size);
            if (send(fd, (uint8_t[]){ST_OK}, 1, 0) < 0)
            {
                free(file);
                free(tag);
                break;
            }
            free(file);
            free(tag);
        }

        else if (op == OP_STORAGE_TRUNCATE)
        {
            uint32_t f_len_net, t_len_net, new_size_net;

            /* ----- file ----- */
            if (recv_all(fd, &f_len_net, 4) <= 0)
                break;
            uint32_t f_len = ntohl(f_len_net);
            char *file = malloc(f_len + 1);
            if (!file)
                break;
            if (recv_all(fd, file, f_len) < 0)
            {
                free(file);
                break;
            }
            file[f_len] = '\0';

            /* ----- tag  (ESTO TE FALTABA) ----- */
            if (recv_all(fd, &t_len_net, 4) <= 0)
            {
                free(file);
                break;
            }
            uint32_t t_len = ntohl(t_len_net);
            char *tag = malloc(t_len + 1);
            if (!tag)
            {
                free(file);
                break;
            }
            if (recv_all(fd, tag, t_len) < 0)
            {
                free(file);
                free(tag);
                break;
            }
            tag[t_len] = '\0';

            /* ----- new_size ----- */
            if (recv_all(fd, &new_size_net, 4) <= 0)
            {
                free(file);
                free(tag);
                break;
            }
            uint32_t new_size = ntohl(new_size_net);

            log_info(STORAGE_LOG, "##TRUNCATE '%s' tag='%s' -> new size: %u (mock)", file, tag, new_size);

            if (send(fd, (uint8_t[]){ST_OK}, 1, 0) < 0)
            {
                free(file);
                free(tag);
                break;
            }

            free(file);
            free(tag);
        }

        if (op == OP_STORAGE_TAG || op == OP_STORAGE_DELETE || op == OP_STORAGE_FLUSH || op == OP_STORAGE_COMMIT)
        {
            uint32_t name_len_net;
            if (recv(fd, &name_len_net, 4, 0) <= 0)
                break;
            uint32_t name_len = ntohl(name_len_net);

            char *name = malloc(name_len + 1);
            if (!name)
                break;
            if (recv_all(fd, name, name_len) < 0)
            {
                free(name);
                break;
            }
            name[name_len] = '\0';

            const char *op_name =
                (op == OP_STORAGE_TAG) ? "TAG" : (op == OP_STORAGE_DELETE) ? "DELETE"
                                             : (op == OP_STORAGE_FLUSH)    ? "FLUSH"
                                                                           : "COMMIT";

            log_info(STORAGE_LOG, "##%s '%s' -> OK (mock)", op_name, name);

            if (send(fd, (uint8_t[]){ST_OK}, 1, 0) < 0)
            {
                free(name);
                break;
            }

            free(name);
        }
    }

    close(fd);
    log_info(STORAGE_LOG, "##Worker desconectado (handler)");
    return;
}

void loop_aceptar_workers(int server_fd, uint32_t block_size)
{
    while (1)
    {
        // aceptar próximo Worker
        int fd = listen_server(STORAGE_LOG, server_fd, (char *)"Worker");
        if (fd < 0)
        {
            log_error(STORAGE_LOG, "listen_server fallo: %s", strerror(errno));
            continue;
        }

        // handshake: espera OP_STORAGE_WORKER_HANDSHAKE + worker_id
        uint32_t worker_id = 0;

        if (protocol_recv_worker_handshake(fd, &worker_id) < 0)
        {
            log_warning(STORAGE_LOG, "Handshake inválido de Worker");
            close(fd);
            continue;
        }

        workers_conectados++;
        log_info(STORAGE_LOG, "##Se conecta el Worker %u - Cantidad de Workers: %d",
                 worker_id, workers_conectados);

        // respuesta OK + BLOCK_SIZE
        if (protocol_send_storage_handshake_ok(fd, block_size) < 0)
        {
            log_error(STORAGE_LOG, "Error enviando handshake OK al Worker %u", worker_id);
            close(fd);
            workers_conectados--;
            continue;
        }

        log_info(STORAGE_LOG, "Handshake OK enviado al Worker %u", worker_id);

        worker_data_t *data = malloc(sizeof(worker_data_t));
        if (!data)
        {
            log_error(STORAGE_LOG, "Error al asignar memoria para worker_data_t");
            close(fd);
            workers_conectados--;
            continue;
        }

        data->fd = fd;
        data->id = worker_id;

        // Crear el hilo, pasando la estructura
        pthread_t th;
        pthread_create(&th, NULL, worker_thread, data);
        pthread_detach(th);
        // NO cerramos fd acá; lo cierra el hilo cuando el worker se vaya
    }
}