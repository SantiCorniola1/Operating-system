#include "../Include/Communication/master_connection_handler.h"


void master_process_connections(void *args)
{
    t_conexion_args *conexion_args = (t_conexion_args *)args;
    t_log *logger = conexion_args->logger;
    int socket_conexion = conexion_args->socket_conexion;
    free(conexion_args);

    log_debug(logger, "Nueva conexión establecida en socket %d", socket_conexion);

    op_code_t op_code;

    while (socket_conexion != -1)
    {
        // Log para diagnosticar qué datos se están recibiendo
        log_debug(logger, "[DEBUG] Master esperando op_code en socket %d", socket_conexion);

        
        if (recv(socket_conexion, &op_code, sizeof(op_code_t), 0) <= 0)
        {
            log_error(logger, "Error al recibir el mensaje del cliente en socket %d, desconectando...", socket_conexion);
            handle_disconnection(socket_conexion, logger);
            break;
        }

        // Log detallado del op_code recibido
        log_debug(logger, "[DEBUG] Master recibió op_code: %d (0x%x) en socket %d", op_code, op_code, socket_conexion);

        switch (op_code) // Procesa las conexiones entrantes
        {
        case HANDSHAKEQC:
            log_info(logger, "## Se conecta un Query Control");
            if (master_handle_query_control_handshake(logger, socket_conexion) == 0)
            {
                log_info(logger, "Handshake con Query Control completado exitosamente");
            }
            else
            {
                log_error(logger, "Error en handshake con Query Control");
            }
            break;

        case HANDSHAKEWORKER:
            log_info(logger, "## Se conecta un Worker");
            if (master_handle_worker_handshake(logger, socket_conexion) == 0)
            {
                log_info(logger, "Handshake con Worker completado exitosamente");
            }
            else
            {
                log_error(logger, "Error en handshake con Worker");
            }
            break;

        case ENVIO_READ:
            log_debug(logger, "## Mensaje de lectura recibido");
            int msg_size;
            if (recv(socket_conexion, &msg_size, sizeof(int), MSG_WAITALL) <= 0) 
            {
                log_error(logger, "Error al recibir tamaño de query_name");
                return -1;
            }


            char* msg = malloc(msg_size);
            if (!msg) {
                log_error(logger, "Error al reservar memoria para query_name");
                return -1;
            }


            if (recv(socket_conexion, msg, msg_size, MSG_WAITALL) <= 0) {
                log_error(logger, "Error al recibir msg");
                free(msg);
                return -1;
            }

            int query_id = find_query_assigned_to_worker(socket_conexion);

            log_debug(logger, "Mensaje de lectura recibido para Query ID %d: %s", query_id, msg);

            querys_conectadas_t *query = find_query_by_pid(query_id);

            if (query != NULL) {
                
                op_code_t handshake = ENVIO_READ;

                if (send(query->query_socket, &handshake, sizeof(op_code_t), 0) == -1) {
                    log_error(logger, "Error al enviar handshake al Master");
                    return -1;
                }

                
                if (send(query->query_socket, &msg_size, sizeof(int), 0) == -1) {
                    log_error(logger, "Error al enviar tamaño del path de query");
                    return -1;
                }

  
                if (send(query->query_socket, msg, msg_size, 0) == -1) {
                    log_error(logger, "Error al enviar path de query");
                    return -1;
                }
                free(msg);
                log_debug(logger, "Procesando mensaje de lectura para Query PID %d", query->pid);
            } else {
                log_warning(logger, "No se encontró la Query asociada al ID %d", query_id);
            }
        break;

        case END_COMAND:
            log_debug(logger, "## Mensaje de finalización de comando recibido");
            int socket = find_query_assigned_to_worker(socket_conexion);
            send_exit_notifications("END COMAND", socket, logger);
            disconect_query_control(socket, logger);
            break;
        case TAG_INEXISTENTE:
            log_debug(logger, "## Mensaje de TAG INEXISTENTE recibido");
            int socket_tag_inexistente = find_query_assigned_to_worker(socket_conexion);
            send_exit_notifications("TAG INEXISTENTE", socket_tag_inexistente, logger);
            disconect_query_control(socket_tag_inexistente, logger);    
            break;
        case TAG_PREEXISTENTE:
            log_debug(logger, "## Mensaje de TAG PREEXISTENTE recibido");
            int socket_tag_preexistente = find_query_assigned_to_worker(socket_conexion);
            send_exit_notifications("TAG PREEXISTENTE", socket_tag_preexistente, logger);
            disconect_query_control(socket_tag_preexistente, logger);    
            break;
        case ESPACIO_INSUFICIENTE:
            log_debug(logger, "## Mensaje de ESPACIO INSUFICIENTE recibido");
            int socket_espacio_insuficiente = find_query_assigned_to_worker(socket_conexion);
            send_exit_notifications("ESPACIO INSUFICIENTE", socket_espacio_insuficiente, logger);
            disconect_query_control(socket_espacio_insuficiente, logger);    
            break;
        case ESCRITURA_NO_PERMITIDA:
            log_debug(logger, "## Mensaje de ESCRITURA NO PERMITIDA recibido");
            int socket_escritura_no_permitida = find_query_assigned_to_worker(socket_conexion);
            send_exit_notifications("ESCRITURA NO PERMITIDA", socket_escritura_no_permitida, logger);
            disconect_query_control(socket_escritura_no_permitida, logger);    
            break;
        case LECTURA_O_ESCRITURA_FUERA_DE_LIMITE:
            log_debug(logger, "## Mensaje de LECTURA O ESCRITURA FUERA DE LIMITE recibido");
            int socket_lectura_fuera_de_limite = find_query_assigned_to_worker(socket_conexion);
            send_exit_notifications("LECTURA O ESCRITURA FUERA DE LIMITE", socket_lectura_fuera_de_limite, logger);
            disconect_query_control(socket_lectura_fuera_de_limite, logger);    
            break;
        case DESALOJO:
            log_debug(logger, "## Mensaje de DESALOJO recibido");
            //hacer recv del pid y pc y mover el proceso a ready cambiando su pc
            //asignarle nulo al worker en su estructura
            sem_post_planificador();
            break;

        default:
            log_warning(logger, "Op_code desconocido recibido: %d", op_code);
            break;
        }
    }

    if(socket_conexion != -1) {
        handle_disconnection(socket_conexion, logger);
    }

    // Cerrar socket al finalizar
    close(socket_conexion);
    log_debug(logger, "Conexión cerrada para socket %d", socket_conexion);
}

int master_handle_query_control_handshake(t_log *logger, int socket_conexion)
{
int query_size;
int prioridad;

log_debug(logger, "Procesando handshake con Query Control en socket %d", socket_conexion);

// Recibir tamaño del path
if (recv(socket_conexion, &query_size, sizeof(int), MSG_WAITALL) <= 0) {
    log_error(logger, "Error al recibir tamaño de query_name");
    return -1;
}

// Reservar memoria para el path
char* query_name = malloc(query_size);
if (!query_name) {
    log_error(logger, "Error al reservar memoria para query_name");
    return -1;
}

// Recibir el path
if (recv(socket_conexion, query_name, query_size, MSG_WAITALL) <= 0) {
    log_error(logger, "Error al recibir query_name");
    free(query_name);
    return -1;
}

// Recibir la prioridad
if (recv(socket_conexion, &prioridad, sizeof(int), MSG_WAITALL) <= 0) {
    log_error(logger, "Error al recibir prioridad");
    free(query_name);
    return -1;
}

log_debug(logger, "Handshake Query Control - query_size: %i, query_name: %s, prioridad: %i", 
         query_size, query_name, prioridad);

querys_conectadas_t* new_query = add_to_query_control_connected_list(socket_conexion, prioridad, query_name);
printf("New Query added with PID %d\n", new_query->pid);
add_to_READY_list(new_query, logger);
print_query_control_connected_list(logger);

// Ahora podés trabajar con query_name y prioridad
// ... asignar ID, encolar, etc.







free(query_name); // liberalo cuando ya no lo necesites
    return 0;
}

int master_handle_worker_handshake(t_log *logger, int socket_conexion)
{
    int worker_id;
    log_debug(logger, "Procesando handshake con Worker en socket %d", socket_conexion);


    if (recv(socket_conexion, &worker_id, sizeof(int), MSG_WAITALL) < 0) {
    log_error(logger, "Error al recibir prioridad");
    return -1;
}
    log_debug(logger, "Handshake Worker - worker_id: %i", worker_id);

    // TODO: Implementar lógica específica del handshake con Worker
    add_to_workers_list(socket_conexion, worker_id);
    print_workers_list(logger);
    printf("Cantidad de Workers conectados: %d\n", count_workers());
    // - Enviar confirmación al Worker
    // - Iniciar planificación si hay queries pendientes

    log_debug(logger, "Handshake con Worker completado");
    return 0;
}


void handle_disconnection(int socket_conexion, t_log* logger) {
    // Primero, verificar si es un Worker
    workers_conectados_t* worker = find_worker_by_socket(socket_conexion);
    if (worker != NULL) {
        log_info(logger, "Desconexión de Worker ID %d en socket %d", worker->id, socket_conexion);
        querys_conectadas_t* query = worker->assigned_query != -1 ? find_query_by_pid(worker->assigned_query) : NULL;
        if (query != NULL) {
            // La query estaba en ejecución, moverla a EXIT
            remove_from_EXEC_list_by_pid(query->pid, logger);
            add_to_exit_queue(query, logger);
            //TODO: se notificará al Query Control correspondiente.
            log_debug(logger, "Query PID %d removida de EXEC y agregada a EXIT", query->pid);
        }
        
        
        remove_worker_by_socket(socket_conexion);
        print_workers_list(logger);
        return;
    }

    // Si no es un Worker, verificar si es un Query Control
    disconect_query_control(socket_conexion, logger);

    log_warning(logger, "Desconexión en socket %d que no corresponde a Worker ni Query Control conocidos", socket_conexion);
}

void send_exit_notifications(char* mensaje,int socket ,t_log* logger) {
    int msg_size = strlen(mensaje) + 1; // +1 para el carácter nulo

    op_code_t op_code = DISC;
    if(send(socket, &op_code, sizeof(op_code_t), 0) == -1) {
        log_error(logger, "Error al enviar op_code de exit");
        return;
    }

    if (send(socket, &msg_size, sizeof(int), 0) == -1) {
        log_error(logger, "Error al enviar tamaño del mensaje de exit");
        return;
    }

    if (send(socket, mensaje, msg_size, 0) == -1) {
        log_error(logger, "Error al enviar mensaje de exit");
        return;
    }

    log_debug(logger, "Notificación de exit enviada: %s", mensaje);
}


void disconect_query_control(int socket_conexion, t_log* logger) {
    querys_conectadas_t* query = find_query_by_socket(socket_conexion);
    if (query != NULL) {
        log_info(logger, "Desconexión de Query Control PID %d en socket %d", query->pid, socket_conexion);
        if(is_query_in_ready_list(query->pid)){
            remove_from_READY_list_by_pid(query->pid, logger);
            add_to_exit_queue(query, logger);
            log_debug(logger, "Query PID %d removida de READY y agregada a EXIT", query->pid);
        }
        else if(is_query_in_exec_list(query->pid)) {
            remove_from_EXEC_list_by_pid(query->pid, logger);
            //notificar al worker que ejecute la query que hubo un error y libere el worker y despues de eso hacer el add to exit queue capaz esto hacerlo en un case
            add_to_exit_queue(query, logger);
            log_debug(logger, "Query PID %d removida de EXEC y agregada a EXIT", query->pid);
        }


        print_query_control_connected_list(logger);
        return;
    }
}