#ifndef STORAGE_HARDLINK_OPS_H_
#define STORAGE_HARDLINK_OPS_H_

#include <stdbool.h>
#include <commons/log.h>
#include <stdint.h>


/**
 * @brief Crea un hard link de un bloque lógico a un bloque físico
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param bloque_logico Número del bloque lógico
 * @param bloque_fisico Número del bloque físico
 * @param logger Logger para registrar eventos
 * @return true si se creó el hard link exitosamente, false en caso contrario
 */
bool crear_hard_link_bloque(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloque_logico, int bloque_fisico, t_log *logger, uint32_t query_id );

/**
 * @brief Elimina un hard link de un bloque lógico
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param bloque_logico Número del bloque lógico
 * @param logger Logger para registrar eventos
 * @return Número del bloque físico que estaba vinculado, -1 en caso de error
 */
int eliminar_hard_link_bloque(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloque_logico, t_log *logger);

/**
 * @brief Obtiene el número del bloque físico asociado a un bloque lógico
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param bloque_logico Número del bloque lógico
 * @param logger Logger para registrar eventos
 * @return Número del bloque físico, -1 en caso de error
 */
int obtener_bloque_fisico_de_logico(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloque_logico, t_log *logger);

#endif /* STORAGE_HARDLINK_OPS_H_ */

