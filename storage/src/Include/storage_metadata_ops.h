#ifndef STORAGE_METADATA_OPS_H_
#define STORAGE_METADATA_OPS_H_

#include <stdbool.h>
#include <stdint.h>
#include <commons/log.h>
#include <commons/config.h>

// Estados del archivo
typedef enum
{
    WORK_IN_PROGRESS,
    COMMITED
} t_file_state;

// Metadata de archivo/tag
typedef struct
{
    int tamanio;
    int *blocks;
    int blocks_count;
    t_file_state estado;
} t_file_metadata;

/**
 * @brief Lee la metadata de un File:Tag
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param logger Logger para registrar eventos
 * @return Estructura t_file_metadata con la metadata leída, NULL en caso de error
 */
t_file_metadata *leer_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger);

/**
 * @brief Escribe la metadata de un File:Tag
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param metadata Metadata a escribir
 * @param logger Logger para registrar eventos
 * @return true si se escribió exitosamente, false en caso contrario
 */
bool escribir_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, t_file_metadata *metadata, t_log *logger);

/**
 * @brief Libera la memoria de la estructura metadata
 * @param metadata Estructura metadata a liberar
 */
void destruir_metadata(t_file_metadata *metadata);

/**
 * @brief Actualiza el campo TAMANIO en metadata
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param nuevo_tamanio_bytes Nuevo tamaño en bytes
 * @param logger Logger para registrar eventos
 * @return true si se actualizó exitosamente, false en caso contrario
 */
bool actualizar_tamanio_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, int nuevo_tamanio_bytes, t_log *logger);

/**
 * @brief Agrega un bloque físico al campo BLOCKS de la metadata
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param bloque Número del bloque físico a agregar
 */
void agregar_bloque_a_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloque);

/**
 * @brief Remueve el último bloque lógico de la lista BLOCKS en metadata
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param logger Logger para registrar eventos
 * @return true si se removió exitosamente, false en caso contrario
 */
bool remover_ultimo_bloque_de_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger);

/**
 * @brief Retorna la cantidad de bloques asignados a un File:Tag leyendo su metadata
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param logger Logger para registrar eventos
 * @return Cantidad de bloques asignados, -1 en caso de error
 */
int retornar_cant_bloques_file(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger);

/**
 * @brief Verifica si existe un File:Tag
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param logger Logger para registrar eventos
 * @return true si existe, false en caso contrario
 */
bool existe_file_tag(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger);

/**
 * @brief Agrega bloques lógicos apuntando al bloque físico 0
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param bloques_actual Cantidad de bloques actuales
 * @param cantidad_agregar Cantidad de bloques a agregar
 * @param logger Logger para registrar eventos
 * @param query_id ID de la query para logs
 * @return true si se agregaron exitosamente, false en caso contrario
 */
bool agregar_bloques_file(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloques_actual, int cantidad_agregar, t_log *logger, uint32_t query_id);

/**
 * @brief Elimina bloques lógicos desde el final y actualiza TAMANIO en bytes
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param bloques_actual Cantidad de bloques actuales
 * @param cantidad_quitar Cantidad de bloques a quitar
 * @param logger Logger para registrar eventos
 * @param query_id ID de la query para logs
 * @return true si se eliminaron exitosamente, false en caso contrario
 */
bool eliminar_bloques_file(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloques_actual, int cantidad_quitar, t_log *logger, uint32_t query_id);

#endif /* STORAGE_METADATA_OPS_H_ */

