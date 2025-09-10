#ifndef WORKER_CONFIG_H_
#define WORKER_CONFIG_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <commons/config.h>
#include <commons/log.h>

typedef struct {
    char* ip_master;
    char* puerto_master;
    char* ip_storage;
    char* puerto_storage;
    int tam_memoria;
    int retardo_memoria;
    char* algoritmo_reemplazo;
    char* path_queries;
    char* log_level;
} t_worker_config;

/**
 * @brief Lee la configuración del worker desde el archivo de configuración
 * @param config_path Ruta al archivo de configuración
 * @param logger Logger para registrar eventos
 * @return Estructura t_worker_config con la configuración cargada
 */
t_worker_config* leer_config_worker(char* config_path, t_log* logger);

/**
 * @brief Libera la memoria de la estructura de configuración
 * @param config Estructura de configuración a liberar
 */
void destruir_config_worker(t_worker_config* config);

#endif
