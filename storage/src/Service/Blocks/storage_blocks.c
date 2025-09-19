#include "Include/storage_blocks.h"

bool escribir_bloque_fisico(char *punto_montaje, int numero_bloque, void *contenido, size_t block_size, t_log *logger)
{
    char *blocks_path = string_from_format("%s/%s", punto_montaje, BLOCKS_DATA_FILE);

    FILE *file = fopen(blocks_path, "r+b");
    if (file == NULL)
    {
        log_error(logger, "Error al abrir archivo de bloques: %s", blocks_path);
        free(blocks_path);
        return false;
    }

    // Posicionarse en el bloque específico
    fseek(file, numero_bloque * block_size, SEEK_SET);

    if (fwrite(contenido, 1, block_size, file) != block_size)
    {
        log_error(logger, "Error al escribir bloque físico %d", numero_bloque);
        fclose(file);
        free(blocks_path);
        return false;
    }

    fclose(file);
    free(blocks_path);

    log_debug(logger, "## Acceso a Bloque Físico - Número de Bloque: %d ## Escritura", numero_bloque);
    return true;
}

char *leer_bloque_fisico(char *punto_montaje, int numero_bloque, size_t block_size, t_log *logger)
{
    char *blocks_path = string_from_format("%s/%s", punto_montaje, BLOCKS_DATA_FILE);

    FILE *file = fopen(blocks_path, "rb");
    if (file == NULL)
    {
        log_error(logger, "Error al abrir archivo de bloques: %s", blocks_path);
        free(blocks_path);
        return NULL;
    }

    char *buffer = malloc(block_size);
    if (buffer == NULL)
    {
        log_error(logger, "Error al asignar memoria para leer bloque");
        fclose(file);
        free(blocks_path);
        return NULL;
    }

    // Posicionarse en el bloque específico
    fseek(file, numero_bloque * block_size, SEEK_SET);

    if (fread(buffer, 1, block_size, file) != block_size)
    {
        log_error(logger, "Error al leer bloque físico %d", numero_bloque);
        fclose(file);
        free(buffer);
        free(blocks_path);
        return NULL;
    }

    fclose(file);
    free(blocks_path);

    log_debug(logger, "## Acceso a Bloque Físico - Número de Bloque: %d ## Lectura", numero_bloque);
    return buffer;
}

bool crear_bloque_fisico(char *punto_montaje, int numero_bloque, size_t block_size, t_log *logger)
{
    char *blocks_path = string_from_format("%s/%s", punto_montaje, BLOCKS_DATA_FILE);

    FILE *file = fopen(blocks_path, "a+b");
    if (file == NULL)
    {
        log_error(logger, "Error al crear/abrir archivo de bloques: %s", blocks_path);
        free(blocks_path);
        return false;
    }

    // Crear bloque vacío
    char *bloque_vacio = calloc(block_size, 1);
    if (bloque_vacio == NULL)
    {
        log_error(logger, "Error al asignar memoria para bloque vacío");
        fclose(file);
        free(blocks_path);
        return false;
    }

    // Posicionarse en el bloque específico y escribir
    fseek(file, numero_bloque * block_size, SEEK_SET);
    if (fwrite(bloque_vacio, 1, block_size, file) != block_size)
    {
        log_error(logger, "Error al crear bloque físico %d", numero_bloque);
        fclose(file);
        free(bloque_vacio);
        free(blocks_path);
        return false;
    }

    fclose(file);
    free(bloque_vacio);
    free(blocks_path);

    log_info(logger, "Bloque físico %d creado (tamaño: %zu bytes)", numero_bloque, block_size);
    return true;
}

bool eliminar_bloque_fisico(char *punto_montaje, int numero_bloque, size_t block_size, t_log *logger)
{
    char *blocks_path = string_from_format("%s/%s", punto_montaje, BLOCKS_DATA_FILE);

    FILE *file = fopen(blocks_path, "r+b");
    if (file == NULL)
    {
        log_error(logger, "Error al abrir archivo de bloques: %s", blocks_path);
        free(blocks_path);
        return false;
    }

    // Limpiar bloque con ceros
    char *bloque_vacio = calloc(block_size, 1);
    if (bloque_vacio == NULL)
    {
        log_error(logger, "Error al asignar memoria para limpiar bloque");
        fclose(file);
        free(blocks_path);
        return false;
    }

    fseek(file, numero_bloque * block_size, SEEK_SET);
    if (fwrite(bloque_vacio, 1, block_size, file) != block_size)
    {
        log_error(logger, "Error al eliminar bloque físico %d", numero_bloque);
        fclose(file);
        free(bloque_vacio);
        free(blocks_path);
        return false;
    }

    fclose(file);
    free(bloque_vacio);
    free(blocks_path);

    log_info(logger, "Bloque físico %d eliminado", numero_bloque);
    return true;
}

bool escribir_bloque_logico(char *punto_montaje, int numero_bloque_logico, int numero_bloque_fisico, t_log *logger)
{
    // En una implementación real, esto manejaría un archivo de índice
    // que mapea bloques lógicos a bloques físicos
    char *index_path = string_from_format("%s/logical_index.dat", punto_montaje);

    FILE *file = fopen(index_path, "r+b");
    if (file == NULL)
    {
        // Crear archivo si no existe
        file = fopen(index_path, "w+b");
        if (file == NULL)
        {
            log_error(logger, "Error al crear archivo de índice lógico: %s", index_path);
            free(index_path);
            return false;
        }
    }

    // Escribir mapeo en la posición correspondiente
    fseek(file, numero_bloque_logico * sizeof(int), SEEK_SET);
    if (fwrite(&numero_bloque_fisico, sizeof(int), 1, file) != 1)
    {
        log_error(logger, "Error al escribir mapeo lógico->físico: %d->%d",
                  numero_bloque_logico, numero_bloque_fisico);
        fclose(file);
        free(index_path);
        return false;
    }

    fclose(file);
    free(index_path);

    log_debug(logger, "Mapeo escrito: bloque lógico %d -> bloque físico %d",
              numero_bloque_logico, numero_bloque_fisico);
    return true;
}

int leer_bloque_logico(char *punto_montaje, int numero_bloque_logico, t_log *logger)
{
    char *index_path = string_from_format("%s/logical_index.dat", punto_montaje);

    FILE *file = fopen(index_path, "rb");
    if (file == NULL)
    {
        log_error(logger, "Error al abrir archivo de índice lógico: %s", index_path);
        free(index_path);
        return -1;
    }

    int numero_bloque_fisico;
    fseek(file, numero_bloque_logico * sizeof(int), SEEK_SET);
    if (fread(&numero_bloque_fisico, sizeof(int), 1, file) != 1)
    {
        log_error(logger, "Error al leer mapeo de bloque lógico %d", numero_bloque_logico);
        fclose(file);
        free(index_path);
        return -1;
    }

    fclose(file);
    free(index_path);

    log_debug(logger, "Mapeo leído: bloque lógico %d -> bloque físico %d",
              numero_bloque_logico, numero_bloque_fisico);
    return numero_bloque_fisico;
}
