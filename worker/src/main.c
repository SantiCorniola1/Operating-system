#include "Include/worker_config.h"
#include "Include/Communication/worker_connection.h"
#include "Include/Communication/worker_communication_handler.h"
#include "Include/Communication/worker_message_serialization.h"
#include "Include/Files/File_parser.h"
#include "Include/Files/query_functions.h"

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
    if (init_config_worker(config_path, logger) == EXIT_FAILURE) {
        log_error(logger, "Error al cargar la configuración del worker %d", worker_id);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // TODO: Inicializar memoria interna según TAM_MEMORIA
    log_debug(logger, "Inicializando memoria interna de %d bytes", config_tam_memoria());

    // // Inicializar conexiones (Storage primero, luego Master según consigna)
    // t_worker_connections* connections = worker_init_connections(
    //     worker_id,
    //     logger
    // );

    // if (connections == NULL) {
    //     log_error(logger, "Error al inicializar conexiones del Worker %d", worker_id);
    //     destruir_config_worker();
    //     log_destroy(logger);
    //     return EXIT_FAILURE;
    // }

    log_debug(logger, "Worker %d inicializado correctamente", worker_id);

    t_query_request* query_request;

    t_dictionary* query_instructions = dictionary_create();

    // Inicializar la estructura de la query
    query_request = malloc(sizeof(t_query_request));
    query_request->query_id = 1;
    query_request->query_name = "query_ejemplo";
    query_request->pc = 0;

    int PCtest = 1; // Emula el PC
    while (PCtest < 2)//connections->socket_master != -1)
    {
        // Esperar query desde master
        // if(deserialize_query(query_request,connections) != 0) {
        //     log_error(logger, "Error al procesar query en Worker %d", worker_id);
        //     break;
        // }
        // Parsear archivo query
        if(parse_file(query_request, query_instructions) != 0) {
            log_error(logger, "Error al parsear query en Worker %d", worker_id);
            break;
        }

        while (PCtest < 4)
        {
            // Obtengo la clave del diccionario como string
            char key[12];
            snprintf(key, sizeof(key), "%d", PCtest);
            t_instruction* instruction = dictionary_get(query_instructions, key);
            if (instruction == NULL) {
                log_info(logger, "No hay más instrucciones para ejecutar en la query %s", query_request->query_name);
                
            }
            if(process_instruction(instruction, NULL, logger) != 0) {
                log_error(logger, "Error al procesar instrucción en Worker %d", worker_id);
                break;
            }
            PCtest++;
        }
        
        
    }
    

    // // Crear hilo para manejar comunicación con Master
    // pthread_t master_thread;
    // if (pthread_create(&master_thread, NULL, worker_handle_master_communication, connections) != 0) {
    //     log_error(logger, "Error al crear hilo de comunicación con Master");
    //     worker_close_connections(connections);
    //     destruir_config_worker(config);
    //     log_destroy(logger);
    //     return EXIT_FAILURE;
    // }

    log_debug(logger, "Worker %d listo para recibir queries del Master", worker_id);

    // Limpiar recursos
    //worker_close_connections(connections);
    destruir_config_worker();
    log_destroy(logger);

    return 0;
}
