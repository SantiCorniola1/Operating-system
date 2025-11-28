#include "Include/storage_hash.h"

char *calcular_hash_bloque(char *content, int size, t_log *logger)
{
    if (content == NULL || size <= 0)
    {
        log_error(logger, "Error: contenido inválido para calcular hash");
        return NULL;
    }

    char *hash = crypto_md5(content, size);
    if (hash == NULL)
    {
        log_error(logger, "Error al calcular hash MD5 del bloque");
        return NULL;
    }

    log_debug(logger, "Hash calculadoQ: %s para bloque de %d bytes", hash, size);
    return hash;
}

int buscar_bloque_por_hash(char *punto_montaje, char *hash, t_log *logger)
{
    pthread_mutex_lock(&hash_index_mutex);

    char *hash_index_path = string_from_format("%s/%s", punto_montaje, BLOCKS_HASH_INDEX_FILE);

    FILE *file = fopen(hash_index_path, "r");
    if (file == NULL)
    {
        log_debug(logger, "No se pudo abrir archivo de índice de hashes: %s", hash_index_path);
        free(hash_index_path);
        pthread_mutex_unlock(&hash_index_mutex);
        return -1;
    }

    char line[256];
    int bloque_numero = -1;

    while (fgets(line, sizeof(line), file))
    {
        // Crear copia de la línea para strtok
        char line_copy[256];
        strcpy(line_copy, line);

        // Formato esperado: hash=block####
        char *token = strtok(line_copy, "=");
        if (token != NULL && strcmp(token, hash) == 0)
        {
            char *block_name = strtok(NULL, "\n");
            if (block_name != NULL)
            {
                // Extraer número del formato "block####"
                if (sscanf(block_name, "block%d", &bloque_numero) == 1)
                {
                    log_debug(logger, "Hash %s encontrado en bloque físico %d", hash, bloque_numero);
                    break;
                }
            }
        }
    }

    fclose(file);
    free(hash_index_path);
    pthread_mutex_unlock(&hash_index_mutex);

    if (bloque_numero == -1)
    {
        log_debug(logger, "Hash %s no encontrado en el índice", hash);
    }

    return bloque_numero;
}

bool agregar_hash_al_indice(char *punto_montaje, char *hash, int bloque_fisico, t_log *logger)
{
    pthread_mutex_lock(&hash_index_mutex);

    char *hash_index_path = string_from_format("%s/%s", punto_montaje, BLOCKS_HASH_INDEX_FILE);

    FILE *file = fopen(hash_index_path, "a");
    if (file == NULL)
    {
        log_error(logger, "Error al abrir archivo de índice de hashes para escritura: %s", hash_index_path);
        free(hash_index_path);
        pthread_mutex_unlock(&hash_index_mutex);
        return false;
    }

    fprintf(file, "%s=block%04d\n", hash, bloque_fisico);
    fclose(file);

    log_info(logger, "## Hash agregado al índice: %s -> block%04d", hash, bloque_fisico);

    free(hash_index_path);
    pthread_mutex_unlock(&hash_index_mutex);
    return true;
}

bool eliminar_hash_del_indice(char *punto_montaje, char *hash, t_log *logger)
{
    pthread_mutex_lock(&hash_index_mutex);

    char *hash_index_path = string_from_format("%s/%s", punto_montaje, BLOCKS_HASH_INDEX_FILE);
    char *temp_path = string_from_format("%s.tmp", hash_index_path);

    FILE *original = fopen(hash_index_path, "r");
    if (original == NULL)
    {
        log_error(logger, "Error al abrir archivo de índice de hashes: %s", hash_index_path);
        free(hash_index_path);
        free(temp_path);
        pthread_mutex_unlock(&hash_index_mutex);
        return false;
    }

    FILE *temp = fopen(temp_path, "w");
    if (temp == NULL)
    {
        log_error(logger, "Error al crear archivo temporal: %s", temp_path);
        fclose(original);
        free(hash_index_path);
        free(temp_path);
        pthread_mutex_unlock(&hash_index_mutex);
        return false;
    }

    char line[256];
    bool hash_encontrado = false;

    while (fgets(line, sizeof(line), original))
    {
        // Crear copia de la línea para strtok
        char line_copy[256];
        strcpy(line_copy, line);

        char *token = strtok(line_copy, "=");
        if (token == NULL || strcmp(token, hash) != 0)
        {
            // Escribir línea si no es el hash a eliminar
            fputs(line, temp);
        }
        else
        {
            hash_encontrado = true;
            log_info(logger, "## Hash eliminado del índice: %s", hash);
        }
    }

    fclose(original);
    fclose(temp);

    // Reemplazar archivo original con el temporal
    if (rename(temp_path, hash_index_path) != 0)
    {
        log_error(logger, "Error al reemplazar archivo de índice");
        remove(temp_path);
        free(hash_index_path);
        free(temp_path);
        pthread_mutex_unlock(&hash_index_mutex);
        return false;
    }

    free(hash_index_path);
    free(temp_path);
    pthread_mutex_unlock(&hash_index_mutex);

    if (!hash_encontrado)
    {
        log_warning(logger, "Hash %s no encontrado para eliminar", hash);
    }

    return hash_encontrado;
}
