#include "Include/worker_config.h"
#include "Include/Communication/worker_connection.h"
#include "Include/Communication/worker_communication_handler.h"
#include "Include/Communication/worker_message_serialization.h"
#include "Include/Files/File_parser.h"
#include "Include/Files/query_functions.h"
#include "Include/worker_flags.h"
#include "Include/worker_semaphores.h"
#include "Include/Memory/memory_structure.h"
#include "Include/clear_structs.h"

op_code_t desalojo_code = DESALOJO;
op_code_t ack_code = DISCONNECT_ACK;

int main(int argc, char* argv[]) {
    // Validar argumentos según consigna: ./bin/worker [archivo_config] [ID Worker]
    // if (argc != 3) {
    //     printf("Uso: %s [archivo_config] [ID Worker]\n", argv[0]);
    //     return EXIT_FAILURE;
    // }

    // char* config_path = argv[1];
    // int worker_id = atoi(argv[2]);

     char* config_path = "src/Config/worker.config";
     int worker_id = 2;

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


    // Inicializar conexiones (Storage primero, luego Master según consigna)
    t_worker_connections* connections = worker_init_connections(
        worker_id,
        logger
    );

    if (connections == NULL) {
        log_error(logger, "Error al inicializar conexiones del Worker %d", worker_id);
        destruir_config_worker();
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // TODO: Inicializar memoria interna según TAM_MEMORIA
    log_debug(logger, "Inicializando memoria interna de %d bytes", config_tam_memoria());

    if (create_real_memory_space() != EXIT_SUCCESS) {
        log_error(logger, "Fallo la creación de Memoria Interna");
        destruir_config_worker();
        log_destroy(logger);
        return EXIT_FAILURE;
    }
    // Asignar algoritmo
    log_debug(logger, "Algoritmo de reemplazo de páginas: %s", config_algoritmo_reemplazo());
    if (strcmp(config_algoritmo_reemplazo(), "CLOCK-M") == 0) {
        mm_set_algorithm_clockm(true);
    } else {
        mm_set_algorithm_clockm(false);
    }


    log_debug(logger, "Worker %d inicializado correctamente", worker_id);

    t_query_request* query_request;

    t_list* query_instructions = list_create();

    // Inicializar la estructura de la query
    query_request = malloc(sizeof(t_query_request));
    //query_request->query_id = 1;
    //query_request->query_name = "query_ejemplo";
    //query_request->pc = 0;

    // Inicializar semáforos
    init_worker_semaphores();

    // Lanzo hilo que espere las peticiones del Master
    pthread_t thread;
    t_worker_request* worker_request = malloc(sizeof(t_worker_request));
    worker_request->socket_master = connections->socket_master;
    worker_request->query_request = query_request;
    worker_request->logger = logger;
    
    // Creo hilo y le paso worker_request como argumento
    pthread_create(&thread, NULL, (void* (*)(void*))worker_wait_for_master_requests, worker_request);

    while (get_connections_status())
    {
        wait_query_request();
        query_request->pc = 0;
        list_clean_instructions(query_instructions);

        // Parsear archivo query
        if(parse_file(query_request, query_instructions) != 0) {
            log_error(logger, "Error al parsear query en Worker %d", worker_id);
            break;
        }
        set_query_exit_status(0); // Reiniciar el estado de salida de la query

        log_debug(logger, "Iniciando ejecución de la query %s en Worker %d, PC: %d", query_request->query_name, worker_id, query_request->pc);
        while (get_connections_status())
        {
            t_instruction* instruction = list_get(query_instructions, query_request->pc);
            if (instruction == NULL) {
                log_debug(logger, "No hay más instrucciones para ejecutar en la query %s", query_request->query_name);
                return EXIT_FAILURE;
            }
            // Log Obligatorio "Fetch Instrucción: “## Query <QUERY_ID>: FETCH - Program Counter: <PROGRAM_COUNTER> - <INSTRUCCIÓN>”."
            log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", query_request->query_id, query_request->pc, get_instruction_string(instruction->instruction));
            if(process_instruction(instruction, connections, query_request->query_id, logger) != 0) {
                log_error(logger, "Error al procesar instrucción en Worker %d", worker_id);
                break;
            }
            // Log Obligatorio "Instrucción realizada: “## Query <QUERY_ID>: - Instrucción realizada: <INSTRUCCIÓN>”."
            log_info(logger, "## Query %d: - Instrucción realizada: %s", query_request->query_id, get_instruction_string(instruction->instruction));

            query_request->pc++;
            if(get_query_exit_status() || get_desalojo_status() || get_query_control_disconnected_status()) {

                if (get_query_control_disconnected_status()) {
                    log_warning(logger, "Worker %d: Query Control desconectado durante la ejecución de la query %s", worker_id, query_request->query_name);
                    if (send(connections->socket_master, &ack_code, sizeof(op_code_t), 0) == EXIT_FAILURE) {
                        log_error(logger, "Worker: Error al enviar ACK de desconexión al Master");
                        set_connections_status(0);
                        break;
                    }
                    
                    set_query_control_disconnected_status(0);
                    break;
                } 
                else if(get_desalojo_status())
                {
                    log_debug(logger, "Worker %d: Desalojando la query %s por pedido del Master", worker_id, query_request->query_name);
                    if(send(connections->socket_master, &desalojo_code, sizeof(op_code_t), 0) == -1) {
                        log_error(logger, "Worker %d: Error al notificar al Master sobre cierre de conexión", worker_id);
                        set_connections_status(0);
                        break;
                    }
                                    // Hacemos FLUSH y borramos la memoria
                    if (mm_flush_all(connections, logger) != EXIT_SUCCESS) {
                        log_error(logger, "Error al hacer FLUSH antes de devolver la query al Master");
                        set_connections_status(0);
                        break;
                    }
                    // Log Obligatorio: Desalojo de Query: “## Query <QUERY_ID>: Desalojada por pedido del Master”
                    log_info(logger, "## Query %d: Desalojada por pedido del Master", query_request->query_id);
                    set_desalojo_status(0);
                }
                log_debug(logger, "Devolviendo query %s al Master", query_request->query_name);
                if (serialize_query(connections->socket_master, query_request->query_id, query_request->pc) == EXIT_FAILURE) {
                    log_error(logger, "Error al serializar query para el Master en Worker %d", worker_id);
                    set_connections_status(0);
                }
                break;
            }
        }
        log_debug(logger, "Borrando páginas de la query de la memoria");
        mm_remove_all(query_request->query_id, logger);     
    }

    // Limpiar recursos
    clear_instruction_list(query_instructions);
    worker_close_connections(connections);
    destruir_config_worker();
    log_destroy(logger);

    return 0;
}



