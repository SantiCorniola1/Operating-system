#ifndef STORAGE_FILESYSTEM_UTILS_H_
#define STORAGE_FILESYSTEM_UTILS_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/bitarray.h>
#include <commons/string.h>
#include <commons/crypto.h>
#include <pthread.h>
#include "storage_config.h"

// Include modular headers
#include "storage_concurrency.h"
#include "storage_hash.h"
#include "storage_bitmap.h"
#include "storage_metadata_ops.h"
#include "storage_blocks.h"
#include "storage_deduplication.h"
#include "storage_init.h"
#include "storage_path_utils.h"
#include "storage_hardlink_ops.h"
#include "storage_block_io.h"
#include "storage_delays.h"
#include "sys/mman.h"

// Constantes del filesystem
#define SUPERBLOCK_FILE "superblock.config"
#define BITMAP_FILE "bitmap.bin"
#define BLOCKS_HASH_INDEX_FILE "blocks_hash_index.config"
#define PHYSICAL_BLOCKS_DIR "physical_blocks"
#define FILES_DIR "files"
#define INITIAL_FILE_NAME "initial_file"
#define INITIAL_TAG_NAME "BASE"
#define METADATA_FILE "metadata.config"
#define LOGICAL_BLOCKS_DIR "logical_blocks"

// Re-exportar tipos de los módulos especializados
typedef t_superblock t_superblock;
typedef t_file_metadata t_file_metadata;
typedef t_file_state t_file_state;

// Maneja la llegada de info de los workers
typedef struct
{
    char *file;
    char *tag;
} file_info;

// Variable global del superblock (definida en storage_init.c)
extern t_superblock *superblock;

// Este header ahora actúa como un punto de entrada que re-exporta
// todas las funciones de los módulos especializados.
// Las funciones están implementadas en:
// - storage_init.c
// - storage_metadata_ops.c
// - storage_hardlink_ops.c
// - storage_path_utils.c
// - storage_block_io.c

#endif /* STORAGE_FILESYSTEM_UTILS_H_ */
