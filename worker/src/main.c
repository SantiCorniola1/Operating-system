#include "Include/worker_config.h"
#include "Include/Communication/worker_connection.h"
#include "Include/Communication/worker_communication_handler.h"
#include <commons/log.h>
#include <stdlib.h>
#include <pthread.h>

int main(int argc, char* argv[]) {
    // Validar argumentos según consigna: ./bin/worker [archivo_config] [ID Worker]
    // if (argc != 3) {
    //     printf("Uso: %s [archivo_config] [ID Worker]\n", argv[0]);
    //     return EXIT_FAILURE;
    // }

    // char* config_path = argv[1];
    // int worker_id = atoi(argv[2]);

     char* config_path = "src/Config/worker.config";
     int worker_id = 1;

    // Crear logger
    char log_name[50];
    snprintf(log_name, sizeof(log_name), "Worker_%d.log", worker_id);
    t_log* logger = log_create(log_name, "Worker", 1, LOG_LEVEL_TRACE);
    if (logger == NULL) {
        perror("Error al crear el logger");
        return EXIT_FAILURE;
    }

    log_info(logger, "Iniciando Worker %d", worker_id);

    // Cargar configuración
    t_worker_config* config = leer_config_worker(config_path, logger);
    if (config == NULL) {
        log_error(logger, "Error al cargar la configuración del worker %d", worker_id);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // TODO: Inicializar memoria interna según TAM_MEMORIA
    log_info(logger, "Inicializando memoria interna de %d bytes", config->tam_memoria);

    // Inicializar conexiones (Storage primero, luego Master según consigna)
    t_worker_connections* connections = worker_init_connections(
        worker_id,
        config->ip_storage, config->puerto_storage,
        config->ip_master, config->puerto_master,
        logger
    );

    if (connections == NULL) {
        log_error(logger, "Error al inicializar conexiones del Worker %d", worker_id);
        destruir_config_worker(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_info(logger, "Worker %d inicializado correctamente", worker_id);

    // Crear hilo para manejar comunicación con Master
    pthread_t master_thread;
    if (pthread_create(&master_thread, NULL, worker_handle_master_communication, connections) != 0) {
        log_error(logger, "Error al crear hilo de comunicación con Master");
        worker_close_connections(connections);
        destruir_config_worker(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_info(logger, "Worker %d listo para recibir queries del Master", worker_id);

    // Esperar a que termine el hilo del Master (el worker se mantiene activo)
    pthread_join(master_thread, NULL);

    // Limpiar recursos
    worker_close_connections(connections);
    destruir_config_worker(config);
    log_destroy(logger);

    return 0;
}
