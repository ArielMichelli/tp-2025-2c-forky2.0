#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>
#include <utils/hello.h>

// Variables globales
t_log* logger;

// Estructura Modulo Query Control
typedef struct {
    char* ip_master;
    int puerto_master;
    char* log_level;
} t_config_query_control;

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
        return LOG_LEVEL_INFO; //  LOG_LEVEL_INFO por defecto
    }
}

// Función para cargar configuración
t_config_query_control* cargar_configuracion(char* path_config) {
    t_config* config = config_create(path_config);
    if (config == NULL) {
        return NULL;
    }
    
    t_config_query_control* config_qc = malloc(sizeof(t_config_query_control));
    config_qc->ip_master = string_duplicate(config_get_string_value(config, "IP_MASTER"));
    config_qc->puerto_master = config_get_int_value(config, "PUERTO_MASTER");
    config_qc->log_level = string_duplicate(config_get_string_value(config, "LOG_LEVEL"));
    
    config_destroy(config);
    return config_qc;
}


// Función para liberar memoria de configuración
void liberar_configuracion(t_config_query_control* config) {
    if (config) {
        free(config->ip_master);
        free(config->log_level);
        free(config);
    }
}

int main(int argc, char* argv[]) {
    // Saludar desde el módulo
    saludar("query_control");
    
    // Validar argumentos básicos antes de crear logger
    if (argc != 4) {
        return EXIT_FAILURE;
    }
    
    char* archivo_config = argv[1];
    char* archivo_query = argv[2];
    int prioridad = atoi(argv[3]);
    
    // Cargar configuración primero
    t_config_query_control* config = cargar_configuracion(archivo_config);
    if (config == NULL) {
        return EXIT_FAILURE;
    }
    
    // Inicializar logger con el nivel desde configuración
    t_log_level log_level = string_to_log_level(config->log_level);
    logger = log_create("query_control.log", "QUERY_CONTROL", true, log_level);
    
    log_info(logger, "Iniciando Query Control...");
    log_info(logger, "Archivo de configuración: %s", archivo_config);
    log_info(logger, "Archivo de query: %s", archivo_query);
    log_info(logger, "Prioridad: %d", prioridad);
    log_info(logger, "Configuración cargada - IP Master: %s, Puerto: %d, Log Level: %s", 
             config->ip_master, config->puerto_master, config->log_level);
    
    // FALTA: Conectar al Master (pendiente implementar con shared conexiones)
    // FALTA: Enviar query al Master (pendiente implementar con shared conexiones)
    // FALTA: Escuchar mensajes del Master (pendiente implementar con shared conexiones)
    
    log_info(logger, "Configuración cargada correctamente. Listo para conectar con Master.");
    
    // Limpiar recursos
    liberar_configuracion(config);
    
    log_info(logger, "Query Control finalizado.");
    log_destroy(logger);
    return EXIT_SUCCESS;
}
