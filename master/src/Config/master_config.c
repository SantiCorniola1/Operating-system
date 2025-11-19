#include "../Include/master_config.h"

t_master_config* leer_config_master(char* config_path, t_log* logger) {
    t_config* config_file = config_create(config_path);
    
    if (config_file == NULL) {
        log_error(logger, "No se pudo leer el archivo de configuración en: %s", config_path);
        return NULL;
    }
    
    t_master_config* config = malloc(sizeof(t_master_config));
    if (config == NULL) {
        log_error(logger, "Error al asignar memoria para la configuración");
        config_destroy(config_file);
        return NULL;
    }
    
    // Leer puerto de escucha
    if (config_has_property(config_file, "PUERTO_ESCUCHA")) {
        config->puerto_escucha = malloc(strlen(config_get_string_value(config_file, "PUERTO_ESCUCHA")) + 1);
        strcpy(config->puerto_escucha, config_get_string_value(config_file, "PUERTO_ESCUCHA"));
        log_debug(logger, "Puerto de escucha configurado: %s", config->puerto_escucha);
    } else {
        log_error(logger, "No se encontró la propiedad PUERTO_ESCUCHA en el archivo de configuración");
        free(config);
        config_destroy(config_file);
        return NULL;
    }
    
    // Leer algoritmo de planificación
    if (config_has_property(config_file, "ALGORITMO_PLANIFICACION")) {
        const char* algo_temp = config_get_string_value(config_file, "ALGORITMO_PLANIFICACION");
        config->algoritmo_planificacion = malloc(strlen(algo_temp) + 1);
        strcpy(config->algoritmo_planificacion, algo_temp);
        log_debug(logger, "Algoritmo de planificación configurado: %s", config->algoritmo_planificacion);
    } else {
        log_error(logger, "No se encontró la propiedad ALGORITMO_PLANIFICACION en el archivo de configuración");
        free(config->puerto_escucha);
        free(config);
        config_destroy(config_file);
        return NULL;
    }
    
    // Leer tiempo de aging
    if (config_has_property(config_file, "TIEMPO_AGING")) {
        config->tiempo_aging = config_get_int_value(config_file, "TIEMPO_AGING");
        log_debug(logger, "Tiempo de aging configurado: %d ms", config->tiempo_aging);
    } else {
        log_error(logger, "No se encontró la propiedad TIEMPO_AGING en el archivo de configuración");
        free(config);
        config_destroy(config_file);
        return NULL;
    }
    
    // Leer nivel de log
    if (config_has_property(config_file, "LOG_LEVEL")) {
        char* log_level_temp = config_get_string_value(config_file, "LOG_LEVEL");
        config->log_level = malloc(strlen(log_level_temp) + 1);
        if (config->log_level == NULL) {
            log_error(logger, "Error al asignar memoria para LOG_LEVEL");
            free(config);
            config_destroy(config_file);
            return NULL;
        }
        strcpy(config->log_level, log_level_temp);
        log_debug(logger, "Nivel de log configurado: %s", config->log_level);
    } else {
        log_error(logger, "No se encontró la propiedad LOG_LEVEL en el archivo de configuración");
        free(config);
        config_destroy(config_file);
        return NULL;
    }
    
    config_destroy(config_file);
    log_debug(logger, "Configuración del master cargada exitosamente");
    
    return config;
}

void destruir_config_master(t_master_config* config) {
    if (config != NULL) {
        if (config->puerto_escucha != NULL) {
            free(config->puerto_escucha);
        }
        if (config->algoritmo_planificacion != NULL) {
            free(config->algoritmo_planificacion);
        }
        if (config->log_level != NULL) {
            free(config->log_level);
        }
        free(config);
    }
}
