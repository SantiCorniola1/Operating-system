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

typedef struct {
    int intruction;
    char* param1;
    char* param2;
    char* param3;
    char* param4;
} t_instruction;

typedef enum
{
    READ= 1,
    WRITE= 2,
    CREATE= 3,
    DELETE= 4,
    TRUNCATE= 5,
    TAG= 6,
    COMMIT= 7,
    FLUSH= 8,
    END= 9

} inst_codes_t;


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
void config_ip_master(char* ip_master);
void config_puerto_master(char* puerto_master);
void config_ip_storage(char* ip_storage);
void config_puerto_storage(char* puerto_storage);
int config_tam_memoria();
int config_retardo_memoria();
void config_algoritmo_reemplazo(char* algoritmo_reemplazo);
void config_path_queries(char* path_queries);
void config_log_level(char* log_level);

#endif
