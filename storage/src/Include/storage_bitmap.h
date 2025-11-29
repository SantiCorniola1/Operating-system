#ifndef STORAGE_BITMAP_H_
#define STORAGE_BITMAP_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/bitarray.h>
#include "storage_concurrency.h"
#include "storage_filesystem_utils.h"

/**
 * @brief Busca un bloque físico libre en el bitmap
 * @param punto_montaje Directorio raíz del filesystem
 * @param fs_size Tamaño del filesystem en bytes
 * @param block_size Tamaño del bloque en bytes
 * @param logger Logger para registrar eventos
 * @param query_id ID de la consulta para logging
 * @return Número del bloque libre encontrado, -1 si no hay bloques libres
 */
int buscar_bloque_libre(char *punto_montaje, int fs_size, int block_size, t_log *logger);

/**
 * @brief Marca un bloque como ocupado en el bitmap
 * @param punto_montaje Directorio raíz del filesystem
 * @param bloque_numero Número del bloque a marcar como ocupado
 * @param fs_size Tamaño del filesystem en bytes
 * @param block_size Tamaño del bloque en bytes
 * @param logger Logger para registrar eventos
 * @param query_id ID de la consulta para logging
 * @return true si se marcó exitosamente, false en caso contrario
 */
bool marcar_bloque_ocupado(char *punto_montaje, int bloque_numero, int fs_size, int block_size, t_log *logger, uint32_t query_id);

/**
 * @brief Marca un bloque como libre en el bitmap
 * @param punto_montaje Directorio raíz del filesystem
 * @param bloque_numero Número del bloque a marcar como libre
 * @param fs_size Tamaño del filesystem en bytes
 * @param block_size Tamaño del bloque en bytes
 * @param logger Logger para registrar eventos
 * @param query_id ID de la consulta para logging
 * @return true si se marcó exitosamente, false en caso contrario
 */
bool marcar_bloque_libre(char *punto_montaje, int bloque_numero, int fs_size, int block_size, t_log *logger, uint32_t query_id);

#endif
