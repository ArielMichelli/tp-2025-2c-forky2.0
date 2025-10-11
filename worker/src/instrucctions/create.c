#include "instructions.h"

void execute_create(const char *instruccion, t_log *logger, int storage_fd)
{
    char copia[256];
    strncpy(copia, instruccion, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    char *token = strtok(copia, " ");
    if (!token || strcmp(token, "CREATE") != 0) return;

    char *file_tag = strtok(NULL, " ");
    if (!file_tag) return;

    char *colon = strchr(file_tag, ':');
    if (!colon) return;

    *colon = '\0';
    const char *file = file_tag;
    const char *tag  = colon + 1;

    t_metadata *meta = metadata_create(LOG_PROCESS);
    metadata_add(meta, "file", file);
    metadata_add(meta, "tag",  tag);
    metadata_add(meta, "tipo",  "CREATE");
    logger_info(logger, "Ejecutando instrucción...", meta);
    metadata_clear(meta);

     /* ---- envío al Storage ---- */
    if (protocol_send_worker_create(storage_fd, file, tag, 0) < 0) {
        logger_error(logger, "[[CREATE]] Fallo al enviar a Storage", meta);
    } else {
        /* ---- esperar respuesta (1 byte: ST_OK / ST_ERROR) ---- */
        uint8_t resp;
        if (recv(storage_fd, &resp, 1, 0) <= 0) {
            logger_error(logger, "[[CREATE]] Sin respuesta de Storage", meta);
        } else if (resp == ST_OK) {
            logger_info(logger, "[[CREATE]] Storage confirmó creación", meta);
        } else {
            logger_error(logger, "[[CREATE]] Storage rechazó creación", meta);
        }
    }

    metadata_clear(meta);

     /* ---- envío al Storage ---- */
    if (protocol_send_worker_create(storage_fd, file, tag, 0) < 0) {
        logger_error(logger, "[[CREATE]] Fallo al enviar a Storage", meta);
    } else {
        /* ---- esperar respuesta (1 byte: ST_OK / ST_ERROR) ---- */
        uint8_t resp;
        if (recv(storage_fd, &resp, 1, 0) <= 0) {
            logger_error(logger, "[[CREATE]] Sin respuesta de Storage", meta);
        } else if (resp == ST_OK) {
            logger_info(logger, "[[CREATE]] Storage confirmó creación", meta);
        } else {
            logger_error(logger, "[[CREATE]] Storage rechazó creación", meta);
        }
    }

    metadata_clear(meta);

    /* ---------- envío CREATE ---------- */
    if (protocol_send_worker_create(storage_fd, file, tag, 0) < 0) {
        t_metadata *meta = metadata_create(LOG_CORE);
        metadata_add(meta, "file", file);
        metadata_add(meta, "tag",  tag);
        logger_error(logger, "[[CREATE]] Error al enviar al Storage", meta);
        metadata_clear(meta);
    } else {
        t_metadata *meta = metadata_create(LOG_CORE);
        metadata_add(meta, "file", file);
        metadata_add(meta, "tag",  tag);
        logger_info(logger, "[[CREATE]] Solicitud enviada al Storage", meta);
        metadata_clear(meta);
    }
}