#include <utils/utils.h>
#include "Include/master_config.h"
#include "Include/Communication/master_connection.h"

int main(int argc, char* argv[]) {
    
    // Crear logger
    t_log* logger = log_create("Master.log", "Master", 1, LOG_LEVEL_TRACE);
    if (logger == NULL) {
        perror("Error al crear el logger");
        return EXIT_FAILURE;
    }
    
    log_info(logger, "Iniciando modulo Master");
    
    // Cargar configuración
   
    t_master_config* config = leer_config_master("src/Config/master.config", logger);
    if (config == NULL) {
        log_error(logger, "Error al cargar la configuración del master");
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    int socket_master = create_server_socket(config->puerto_escucha, logger);

    // Inicio servidor de escucha
    while (master_handle_clients(logger, socket_master))
    {
        /* code */
    }
    

    
    // Limpiar recursos
    destruir_config_master(config);
    log_destroy(logger);

    return 0;
}
