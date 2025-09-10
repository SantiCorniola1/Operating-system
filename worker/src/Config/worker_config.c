#include "../Include/worker_config.h"

t_worker_config* leer_config_worker(char* config_path, t_log* logger) {
    t_config* config_file = config_create(config_path);

    if (config_file == NULL) {
        log_error(logger, "No se pudo leer el archivo de configuración en: %s", config_path);
        return NULL;
    }

    t_worker_config* config = malloc(sizeof(t_worker_config));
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

    // Leer IP del Storage
    if (config_has_property(config_file, "IP_STORAGE")) {
        char* ip_storage_temp = config_get_string_value(config_file, "IP_STORAGE");
        config->ip_storage = malloc(strlen(ip_storage_temp) + 1);
        if (config->ip_storage == NULL) {
            log_error(logger, "Error al asignar memoria para IP_STORAGE");
            free(config->ip_master);
            free(config->puerto_master);
            free(config);
            config_destroy(config_file);
            return NULL;
        }
        strcpy(config->ip_storage, ip_storage_temp);
        log_debug(logger, "IP Storage configurado: %s", config->ip_storage);
    } else {
        log_error(logger, "No se encontró la propiedad IP_STORAGE en el archivo de configuración");
        free(config->ip_master);
        free(config->puerto_master);
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    // Leer Puerto del Storage
    if (config_has_property(config_file, "PUERTO_STORAGE")) {
        char* puerto_storage_temp = config_get_string_value(config_file, "PUERTO_STORAGE");
        config->puerto_storage = malloc(strlen(puerto_storage_temp) + 1);
        if (config->puerto_storage == NULL) {
            log_error(logger, "Error al asignar memoria para PUERTO_STORAGE");
            free(config->ip_master);
            free(config->puerto_master);
            free(config->ip_storage);
            free(config);
            config_destroy(config_file);
            return NULL;
        }
        strcpy(config->puerto_storage, puerto_storage_temp);
        log_debug(logger, "Puerto Storage configurado: %s", config->puerto_storage);
    } else {
        log_error(logger, "No se encontró la propiedad PUERTO_STORAGE en el archivo de configuración");
        free(config->ip_master);
        free(config->puerto_master);
        free(config->ip_storage);
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    // Leer tamaño de memoria
    if (config_has_property(config_file, "TAM_MEMORIA")) {
        config->tam_memoria = config_get_int_value(config_file, "TAM_MEMORIA");
        log_debug(logger, "Tamaño de memoria configurado: %d bytes", config->tam_memoria);
    } else {
        log_error(logger, "No se encontró la propiedad TAM_MEMORIA en el archivo de configuración");
        free(config->ip_master);
        free(config->puerto_master);
        free(config->ip_storage);
        free(config->puerto_storage);
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    // Leer retardo de memoria
    if (config_has_property(config_file, "RETARDO_MEMORIA")) {
        config->retardo_memoria = config_get_int_value(config_file, "RETARDO_MEMORIA");
        log_debug(logger, "Retardo de memoria configurado: %d ms", config->retardo_memoria);
    } else {
        log_error(logger, "No se encontró la propiedad RETARDO_MEMORIA en el archivo de configuración");
        free(config->ip_master);
        free(config->puerto_master);
        free(config->ip_storage);
        free(config->puerto_storage);
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    // Leer algoritmo de reemplazo
    if (config_has_property(config_file, "ALGORITMO_REEMPLAZO")) {
        char* algoritmo_reemplazo_temp = config_get_string_value(config_file, "ALGORITMO_REEMPLAZO");
        config->algoritmo_reemplazo = malloc(strlen(algoritmo_reemplazo_temp) + 1);
        if (config->algoritmo_reemplazo == NULL) {
            log_error(logger, "Error al asignar memoria para ALGORITMO_REEMPLAZO");
            free(config->ip_master);
            free(config->puerto_master);
            free(config->ip_storage);
            free(config->puerto_storage);
            free(config);
            config_destroy(config_file);
            return NULL;
        }
        strcpy(config->algoritmo_reemplazo, algoritmo_reemplazo_temp);
        log_debug(logger, "Algoritmo de reemplazo configurado: %s", config->algoritmo_reemplazo);
    } else {
        log_error(logger, "No se encontró la propiedad ALGORITMO_REEMPLAZO en el archivo de configuración");
        free(config->ip_master);
        free(config->puerto_master);
        free(config->ip_storage);
        free(config->puerto_storage);
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    // Leer path de queries
    if (config_has_property(config_file, "PATH_QUERIES")) {
        char* path_queries_temp = config_get_string_value(config_file, "PATH_QUERIES");
        config->path_queries = malloc(strlen(path_queries_temp) + 1);
        if (config->path_queries == NULL) {
            log_error(logger, "Error al asignar memoria para PATH_QUERIES");
            free(config->ip_master);
            free(config->puerto_master);
            free(config->ip_storage);
            free(config->puerto_storage);
            free(config->algoritmo_reemplazo);
            free(config);
            config_destroy(config_file);
            return NULL;
        }
        strcpy(config->path_queries, path_queries_temp);
        log_debug(logger, "Path de queries configurado: %s", config->path_queries);
    } else {
        log_error(logger, "No se encontró la propiedad PATH_QUERIES en el archivo de configuración");
        free(config->ip_master);
        free(config->puerto_master);
        free(config->ip_storage);
        free(config->puerto_storage);
        free(config->algoritmo_reemplazo);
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
            free(config->ip_storage);
            free(config->puerto_storage);
            free(config->algoritmo_reemplazo);
            free(config->path_queries);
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
        free(config->ip_storage);
        free(config->puerto_storage);
        free(config->algoritmo_reemplazo);
        free(config->path_queries);
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    config_destroy(config_file);
    log_debug(logger, "Configuración del worker cargada exitosamente");

    return config;
}

void destruir_config_worker(t_worker_config* config) {
    if (config != NULL) {
        if (config->ip_master != NULL) {
            free(config->ip_master);
        }
        if (config->puerto_master != NULL) {
            free(config->puerto_master);
        }
        if (config->ip_storage != NULL) {
            free(config->ip_storage);
        }
        if (config->puerto_storage != NULL) {
            free(config->puerto_storage);
        }
        if (config->algoritmo_reemplazo != NULL) {
            free(config->algoritmo_reemplazo);
        }
        if (config->path_queries != NULL) {
            free(config->path_queries);
        }
        if (config->log_level != NULL) {
            free(config->log_level);
        }
        free(config);
    }
}
