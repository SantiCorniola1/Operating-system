#include "Include/storage_bitmap.h"

int buscar_bloque_libre(char *punto_montaje, int fs_size, int block_size, t_log *logger)
{
    pthread_mutex_lock(&bitmap_mutex);

    char *bitmap_path = string_from_format("%s/%s", punto_montaje, BITMAP_FILE);
    int total_blocks = fs_size / block_size;

    FILE *file = fopen(bitmap_path, "rb");
    if (file == NULL)
    {
        log_error(logger, "Error al abrir bitmap: %s", bitmap_path);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return -1;
    }

    // Leer bitmap completo
    char *bitmap_data = malloc(total_blocks / 8 + 1);
    if (fread(bitmap_data, 1, total_blocks / 8 + 1, file) != (size_t)(total_blocks / 8 + 1))
    {
        log_error(logger, "Error al leer bitmap completo");
        fclose(file);
        free(bitmap_data);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return -1;
    }
    fclose(file);

    t_bitarray *bitmap = bitarray_create_with_mode(bitmap_data, total_blocks, MSB_FIRST);
    if (bitmap == NULL)
    {
        log_error(logger, "Error al crear bitarray");
        free(bitmap_data);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return -1;
    }

    // Buscar primer bit libre (0)
    int bloque_libre = -1;
    for (int i = 0; i < total_blocks; i++)
    {
        if (!bitarray_test_bit(bitmap, i))
        {
            bloque_libre = i;
            log_debug(logger, "Bloque libre encontrado: %d", bloque_libre);
            break;
        }
    }

    bitarray_destroy(bitmap);
    free(bitmap_path);
    pthread_mutex_unlock(&bitmap_mutex);

    if (bloque_libre == -1)
    {
        log_warning(logger, "No se encontraron bloques libres en el filesystem");
    }

    return bloque_libre;
}

bool marcar_bloque_ocupado(char *punto_montaje, int bloque_numero, int fs_size, int block_size, t_log *logger)
{
    pthread_mutex_lock(&bitmap_mutex);

    char *bitmap_path = string_from_format("%s/%s", punto_montaje, BITMAP_FILE);
    int total_blocks = fs_size / block_size;

    if (bloque_numero < 0 || bloque_numero >= total_blocks)
    {
        log_error(logger, "Número de bloque inválido: %d", bloque_numero);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return false;
    }

    FILE *file = fopen(bitmap_path, "r+b");
    if (file == NULL)
    {
        log_error(logger, "Error al abrir bitmap: %s", bitmap_path);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return false;
    }

    // Leer bitmap completo
    char *bitmap_data = malloc(total_blocks / 8 + 1);
    if (fread(bitmap_data, 1, total_blocks / 8 + 1, file) != (size_t)(total_blocks / 8 + 1))
    {
        log_error(logger, "Error al leer bitmap");
        fclose(file);
        free(bitmap_data);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return false;
    }

    t_bitarray *bitmap = bitarray_create_with_mode(bitmap_data, total_blocks, MSB_FIRST);
    if (bitmap == NULL)
    {
        log_error(logger, "Error al crear bitarray");
        fclose(file);
        free(bitmap_data);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return false;
    }

    // Marcar bloque como ocupado
    bitarray_set_bit(bitmap, bloque_numero);

    // Escribir bitmap actualizado
    fseek(file, 0, SEEK_SET);
    fwrite(bitmap->bitarray, 1, total_blocks / 8 + 1, file);

    fclose(file);
    bitarray_destroy(bitmap);
    free(bitmap_path);

    log_info(logger, "## Bloque Físico Reservado - Número de Bloque: %d", bloque_numero);

    pthread_mutex_unlock(&bitmap_mutex);
    return true;
}

bool marcar_bloque_libre(char *punto_montaje, int bloque_numero, int fs_size, int block_size, t_log *logger)
{
    pthread_mutex_lock(&bitmap_mutex);

    char *bitmap_path = string_from_format("%s/%s", punto_montaje, BITMAP_FILE);
    int total_blocks = fs_size / block_size;

    if (bloque_numero < 0 || bloque_numero >= total_blocks)
    {
        log_error(logger, "Número de bloque inválido: %d", bloque_numero);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return false;
    }

    FILE *file = fopen(bitmap_path, "r+b");
    if (file == NULL)
    {
        log_error(logger, "Error al abrir bitmap: %s", bitmap_path);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return false;
    }

    // Leer bitmap completo
    char *bitmap_data = malloc(total_blocks / 8 + 1);
    if (fread(bitmap_data, 1, total_blocks / 8 + 1, file) != (size_t)(total_blocks / 8 + 1))
    {
        log_error(logger, "Error al leer bitmap");
        fclose(file);
        free(bitmap_data);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return false;
    }

    t_bitarray *bitmap = bitarray_create_with_mode(bitmap_data, total_blocks, MSB_FIRST);
    if (bitmap == NULL)
    {
        log_error(logger, "Error al crear bitarray");
        fclose(file);
        free(bitmap_data);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return false;
    }

    // Marcar bloque como libre
    bitarray_clean_bit(bitmap, bloque_numero);

    // Escribir bitmap actualizado
    fseek(file, 0, SEEK_SET);
    fwrite(bitmap->bitarray, 1, total_blocks / 8 + 1, file);

    fclose(file);
    bitarray_destroy(bitmap);
    free(bitmap_path);

    log_info(logger, "## Bloque Físico Liberado - Número de Bloque: %d", bloque_numero);

    pthread_mutex_unlock(&bitmap_mutex);
    return true;
}
