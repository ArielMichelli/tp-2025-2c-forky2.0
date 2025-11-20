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
#include <handlers/handlers.h>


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

    log_info(STORAGE_LOG, "Worker %u hilo iniciado. punto_montaje='%s'", worker_id, data->punto_montaje);
    
    //free(arg); // Importante liberar el malloc de loop_aceptar_workers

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
            log_info(STORAGE_LOG, "Recibido OP_STORAGE_READ");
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

            void* buffer = handle_read_file_tag(data->punto_montaje, name, base, size);

                if (!buffer) {
                send(fd, (uint8_t[]){ST_ERROR}, 1, 0);
                free(name);
                continue;
            }

            // Enviar respuesta real
            send(fd, (uint8_t[]){ST_OK}, 1, 0);
            uint32_t size_net_resp = htonl(size);
            send_all(fd, &size_net_resp, 4);
            send_all(fd, buffer, size);

            free(buffer);
            free(name);
        }

        if (op == OP_STORAGE_WRITE)
        {
            log_info(STORAGE_LOG, "Recibido OP_STORAGE_WRITE");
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

            char *buffer = malloc(size);
            if (!buffer)
            {
                free(name);
                break;
            }
            if (recv_all(fd, buffer, size) < 0)
            {
                free(buffer);
                free(name);
                break;
            }

            handle_write_file_tag(data->punto_montaje, name, buffer, size);

            // responder solo ST_OK
            if (send(fd, (uint8_t[]){ST_OK}, 1, 0) < 0)
            {
                free(buffer);
                free(name);
                break;
            }

            free(buffer);
            free(name);
        }

        if (op == OP_STORAGE_CREATE)
        {
            log_info(STORAGE_LOG, "Recibido OP_STORAGE_CREATE");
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
            
            log_info(STORAGE_LOG, "##CREATE '%s' tag='%s' size=%u -> creando archivo real...", file, tag, size);
            handle_create_file_tag(data->punto_montaje, tag);  //(crea /Files/<tag>.txt)

            // responder al Worker
            if (send(fd, (uint8_t[]){ST_OK}, 1, 0) < 0)
            {
                free(file);
                free(tag);
                break;
            }

            log_info(STORAGE_LOG, "Archivo de tag '%s' creado correctamente en Files/", tag);

            free(file);
            free(tag);
        }

        else if (op == OP_STORAGE_TRUNCATE)
        {
            log_info(STORAGE_LOG, "Recibido OP_STORAGE_TRUNCATE");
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

        // ========== OP_STORAGE_TAG ==========
            if (op == OP_STORAGE_TAG)
            {
                log_info(STORAGE_LOG, "Recibido OP_STORAGE_TAG");

                char *file_orig, *tag_orig, *file_dst, *tag_dst;
                if (protocol_recv_worker_tag(fd, &file_orig, &tag_orig, &file_dst, &tag_dst) < 0) {
                    log_error(STORAGE_LOG, "Error recibiendo datos del TAG");
                    send(fd, (uint8_t[]){ST_ERROR}, 1, 0);
                    break;
                }

                log_info(STORAGE_LOG, "TAG %s:%s -> %s:%s", file_orig, tag_orig, file_dst, tag_dst);

                // Construir paths reales
                char src_path[512], dst_path[512];
                snprintf(src_path, sizeof(src_path), "%s/Files/%s.txt", data->punto_montaje, tag_orig);
                snprintf(dst_path, sizeof(dst_path), "%s/Files/%s.txt", data->punto_montaje, tag_dst);

                FILE *src = fopen(src_path, "rb");
                if (!src) {
                    log_error(STORAGE_LOG, "No se pudo abrir archivo origen: %s", src_path);
                    send(fd, (uint8_t[]){ST_ERROR}, 1, 0);
                    goto cleanup_tag;
                }

                FILE *dst = fopen(dst_path, "wb");
                if (!dst) {
                    log_error(STORAGE_LOG, "No se pudo crear archivo destino: %s", dst_path);
                    fclose(src);
                    send(fd, (uint8_t[]){ST_ERROR}, 1, 0);
                    goto cleanup_tag;
                }

                char buffer[4096];
                size_t bytes;
                while ((bytes = fread(buffer, 1, sizeof(buffer), src)) > 0) {
                    fwrite(buffer, 1, bytes, dst);
                }

                fclose(src);
                fclose(dst);

                log_info(STORAGE_LOG, "Archivo clonado correctamente de '%s' a '%s'", src_path, dst_path);

                // Enviar confirmación al Worker
                if (send(fd, (uint8_t[]){ST_OK}, 1, MSG_NOSIGNAL) < 0) {
                    log_error(STORAGE_LOG, "Error enviando ST_OK al Worker (errno=%d)", errno);
                } else {
                    log_debug(STORAGE_LOG, "ST_OK enviado correctamente al Worker (fd=%d)", fd);
                }

                cleanup_tag:
                free(file_orig);
                free(tag_orig);
                free(file_dst);
                free(tag_dst);
            }

            // ========== DELETE / FLUSH / COMMIT ==========
            else if (op == OP_STORAGE_DELETE || op == OP_STORAGE_FLUSH || op == OP_STORAGE_COMMIT)
            {
                const char *op_name =
                    (op == OP_STORAGE_DELETE) ? "DELETE" :
                    (op == OP_STORAGE_FLUSH)  ? "FLUSH"  : "COMMIT";

                log_info(STORAGE_LOG, "Recibido %s (mock)", op_name);

                // Leer file
                uint32_t file_len_net;
                if (recv(fd, &file_len_net, 4, 0) <= 0)
                    break;

                uint32_t file_len = ntohl(file_len_net);
                char *file = malloc(file_len + 1);
                if (!file)
                    break;

                if (recv_all(fd, file, file_len) < 0) {
                    free(file);
                    break;
                }
                file[file_len] = '\0';

                // Leer tag (si es COMMIT/FLUSH)
                char *tag = NULL;
                if (op == OP_STORAGE_COMMIT || op == OP_STORAGE_FLUSH) {
                    uint32_t tag_len_net;
                    if (recv(fd, &tag_len_net, 4, 0) <= 0) {
                        free(file);
                        break;
                    }

                    uint32_t tag_len = ntohl(tag_len_net);
                    tag = malloc(tag_len + 1);
                    if (!tag) {
                        free(file);
                        break;
                    }

                    if (recv_all(fd, tag, tag_len) < 0) {
                        free(file);
                        free(tag);
                        break;
                    }
                    tag[tag_len] = '\0';
                }

                // Ejecutar operación real según el tipo
                if (op == OP_STORAGE_DELETE) {
                    // DELETE solo recibe file (que en realidad es file:tag completo)
                    log_info(STORAGE_LOG, "##DELETE '%s'", file);
                    handle_delete_file_tag(data->punto_montaje, file);
                    send(fd, (uint8_t[]){ST_OK}, 1, 0);
                } else {
                    // COMMIT/FLUSH requieren tag adicional
                    if (tag) {
                        log_info(STORAGE_LOG, "##%s '%s:%s' -> OK (mock)", op_name, file, tag);
                        free(tag);
                    } else {
                        log_info(STORAGE_LOG, "##%s '%s' -> OK (mock)", op_name, file);
                    }
                    send(fd, (uint8_t[]){ST_OK}, 1, 0);
                }
                
                free(file);
            }
    }

    shutdown(fd, SHUT_WR);
    close(fd);
    log_info(STORAGE_LOG, "##Worker desconectado (handler)");

    free((void*)data->punto_montaje);
    free(data);
    
    return NULL;
}

void loop_aceptar_workers(int server_fd, uint32_t block_size, const char* punto_montaje)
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

        if (protocol_recv_worker_handshake(fd, &worker_id) < 0) {
            log_warning(STORAGE_LOG, "Handshake inválido de Worker");
            protocol_send_storage_handshake_error(fd); // enviar ST_ERROR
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
        data->punto_montaje = strdup(punto_montaje);   // <— copia propia para el hilo
        if (!data->punto_montaje) {
            log_error(STORAGE_LOG, "No se pudo duplicar punto_montaje");
            close(fd);
            free(data);
            workers_conectados--;
            continue;
        }

        // Crear el hilo, pasando la estructura
        pthread_t th;
        pthread_create(&th, NULL, worker_thread, data);
        pthread_detach(th);
        // NO cerramos fd acá; lo cierra el hilo cuando el worker se vaya
    }
}