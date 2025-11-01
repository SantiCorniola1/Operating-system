#ifndef WORKER_CONFIG_H_
#define WORKER_CONFIG_H_

#include "Include/worker_main.h"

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
int init_config_worker(char* config_path, t_log* logger);

/**
 * @brief Libera la memoria de la estructura de configuración
 * @param config Estructura de configuración a liberar
 */
void destruir_config_worker();
char* config_ip_master();
char* config_puerto_master();
char* config_ip_storage();
char* config_puerto_storage();
int config_tam_memoria();
int config_retardo_memoria();
char* config_algoritmo_reemplazo();
char* config_path_queries();
char* config_log_level();
uint32_t config_tam_bloque();
void set_config_tam_bloque(uint32_t nuevo_tam_bloque);

#endif
