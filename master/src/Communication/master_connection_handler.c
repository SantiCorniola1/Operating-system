#include "../Include/Communication/master_connection_handler.h"



void master_process_connections(void *args)
{
    t_conexion_args *conexion_args = (t_conexion_args *)args;
    t_log *logger = conexion_args->logger;
    int socket_conexion = conexion_args->socket_conexion;
    sem_t sem_ack = conexion_args->sem_ack;
    free(conexion_args);

    log_debug(logger, "Nueva conexión establecida en socket %d", socket_conexion);

    op_code_t op_code;

    while (socket_conexion != -1)
    {
        // Log para diagnosticar qué datos se están recibiendo
        log_debug(logger, "[DEBUG] Master esperando op_code en socket %d", socket_conexion);

        int socket;
        uint32_t pid;
        uint32_t pc;
        
        if (recv(socket_conexion, &op_code, sizeof(op_code_t), 0) <= 0)
        {
            log_error(logger, "Error al recibir el mensaje del cliente en socket %d, desconectando...", socket_conexion);
            handle_disconnection(socket_conexion, logger, sem_ack);
            break;
        }

        // Log detallado del op_code recibido
        log_debug(logger, "[DEBUG] Master recibió op_code: %d (0x%x) en socket %d", op_code, op_code, socket_conexion);

        switch (op_code) // Procesa las conexiones entrantes
        {
        case HANDSHAKEQC:
            log_debug(logger, "## Se conecta un Query Control");
            if (master_handle_query_control_handshake(logger, socket_conexion) == 0)
            {
                log_debug(logger, "Handshake con Query Control completado exitosamente");
            }
            else
            {
                log_error(logger, "Error en handshake con Query Control");
            }
            break;

        case HANDSHAKEWORKER:
            log_debug(logger, "## Se conecta un Worker");
            if (master_handle_worker_handshake(logger, socket_conexion) == 0)
            {
                log_debug(logger, "Handshake con Worker completado exitosamente");
            }
            else
            {
                log_error(logger, "Error en handshake con Worker");
            }
            break;

        case ENVIO_READ:
            if(resend_package_to_query_control(find_query_by_pid(find_query_assigned_to_worker(socket_conexion))->query_socket, socket_conexion,logger) != EXIT_SUCCESS)
            {
                log_error(logger, "Murio");
                return -1;
            }
            log_info(logger,"Envío de lectura de Query a Query Control: “## Se envía un mensaje de lectura de la Query <%i> en el Worker <%i> al Query Control",find_query_assigned_to_worker(socket_conexion),find_worker_by_socket(socket_conexion)->id);
            
        break;

        case END_COMAND:
            log_debug(logger, "## Mensaje de finalización de comando recibido");
            if (deserialize_desalojo(socket_conexion, &pid, &pc) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            socket = find_query_by_pid(pid)->query_socket;
            disconect_query_control2(socket,socket_conexion, logger);
            send_exit_notifications("END COMAND", socket, logger);  
            
            log_info(logger,"Finalización de Query en Worker: “## Se terminó la Query <%i> en el Worker <%i>",pid,find_worker_by_socket(socket_conexion)->id);
            break;
        case TAG_INEXISTENTE:
            log_debug(logger, "## Mensaje de TAG INEXISTENTE recibido");
            if (deserialize_desalojo(socket_conexion, &pid, &pc) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            socket = find_query_by_pid(pid)->query_socket;
            disconect_query_control2(socket,socket_conexion, logger); 
            send_exit_notifications("TAG INEXISTENTE", socket, logger);
            log_info(logger,"Finalización de Query en Worker: “## Se terminó la Query <%i> en el Worker <%i>",pid,find_worker_by_socket(socket_conexion)->id); 
            break;
        case TAG_PREEXISTENTE:
            log_debug(logger, "## Mensaje de TAG PREEXISTENTE recibido");
            if (deserialize_desalojo(socket_conexion, &pid, &pc) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            socket = find_query_by_pid(pid)->query_socket;
            disconect_query_control2(socket,socket_conexion, logger); 
            send_exit_notifications("TAG PREEXISTENTE", socket, logger);
            
            log_info(logger,"Finalización de Query en Worker: “## Se terminó la Query <%i> en el Worker <%i>",pid,find_worker_by_socket(socket_conexion)->id); 
            break;
        case FILE_PREEXISTENTE:
            log_debug(logger, "## Mensaje de FILE PREEXISTENTE recibido");
            if (deserialize_desalojo(socket_conexion, &pid, &pc) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            socket = find_query_by_pid(pid)->query_socket;
            disconect_query_control2(socket,socket_conexion, logger); 
            send_exit_notifications("FILE PREEXISTENTE", socket, logger);
            
            log_info(logger,"Finalización de Query en Worker: “## Se terminó la Query <%i> en el Worker <%i>",pid,find_worker_by_socket(socket_conexion)->id); 
            break;
        case ESPACIO_INSUFICIENTE:
            log_debug(logger, "## Mensaje de ESPACIO INSUFICIENTE recibido");
            if (deserialize_desalojo(socket_conexion, &pid, &pc) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            socket = find_query_by_pid(pid)->query_socket;
            disconect_query_control2(socket,socket_conexion, logger); 
            send_exit_notifications("ESPACIO INSUFICIENTE", socket, logger);
            
            log_info(logger,"Finalización de Query en Worker: “## Se terminó la Query <%i> en el Worker <%i>",pid,find_worker_by_socket(socket_conexion)->id);
            break;
        case ESCRITURA_NO_PERMITIDA:
            log_debug(logger, "## Mensaje de ESCRITURA NO PERMITIDA recibido");
            if (deserialize_desalojo(socket_conexion, &pid, &pc) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            log_debug(logger, "ESCRITURA NO PERMITIDA para PID %d con PC %d", pid, pc);
            socket = find_query_by_pid(pid)->query_socket;
            disconect_query_control2(socket,socket_conexion, logger);  
            send_exit_notifications("ESCRITURA NO PERMITIDA", socket, logger);
           
            log_info(logger,"Finalización de Query en Worker: “## Se terminó la Query <%i> en el Worker <%i>",pid,find_worker_by_socket(socket_conexion)->id);
            break;
        case LECTURA_O_ESCRITURA_FUERA_DE_LIMITE:
            log_debug(logger, "## Mensaje de LECTURA O ESCRITURA FUERA DE LIMITE recibido");
            if (deserialize_desalojo(socket_conexion, &pid, &pc) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            log_debug(logger, "LECTURA O ESCRITURA FUERA DE LIMITE para PID %d con PC %d", pid, pc);
            socket = find_query_by_pid(pid)->query_socket;
            disconect_query_control2(socket,socket_conexion, logger); 
            send_exit_notifications("LECTURA O ESCRITURA FUERA DE LIMITE", socket, logger);
           
            log_info(logger,"Finalización de Query en Worker: “## Se terminó la Query <%i> en el Worker <%i>",pid,find_worker_by_socket(socket_conexion)->id); 
            break;
        case DESALOJO:
            log_debug(logger, "## Mensaje de DESALOJO recibido");
            //hacer recv del pid y pc y mover el proceso a ready cambiando su pc
            uint32_t pid_desalojo;
            uint32_t pc_desalojo;
            if (deserialize_desalojo(socket_conexion, &pid_desalojo, &pc_desalojo) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            log_debug(logger, "DESALOJO recibido para PID %d con PC %d", pid_desalojo, pc_desalojo);
            querys_conectadas_t* query_desalojo = find_query_by_pid(pid_desalojo);
            remove_from_EXEC_list_by_pid(pid_desalojo, logger);
            if (query_desalojo != NULL) {
                query_desalojo->pc = pc_desalojo;
                log_info(logger, "## Se desaloja la Query <%i> (%i) del Worker <socket %i> - Motivo: <DESALOJO>", query_desalojo->pid,query_desalojo->prioridad,query_desalojo->socket_worker_asociado);
                add_to_READY_list_without_post(query_desalojo, logger);
            } else {
                log_warning(logger, "No se encontró la Query asociada al PID %d para desalojo", pid_desalojo);
            }
            
            unassign_query_from_worker(socket_conexion);
            sem_post_desalojo();
            log_debug(logger, "sem post enviadooooo");
            break;
        case DISCONNECT_ACK:
            log_debug(logger, "## Mensaje de DISCONNECT_ACK recibido");
            sem_post(&sem_ack);
            log_debug(logger, "sem post ack enviadooooo");
            break;

        case CLOSE_CONNECTION:
            log_debug(logger, "## Mensaje de CIERRE DE CONEXIÓN recibido");
            close(socket_conexion);
            log_debug(logger, "Conexión cerrada para socket %d", socket_conexion);
            return;
            
        default:
            log_warning(logger, "Op_code desconocido recibido: %d", op_code);
            break;
        }
    }

    //if(socket_conexion == -1) {
    //    handle_disconnection(socket_conexion, logger, sem_ack);
    //}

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



querys_conectadas_t* new_query = add_to_query_control_connected_list(socket_conexion, prioridad, query_name);
//printf("New Query added with PID %d\n", new_query->pid);
add_to_READY_list(new_query, logger);
post_sem_aging();
log_info(logger, "Conexión de Query Control: “## Se conecta un Query Control para ejecutar la Query <%s> con prioridad <%i> - Id asignado: <%i>. Nivel multiprocesamiento <%i>”", //TODO completar
         query_name, prioridad,new_query->pid,count_query_control_connected_list());
print_query_control_connected_list(logger);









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

    
    add_to_workers_list(socket_conexion, worker_id);
    print_workers_list(logger);
    log_info(logger, "Conexión de Worker: “## Se conecta el Worker <%i> - Cantidad total de Workers: <%i>”", worker_id,count_workers());
   

    log_debug(logger, "Handshake con Worker completado");
    return 0;
}


void handle_disconnection(int socket_conexion, t_log* logger,sem_t sem_ack) {
    // Primero, verificar si es un Worker
    workers_conectados_t* worker = find_worker_by_socket(socket_conexion);
    if (worker != NULL) {
        log_info(logger, "Desconexión de Worker ID %d en socket %d", worker->id, socket_conexion);
        
        querys_conectadas_t* query = worker->assigned_query != -1 ? find_query_by_pid(worker->assigned_query) : NULL;
        if (query != NULL) {
            // La query estaba en ejecución, moverla a EXIT
             log_info(logger,"Desconexión de Worker: “## Se desconecta el Worker <%i> - Se finaliza la Query <%i> - Cantidad total de Workers: <%i> ”",
                 worker->id, worker->assigned_query, count_workers());
            
            remove_from_EXEC_list_by_pid(query->pid, logger);
            add_to_exit_queue(query, logger);
            disconect_query_control2(query->query_socket,socket_conexion, logger); 
            send_exit_notifications("DESCONEXION DE WORKER", query->query_socket, logger);
            log_info(logger, "Desalojo de Query en Worker: “## Se desaloja la Query <%i> (%i) del Worker <%i> - Motivo: <DESCONEXION>", query->pid,query->prioridad,worker->id);

        }
        
        
        remove_worker_by_socket(socket_conexion);
       
        print_workers_list(logger);
        return;
    }

    // Si no es un Worker, verificar si es un Query Control
    
    disconect_query_control(socket_conexion,find_socket_worker_by_query_socket(socket_conexion) ,logger,sem_ack);

    log_warning(logger, "Desconexión en socket %d que no corresponde a Worker ni Query Control conocidos", socket_conexion);
}

void send_exit_notifications(char* mensaje,int socket ,t_log* logger) {
    int msg_size = strlen(mensaje) + 1; // +1 para el carácter nulo

    op_code_t op_code = DISC;
    if(send(socket, &op_code, sizeof(op_code_t), MSG_NOSIGNAL) == -1) {
        log_error(logger, "Error al enviar op_code de exit");
        return;
    }

    if (send(socket, &msg_size, sizeof(int), MSG_NOSIGNAL) == -1) {
        log_error(logger, "Error al enviar tamaño del mensaje de exit");
        return;
    }

    if (send(socket, mensaje, msg_size, MSG_NOSIGNAL) == -1) {
        log_error(logger, "Error al enviar mensaje de exit");
        return;
    }

    log_debug(logger, "Notificación de exit enviada: %s", mensaje);
}


void disconect_query_control(int socket_query,int socket_worker, t_log* logger, sem_t sem_ack) { // ESTO PUEDE DAR ERROES
    querys_conectadas_t* query = find_query_by_socket(socket_query);
    log_debug(logger, "ENTRA POR DISCONECT QUERY CONTROL 1 %d", socket_query);
    if (query != NULL) {
        log_info(logger,"Desconexión de Query Control: “## Se desconecta un Query Control. Se finaliza la Query <%i> con prioridad <%i>. Nivel multiprocesamiento <%i>”",query->pid,query->prioridad,count_query_control_connected_list());//todo completar esto
        if(is_query_in_ready_list(query->pid)){
            remove_from_READY_list_by_pid(query->pid, logger);
            add_to_exit_queue(query, logger);
            log_debug(logger, "Query PID %d removida de READY y agregada a EXIT", query->pid);
        }
        else if(is_query_in_exec_list(query->pid)) {
            remove_from_EXEC_list_by_pid(query->pid, logger);
            
            op_code_t op_code = DISCONNECT;
            if (send(socket_worker, &op_code, sizeof(op_code_t), MSG_NOSIGNAL) == -1) {
                log_error(logger, "Error al notificar al Worker sobre la desconexión de Query Control");
            } else {
                log_debug(logger, "Notificación de desconexión enviada al Worker en socket %d", socket_worker);
            }
          
            sem_wait(&sem_ack);

            add_to_exit_queue(query, logger);
            unassign_query_from_worker(socket_worker);
            sem_post_planificador();
            log_debug(logger, "Query PID %d removida de EXEC y agregada a EXIT", query->pid);
        }


        print_query_control_connected_list(logger);
        
        return;
    }
}

void disconect_query_control2(int socket_query,int socket_worker, t_log* logger) {
    querys_conectadas_t* query = find_query_by_socket(socket_query);
    log_debug(logger, "ENTRA POR DISCONNECT QUERY CONTROL 2 %d", socket_query);
    if (query != NULL) {
        log_info(logger,"Desconexión de Query Control: “## Se desconecta un Query Control. Se finaliza la Query <%i> con prioridad <%i>. Nivel multiprocesamiento <%i>”",query->pid,query->prioridad,count_query_control_connected_list());//todo completar esto
            log_debug(logger, "Desconexión de Query Control en EXEC para PID %d", query->pid);
            remove_from_EXEC_list_by_pid(query->pid, logger);
            add_to_exit_queue(query, logger);
            unassign_query_from_worker(socket_worker);
            sem_post_planificador();
            log_debug(logger, "Query PID %d removida de EXEC y agregada a EXIT", query->pid);
        


        print_query_control_connected_list(logger);
        
        return;
    }
}




int deserialize_desalojo(int socket_master, uint32_t *out_pid, uint32_t *out_pc)
{
    if (out_pid == NULL || out_pc == NULL) return -1;

    uint32_t stream_size = 0;
    ssize_t bytes = recv(socket_master, &stream_size, sizeof(uint32_t), MSG_WAITALL);
    if (bytes != sizeof(uint32_t)) {
        return -1;
    }

    if (stream_size < sizeof(uint32_t) * 2) {
        // paquete inválido
        return -1;
    }

    void *stream = malloc(stream_size);
    if (!stream) return -1;

    bytes = recv(socket_master, stream, stream_size, MSG_WAITALL);
    if (bytes != (ssize_t)stream_size) {
        free(stream);
        return -1;
    }

    uint32_t offset = 0;
    memcpy(out_pid, (uint8_t*)stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(out_pc, (uint8_t*)stream + offset, sizeof(uint32_t));

    free(stream);
    return 0;
}



int resend_package_to_query_control(int socket_query_control, int socket_worker, t_log* logger) {

    if (socket_query_control == -1) {
        log_error(logger, "Socket de Query Control inválido");
        return EXIT_FAILURE;
    }
    if(socket_worker == -1) {
        log_error(logger, "Socket de Worker inválido");
        return EXIT_FAILURE;
    }
    

    t_paquete* paquete = malloc(sizeof(t_paquete));
    if (paquete == NULL) {
        log_error(logger, "Error al asignar memoria para el paquete del Worker");
        return EXIT_FAILURE;
    }

    paquete->buffer = malloc(sizeof(t_buffer));
    if (paquete->buffer == NULL) {
        log_error(logger, "Error al asignar memoria para el buffer del Worker");
        free(paquete);
        return EXIT_FAILURE;
    }

    paquete->op_code = ENVIO_READ;

    // Recibir tamaño del stream
    if(recv(socket_worker, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) <= 0) {
        log_error(logger, "Error al recibir tamaño del stream del Worker");
        return EXIT_FAILURE;
    }

    // Recibir stream
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (paquete->buffer->stream == NULL) {
        log_error(logger, "Error al asignar memoria para el stream del Worker");
        return EXIT_FAILURE;
    }
    
    if(recv(socket_worker, paquete->buffer->stream, paquete->buffer->stream_size, 0) <= 0) {
        log_error(logger, "Error al recibir stream del Worker");
        free(paquete->buffer->stream);
        return EXIT_FAILURE;
    }

    // Enviar op_code
    if (send(socket_query_control, &(paquete->op_code), sizeof(op_code_t), MSG_NOSIGNAL) == -1) {
        log_error(logger, "Error al reenviar op_code al Query Control");
        return EXIT_FAILURE;
    }

    // Enviar tamaño del stream
    if (send(socket_query_control, &(paquete->buffer->stream_size), sizeof(uint32_t), MSG_NOSIGNAL) == -1) {
        log_error(logger, "Error al reenviar tamaño del stream al Query Control");
        return EXIT_FAILURE;
    }

    // Enviar stream
    if (send(socket_query_control, paquete->buffer->stream, paquete->buffer->stream_size, MSG_NOSIGNAL) == -1) {
        log_error(logger, "Error al reenviar stream al Query Control");
        return EXIT_FAILURE;
    }

    log_debug(logger, "Paquete reenviado exitosamente al Query Control en socket %d", socket_query_control);
    return EXIT_SUCCESS;
}