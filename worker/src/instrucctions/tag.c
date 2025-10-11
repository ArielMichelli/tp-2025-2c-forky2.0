#include "instructions.h"

void execute_tag(const char *instruccion, t_log *logger, int storage_fd)
{
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    /* ---------- primer token ---------- */
    char *token = strtok(copia, " ");
    if (!token || strcmp(token, "TAG") != 0) return;

    /* ---------- origen ---------- */
    char *origen = strtok(NULL, " ");
    if (!origen) return;

    char *colon_o = strchr(origen, ':');
    if (!colon_o) return;
    *colon_o = '\0';
    const char *file_orig = origen;
    const char *tag_orig  = colon_o + 1;

    /* ---------- destino ---------- */
    char *destino = strtok(NULL, " ");
    if (!destino) return;

    char *colon_d = strchr(destino, ':');
    if (!colon_d) return;
    *colon_d = '\0';
    const char *file_dst = destino;
    const char *tag_dst  = colon_d + 1;

    /* ---------- log ---------- */
    t_metadata *meta = metadata_create(LOG_PROCESS);
    logger_info(logger, "Ejecutando instrucción...", meta);

    /* ---------- envío al Storage ---------- */
    metadata_clear(meta);
    if (protocol_send_worker_tag(storage_fd, file_orig, tag_orig,
                                           file_dst, tag_dst) < 0) {
        logger_error(logger, "[[TAG]] Fallo al enviar a Storage", meta);
    } else {
        /* ---------- esperar respuesta (1 byte: ST_OK / ST_ERROR) ---------- */
        uint8_t resp;
        if (recv(storage_fd, &resp, 1, 0) <= 0) {
            logger_error(logger, "[[TAG]] Sin respuesta de Storage", meta);
        } else if (resp == ST_OK) {
            logger_info(logger, "[[TAG]] Storage confirmó creación", meta);
        } else {
            logger_error(logger, "[[TAG]] Storage rechazó creación", meta);
        }
    }
}