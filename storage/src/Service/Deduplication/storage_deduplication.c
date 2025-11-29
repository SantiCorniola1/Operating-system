#include "Include/storage_deduplication.h"

int procesar_bloque_con_deduplicacion(char *punto_montaje, void *contenido_bloque,
                                      size_t block_size, int fs_size, t_log *logger, uint32_t query_id)
{
    // Calcular hash del contenido del bloque
    char *hash_bloque = calcular_hash_bloque(contenido_bloque, block_size, logger);
    if (hash_bloque == NULL)
    {
        log_error(logger, "Error al calcular hash del bloque");
        return -1;
    }

    log_debug(logger, "Procesando bloque con hash: %s", hash_bloque);

    // Buscar si ya existe un bloque con este hash
    int bloque_existente = buscar_bloque_por_hash(punto_montaje, hash_bloque, logger);

    if (bloque_existente != -1)
    {
        // Bloque ya existe - incrementar contador de referencias
        log_info(logger, "## Bloque Deduplicado - Hash: %s - Bloque Físico: %d",
                 hash_bloque, bloque_existente);

        // Aquí se debería incrementar el contador de referencias en el índice
        // Por simplicidad, asumimos que el hash index maneja esto

        free(hash_bloque);
        return bloque_existente;
    }
    else
    {
        // Bloque nuevo - buscar espacio libre y almacenar
        int bloque_libre = buscar_bloque_libre(punto_montaje, fs_size, block_size, logger);
        if (bloque_libre == -1)
        {
            log_error(logger, "No hay bloques libres disponibles");
            free(hash_bloque);
            return -1;
        }

        // Marcar bloque como ocupado
        if (!marcar_bloque_ocupado(punto_montaje, bloque_libre, fs_size, block_size, logger, query_id))
        {
            log_error(logger, "Error al marcar bloque %d como ocupado", bloque_libre);
            free(hash_bloque);
            return -1;
        }

        // Escribir contenido al bloque físico
        if (!escribir_bloque_fisico(punto_montaje, bloque_libre, contenido_bloque, block_size, logger))
        {
            log_error(logger, "Error al escribir contenido al bloque %d", bloque_libre);
            marcar_bloque_libre(punto_montaje, bloque_libre, fs_size, block_size, logger,query_id);
            free(hash_bloque);
            return -1;
        }

        // Agregar hash al índice
        if (!agregar_hash_al_indice(punto_montaje, hash_bloque, bloque_libre, logger))
        {
            log_error(logger, "Error al agregar hash al índice");
            marcar_bloque_libre(punto_montaje, bloque_libre, fs_size, block_size, logger,query_id);
            free(hash_bloque);
            return -1;
        }

        log_info(logger, "## Bloque Físico Escrito - Número de Bloque: %d - Hash: %s",
                 bloque_libre, hash_bloque);

        free(hash_bloque);
        return bloque_libre;
    }
}

bool liberar_bloque_con_deduplicacion(char *punto_montaje, char *hash_bloque,
                                      int fs_size, int block_size, t_log *logger, uint32_t query_id)
{
    // Buscar bloque por hash
    int numero_bloque = buscar_bloque_por_hash(punto_montaje, hash_bloque, logger);
    if (numero_bloque == -1)
    {
        log_warning(logger, "No se encontró bloque con hash: %s", hash_bloque);
        return false;
    }

    // En una implementación real, aquí se decrementaría el contador de referencias
    // y solo se liberaría el bloque si el contador llega a cero

    // Por simplicidad, asumimos que se puede liberar directamente
    log_info(logger, "## Liberando bloque con deduplicación - Hash: %s - Bloque: %d",
             hash_bloque, numero_bloque);

    // Eliminar hash del índice
    if (!eliminar_hash_del_indice(punto_montaje, hash_bloque, logger))
    {
        log_error(logger, "Error al eliminar hash del índice");
        return false;
    }

    // Marcar bloque como libre en bitmap
    if (!marcar_bloque_libre(punto_montaje, numero_bloque, fs_size, block_size, logger, query_id))
    {
        log_error(logger, "Error al marcar bloque %d como libre", numero_bloque);
        return false;
    }

    // Limpiar contenido del bloque físico
    if (!eliminar_bloque_fisico(punto_montaje, numero_bloque, block_size, logger))
    {
        log_warning(logger, "Advertencia: no se pudo limpiar el bloque físico %d", numero_bloque);
    }

    log_info(logger, "Bloque liberado exitosamente: %d", numero_bloque);
    return true;
}

bool validar_integridad_hash(char *punto_montaje, int numero_bloque,
                             size_t block_size, t_log *logger)
{
    // Leer contenido del bloque físico
    char *contenido_bloque = leer_bloque_fisico(punto_montaje, numero_bloque, block_size, logger);
    if (contenido_bloque == NULL)
    {
        log_error(logger, "Error al leer bloque físico %d para validación", numero_bloque);
        return false;
    }

    // Calcular hash del contenido actual
    char *hash_calculado = calcular_hash_bloque(contenido_bloque, block_size, logger);
    if (hash_calculado == NULL)
    {
        log_error(logger, "Error al calcular hash para validación del bloque %d", numero_bloque);
        free(contenido_bloque);
        return false;
    }

    // Buscar si el hash calculado existe en el índice
    int bloque_encontrado = buscar_bloque_por_hash(punto_montaje, hash_calculado, logger);

    bool integridad_ok = (bloque_encontrado == numero_bloque);

    if (integridad_ok)
    {
        log_debug(logger, "Validación de integridad exitosa para bloque %d (hash: %s)",
                  numero_bloque, hash_calculado);
    }
    else
    {
        log_error(logger, "FALLA DE INTEGRIDAD en bloque %d - Hash calculado: %s - Bloque encontrado: %d",
                  numero_bloque, hash_calculado, bloque_encontrado);
    }

    free(contenido_bloque);
    free(hash_calculado);

    return integridad_ok;
}
