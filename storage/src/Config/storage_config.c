#include "../Include/storage_config.h"

t_storage_config* config;

t_superblock *superblock;


t_storage_config* leer_config_storage(char* config_path, t_log* logger) {
    t_config* config_file = config_create(config_path);

    if (config_file == NULL) {
        log_error(logger, "No se pudo leer el archivo de configuración en: %s", config_path);
        return NULL;
    }

    config = malloc(sizeof(t_storage_config));
    if (config == NULL) {
        log_error(logger, "Error al asignar memoria para la configuración");
        config_destroy(config_file);
        return NULL;
    }

    // Leer puerto de escucha
    if (config_has_property(config_file, "PUERTO_ESCUCHA")) {
        char* puerto_escucha_temp = config_get_string_value(config_file, "PUERTO_ESCUCHA");
        config->puerto_escucha = malloc(strlen(puerto_escucha_temp) + 1);
        if (config->puerto_escucha == NULL) {
            log_error(logger, "Error al asignar memoria para PUERTO_ESCUCHA");
            free(config);
            config_destroy(config_file);
            return NULL;
        }
        strcpy(config->puerto_escucha, puerto_escucha_temp);
        log_debug(logger, "Puerto de escucha configurado: %s", config->puerto_escucha);
    } else {
        log_error(logger, "No se encontró la propiedad PUERTO_ESCUCHA en el archivo de configuración");
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    // Leer fresh start
    if (config_has_property(config_file, "FRESH_START")) {
        char* fresh_start_str = config_get_string_value(config_file, "FRESH_START");
        config->fresh_start = (strcmp(fresh_start_str, "TRUE") == 0 || strcmp(fresh_start_str, "true") == 0);
        log_debug(logger, "Fresh start configurado: %s", config->fresh_start ? "TRUE" : "FALSE");
    } else {
        log_error(logger, "No se encontró la propiedad FRESH_START en el archivo de configuración");
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    // Leer punto de montaje
    if (config_has_property(config_file, "PUNTO_MONTAJE")) {
        char* punto_montaje_temp = config_get_string_value(config_file, "PUNTO_MONTAJE");
        config->punto_montaje = malloc(strlen(punto_montaje_temp) + 1);
        if (config->punto_montaje == NULL) {
            log_error(logger, "Error al asignar memoria para PUNTO_MONTAJE");
            free(config);
            config_destroy(config_file);
            return NULL;
        }
        strcpy(config->punto_montaje, punto_montaje_temp);
        log_debug(logger, "Punto de montaje configurado: %s", config->punto_montaje);
    } else {
        log_error(logger, "No se encontró la propiedad PUNTO_MONTAJE en el archivo de configuración");
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    // Leer retardo de operación
    if (config_has_property(config_file, "RETARDO_OPERACION")) {
        config->retardo_operacion = config_get_int_value(config_file, "RETARDO_OPERACION");
        log_debug(logger, "Retardo de operación configurado: %d ms", config->retardo_operacion);
    } else {
        log_error(logger, "No se encontró la propiedad RETARDO_OPERACION en el archivo de configuración");
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    // Leer retardo de acceso a bloque
    if (config_has_property(config_file, "RETARDO_ACCESO_BLOQUE")) {
        config->retardo_acceso_bloque = config_get_int_value(config_file, "RETARDO_ACCESO_BLOQUE");
        log_debug(logger, "Retardo de acceso a bloque configurado: %d ms", config->retardo_acceso_bloque);
    } else {
        log_error(logger, "No se encontró la propiedad RETARDO_ACCESO_BLOQUE en el archivo de configuración");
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
    log_debug(logger, "Configuración del storage cargada exitosamente");

    return config;
}

t_superblock* leer_config_fs(char* config_path, t_log* logger) {
    t_config* config_file = config_create(config_path);

    if (config_file == NULL) {
        log_error(logger, "No se pudo leer el archivo de configuración FS en: %s", config_path);
        return NULL;
    }

    t_superblock* config = malloc(sizeof(t_superblock));
    if (config == NULL) {
        log_error(logger, "Error al asignar memoria para configuración FS");
        config_destroy(config_file);
        return NULL;
    }

    // Leer FS_SIZE
    if (config_has_property(config_file, "FS_SIZE")) {
        config->fs_size = config_get_int_value(config_file, "FS_SIZE");
        log_debug(logger, "FS_SIZE configurado: %d", config->fs_size);
    } else {
        log_error(logger, "No se encontró FS_SIZE en el archivo de configuración FS");
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    // Leer BLOCK_SIZE
    if (config_has_property(config_file, "BLOCK_SIZE")) {
        config->block_size = config_get_int_value(config_file, "BLOCK_SIZE");
        log_debug(logger, "BLOCK_SIZE configurado: %d", config->block_size);
    } else {
        log_error(logger, "No se encontró BLOCK_SIZE en el archivo de configuración FS");
        free(config);
        config_destroy(config_file);
        return NULL;
    }

    config_destroy(config_file);
    superblock=config;
    return config;
}


void destruir_config_storage(t_storage_config* config) {
    if (config != NULL) {
        if (config->puerto_escucha != NULL) {
            free(config->puerto_escucha);
        }
        if (config->punto_montaje != NULL) {
            free(config->punto_montaje);
        }
        if (config->log_level != NULL) {
            free(config->log_level);
        }
        free(config);
    }
}



char* get_puerto_escucha()
{
    return config->puerto_escucha;
}

bool get_fresh_start() {
    return config->fresh_start;
}

char* get_punto_montaje() {
    return config->punto_montaje;
}

int get_retardo_operacion() {
    return config->retardo_operacion;
}

int get_retardo_acceso_bloque() {
    return config->retardo_acceso_bloque;
}

char* get_log_level() {
    return config->log_level;
}
