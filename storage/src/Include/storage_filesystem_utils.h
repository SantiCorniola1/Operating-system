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
#include "storage_metadata.h"
#include "storage_blocks.h"
#include "storage_deduplication.h"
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

// Estructura del superbloque
typedef struct
{
    int fs_size;
    int block_size;
} t_superblock;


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

// Maneja la llegada de info de los workers
typedef struct  
{
    char *file;
    char *tag; 
} file_info;


extern t_superblock *superblock;

/**
 * @brief Verifica cuántas referencias tiene un bloque físico
 * @param punto_montaje Directorio raíz del filesystem
 * @param bloque_fisico Número del bloque físico
 * @param logger Logger para registrar eventos
 * @return Cantidad de referencias al bloque, -1 en caso de error
 */
int contar_referencias_bloque(char *punto_montaje, int bloque_fisico, t_log *logger);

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
 * @brief Genera el path completo a un bloque físico
 * @param punto_montaje Directorio raíz del filesystem
 * @param bloque_numero Número del bloque
 * @return Path completo al bloque físico, debe ser liberado por el llamador
 */
char *generar_path_bloque_fisico(char *punto_montaje, int bloque_numero);

/**
 * @brief Genera el path completo a un directorio de File:Tag
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @return Path completo al directorio del tag, debe ser liberado por el llamador
 */
char *generar_path_file_tag(char *punto_montaje, char *nombre_file, char *nombre_tag);

/**
 * @brief Realiza deduplicación de un bloque durante el commit
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param bloque_logico Número del bloque lógico
 * @param block_size Tamaño del bloque en bytes
 * @param fs_size Tamaño del filesystem en bytes
 * @param logger Logger para registrar eventos
 * @return true si se realizó deduplicación exitosamente, false en caso contrario
 */
bool deduplicar_bloque(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloque_logico, int block_size, int fs_size, t_log *logger, uint32_t query_id);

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
bool crear_hard_link_bloque(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloque_logico, int bloque_fisico, t_log *logger);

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
 * @return Estructura t_superblock con la configuración leída, NULL en caso de error
 */
bool leer_superblock(char *punto_montaje, t_log *logger);

/**
 * @brief Libera la memoria de la estructura superblock
 * @param superblock Estructura superblock a liberar
 */
void destruir_superblock(t_superblock *superblock);

/**
 * @brief Crea un sub directorio file con valores iniciales
 * @param nombre_file Nombre del file a crear
 * @param nombre_tag Nombre del tag a crear
 * @param logger Logger para registrar eventos
 * @return true si la creación fue exitosa, false en caso contrario
 */
 bool crear_sub_file(char *punto_montaje, char *nombre_file, char *tag_file, t_log *logger);

 /**
 * @brief Retorna la cantidad de bloques asignados a un File:Tag leyendo su metadata.
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @param logger Logger para registrar eventos
 * @return Cantidad de bloques asignados, -1 en caso de error
 */
int retornar_cant_bloques_file(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger);


/**
 * @brief Cuenta la cantidad de bloques asignados en el array de strings BLOCKS
 * @param bloques_asignados_str Array de strings finalizado en NULL
 * @return Cantidad de elementos del array
 */
int contar_bloques_asignados(char **bloques_asignados_str);

/**
 * @brief Agrega bloques lógicos apuntando al bloque físico 0
 */
bool agregar_bloques_file(char *nombre_file, char *nombre_tag, int bloques_actual, int cantidad_agregar, t_log *logger, uint32_t query_id);

/**
 * @brief Elimina bloques lógicos desde el final y actualiza TAMANIO en bytes
 */
bool eliminar_bloques_file(char *nombre_file, char *nombre_tag, int bloques_actual, int cantidad_quitar, t_log *logger, uint32_t query_id);


/**
 * @brief Genera el path completo al archivo metadata de un File:Tag
 */
char *generar_path_file_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag);

/**
 * @brief Remueve el último bloque lógico de la lista BLOCKS en metadata
 */
bool remover_ultimo_bloque_de_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger);

/**
 * @brief Agrega un bloque físico al campo BLOCKS de la metadata
 */
void agregar_bloque_a_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloque);

/**
 * @brief Construye un nuevo string BLOCKS agregando un bloque al final
 */
char* agregar_bloque_a_lista(const char* blocks_str, int nuevo_bloque);

/**
 * @brief Actualiza el campo TAMANIO en metadata
 */
bool actualizar_tamanio_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, int nuevo_tamanio_bytes, t_log *logger);

#endif
