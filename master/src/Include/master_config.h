#ifndef MASTER_CONFIG_H_
#define MASTER_CONFIG_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <commons/config.h>
#include <commons/log.h>


typedef struct {
    const char* puerto_escucha; 
    char* algoritmo_planificacion;
    int tiempo_aging;
    char* log_level;
} t_master_config;

/**
 * @brief Lee la configuración del master desde el archivo de configuración
 * @param config_path Ruta al archivo de configuración
 * @param logger Logger para registrar eventos
 * @return Estructura t_master_config con la configuración cargada
 */
t_master_config* leer_config_master(char* config_path, t_log* logger);

/**
 * @brief Libera la memoria de la estructura de configuración
 * @param config Estructura de configuración a liberar
 */
void destruir_config_master(t_master_config* config);

/**
 * @brief Convierte string del algoritmo a enum
 * @param algoritmo_str String del algoritmo
 * @return Enum del algoritmo correspondiente
 */

#endif
