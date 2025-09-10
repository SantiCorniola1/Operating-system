#include "../Include/query_control_config.h"

t_query_control_config* leer_config_query_control(char* config_path, t_log* logger) {
    t_config* config_file = config_create(config_path);

    if (config_file == NULL) {
        log_error(logger, "No se pudo leer el archivo de configuración en: %s", config_path);
        return NULL;
    }

    t_query_control_config* config = malloc(sizeof(t_query_control_config));
    if (config == NULL) {
        log_error(logger, "Error al asignar memoria para la configuración");
        config_destroy(config_file);
        return NULL;
    }

    // Leer IP del Master
    if (config_has_property(config_file, "IP_MASTER")) {
        char* ip_master_temp = config_get_string_value(config_file, "IP_MASTER");
        config->ip_master = malloc(strlen(ip_master_temp) + 1);
        if (config->ip_master == NULL) {
            log_error(logger, "Error al asignar memoria para IP_MASTER");
            free(config);
            config_destroy(config_file);
            return NULL;
        }
        strcpy(config->ip_master, ip_master_temp);
        log_debug(logger, "IP Master configurado: %s", config->ip_master);
    } else {
        log_error(logger, "No se encontró la propiedad IP_MASTER en el archivo de configuración");
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    // Leer Puerto del Master
    if (config_has_property(config_file, "PUERTO_MASTER")) {
        char* puerto_master_temp = config_get_string_value(config_file, "PUERTO_MASTER");
        config->puerto_master = malloc(strlen(puerto_master_temp) + 1);
        if (config->puerto_master == NULL) {
            log_error(logger, "Error al asignar memoria para PUERTO_MASTER");
            free(config->ip_master);
            free(config);
            config_destroy(config_file);
            return NULL;
        }
        strcpy(config->puerto_master, puerto_master_temp);
        log_debug(logger, "Puerto Master configurado: %s", config->puerto_master);
    } else {
        log_error(logger, "No se encontró la propiedad PUERTO_MASTER en el archivo de configuración");
        free(config->ip_master);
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
            free(config->ip_master);
            free(config->puerto_master);
            free(config);
            config_destroy(config_file);
            return NULL;
        }
        strcpy(config->log_level, log_level_temp);
        log_debug(logger, "Nivel de log configurado: %s", config->log_level);
    } else {
        log_error(logger, "No se encontró la propiedad LOG_LEVEL en el archivo de configuración");
        free(config->ip_master);
        free(config->puerto_master);
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    config_destroy(config_file);
    log_debug(logger, "Configuración del query_control cargada exitosamente");

    return config;
}

void destruir_config_query_control(t_query_control_config* config) {
    if (config != NULL) {
        if (config->ip_master != NULL) {
            free(config->ip_master);
        }
        if (config->puerto_master != NULL) {
            free(config->puerto_master);
        }
        if (config->log_level != NULL) {
            free(config->log_level);
        }
        free(config);
    }
}
