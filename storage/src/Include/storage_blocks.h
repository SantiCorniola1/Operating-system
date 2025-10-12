#ifndef STORAGE_BLOCKS_H
#define STORAGE_BLOCKS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/string.h>
#include <commons/log.h>
#include "storage_concurrency.h"

// Constants for blocks
#define BLOCKS_DATA_FILE "blocks.dat"

// Function declarations for block management
bool escribir_bloque_fisico(char *punto_montaje, int numero_bloque, void *contenido, size_t block_size, t_log *logger);
char *leer_bloque_fisico(char *punto_montaje, int numero_bloque, size_t block_size, t_log *logger);
bool crear_bloque_fisico(char *punto_montaje, int numero_bloque, size_t block_size, t_log *logger);
bool eliminar_bloque_fisico(char *punto_montaje, int numero_bloque, size_t block_size, t_log *logger);

// Logical block operations
bool escribir_bloque_logico(char *punto_montaje, int numero_bloque_logico, int numero_bloque_fisico, t_log *logger);
int leer_bloque_logico(char *punto_montaje, int numero_bloque_logico, t_log *logger);

#endif // STORAGE_BLOCKS_H
