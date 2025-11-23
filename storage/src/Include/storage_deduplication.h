#ifndef STORAGE_DEDUPLICATION_H
#define STORAGE_DEDUPLICATION_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/string.h>
#include <commons/log.h>
#include "storage_hash.h"
#include "storage_bitmap.h"
#include "storage_blocks.h"
#include "storage_concurrency.h"

// Function declarations for deduplication logic
int procesar_bloque_con_deduplicacion(char *punto_montaje, void *contenido_bloque,
                                      size_t block_size, int fs_size, t_log *logger, uint32_t query_id);
bool liberar_bloque_con_deduplicacion(char *punto_montaje, char *hash_bloque,
                                      int fs_size, int block_size, t_log *logger, uint32_t query_id);
bool validar_integridad_hash(char *punto_montaje, int numero_bloque,
                             size_t block_size, t_log *logger);

#endif // STORAGE_DEDUPLICATION_H
