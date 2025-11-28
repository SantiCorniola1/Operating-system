#include <utils/utils.h>
#include "Include/master_config.h"
#include "Include/Communication/master_connection.h"
#include "Include/Communication/master_connection_handler.h"
#include "Include/Communication/query_control_list.h"
#include "Include/planificador.h"
#include "Include/aging.h"
#include "Include/Communication/workers_list.h"


// Variable global para control del planificador
static bool planificador_running = true;
static pthread_t planificador_thread;
static pthread_t aging_thread;

int main(int argc, char* argv[]) {

    // Crear logger

     if (argc != 2) {
         printf("Uso: %s [archivo_config] \n", argv[0]);
         return EXIT_FAILURE;
     }

    char* config_path = argv[1];

    t_log* logger = log_create("Master.log", "Master", 1, LOG_LEVEL_DEBUG);
    if (logger == NULL) {
        perror("Error al crear el logger");
        return EXIT_FAILURE;
    }

    log_debug(logger, "Iniciando modulo Master");

    init_query_control_connected_list();
    init_workers_list();
    initialize_state_queues_and_mutexes(logger);

    // Cargar configuración

    t_master_config* config = leer_config_master(config_path, logger);
    if (config == NULL) {
        log_error(logger, "Error al cargar la configuración del master");
        log_destroy(logger);
        return EXIT_FAILURE;
    }
    log_debug(logger, "Puerto de escucha: %s", config->puerto_escucha);
    int socket_master = create_server_socket(config->puerto_escucha, logger);
    if (socket_master == -1) {
        log_error(logger, "Error al crear servidor del master");
        destruir_config_master(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_debug(logger, "Master servidor iniciado en puerto %s", config->puerto_escucha);

    // Inicializar argumentos para el planificador
    sts_args_t planificador_args = {
        .logger = logger,
        .master_config = config,
        .running_flag = &planificador_running,
        .aging_time = config->tiempo_aging
    };
    planificador_args.algoritmo = malloc(sizeof(config->algoritmo_planificacion)); 
    strcpy(planificador_args.algoritmo, config->algoritmo_planificacion);


   
    // Iniciar el planificador
    if (pthread_create(&planificador_thread, NULL, short_term_scheduler_loop, &planificador_args) != 0) {
        log_error(logger, "Error al crear el hilo del planificador");
        close(socket_master);
        destruir_config_master(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_debug(logger, "Planificador iniciado correctamente");

    aging_args_t aging_args = {
        .logger = logger,
        .master_config = config,
        .running_flag = &planificador_running,
        .aging_time = config->tiempo_aging
    };

    if(strcmp(config->algoritmo_planificacion, "PRIORIDADES") == 0 && config->tiempo_aging > 0)
    {
        if (pthread_create(&aging_thread, NULL, aging_loop, &aging_args) != 0) {
            log_error(logger, "Error al crear el hilo de aging");
            // No abortamos; se sigue con servidor. Alternativamente podrías limpiar y salir.
        } else {
            log_debug(logger, "Hilo de aging iniciado correctamente");
        }

    }

    // Inicio servidor de escucha
    while (master_handle_clients(logger, socket_master)) {
        // El manejo de clientes continúa normalmente
    }

    // Señalizar finalización del planificador
    planificador_running = false;
    sem_post(&planificador_sem);  // Despertar al planificador para que pueda terminar
    
    // Esperar a que termine el planificador
    pthread_join(planificador_thread, NULL);
    pthread_join(aging_thread, NULL);



    // Limpiar recursos
    destruir_config_master(config);
    log_destroy(logger);

    return 0;
}
