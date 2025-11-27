#include "Include/storage_filesystem.h"
#include "Include/storage_filesystem_utils.h"



bool inicializar_filesystem(t_storage_config *config, t_log *logger)
{
    log_info(logger, "Iniciando inicialización del filesystem");

    // Inicializar mutex para operaciones concurrentes
    inicializar_mutex();

    // Verificar si es un fresh start
    if (config->fresh_start)
    {
        log_info(logger, "FRESH_START=TRUE - Formateando filesystem");

        // Limpiar filesystem existente
        if (!limpiar_filesystem(config->punto_montaje, logger))
        {
            log_error(logger, "Error al limpiar filesystem existente");
            return false;
        }

        // Crear estructura de directorios
        if (!crear_estructura_directorios(config->punto_montaje, logger))
        {
            log_error(logger, "Error al crear estructura de directorios");
            return false;
        }

         // Crear superblock con valores por defecto (o verifica que existe)
        
        if ( leer_config_fs("src/Config/superblock.config",logger) == NULL)
        {
            log_error(logger, "Error al cargar la configuración del storage");
            log_destroy(logger);
            return EXIT_FAILURE;
        }
    
        // Crear bitmap
        if (!crear_bitmap(config->punto_montaje, superblock->fs_size, superblock->block_size, logger))
        {
            log_error(logger, "Error al crear bitmap");
            return false;
        }

        // Crear índice de hash de bloques
        if (!crear_blocks_hash_index(config->punto_montaje, logger))
        {
            log_error(logger, "Error al crear blocks hash index");
            return false;
        }

        // Crear bloques físicos
        if (!crear_bloques_fisicos(config->punto_montaje, superblock->fs_size, superblock->block_size, logger))
        {
            log_error(logger, "Error al crear bloques físicos");
            return false;
        }

        // Crear archivo inicial
        if (!crear_archivo_inicial(config->punto_montaje, superblock->block_size, logger))
        {
            log_error(logger, "Error al crear archivo inicial");
            return false;
        }

        log_info(logger, "Filesystem inicializado exitosamente");
    }
    else
    {
        log_info(logger, "FRESH_START=FALSE - Cargando filesystem existente");

        // Verificar que existan las estructuras necesarias
        if(superblock == NULL)
        {
            log_error(logger, "No se encontró filesystem existente válido");
            return false;
        }

        log_info(logger, "Filesystem existente cargado exitosamente");
    }

    return true;
}
