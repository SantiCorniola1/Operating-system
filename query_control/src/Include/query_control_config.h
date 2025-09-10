#ifndef QUERY_CONTROL_CONFIG_H_
#define QUERY_CONTROL_CONFIG_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <commons/config.h>
#include <commons/log.h>

typedef struct {
    char* ip_master;
    char* puerto_master;
    char* log_level;
} t_query_control_config;

/**
 * @brief Lee la configuración del query_control desde el archivo de configuración
 * @param config_path Ruta al archivo de configuración
 * @param logger Logger para registrar eventos
 * @return Estructura t_query_control_config con la configuración cargada
 */
t_query_control_config* leer_config_query_control(char* config_path, t_log* logger);

/**
 * @brief Libera la memoria de la estructura de configuración
 * @param config Estructura de configuración a liberar
 */
void destruir_config_query_control(t_query_control_config* config);

#endif
