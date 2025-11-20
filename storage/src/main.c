#include <commons/config.h>
#include <commons/log.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdint.h>
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <stdbool.h>
#include <utils/sockets.h>         
#include "connections/connections.h"
#include "fs_init/fs_init.h"

t_log* STORAGE_LOG;

static uint32_t leer_block_size(const char* punto){
    char path[512];
    snprintf(path, sizeof(path), "%s/superblock.config", punto);
    t_config* sb = config_create(path);
    if (!sb) {
        return 128;
    }
    uint32_t bs = (uint32_t) config_get_int_value(sb, "BLOCK_SIZE");
    config_destroy(sb);
    return bs;
}

int main(int argc, char** argv) {
    const char* cfg_path = (argc > 1) ? argv[1] : "./storage.config";
    STORAGE_LOG = log_create("storage.log", "Storage", 1, LOG_LEVEL_INFO);

    // Cargar configuración
    t_config* cfg = config_create((char*)cfg_path);
    if (!cfg) {
        perror("Error al abrir storage.config");
        return 1;
    }

    // Leer parámetros del config
    int puerto = config_get_int_value(cfg, "PUERTO_ESCUCHA");
    char* fresh_start_str = config_get_string_value(cfg, "FRESH_START");
    bool fresh_start = (strcmp(fresh_start_str, "TRUE") == 0 || strcmp(fresh_start_str, "true") == 0);
    
    // Obtener valor del punto de montaje y duplicarlo
    const char* punto_tmp = config_get_string_value(cfg, "PUNTO_MONTAJE");
    char* punto = strdup(punto_tmp);  // hacemos una copia segura del string

    // Crear directorio raíz si no existe
    if (mkdir(punto, 0755) == -1 && errno != EEXIST) {
        perror("mkdir PUNTO_MONTAJE");
        free(punto);
        return 1;
    }

    // Inicializar el File System
    if (!fs_init(punto, fresh_start, STORAGE_LOG)) {
        log_error(STORAGE_LOG, "Error al inicializar el File System");
        free(punto);
        config_destroy(cfg);
        return 1;
    }

    uint32_t block_size = leer_block_size(punto);

    char puerto_str[16];
    snprintf(puerto_str, sizeof(puerto_str), "%d", puerto);
    int server_fd = start_server(STORAGE_LOG, "0.0.0.0", puerto_str);

    log_info(STORAGE_LOG, "Storage escuchando en %d, montaje=%s (BLOCK_SIZE=%u)",
            puerto, punto, block_size);

    // Ahora sí podés liberar el config sin perder la ruta
    config_destroy(cfg);

    log_info(STORAGE_LOG, "Iniciando loop_aceptar_workers con punto_montaje='%s'", punto);

    loop_aceptar_workers(server_fd, block_size, punto);

    // Liberamos la copia al final
    free(punto);
    return 0;
}
