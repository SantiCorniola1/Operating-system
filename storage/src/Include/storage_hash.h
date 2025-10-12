#ifndef STORAGE_HASH_H_
#define STORAGE_HASH_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/crypto.h>
#include "storage_concurrency.h"
#include "storage_filesystem_utils.h"

/**
 * @brief Calcula el hash MD5 del contenido de un bloque
 * @param content Contenido del bloque
 * @param size Tamaño del contenido
 * @param logger Logger para registrar eventos
 * @return String con el hash MD5 calculado, debe ser liberado por el llamador
 */
char *calcular_hash_bloque(char *content, int size, t_log *logger);

/**
 * @brief Busca un bloque físico que coincida con el hash dado
 * @param punto_montaje Directorio raíz del filesystem
 * @param hash Hash a buscar
 * @param logger Logger para registrar eventos
 * @return Número del bloque físico si se encuentra, -1 si no existe
 */
int buscar_bloque_por_hash(char *punto_montaje, char *hash, t_log *logger);

/**
 * @brief Agrega un hash al índice asociándolo con un bloque físico
 * @param punto_montaje Directorio raíz del filesystem
 * @param hash Hash a agregar
 * @param bloque_fisico Número del bloque físico
 * @param logger Logger para registrar eventos
 * @return true si se agregó exitosamente, false en caso contrario
 */
bool agregar_hash_al_indice(char *punto_montaje, char *hash, int bloque_fisico, t_log *logger);

/**
 * @brief Elimina un hash del índice
 * @param punto_montaje Directorio raíz del filesystem
 * @param hash Hash a eliminar
 * @param logger Logger para registrar eventos
 * @return true si se eliminó exitosamente, false en caso contrario
 */
bool eliminar_hash_del_indice(char *punto_montaje, char *hash, t_log *logger);

#endif
