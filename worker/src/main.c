#include "main.h"
#include <ctype.h>                    
#include <unistd.h>
#include <utils/protocol.h>        
#include "connections/connections.h"

t_log* logger;

uint32_t parse_worker_id(const char* arg) {
    int all_digits = 1;
    const char* p;

    for (p = arg; *p; ++p) {
        if (!isdigit((unsigned char)*p)) { all_digits = 0; break; }
    }
    if (all_digits) return (uint32_t)atoi(arg);

    char buf[32] = {0}; 
    int j = 0;
    for (const char* p = arg; *p && j < (int)sizeof(buf)-1; ++p) {
        if (isdigit((unsigned char)*p)) buf[j++] = *p;
    }
    if (j == 0) return 0;
    return (uint32_t)atoi(buf);
}

// Función para convertir string a nivel de log
t_log_level string_to_log_level(char* level_str) {
    if (string_equals_ignore_case(level_str, "TRACE")) {
        return LOG_LEVEL_TRACE;
    } else if (string_equals_ignore_case(level_str, "DEBUG")) {
        return LOG_LEVEL_DEBUG;
    } else if (string_equals_ignore_case(level_str, "INFO")) {
        return LOG_LEVEL_INFO;
    } else if (string_equals_ignore_case(level_str, "WARNING")) {
        return LOG_LEVEL_WARNING;
    } else if (string_equals_ignore_case(level_str, "ERROR")) {
        return LOG_LEVEL_ERROR;
    } else {
        return LOG_LEVEL_INFO; // Por defecto
    }
}

// Función para cargar configuración del Worker
t_config_worker* cargar_configuracion(char* path_config) {
    t_config* config = config_create(path_config);
    if (config == NULL) {
        return NULL;
    }
    
    // Levanto los datos de la configuracion:
    t_config_worker* config_worker = malloc(sizeof(t_config_worker));
    config_worker->ip_master = string_duplicate(config_get_string_value(config, "IP_MASTER"));
    config_worker->puerto_master = config_get_int_value(config, "PUERTO_MASTER");
    config_worker->ip_storage = string_duplicate(config_get_string_value(config, "IP_STORAGE"));
    config_worker->puerto_storage = config_get_int_value(config, "PUERTO_STORAGE");
    config_worker->tam_memoria = config_get_int_value(config, "TAM_MEMORIA");
    config_worker->retardo_memoria = config_get_int_value(config, "RETARDO_MEMORIA");
    config_worker->algoritmo_reemplazo = string_duplicate(config_get_string_value(config, "ALGORITMO_REEMPLAZO"));
    config_worker->path_scripts = string_duplicate(config_get_string_value(config, "PATH_SCRIPTS"));
    config_worker->log_level = string_duplicate(config_get_string_value(config, "LOG_LEVEL"));
    
    config_destroy(config);
    return config_worker;
}

// Función para liberar memoria de configuración
void liberar_configuracion(t_config_worker* config) {
    if (config) {
        free(config->ip_master);
        free(config->ip_storage);
        free(config->algoritmo_reemplazo);
        free(config->path_scripts);
        free(config->log_level);
        free(config);
    }
}

// Función para procesar una query (placeholder)
void procesar_query(char* query_path) {
    log_info(logger, "Procesando query: %s", query_path);
    // HACER==> Implementar la lógica de procesamiento de queries
    log_info(logger, "Query procesada exitosamente: %s", query_path);
}

int main(int argc, char* argv[]) {
  
    // Validar argumentos básicos
    if (argc != 3) {
        fprintf(stderr, "Uso: %s [archivo_config] [ID_Worker]\n", argv[0]);
        fprintf(stderr, "Ejemplo: %s config.txt W001\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    char* archivo_config = argv[1];
    char* worker_id = argv[2];
    
    // Cargar configuración primero
    t_config_worker* config = cargar_configuracion(archivo_config);
    if (config == NULL) {
        fprintf(stderr, "Error: No se pudo cargar el archivo de configuración: %s\n", archivo_config);
        return EXIT_FAILURE;
    }
    
    // Inicializar logger con el nivel desde configuración
    t_log_level log_level = string_to_log_level(config->log_level);
    char* log_filename = string_from_format("worker_%s.log", worker_id);
    logger = log_create(log_filename, "WORKER", true, log_level);
    free(log_filename);
    
    log_info(logger, "Iniciando Worker...");
    log_info(logger, "Worker ID: %s", worker_id);
    log_info(logger, "Archivo de configuración: %s", archivo_config);
    log_info(logger, "Configuración cargada:");
    log_info(logger, "  - IP Master: %s:%d", config->ip_master, config->puerto_master);
    log_info(logger, "  - IP Storage: %s:%d", config->ip_storage, config->puerto_storage);
    log_info(logger, "  - Tamaño memoria: %d KB", config->tam_memoria);
    log_info(logger, "  - Retardo memoria: %d ms", config->retardo_memoria);
    log_info(logger, "  - Algoritmo reemplazo: %s", config->algoritmo_reemplazo);
    log_info(logger, "  - Path scripts: %s", config->path_scripts);
    log_info(logger, "  - Log level: %s", config->log_level);
    
    // Conectar al Storage
    log_info(logger, "Intentando conectar al Storage en %s:%d", config->ip_storage, config->puerto_storage);
    
    int storage_conn = connect_storage_server(logger, config);
    
    if (storage_conn < 0) {
        log_error(logger, "No se pudo conectar al Storage. Worker finalizado.");
        liberar_configuracion(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }
    
    //Worker -> Storage: OP_WORKER_HANDSHAKE + worker_id
    uint32_t worker_id_u32 = parse_worker_id(worker_id);
    log_info(logger, "Enviando handshake al Storage (worker_id=%u)...", worker_id_u32);

    if (protocol_send_worker_handshake(storage_conn, worker_id_u32) < 0) {
        log_error(logger, "Fallo al enviar handshake a Storage.");
        disconnect_storage_server(logger, storage_conn);
        liberar_configuracion(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    //Storage -> Worker: OP_STORAGE_HANDSHAKE_OK + block_size
    uint32_t block_size = 0;
    if (protocol_recv_storage_handshake_ok(storage_conn, &block_size) < 0) {
        log_error(logger, "Handshake inválido desde Storage (no se recibió HANDSHAKE_OK).");
        disconnect_storage_server(logger, storage_conn);
        liberar_configuracion(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_info(logger, "Handshake OK con Storage. BLOCK_SIZE=%u bytes", block_size);


    //Conexión a Master (uego de conectarse a Storage)
    log_info(logger, "Intentando conectar al Master en %s:%d",config->ip_master, config->puerto_master);

    int master_conn = connect_master_server(logger, config);
    
    if (master_conn < 0) {
        log_error(logger, "No se pudo conectar al Master. Worker finalizado.");
        disconnect_storage_server(logger, storage_conn);
        liberar_configuracion(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_info(logger, "Conexión con Master establecida. Indicando ID de Worker...");

    // >>>> PUNTO DE INTEGRACIÓN: “indicar su ID” al Master.
    // Aún no tenemos protocolo del Master en tus archivos.
    //   protocol_send_worker_register(master_conn, worker_id_u32);
    //   protocol_recv_master_ack(...);
    // Por ahora dejamos solo el log para cumplir el orden de la consigna:

    log_info(logger, "ID de Worker indicado (pendiente protocolo Master).");

    // HACER ==> Inicializar memoria del Worker
    log_info(logger, "HACER ==> Inicializar memoria de %d KB con algoritmo %s", 
             config->tam_memoria, config->algoritmo_reemplazo);
    
    // HACER ==> Registrarse en el Master con el Worker ID
    log_info(logger, "HACER ==> Registrar Worker %s en el Master", worker_id);
    
    // HACER ==> Loop principal - escuchar asignaciones de queries del Master
    log_info(logger, "HACER ==> Esperar asignaciones de queries del Master...");
    
    // Placeholder para el loop principal
    log_info(logger, "Worker %s conectado al Storage y listo para procesar queries desde %s", 
             worker_id, config->path_scripts);
    
    // Mantener la conexión por un tiempo para pruebas
    log_info(logger, "Manteniendo conexión activa por 15 segundos...");
    usleep(15000000); // 15 segundos

    // Desconectar del Master
    disconnect_master_server(logger, master_conn);

    // Desconectar del Storage
    disconnect_storage_server(logger, storage_conn);
    
    // Limpiar recursos
    liberar_configuracion(config);
    
    log_info(logger, "Worker %s finalizado.", worker_id);
    log_destroy(logger);
    return EXIT_SUCCESS;
}
