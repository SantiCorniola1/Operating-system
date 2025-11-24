#ifndef STORAGE_INIT_H_
#define STORAGE_INIT_H_

#include <stdbool.h>
#include <commons/log.h>

// Estructura del superbloque
typedef struct
{
    int fs_size;
    int block_size;
} t_superblock;

/**
 * @brief Crea la estructura base de directorios del filesystem
 * @param punto_montaje Directorio raíz del filesystem
 * @param logger Logger para registrar eventos
 * @return true si la creación fue exitosa, false en caso contrario
 */
bool crear_estructura_directorios(char *punto_montaje, t_log *logger);

/**
 * @brief Crea el archivo superblock.config con los valores por defecto
 * @param punto_montaje Directorio raíz del filesystem
 * @param logger Logger para registrar eventos
 * @return true si la creación fue exitosa, false en caso contrario
 */
bool crear_superblock(char *punto_montaje, t_log *logger);

/**
 * @brief Crea el archivo bitmap.bin inicializado
 * @param punto_montaje Directorio raíz del filesystem
 * @param fs_size Tamaño del filesystem en bytes
 * @param block_size Tamaño del bloque en bytes
 * @param logger Logger para registrar eventos
 * @return true si la creación fue exitosa, false en caso contrario
 */
bool crear_bitmap(char *punto_montaje, int fs_size, int block_size, t_log *logger);

/**
 * @brief Crea el archivo blocks_hash_index.config
 * @param punto_montaje Directorio raíz del filesystem
 * @param logger Logger para registrar eventos
 * @return true si la creación fue exitosa, false en caso contrario
 */
bool crear_blocks_hash_index(char *punto_montaje, t_log *logger);

/**
 * @brief Crea los bloques físicos del filesystem
 * @param punto_montaje Directorio raíz del filesystem
 * @param fs_size Tamaño del filesystem en bytes
 * @param block_size Tamaño del bloque en bytes
 * @param logger Logger para registrar eventos
 * @return true si la creación fue exitosa, false en caso contrario
 */
bool crear_bloques_fisicos(char *punto_montaje, int fs_size, int block_size, t_log *logger);

/**
 * @brief Crea el archivo inicial initial_file con tag BASE
 * @param punto_montaje Directorio raíz del filesystem
 * @param block_size Tamaño del bloque en bytes
 * @param logger Logger para registrar eventos
 * @return true si la creación fue exitosa, false en caso contrario
 */
bool crear_archivo_inicial(char *punto_montaje, int block_size, t_log *logger);

/**
 * @brief Limpia el filesystem existente si existe
 * @param punto_montaje Directorio raíz del filesystem
 * @param logger Logger para registrar eventos
 * @return true si la limpieza fue exitosa, false en caso contrario
 */
bool limpiar_filesystem(char *punto_montaje, t_log *logger);

/**
 * @brief Lee la configuración del superbloque
 * @param punto_montaje Directorio raíz del filesystem
 * @param logger Logger para registrar eventos
 * @return true si se cargó exitosamente, false en caso de error
 */
bool leer_superblock(char *punto_montaje, t_log *logger);

/**
 * @brief Libera la memoria de la estructura superblock
 * @param superblock Estructura superblock a liberar
 */
void destruir_superblock(t_superblock *superblock);

/**
 * @brief Crea un sub directorio file con valores iniciales
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del file a crear
 * @param tag_file Nombre del tag a crear
 * @param logger Logger para registrar eventos
 * @return true si la creación fue exitosa, false en caso contrario
 */
bool crear_sub_file(char *punto_montaje, char *nombre_file, char *tag_file, t_log *logger);

#endif /* STORAGE_INIT_H_ */

