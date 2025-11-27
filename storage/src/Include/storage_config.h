#ifndef STORAGE_CONFIG_H_
#define STORAGE_CONFIG_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <commons/config.h>
#include <commons/log.h>

typedef struct {
    char* puerto_escucha;
    bool fresh_start;
    char* punto_montaje;
    int retardo_operacion;
    int retardo_acceso_bloque;
    char* log_level;
} t_storage_config;

typedef struct {
    int fs_size;
    int block_size;
} t_superblock;

extern t_storage_config* config;

extern t_superblock* superblock; 

/**
 * @brief Lee la configuración del storage desde el archivo de configuración
 * @param config_path Ruta al archivo de configuración
 * @param logger Logger para registrar eventos
 * @return Estructura t_storage_config con la configuración cargada
 */
t_storage_config* leer_config_storage(char* config_path, t_log* logger);


/**
 * @brief Lee la configuración del storage desde el archivo de configuración del superblock
 * @param config_path Ruta al archivo de configuración
 * @param logger Logger para registrar eventos
 * @return Estructura t_storage_config con la configuración cargada
 */
t_superblock* leer_config_fs(char* config_path, t_log* logger);

/**
 * @brief Libera la memoria de la estructura de configuración
 * @param config Estructura de configuración a liberar
 */
void destruir_config_storage(t_storage_config* config);

// ------ Getters ------
char* get_puerto_escucha();
bool get_fresh_start();
char* get_punto_montaje();
int get_retardo_operacion();
int get_retardo_acceso_bloque();
char* get_log_level();

#endif
