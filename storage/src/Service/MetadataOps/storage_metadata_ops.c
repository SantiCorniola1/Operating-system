#include "../../Include/storage_metadata_ops.h"
#include "../../Include/storage_path_utils.h"
#include "../../Include/storage_hardlink_ops.h"
#include "../../Include/storage_bitmap.h"
#include "../../Include/storage_config.h"
#include <commons/string.h>
#include <commons/collections/list.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define METADATA_FILE "metadata.config"

// Declaración externa del superblock
extern t_superblock *superblock;

// Funciones auxiliares internas
static char *agregar_bloque_a_lista(const char *blocks_str, int nuevo_bloque);
static int contar_bloques_asignados(char **bloques_asignados_str);

t_file_metadata *leer_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger)
{
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *metadata_path = string_from_format("%s/%s", file_tag_path, METADATA_FILE);

    t_config *config = config_create(metadata_path);
    if (config == NULL)
    {
        log_error(logger, "Error al leer metadata: %s", metadata_path);
        free(file_tag_path);
        free(metadata_path);
        return NULL;
    }

    t_file_metadata *metadata = malloc(sizeof(t_file_metadata));
    if (metadata == NULL)
    {
        log_error(logger, "Error al asignar memoria para metadata");
        config_destroy(config);
        free(file_tag_path);
        free(metadata_path);
        return NULL;
    }
    //metadata->tamanio = config_get_int_value(config, "TAMANIO");
    metadata->tamanio = atoi(config_get_string_value(config, "TAMAÑO"));

    // Leer lista de bloques
    char **blocks_str_array = config_get_array_value(config, "BLOCKS");
    if (blocks_str_array != NULL)
    {
        // Contar elementos
        int count = 0;
        while (blocks_str_array[count] != NULL)
        {
            count++;
        }

        metadata->blocks_count = count;
        metadata->blocks = malloc(sizeof(int) * count);

        for (int i = 0; i < count; i++)
        {
            metadata->blocks[i] = atoi(blocks_str_array[i]);
        }

        string_array_destroy(blocks_str_array);
    }
    else
    {
        metadata->blocks_count = 0;
        metadata->blocks = NULL;
    }

    // Leer estado
    char *estado_str = config_get_string_value(config, "ESTADO");
    if (strcmp(estado_str, "COMMITED") == 0)
    {
        metadata->estado = COMMITED;
    }
    else
    {
        metadata->estado = WORK_IN_PROGRESS;
    }

    config_destroy(config);
    free(file_tag_path);
    free(metadata_path);

    log_debug(logger, "Metadata leída - File: %s, Tag: %s, Tamaño: %d, Bloques: %d", nombre_file, nombre_tag, metadata->tamanio, metadata->blocks_count);

    return metadata;
}

bool escribir_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, t_file_metadata *metadata, t_log *logger)
{
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *metadata_path = string_from_format("%s/%s", file_tag_path, METADATA_FILE);

    FILE *file = fopen(metadata_path, "w");
    if (file == NULL)
    {
        log_error(logger, "Error al escribir metadata: %s", metadata_path);
        free(file_tag_path);
        free(metadata_path);
        return false;
    }

    fprintf(file, "TAMAÑO=%d\n", metadata->tamanio);

    // Escribir lista de bloques
    fprintf(file, "BLOCKS=[");
    for (int i = 0; i < metadata->blocks_count; i++)
    {
        fprintf(file, "%d", metadata->blocks[i]);
        if (i < metadata->blocks_count - 1)
        {
            fprintf(file, ",");
        }
    }
    fprintf(file, "]\n");

    // Escribir estado
    if (metadata->estado == COMMITED)
    {
        fprintf(file, "ESTADO=COMMITED\n");
    }
    else
    {
        fprintf(file, "ESTADO=WORK_IN_PROGRESS\n");
    }

    fclose(file);
    free(file_tag_path);
    free(metadata_path);

    log_debug(logger, "Metadata escrita - File: %s, Tag: %s", nombre_file, nombre_tag);
    return true;
}

void destruir_metadata(t_file_metadata *metadata)
{
    if (metadata != NULL)
    {
        if (metadata->blocks != NULL)
        {
            free(metadata->blocks);
        }
        free(metadata);
    }
}

bool actualizar_tamanio_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, int nuevo_tamanio_bytes, t_log *logger)
{
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *metadata_path = string_from_format("%s/%s", file_tag_path, METADATA_FILE);

    t_config *config = config_create(metadata_path);
    if (config == NULL)
    {
        log_error(logger, "No se pudo abrir metadata para actualizar tamaño");
        free(file_tag_path);
        free(metadata_path);
        return false;
    }

    char nuevo_tam_str[20];
    sprintf(nuevo_tam_str, "%d", nuevo_tamanio_bytes);

    config_set_value(config, "TAMAÑO", nuevo_tam_str);
    config_save(config);

    config_destroy(config);
    free(file_tag_path);
    free(metadata_path);

    log_info(logger, "Tamaño actualizado en metadata %s:%s -> %d bytes", nombre_file, nombre_tag, nuevo_tamanio_bytes);

    return true;
}

void agregar_bloque_a_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloque)
{
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *metadata_path = string_from_format("%s/%s", file_tag_path, METADATA_FILE);

    t_config *metadata = config_create(metadata_path);
    if (metadata == NULL)
    {
        printf("Error al abrir metadata\n");
        free(file_tag_path);
        free(metadata_path);
        return;
    }

    char *blocks_actual = config_get_string_value(metadata, "BLOCKS");
    char *blocks_nuevo = agregar_bloque_a_lista(blocks_actual, bloque);

    config_set_value(metadata, "BLOCKS", blocks_nuevo);
    config_save(metadata);

    free(blocks_nuevo);
    config_destroy(metadata);
    free(file_tag_path);
    free(metadata_path);
}

bool remover_ultimo_bloque_de_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger)
{
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *metadata_path = string_from_format("%s/%s", file_tag_path, METADATA_FILE);

    t_config *config = config_create(metadata_path);
    if (config == NULL)
    {
        log_error(logger, "No se pudo abrir metadata para remover último bloque");
        free(file_tag_path);
        free(metadata_path);
        return false;
    }

    char *blocks_actual = config_get_string_value(config, "BLOCKS");
    if (blocks_actual == NULL)
    {
        log_error(logger, "Metadata sin campo BLOCKS");
        config_destroy(config);
        free(file_tag_path);
        free(metadata_path);
        return false;
    }

    // Tomar contenido sin brackets
    char *sin_brackets = string_substring(blocks_actual, 1, strlen(blocks_actual) - 2);
    char **block_tokens = string_split(sin_brackets, ",");

    t_list *lista = list_create();

    // Copiar todos menos el último
    int cantidad = 0;
    while (block_tokens[cantidad] != NULL)
        cantidad++;

    for (int i = 0; i < cantidad - 1; i++)
    {
        list_add(lista, strdup(block_tokens[i]));
    }

    // Reconstruir string
    char *resultado = string_new();
    string_append(&resultado, "[");

    for (int i = 0; i < list_size(lista); i++)
    {
        char *elem = list_get(lista, i);
        string_append(&resultado, elem);
        if (i < list_size(lista) - 1)
            string_append(&resultado, ",");
    }

    string_append(&resultado, "]");

    config_set_value(config, "BLOCKS", resultado);
    config_save(config);

    free(resultado);
    free(sin_brackets);
    string_iterate_lines(block_tokens, free);
    free(block_tokens);
    list_destroy_and_destroy_elements(lista, free);
    config_destroy(config);
    free(file_tag_path);
    free(metadata_path);

    log_info(logger, "Se removió el último bloque lógico de la metadata %s:%s", nombre_file, nombre_tag);

    return true;
}

int retornar_cant_bloques_file(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger)
{
    char *path_file_metadata = generar_path_file_metadata(punto_montaje, nombre_file, nombre_tag);
    if (path_file_metadata == NULL)
    {
        log_error(logger, "Error al entrar a la metadata en: %s", path_file_metadata);
        return -1;
    }

    t_config *config_metadata = config_create(path_file_metadata);
    if (config_metadata == NULL)
    {
        log_error(logger, "No se pudo abrir el archivo de metadata");
        free(path_file_metadata);
        return -1;
    }

    char **bloques_asignados_str = config_get_array_value(config_metadata, "BLOCKS");
    int cant_bloques = contar_bloques_asignados(bloques_asignados_str);

    string_array_destroy(bloques_asignados_str);
    config_destroy(config_metadata);
    free(path_file_metadata);

    return cant_bloques;
}

bool existe_file_tag(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger)
{
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *metadata_path = string_from_format("%s/%s", file_tag_path, METADATA_FILE);

    FILE *file = fopen(metadata_path, "r");
    bool existe = (file != NULL);

    if (file != NULL)
    {
        fclose(file);
    }

    free(file_tag_path);
    free(metadata_path);

    return existe;
}

bool agregar_bloques_file(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloques_actual, int cantidad_agregar, t_log *logger, uint32_t query_id)
{
    if (cantidad_agregar <= 0)
    {
        return true;
    }

    if (superblock == NULL)
    {
        log_error(logger, "Superblock no cargado para agregar bloques");
        return false;
    }

    int bloque_fisico_inicial = 0; // siempre bloque físico 0 por el enunciado

    for (int i = 0; i < cantidad_agregar; i++)
    {
        int bloque_logico = bloques_actual + i;

        if (!crear_hard_link_bloque(punto_montaje, nombre_file, nombre_tag, bloque_logico, bloque_fisico_inicial, logger, query_id))
        {
            return false;
        }

        agregar_bloque_a_metadata(punto_montaje, nombre_file, nombre_tag, bloque_fisico_inicial);

        log_info(logger, "##%d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico %d",
                 query_id, nombre_file, nombre_tag, bloque_logico, bloque_fisico_inicial);
    }

    int nuevo_tamanio_bytes = (bloques_actual + cantidad_agregar) * superblock->block_size;
    if (!actualizar_tamanio_metadata(punto_montaje, nombre_file, nombre_tag, nuevo_tamanio_bytes, logger))
    {
        return false;
    }

    return true;
}

bool eliminar_bloques_file(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloques_actual, int cantidad_quitar, t_log *logger, uint32_t query_id)
{
    if (cantidad_quitar <= 0)
        return true;

    if (cantidad_quitar > bloques_actual)
    {
        log_error(logger, "No se pueden quitar %d bloques si solo existen %d en %s:%s",
                  cantidad_quitar, bloques_actual, nombre_file, nombre_tag);
        return false;
    }

    if (superblock == NULL)
    {
        log_error(logger, "Superblock no cargado para eliminar bloques");
        return false;
    }

    for (int i = 0; i < cantidad_quitar; i++)
    {
        int bloque_logico = (bloques_actual - 1) - i;

        int bloque_fisico = eliminar_hard_link_bloque(
            punto_montaje, nombre_file, nombre_tag, bloque_logico, logger);

        if (bloque_fisico == -1)
            return false;

        log_info(logger,
                 "##%d - %s:%s Hardlink eliminado: lógico %d → físico %d",
                 query_id, nombre_file, nombre_tag,
                 bloque_logico, bloque_fisico);

        // 2) Ver cuántos hardlinks quedan del bloque físico
        char *physical_block_path = generar_path_bloque_fisico(punto_montaje, bloque_fisico);
        struct stat sb;
        bool existe = (stat(physical_block_path, &sb) == 0);
        free(physical_block_path);

        if (!existe)
        {
            remover_ultimo_bloque_de_metadata(punto_montaje, nombre_file, nombre_tag, logger);
            continue;
        }

        if (sb.st_nlink > 1)
        {
            log_info(logger,
                     "##%d - Bloque físico %d NO liberado (st_nlink=%ld, aún lo usan otros)",
                     query_id, bloque_fisico, sb.st_nlink);

            remover_ultimo_bloque_de_metadata(punto_montaje, nombre_file, nombre_tag, logger);
            continue;
        }

        log_info(logger,
                 "##%d - Bloque físico %d será liberado (sin más referencias)",
                 query_id, bloque_fisico);

        char *contenido = leer_bloque_fisico(punto_montaje, bloque_fisico,
                                             superblock->block_size, logger);

        if (contenido)
        {
            char *hash = calcular_hash_bloque(contenido, superblock->block_size, logger);
            if (hash)
            {
                eliminar_hash_del_indice(punto_montaje, hash, logger);
                free(hash);
            }
            free(contenido);
        }

        
        marcar_bloque_libre(punto_montaje, bloque_fisico,
                            superblock->fs_size, superblock->block_size,
                            logger, query_id);

        log_info(logger, "##%d - Bloque Físico Liberado - Número: %d",
                 query_id, bloque_fisico);

        
        eliminar_bloque_fisico(punto_montaje, bloque_fisico,
                               superblock->block_size, logger);

            
        if (!remover_ultimo_bloque_de_metadata(punto_montaje, nombre_file,
                                               nombre_tag, logger))
        {
            return false;
        }
    }

    return true;
}


// Funciones auxiliares internas
static char *agregar_bloque_a_lista(const char *blocks_str, int nuevo_bloque)
{
    // blocks_str viene como "[1,2,3]"
    char *sin_brackets = string_substring(blocks_str, 1, strlen(blocks_str) - 2);

    // separar por comas
    char **block_tokens = string_split(sin_brackets, ",");

    // armar lista dinámica
    t_list *lista = list_create();

    for (int i = 0; block_tokens[i] != NULL; i++)
    {
        list_add(lista, strdup(block_tokens[i]));
    }

    // agregar número nuevo
    char nuevo_bloque_str[20];
    sprintf(nuevo_bloque_str, "%d", nuevo_bloque);
    list_add(lista, strdup(nuevo_bloque_str));

    // reconstruir string en formato "[1,2,3]"
    char *resultado = string_new();
    string_append(&resultado, "[");

    for (int i = 0; i < list_size(lista); i++)
    {
        char *elem = list_get(lista, i);
        string_append(&resultado, elem);
        if (i < list_size(lista) - 1)
            string_append(&resultado, ",");
    }

    string_append(&resultado, "]");

    free(sin_brackets);
    string_iterate_lines(block_tokens, free);
    free(block_tokens);
    list_destroy_and_destroy_elements(lista, free);

    return resultado;
}

static int contar_bloques_asignados(char **bloques_asignados_str)
{
    if (bloques_asignados_str == NULL)
    {
        return 0;
    }

    int count = 0;
    while (bloques_asignados_str[count] != NULL)
    {
        count++;
    }

    return count;
}

