#include "Include/storage_config.h"
#include "Include/storage_filesystem.h"
#include "Include/storage_metadata.h"
#include "Include/Communication/storage_connection.h"
#include "Include/Communication/storage_connection_handler.h"
#include "Include/storage_filesystem_utils.h"
#include <commons/log.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
      if (argc != 2) {
         printf("Uso: %s [archivo_config] \n", argv[0]);
         return EXIT_FAILURE;
     }

    char* config_path = argv[1];


    // Crear logger
    t_log *logger = log_create("Storage.log", "Storage", 1, LOG_LEVEL_TRACE);
    if (logger == NULL)
    {
        perror("Error al crear el logger");
        return EXIT_FAILURE;
    }

    log_info(logger, "Iniciando módulo Storage");

    // Cargar configuración
    t_storage_config *config = leer_config_storage(config_path, logger);
    if (config == NULL)
    {
        log_error(logger, "Error al cargar la configuración del storage");
        log_destroy(logger);
        return EXIT_FAILURE;
    }


      // Crear superblock con valores por defecto (o verifica que existe)
        
    if ( leer_config_fs("../src/Config/superblock.config",logger) == NULL)
    {
        log_error(logger, "Error al cargar la configuración del storage");
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // Inicializar filesystem según FRESH_START
    if (!inicializar_filesystem(config, logger))
    {
        log_error(logger, "Error al inicializar filesystem");
        destruir_config_storage(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_info(logger, "Filesystem inicializado correctamente en: %s", config->punto_montaje);

    // Crear servidor para workers
    int socket_storage = create_server_socket(config->puerto_escucha, logger);
    if (socket_storage == -1)
    {
        log_error(logger, "Error al crear servidor de storage");
        destruir_config_storage(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_info(logger, "Storage servidor iniciado en puerto %s", config->puerto_escucha);
    log_info(logger, "Esperando conexiones de Workers...");

    // Loop principal para atender workers
    while (storage_handle_clients(logger, socket_storage))
    {
        // Continuar atendiendo clientes
    }

    
    // Limpiar recursos
    
    close(socket_storage);
    destruir_config_storage(config);
    log_destroy(logger);

    return 0;
}
