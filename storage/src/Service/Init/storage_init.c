#include "../../Include/storage_init.h"
#include "../../Include/storage_path_utils.h"
#include "../../Include/storage_bitmap.h"
#include "../../Include/storage_hash.h"
#include <commons/config.h>
#include <commons/string.h>
#include <commons/bitarray.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <sys/mman.h>
#include <unistd.h>

#define PHYSICAL_BLOCKS_DIR "physical_blocks"
#define FILES_DIR "files"
#define INITIAL_FILE_NAME "initial_file"
#define INITIAL_TAG_NAME "BASE"
#define METADATA_FILE "metadata.config"
#define LOGICAL_BLOCKS_DIR "logical_blocks"
#define SUPERBLOCK_FILE "superblock.config"
#define BITMAP_FILE "bitmap.bin"
#define BLOCKS_HASH_INDEX_FILE "blocks_hash_index.config"

// Variable global del superblock
t_superblock *superblock = NULL;

bool crear_estructura_directorios(char *punto_montaje, t_log *logger)
{
    log_info(logger, "Creando estructura de directorios en: %s", punto_montaje);

    // Crear directorio raíz si no existe
    if (mkdir(punto_montaje, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio raíz: %s", punto_montaje);
            return false;
        }
    }

    // Crear directorio physical_blocks
    char *physical_blocks_path = string_from_format("%s/%s", punto_montaje, PHYSICAL_BLOCKS_DIR);
    if (mkdir(physical_blocks_path, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio physical_blocks: %s", physical_blocks_path);
            free(physical_blocks_path);
            return false;
        }
    }
    free(physical_blocks_path);

    // Crear directorio files
    char *files_path = string_from_format("%s/%s", punto_montaje, FILES_DIR);
    if (mkdir(files_path, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio files: %s", files_path);
            free(files_path);
            return false;
        }
    }
    free(files_path);

    log_info(logger, "Estructura de directorios creada exitosamente");
    return true;
}

bool crear_superblock(char *punto_montaje, t_log *logger)
{
    char *superblock_path = string_from_format("%s/%s", punto_montaje, SUPERBLOCK_FILE);

    // verificar si ya existe
    FILE *fileSuperBlock = fopen(superblock_path, "r");
    if (fileSuperBlock != NULL)
    {
        log_info(logger, "Superblock encontrado en %s, se utilizará el existente.", superblock_path);
        fclose(fileSuperBlock);
        free(superblock_path);
        return true;
    }

    log_info(logger, "Superblock no encontrado en %s, creando uno nuevo por defecto.", superblock_path);

    // no existe entonces se crea
    fileSuperBlock = fopen(superblock_path, "w");
    if (fileSuperBlock == NULL)
    {
        log_error(logger, "Error al crear superblock: %s", superblock_path);
        free(superblock_path);
        return false;
    }

    // Escribir configuración inicial del superbloque
    fprintf(fileSuperBlock, "FS_SIZE=16384\n");   // 16KB por defecto
    fprintf(fileSuperBlock, "BLOCK_SIZE=1024\n"); // 1KB por bloque por defecto

    fclose(fileSuperBlock);
    free(superblock_path);

    log_info(logger, "Superblock creado: %s", superblock_path);
    return true;
}

bool crear_bitmap(char *punto_montaje, int fs_size, int block_size, t_log *logger)
{
    char *bitmap_path = string_from_format("%s/%s", punto_montaje, BITMAP_FILE);
    int total_blocks = fs_size / block_size;

    // Calcular tamaño necesario del bitmap (1 bit por bloque)
    int bitmap_size = (total_blocks + 7) / 8; // Redondear hacia arriba

    FILE *file = fopen(bitmap_path, "wb+");
    if (file == NULL)
    {
        log_error(logger, "Error al crear bitmap: %s", bitmap_path);
        free(bitmap_path);
        return false;
    }

    int fildes = fileno(file);
    if (ftruncate(fildes, bitmap_size) == -1)
    {
        log_error(logger, "Error al truncar bitmap");
        fclose(file);
        free(bitmap_path);
        return false;
    }

    // se mapea en memoria
    void *mapeo = mmap(0, bitmap_size, PROT_WRITE | PROT_READ, MAP_SHARED, fildes, 0);
    if (mapeo == MAP_FAILED)
    {
        log_error(logger, "Error al mapear bitmap: %s", strerror(errno));
        fclose(file);
        free(bitmap_path);
        return false;
    }

    // creo la estructura para los bloques de memoria
    t_bitarray *manejador = bitarray_create_with_mode(mapeo, bitmap_size, LSB_FIRST);

    // inicializar bitmap con todos los bloques libres (en 0)
    for (int i = 0; i < total_blocks; i++)
    {
        bitarray_clean_bit(manejador, i);
    }

    // sincroniza los datos
    msync(mapeo, bitmap_size, MS_SYNC);

    bitarray_destroy(manejador);
    munmap(mapeo, bitmap_size);
    fclose(file);
    free(bitmap_path);

    log_info(logger, "Bitmap creado: %d bloques, %d bytes", total_blocks, bitmap_size);
    return true;
}

bool crear_blocks_hash_index(char *punto_montaje, t_log *logger)
{
    char *hash_index_path = string_from_format("%s/%s", punto_montaje, BLOCKS_HASH_INDEX_FILE);

    FILE *file = fopen(hash_index_path, "w");
    if (file == NULL)
    {
        log_error(logger, "Error al crear índice de hashes: %s", hash_index_path);
        free(hash_index_path);
        return false;
    }

    // Archivo vacío inicialmente
    fclose(file);
    free(hash_index_path);

    log_info(logger, "Índice de hashes creado: %s", hash_index_path);
    return true;
}

bool crear_bloques_fisicos(char *punto_montaje, int fs_size, int block_size, t_log *logger)
{
    int total_blocks = fs_size / block_size;

    log_info(logger, "Creando %d bloques físicos de %d bytes cada uno", total_blocks, block_size);

    for (int i = 0; i < total_blocks; i++)
    {
        char *bloque_path = generar_path_bloque_fisico(punto_montaje, i);

        FILE *file = fopen(bloque_path, "wb");
        if (file == NULL)
        {
            log_error(logger, "Error al crear bloque físico %d: %s", i, bloque_path);
            free(bloque_path);
            return false;
        }

        // Crear bloque vacío
        char *bloque_vacio = calloc(block_size, 1);
        if (bloque_vacio == NULL)
        {
            log_error(logger, "Error al asignar memoria para bloque %d", i);
            fclose(file);
            free(bloque_path);
            return false;
        }

        if (fwrite(bloque_vacio, 1, block_size, file) != (size_t)block_size)
        {
            log_error(logger, "Error al escribir bloque físico %d", i);
            fclose(file);
            free(bloque_vacio);
            free(bloque_path);
            return false;
        }

        fclose(file);
        free(bloque_vacio);
        free(bloque_path);
    }

    log_info(logger, "Bloques físicos creados exitosamente");
    return true;
}

bool crear_archivo_inicial(char *punto_montaje, int block_size, t_log *logger)
{
    // Crear directorio para el archivo inicial
    char *initial_file_path = string_from_format("%s/%s/%s", punto_montaje, FILES_DIR, INITIAL_FILE_NAME);
    if (mkdir(initial_file_path, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio del archivo inicial: %s", initial_file_path);
            free(initial_file_path);
            return false;
        }
    }

    // Crear directorio para el tag BASE
    char *initial_tag_path = string_from_format("%s/%s", initial_file_path, INITIAL_TAG_NAME);
    if (mkdir(initial_tag_path, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio del tag inicial: %s", initial_tag_path);
            free(initial_file_path);
            free(initial_tag_path);
            return false;
        }
    }

    // Crear directorio logical_blocks dentro del tag
    char *logical_blocks_path = string_from_format("%s/%s", initial_tag_path, LOGICAL_BLOCKS_DIR);
    if (mkdir(logical_blocks_path, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio logical_blocks: %s", logical_blocks_path);
            free(initial_file_path);
            free(initial_tag_path);
            free(logical_blocks_path);
            return false;
        }
    }

    // Crear archivo de metadata
    char *metadata_path = string_from_format("%s/%s", initial_tag_path, METADATA_FILE);
    FILE *file = fopen(metadata_path, "w");
    if (file == NULL)
    {
        log_error(logger, "Error al crear metadata inicial: %s", metadata_path);
        free(initial_file_path);
        free(initial_tag_path);
        free(logical_blocks_path);
        free(metadata_path);
        return false;
    }

    // Escribir metadata inicial con un bloque
    fprintf(file, "TAMAÑO=%d\n", block_size);
    fprintf(file, "BLOCKS=[0]\n");
    fprintf(file, "ESTADO=COMMITED\n");

    fclose(file);

    // Crear primer bloque lógico como hard link al bloque físico 0
    char *logical_block_path = string_from_format("%s/000000.dat", logical_blocks_path);
    char *physical_block_path = generar_path_bloque_fisico(punto_montaje, 0);

    // Escribir contenido inicial al bloque físico 0
    FILE *physical_file = fopen(physical_block_path, "wb");
    if (physical_file == NULL)
    {
        log_error(logger, "Error al abrir bloque físico 0: %s", physical_block_path);
        free(initial_file_path);
        free(initial_tag_path);
        free(logical_blocks_path);
        free(metadata_path);
        free(logical_block_path);
        free(physical_block_path);
        return false;
    }

    char *block_content = calloc(block_size, 1);
    memset(block_content, '0', block_size);
    fwrite(block_content, 1, block_size, physical_file);
    fclose(physical_file);

    uint32_t query_id_inicial = 0;
    if (!marcar_bloque_ocupado(punto_montaje, 0, superblock->fs_size, block_size, logger, query_id_inicial))
    {
        log_error(logger, "Error al marcar bloque 0 como ocupado en el bitmap");
    }

    // Crear hard link
    if (link(physical_block_path, logical_block_path) != 0)
    {
        log_error(logger, "Error al crear hard link: %s -> %s", physical_block_path, logical_block_path);
        free(block_content);
        free(initial_file_path);
        free(initial_tag_path);
        free(logical_blocks_path);
        free(metadata_path);
        free(logical_block_path);
        free(physical_block_path);
        return false;
    }

    // Agregar hash al índice
    char *hash = calcular_hash_bloque(block_content, block_size, logger);
    if (hash != NULL)
    {
        agregar_hash_al_indice(punto_montaje, hash, 0, logger);
        free(hash);
    }

    free(block_content);
    free(initial_file_path);
    free(initial_tag_path);
    free(logical_blocks_path);
    free(metadata_path);
    free(logical_block_path);
    free(physical_block_path);

    log_info(logger, "Archivo inicial creado: %s:%s", INITIAL_FILE_NAME, INITIAL_TAG_NAME);
    return true;
}

bool limpiar_filesystem(char *punto_montaje, t_log *logger)
{
    log_warning(logger, "Limpiando filesystem existente en: %s", punto_montaje);

    // Verificar si el directorio existe
    struct stat st = {0};
    if (stat(punto_montaje, &st) == -1)
    {
        return true; // No hay nada que limpiar
    }

    // Eliminar archivos específicos y directorios
    char *bitmap_path = string_from_format("%s/%s", punto_montaje, BITMAP_FILE);
    char *rm_bitmap = string_from_format("rm -f %s", bitmap_path);
    system(rm_bitmap);
    free(rm_bitmap);
    free(bitmap_path);

    char *hash_index_path = string_from_format("%s/%s", punto_montaje, BLOCKS_HASH_INDEX_FILE);
    char *rm_hash = string_from_format("rm -f %s", hash_index_path);
    system(rm_hash);
    free(rm_hash);
    free(hash_index_path);

    char *physical_blocks_path = string_from_format("%s/%s", punto_montaje, PHYSICAL_BLOCKS_DIR);
    char *rm_physical = string_from_format("rm -rf %s", physical_blocks_path);
    system(rm_physical);
    free(rm_physical);
    free(physical_blocks_path);

    char *files_path = string_from_format("%s/%s", punto_montaje, FILES_DIR);
    char *rm_files = string_from_format("rm -rf %s", files_path);
    system(rm_files);
    free(rm_files);
    free(files_path);

    log_info(logger, "Filesystem limpiado exitosamente (se conservó superblock.config si existía);");
    return true;
}

bool leer_superblock(char *punto_montaje, t_log *logger)
{
    char *superblock_path = string_from_format("%s/%s", punto_montaje, SUPERBLOCK_FILE);

    t_config *config = config_create(superblock_path);
    if (config == NULL)
    {
        log_error(logger, "Error al leer superblock: %s", superblock_path);
        free(superblock_path);
        return false;
    }

    superblock = malloc(sizeof(t_superblock));
    if (superblock == NULL)
    {
        log_error(logger, "Error al asignar memoria para superblock");
        config_destroy(config);
        free(superblock_path);
        return false;
    }

    superblock->fs_size = config_get_int_value(config, "FS_SIZE");
    superblock->block_size = config_get_int_value(config, "BLOCK_SIZE");

    config_destroy(config);
    free(superblock_path);

    log_debug(logger, "Superblock leído - FS_SIZE: %d, BLOCK_SIZE: %d", superblock->fs_size, superblock->block_size);

    return true;
}

void destruir_superblock(t_superblock *sb)
{
    if (sb != NULL)
    {
        free(sb);
    }

    if (superblock == sb)
    {
        superblock = NULL;
    }
}

bool crear_sub_file(char *punto_montaje, char *nombre_file, char *tag_file, t_log *logger)
{
    // crea directorio, retorna false si ya existe
    char *sub_file = string_from_format("%s/%s/%s", punto_montaje, FILES_DIR, nombre_file);
    if (mkdir(sub_file, 0755) == -1)
    {
        if (errno == EEXIST)
        {
            log_error(logger, "El File %s ya existe", sub_file);
        }
        else
        {
            log_error(logger, "Error al crear directorio del File %s: %s", sub_file, strerror(errno));
        }
        free(sub_file);
        return false;
    }

    // crea directorio del tag
    char *tag_path = string_from_format("%s/%s", sub_file, tag_file);
    if (mkdir(tag_path, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio del tag: %s", tag_path);
            free(sub_file);
            free(tag_path);
            return false;
        }
    }

    // crea directorio logical_blocks
    char *logical_blocks_path = string_from_format("%s/%s", tag_path, LOGICAL_BLOCKS_DIR);
    if (mkdir(logical_blocks_path, 0755) == -1)
    {
        log_error(logger, "Error al crear el directorio logical_blocks del tag: %s", tag_path);
        free(sub_file);
        free(tag_path);
        free(logical_blocks_path);
        return false;
    }

    // crea archivo metadata
    char *metadata_path = string_from_format("%s/%s", tag_path, METADATA_FILE);
    FILE *metadata_file = fopen(metadata_path, "w");
    if (metadata_file == NULL)
    {
        log_error(logger, "Error al crear el archivo Metadata del tag: %s", tag_path);
        free(sub_file);
        free(tag_path);
        free(logical_blocks_path);
        free(metadata_path);
        return false;
    }

    fprintf(metadata_file, "TAMAÑO=%d\n", 0);
    fprintf(metadata_file, "BLOCKS=[]\n");
    fprintf(metadata_file, "ESTADO=WORK_IN_PROGRESS\n");

    fclose(metadata_file);
    free(sub_file);
    free(tag_path);
    free(logical_blocks_path);
    free(metadata_path);

    return true;
}

