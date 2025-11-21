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

        int socket;
        uint32_t pid;
        uint32_t pc;
        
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
            log_debug(logger, "## Mensaje de ENVIO READ recibido");
            char *file_tag = NULL;
            void *data = NULL;
            uint32_t data_size = 0;
            if (deserialize_read_to_master(socket_conexion, &file_tag, &data, &data_size) == -1) {
                log_error(logger, "Error al deserializar el mensaje de ENVIO READ");
            } else {
                log_debug(logger, "ENVIO READ deserializado: tag=%s, data=%s", file_tag, (char*)data);
                
                //send to query control associated
            }
            log_info(logger,"Envío de lectura de Query a Query Control: “## Se envía un mensaje de lectura de la Query <%i> en el Worker <%i> al Query Control",find_query_assigned_to_worker(socket_conexion),find_worker_by_socket(socket_conexion)->id);
            //buscar el query id y worker id

            if (file_tag) free(file_tag);
            if (data) free(data);
            
        break;

        case END_COMAND:
            log_debug(logger, "## Mensaje de finalización de comando recibido");
            if (deserialize_desalojo(socket_conexion, &pid, &pc) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            socket = find_query_by_pid(pid)->query_socket;
            send_exit_notifications("END COMAND", socket, logger);
            disconect_query_control(socket,socket_conexion, logger);
            log_info(logger,"Finalización de Query en Worker: “## Se terminó la Query <####> en el Worker <####>");//TODO checkear si esto anda bien
            break;
        case TAG_INEXISTENTE:
            log_debug(logger, "## Mensaje de TAG INEXISTENTE recibido");
            if (deserialize_desalojo(socket_conexion, &pid, &pc) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            socket = find_query_by_pid(pid)->query_socket;
            send_exit_notifications("TAG INEXISTENTE", socket, logger);
            disconect_query_control(socket,socket_conexion, logger);  
            break;
        case TAG_PREEXISTENTE:
            log_debug(logger, "## Mensaje de TAG PREEXISTENTE recibido");
            if (deserialize_desalojo(socket_conexion, &pid, &pc) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            socket = find_query_by_pid(pid)->query_socket;
            send_exit_notifications("TAG PREEXISTENTE", socket, logger);
            disconect_query_control(socket,socket_conexion, logger);  
            break;
        case ESPACIO_INSUFICIENTE:
            log_debug(logger, "## Mensaje de ESPACIO INSUFICIENTE recibido");
            if (deserialize_desalojo(socket_conexion, &pid, &pc) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            socket = find_query_by_pid(pid)->query_socket;
            send_exit_notifications("ESPACIO INSUFICIENTE", socket, logger);
            disconect_query_control(socket,socket_conexion, logger);  
            break;
        case ESCRITURA_NO_PERMITIDA:
            log_debug(logger, "## Mensaje de ESCRITURA NO PERMITIDA recibido");
            if (deserialize_desalojo(socket_conexion, &pid, &pc) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            socket = find_query_by_pid(pid)->query_socket;
            send_exit_notifications("ESCRITURA NO PERMITIDA", socket, logger);
            disconect_query_control(socket,socket_conexion, logger);  
            break;
        case LECTURA_O_ESCRITURA_FUERA_DE_LIMITE:
            log_debug(logger, "## Mensaje de LECTURA O ESCRITURA FUERA DE LIMITE recibido");
            if (deserialize_desalojo(socket_conexion, &pid, &pc) == -1) {
                log_error(logger, "Error al deserializar el mensaje de DESALOJO");
                break;
            }
            socket = find_query_by_pid(pid)->query_socket;
            send_exit_notifications("LECTURA O ESCRITURA FUERA DE LIMITE", socket, logger);
            disconect_query_control(socket,socket_conexion, logger);   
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
                add_to_READY_list_without_post(query_desalojo, logger);
                log_info(logger, "## Se desaloja la Query <%i> (%i) del Worker <socket %i> - Motivo: <DESALOJO>", query_desalojo->pid,query_desalojo->prioridad,query_desalojo->socket_worker_asociado);
            } else {
                log_warning(logger, "No se encontró la Query asociada al PID %d para desalojo", pid_desalojo);
            }
            
            unassign_query_from_worker(socket_conexion);
            sem_post_desalojo();
            log_debug(logger, "sem post enviadooooo");
            break;

        case CLOSE_CONNECTION:
            log_debug(logger, "## Mensaje de CIERRE DE CONEXIÓN recibido");
            socket_conexion = -1; // Salir del bucle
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
            log_info(logger, "Desalojo de Query en Worker: “## Se desaloja la Query <%i> (%i) del Worker <%i> - Motivo: <DESCONEXION >", query->pid,query->prioridad,worker->id);
        }
        
        
        remove_worker_by_socket(socket_conexion);
        print_workers_list(logger);
        return;
    }

    // Si no es un Worker, verificar si es un Query Control
    
    disconect_query_control(socket_conexion,find_socket_worker_by_query_socket(socket_conexion) ,logger);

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


void disconect_query_control(int socket_query,int socket_worker, t_log* logger) {
    querys_conectadas_t* query = find_query_by_socket(socket_query);
    if (query != NULL) {
        log_info(logger, "Desconexión de Query Control PID %d en socket %d", query->pid, socket_query);
        if(is_query_in_ready_list(query->pid)){
            remove_from_READY_list_by_pid(query->pid, logger);
            add_to_exit_queue(query, logger);
            log_debug(logger, "Query PID %d removida de READY y agregada a EXIT", query->pid);
        }
        else if(is_query_in_exec_list(query->pid)) {
            remove_from_EXEC_list_by_pid(query->pid, logger);
            //notificar al worker que ejecute la query que hubo un error y libere el worker y despues activar el sts
            add_to_exit_queue(query, logger);
            unassign_query_from_worker(socket_worker);
            sem_post_planificador();
            log_debug(logger, "Query PID %d removida de EXEC y agregada a EXIT", query->pid);
        }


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

int deserialize_read_to_master(int socket_master, char **out_file_tag, void **out_data, uint32_t *out_data_size)
{
    if (!out_file_tag || !out_data || !out_data_size) return -1;

    uint32_t stream_size = 0;
    ssize_t bytes = recv(socket_master, &stream_size, sizeof(uint32_t), MSG_WAITALL);
    if (bytes != (ssize_t)sizeof(uint32_t)) return -1;

    if (stream_size < (uint32_t)(sizeof(uint32_t) + sizeof(uint32_t))) {
        // mínimo: tag_length(uint32_t) + data_length(uint32_t)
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
    uint32_t tag_len = 0;
    memcpy(&tag_len, (uint8_t*)stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    if (offset + tag_len + sizeof(uint32_t) > stream_size) { free(stream); return -1; }

    *out_file_tag = malloc(tag_len + 1);
    if (!*out_file_tag) { free(stream); return -1; }
    if (tag_len > 0) memcpy(*out_file_tag, (uint8_t*)stream + offset, tag_len);
    (*out_file_tag)[tag_len] = '\0';
    offset += tag_len;

    uint32_t data_len = 0;
    memcpy(&data_len, (uint8_t*)stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    if (offset + data_len > stream_size) { free(*out_file_tag); free(stream); return -1; }

    *out_data_size = data_len;
    if (data_len > 0) {
        *out_data = malloc(data_len);
        if (!*out_data) { free(*out_file_tag); free(stream); return -1; }
        memcpy(*out_data, (uint8_t*)stream + offset, data_len);
    } else {
        *out_data = NULL;
    }

    free(stream);
    return 0;
}