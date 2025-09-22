#include "../Include/worker_config.h"

t_worker_config* config;

int init_config_worker(char* config_path, t_log* logger) {
    t_config* config_file = config_create(config_path);

    if (config_file == NULL) {
        log_error(logger, "No se pudo leer el archivo de configuración en: %s", config_path);
        return EXIT_FAILURE;
    }

    config = malloc(sizeof(t_worker_config));
    if (config == NULL) {
        log_error(logger, "Error al asignar memoria para la configuración");
        config_destroy(config_file);
        return EXIT_FAILURE;
    }

    // Leer IP del Master
    if (config_has_property(config_file, "IP_MASTER")) {
        char* ip_master_temp = config_get_string_value(config_file, "IP_MASTER");
        config->ip_master = malloc(strlen(ip_master_temp) + 1);
        if (config->ip_master == NULL) {
            log_error(logger, "Error al asignar memoria para IP_MASTER");
            destruir_config_worker();
            config_destroy(config_file);
            return EXIT_FAILURE;
        }
        strcpy(config->ip_master, ip_master_temp);
        log_debug(logger, "IP Master configurado: %s", config->ip_master);
    } else {
        log_error(logger, "No se encontró la propiedad IP_MASTER en el archivo de configuración");
        destruir_config_worker();
        config_destroy(config_file);
        return EXIT_FAILURE;
    }

    // Leer Puerto del Master
    if (config_has_property(config_file, "PUERTO_MASTER")) {
        char* puerto_master_temp = config_get_string_value(config_file, "PUERTO_MASTER");
        config->puerto_master = malloc(strlen(puerto_master_temp) + 1);
        if (config->puerto_master == NULL) {
            log_error(logger, "Error al asignar memoria para PUERTO_MASTER");
            destruir_config_worker();
            config_destroy(config_file);
            return EXIT_FAILURE;
        }
        strcpy(config->puerto_master, puerto_master_temp);
        log_debug(logger, "Puerto Master configurado: %s", config->puerto_master);
    } else {
        log_error(logger, "No se encontró la propiedad PUERTO_MASTER en el archivo de configuración");
        destruir_config_worker();
        config_destroy(config_file);
        return EXIT_FAILURE;
    }

    // Leer IP del Storage
    if (config_has_property(config_file, "IP_STORAGE")) {
        char* ip_storage_temp = config_get_string_value(config_file, "IP_STORAGE");
        config->ip_storage = malloc(strlen(ip_storage_temp) + 1);
        if (config->ip_storage == NULL) {
            log_error(logger, "Error al asignar memoria para IP_STORAGE");
            destruir_config_worker();
            config_destroy(config_file);
            return EXIT_FAILURE;
        }
        strcpy(config->ip_storage, ip_storage_temp);
        log_debug(logger, "IP Storage configurado: %s", config->ip_storage);
    } else {
        log_error(logger, "No se encontró la propiedad IP_STORAGE en el archivo de configuración");
        destruir_config_worker();
        config_destroy(config_file);
        return EXIT_FAILURE;
    }

    // Leer Puerto del Storage
    if (config_has_property(config_file, "PUERTO_STORAGE")) {
        char* puerto_storage_temp = config_get_string_value(config_file, "PUERTO_STORAGE");
        config->puerto_storage = malloc(strlen(puerto_storage_temp) + 1);
        if (config->puerto_storage == NULL) {
            log_error(logger, "Error al asignar memoria para PUERTO_STORAGE");
            destruir_config_worker();
            config_destroy(config_file);
            return EXIT_FAILURE;
        }
        strcpy(config->puerto_storage, puerto_storage_temp);
        log_debug(logger, "Puerto Storage configurado: %s", config->puerto_storage);
    } else {
        log_error(logger, "No se encontró la propiedad PUERTO_STORAGE en el archivo de configuración");
        destruir_config_worker();
        config_destroy(config_file);
        return EXIT_FAILURE;
    }

    // Leer tamaño de memoria
    if (config_has_property(config_file, "TAM_MEMORIA")) {
        config->tam_memoria = config_get_int_value(config_file, "TAM_MEMORIA");
        log_debug(logger, "Tamaño de memoria configurado: %d bytes", config->tam_memoria);
    } else {
        log_error(logger, "No se encontró la propiedad TAM_MEMORIA en el archivo de configuración");
        destruir_config_worker();
        config_destroy(config_file);
        return EXIT_FAILURE;
    }

    // Leer retardo de memoria
    if (config_has_property(config_file, "RETARDO_MEMORIA")) {
        config->retardo_memoria = config_get_int_value(config_file, "RETARDO_MEMORIA");
        log_debug(logger, "Retardo de memoria configurado: %d ms", config->retardo_memoria);
    } else {
        log_error(logger, "No se encontró la propiedad RETARDO_MEMORIA en el archivo de configuración");
        destruir_config_worker();
        config_destroy(config_file);
        return EXIT_FAILURE;
    }

    // Leer algoritmo de reemplazo
    if (config_has_property(config_file, "ALGORITMO_REEMPLAZO")) {
        char* algoritmo_reemplazo_temp = config_get_string_value(config_file, "ALGORITMO_REEMPLAZO");
        config->algoritmo_reemplazo = malloc(strlen(algoritmo_reemplazo_temp) + 1);
        if (config->algoritmo_reemplazo == NULL) {
            log_error(logger, "Error al asignar memoria para ALGORITMO_REEMPLAZO");
            destruir_config_worker();
            config_destroy(config_file);
            return EXIT_FAILURE;
        }
        strcpy(config->algoritmo_reemplazo, algoritmo_reemplazo_temp);
        log_debug(logger, "Algoritmo de reemplazo configurado: %s", config->algoritmo_reemplazo);
    } else {
        log_error(logger, "No se encontró la propiedad ALGORITMO_REEMPLAZO en el archivo de configuración");
        destruir_config_worker();
        config_destroy(config_file);
        return EXIT_FAILURE;
    }

    // Leer path de queries
    if (config_has_property(config_file, "PATH_QUERIES")) {
        char* path_queries_temp = config_get_string_value(config_file, "PATH_QUERIES");
        config->path_queries = malloc(strlen(path_queries_temp) + 1);
        if (config->path_queries == NULL) {
            log_error(logger, "Error al asignar memoria para PATH_QUERIES");
            destruir_config_worker();
            config_destroy(config_file);
            return EXIT_FAILURE;
        }
        strcpy(config->path_queries, path_queries_temp);
        log_debug(logger, "Path de queries configurado: %s", config->path_queries);
    } else {
        log_error(logger, "No se encontró la propiedad PATH_QUERIES en el archivo de configuración");
        destruir_config_worker();
        config_destroy(config_file);
        return EXIT_FAILURE;
    }

    // Leer nivel de log
    if (config_has_property(config_file, "LOG_LEVEL")) {
        char* log_level_temp = config_get_string_value(config_file, "LOG_LEVEL");
        config->log_level = malloc(strlen(log_level_temp) + 1);
        if (config->log_level == NULL) {
            log_error(logger, "Error al asignar memoria para LOG_LEVEL");
            destruir_config_worker();
            config_destroy(config_file);
            return EXIT_FAILURE;
        }
        strcpy(config->log_level, log_level_temp);
        log_debug(logger, "Nivel de log configurado: %s", config->log_level);
    } else {
        log_error(logger, "No se encontró la propiedad LOG_LEVEL en el archivo de configuración");
        destruir_config_worker();
        config_destroy(config_file);
        return EXIT_FAILURE;
    }

    config_destroy(config_file);
    log_debug(logger, "Configuración del worker cargada exitosamente");

    return EXIT_SUCCESS;
}

void destruir_config_worker() {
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

void config_ip_master(char* ip_master){
    ip_master = malloc(strlen(config->ip_master) + 1);
    strcpy(ip_master, config->ip_master);
}
void config_puerto_master(char* puerto_master){
    puerto_master = malloc(strlen(config->puerto_master) + 1);
    strcpy(puerto_master, config->puerto_master);
}
void config_ip_storage(char* ip_storage){
    ip_storage = malloc(strlen(config->ip_storage) + 1);
    strcpy(ip_storage, config->ip_storage);
}
void config_puerto_storage(char* puerto_storage){
    puerto_storage = malloc(strlen(config->puerto_storage) + 1);
    strcpy(puerto_storage, config->puerto_storage);
}
int config_tam_memoria(){
    return config->tam_memoria;
}
int config_retardo_memoria(){
    return config->retardo_memoria;
}
void config_algoritmo_reemplazo(char* algoritmo_reemplazo){
    algoritmo_reemplazo = malloc(strlen(config->algoritmo_reemplazo) + 1);
    strcpy(algoritmo_reemplazo, config->algoritmo_reemplazo);
}
void config_path_queries(char* path_queries){
    path_queries = malloc(strlen(config->path_queries) + 1);
    strcpy(path_queries, config->path_queries);
}
void config_log_level(char* log_level){
    log_level = malloc(strlen(config->log_level) + 1);
    strcpy(log_level, config->log_level);
}