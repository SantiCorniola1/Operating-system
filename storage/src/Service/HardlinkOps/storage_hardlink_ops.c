#include "../../Include/storage_hardlink_ops.h"
#include "../../Include/storage_init.h"
#include "../../Include/storage_path_utils.h"
#include <commons/log.h>
#include <commons/string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdint.h>


#define LOGICAL_BLOCKS_DIR "logical_blocks"

// Declaración externa del superblock
extern t_superblock *superblock;

bool crear_hard_link_bloque(char *punto_montaje, char *nombre_file,
                            char *nombre_tag, int bloque_logico,
                            int bloque_fisico, t_log *logger, uint32_t query_id) {
  char *file_tag_path =
      generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
  char *logical_blocks_path =
      string_from_format("%s/%s", file_tag_path, LOGICAL_BLOCKS_DIR);
  char *logical_block_path =
      string_from_format("%s/%06d.dat", logical_blocks_path, bloque_logico);
  char *physical_block_path =
      generar_path_bloque_fisico(punto_montaje, bloque_fisico);

  // Crear hard link
  if (link(physical_block_path, logical_block_path) != 0) {
    log_error(logger, "Error al crear hard link: %s -> %s", physical_block_path,
              logical_block_path);
    free(file_tag_path);
    free(logical_blocks_path);
    free(logical_block_path);
    free(physical_block_path);
    return false;
  }

  free(file_tag_path);
  free(logical_blocks_path);
  free(logical_block_path);
  free(physical_block_path);

  log_info(logger,
        "##%d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico %d",
         query_id, nombre_file, nombre_tag, bloque_logico, bloque_fisico);
  return true;
}

int eliminar_hard_link_bloque(char *punto_montaje, char *nombre_file,
                              char *nombre_tag, int bloque_logico,
                              t_log *logger) {
  // Primero obtener el bloque físico al que apunta
  int bloque_fisico = obtener_bloque_fisico_de_logico(
      punto_montaje, nombre_file, nombre_tag, bloque_logico, logger);

  char *file_tag_path =
      generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
  char *logical_blocks_path =
      string_from_format("%s/%s", file_tag_path, LOGICAL_BLOCKS_DIR);
  char *logical_block_path =
      string_from_format("%s/%06d.dat", logical_blocks_path, bloque_logico);

  if (unlink(logical_block_path) != 0) {
    log_error(logger, "Error al eliminar hard link: %s", logical_block_path);
    free(file_tag_path);
    free(logical_blocks_path);
    free(logical_block_path);
    return -1;
  }

  free(file_tag_path);
  free(logical_blocks_path);
  free(logical_block_path);

  log_debug(logger,
            "Hard link eliminado: bloque lógico %d (era bloque físico %d)",
            bloque_logico, bloque_fisico);
  return bloque_fisico;
}

int obtener_bloque_fisico_de_logico(char *punto_montaje, char *nombre_file,
                                    char *nombre_tag, int bloque_logico,
                                    t_log *logger) {
  char *file_tag_path =
      generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
  char *logical_blocks_path =
      string_from_format("%s/%s", file_tag_path, LOGICAL_BLOCKS_DIR);
  char *logical_block_path =
      string_from_format("%s/%06d.dat", logical_blocks_path, bloque_logico);

  struct stat stat_buf;
  if (stat(logical_block_path, &stat_buf) != 0) {
    log_error(logger, "Error al obtener stat del bloque lógico %d",
              bloque_logico);
    free(file_tag_path);
    free(logical_blocks_path);
    free(logical_block_path);
    return -1;
  }

  // Buscar cuál bloque físico tiene el mismo inode
  if (superblock == NULL) {
    log_error(logger, "Superblock no cargado para obtener bloque físico");
    free(file_tag_path);
    free(logical_blocks_path);
    free(logical_block_path);
    return -1;
  }

  int fs_size = superblock->fs_size;
  int block_size = superblock->block_size;
  int total_blocks = fs_size / block_size;

  for (int i = 0; i < total_blocks; i++) {
    char *physical_block_path = generar_path_bloque_fisico(punto_montaje, i);
    struct stat physical_stat;

    if (stat(physical_block_path, &physical_stat) == 0) {
      if (stat_buf.st_ino == physical_stat.st_ino) {
        free(physical_block_path);
        free(file_tag_path);
        free(logical_blocks_path);
        free(logical_block_path);
        return i;
      }
    }

    free(physical_block_path);
  }

  free(file_tag_path);
  free(logical_blocks_path);
  free(logical_block_path);

  log_error(logger, "No se encontró bloque físico para el bloque lógico %d",
            bloque_logico);
  return -1;
}
