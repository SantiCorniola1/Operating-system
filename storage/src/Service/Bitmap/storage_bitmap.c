#include "Include/storage_bitmap.h"
#include <sys/mman.h>
#include <stdint.h>

int buscar_bloque_libre(char *punto_montaje, int fs_size, int block_size, t_log *logger)
{
    pthread_mutex_lock(&bitmap_mutex);

    char *bitmap_path = string_from_format("%s/%s", punto_montaje, BITMAP_FILE);
    int total_blocks = fs_size / block_size; // bloques que esta dividido el fs => tamaño del bitmap en bits
    int file_size = (total_blocks + 7) / 8;  // cada bloque representa un bit (redondeo para arriba  por eso: +7) => tamaño del bitmap en bytes

    FILE *file = fopen(bitmap_path, "r+b");
    if (file == NULL)
    {
        log_error(logger, "Error al abrir bitmap: %s", bitmap_path);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return -1;
    }

    int fildes = fileno(file);

    void *mapeo = mmap(0, file_size, PROT_READ | PROT_WRITE, MAP_SHARED, fildes, 0);
    if (mapeo == MAP_FAILED)
    {
        log_error(logger, "Error al mapear el bitmap en memoria: %s", bitmap_path);
        free(bitmap_path);
        fclose(file);
        pthread_mutex_unlock(&bitmap_mutex);
        return -1;
    }

    t_bitarray *lectorDeBLoques = bitarray_create_with_mode(mapeo, file_size, LSB_FIRST);

    for (int i = 0; i < total_blocks; i++)
    {
        if (!bitarray_test_bit(lectorDeBLoques, i))
        {
            bitarray_destroy(lectorDeBLoques);
            munmap(mapeo, file_size);
            fclose(file);
            free(bitmap_path);
            pthread_mutex_unlock(&bitmap_mutex);
            return i;
        }
    }

    bitarray_destroy(lectorDeBLoques);
    munmap(mapeo, file_size);
    fclose(file);
    free(bitmap_path);
    pthread_mutex_unlock(&bitmap_mutex);

    log_warning(logger, "## No hay espacio libre en memoria. Bloques disponibles: 0");
    return -1;
}

bool marcar_bloque_ocupado(char *punto_montaje, int bloque_numero, int fs_size, int block_size, t_log *logger, uint32_t  query_id)
{
    pthread_mutex_lock(&bitmap_mutex);

    char *bitmap_path = string_from_format("%s/%s", punto_montaje, BITMAP_FILE);
    int total_blocks = fs_size / block_size;
    int file_size = (total_blocks + 7) / 8;

    FILE *file = fopen(bitmap_path, "r+b");
    if (file == NULL)
    {
        log_error(logger, "Error al abrir bitmap: %s", bitmap_path);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return false;
    }

    int fildes = fileno(file);

    void *mapeo = mmap(0, file_size, PROT_READ | PROT_WRITE, MAP_SHARED, fildes, 0);
    if (mapeo == MAP_FAILED)
    {
        log_error(logger, "Error al mapear el bitmap en memoria: %s", bitmap_path);
        free(bitmap_path);
        fclose(file);
        pthread_mutex_unlock(&bitmap_mutex);
        return false;
    }

    t_bitarray *bitmap = bitarray_create_with_mode(mapeo, file_size, LSB_FIRST);

    bitarray_set_bit(bitmap, bloque_numero);

    msync(mapeo, file_size, MS_SYNC);

    bitarray_destroy(bitmap);
    munmap(mapeo, file_size);
    free(bitmap_path);
    fclose(file);
    pthread_mutex_unlock(&bitmap_mutex);

    log_info(logger, "##%d Bloque Físico Reservado Número de Bloque: %d", query_id, bloque_numero);
    return true;
}

bool marcar_bloque_libre(char *punto_montaje, int bloque_numero, int fs_size, int block_size, t_log *logger, uint32_t  query_id)
{
    pthread_mutex_lock(&bitmap_mutex);

    char *bitmap_path = string_from_format("%s/%s", punto_montaje, BITMAP_FILE);
    int total_blocks = fs_size / block_size;
    int file_size = (total_blocks + 7) / 8;

    FILE *file = fopen(bitmap_path, "r+b");
    if (file == NULL)
    {
        log_error(logger, "Error al abrir bitmap: %s", bitmap_path);
        free(bitmap_path);
        pthread_mutex_unlock(&bitmap_mutex);
        return false;
    }

    int fildes = fileno(file);

    void *mapeo = mmap(0, file_size, PROT_READ | PROT_WRITE, MAP_SHARED, fildes, 0);
    if (mapeo == MAP_FAILED)
    {
        log_error(logger, "Error al mapear el bitmap en memoria: %s", bitmap_path);
        free(bitmap_path);
        fclose(file);
        pthread_mutex_unlock(&bitmap_mutex);
        return false;
    }

    t_bitarray *bitmap = bitarray_create_with_mode(mapeo, file_size, LSB_FIRST);

    bitarray_clean_bit(bitmap, bloque_numero);

    msync(mapeo, file_size, MS_SYNC);

    bitarray_destroy(bitmap);
    munmap(mapeo, file_size);
    free(bitmap_path);
    fclose(file);
    pthread_mutex_unlock(&bitmap_mutex);

    log_info(logger, "##%d Bloque Físico Liberado Número de Bloque: %d", query_id, bloque_numero);    return true;
}

