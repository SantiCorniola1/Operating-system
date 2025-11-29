#include "../../Include/storage_block_io.h"
#include "../../Include/storage_path_utils.h"
#include <stdio.h>
#include <string.h>

bool escribir_bloque_fisico(char *punto_montaje, int block_number, const void *data, size_t size, t_log *logger)
{
    char *block_path = generar_path_bloque_fisico(punto_montaje, block_number);
    if (block_path == NULL)
    {
        log_error(logger, "No se pudo generar path para el bloque físico %d", block_number);
        return false;
    }

    FILE *block_file = fopen(block_path, "r+b");
    if (block_file == NULL)
    {
        log_error(logger, "No se pudo abrir el bloque físico %d para escritura (%s)", block_number, block_path);
        free(block_path);
        return false;
    }

    size_t written = fwrite(data, 1, size, block_file);
    fflush(block_file);
    fclose(block_file);
    free(block_path);

    if (written != size)
    {
        log_error(logger, "No se pudo escribir el bloque físico %d completo", block_number);
        return false;
    }

    return true;
}

void *leer_bloque_fisico(char *punto_montaje, int block_number, size_t size, t_log *logger)
{
    char *block_path = generar_path_bloque_fisico(punto_montaje, block_number);
    if (block_path == NULL)
    {
        log_error(logger, "No se pudo generar path para el bloque físico %d", block_number);
        return NULL;
    }

    FILE *block_file = fopen(block_path, "rb");
    if (block_file == NULL)
    {
        log_error(logger, "No se pudo abrir el bloque físico %d para lectura (%s)", block_number, block_path);
        free(block_path);
        return NULL;
    }

    void *buffer = malloc(size);
    if (buffer == NULL)
    {
        log_error(logger, "No se pudo reservar memoria para leer bloque %d", block_number);
        fclose(block_file);
        free(block_path);
        return NULL;
    }

    size_t bytes_read = fread(buffer, 1, size, block_file);
    fclose(block_file);
    free(block_path);

    if (bytes_read < size)
    {
        memset((char *)buffer + bytes_read, 0, size - bytes_read);
    }

    return buffer;
}

