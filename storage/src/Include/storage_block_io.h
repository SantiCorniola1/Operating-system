#ifndef STORAGE_BLOCK_IO_H_
#define STORAGE_BLOCK_IO_H_

#include <stdlib.h>
#include <stdbool.h>
#include <commons/log.h>

/**
 * @brief Escribe contenido a un bloque físico
 * @param punto_montaje Directorio raíz del filesystem
 * @param block_number Número del bloque físico
 * @param data Datos a escribir
 * @param size Tamaño de los datos
 * @param logger Logger para registrar eventos
 * @return true si se escribió exitosamente, false en caso contrario
 */
bool escribir_bloque_fisico(char *punto_montaje, int block_number, const void *data, size_t size, t_log *logger);

/**
 * @brief Lee el contenido de un bloque físico
 * @param punto_montaje Directorio raíz del filesystem
 * @param block_number Número del bloque físico
 * @param size Tamaño a leer
 * @param logger Logger para registrar eventos
 * @return Buffer con el contenido leído (debe ser liberado por el llamador), NULL en caso de error
 */
void *leer_bloque_fisico(char *punto_montaje, int block_number, size_t size, t_log *logger);

#endif /* STORAGE_BLOCK_IO_H_ */

