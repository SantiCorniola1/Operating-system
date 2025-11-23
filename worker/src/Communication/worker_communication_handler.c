#include "../Include/Communication/worker_communication_handler.h"

int worker_wait_for_master_requests(t_worker_request* worker_request)
{
    t_log* logger = worker_request->logger;
    int socket_master = worker_request->socket_master;


    log_debug(logger, "Worker: Esperando solicitudes del Master...");
    op_code_t op_code;

    while (get_connections_status())
    {
        
        if (recv(socket_master, &op_code, sizeof(op_code_t), 0) <= 0) {
            log_error(logger, "Worker: Error al recibir op_code del Master o conexión cerrada");
            break;
        }
        log_debug(logger, "Worker: Op_code %d recibido del Master", op_code);

        // Aquí se pueden manejar diferentes tipos de solicitudes según el op_code
        switch (op_code) {
            case QUERY_REQUEST:
                log_debug(logger, "Worker: Solicitud de query recibida del Master");
                if (deserialize_query(worker_request->query_request, worker_request->socket_master) == EXIT_FAILURE) {
                    log_error(logger, "Worker: Error al deserializar la query recibida del Master");
                    set_connections_status(0);
                    break;
                }
                signal_query_request();
                // Log Obligatorio ## Query <QUERY_ID>: Se recibe la Query. El path de operaciones es: <PATH_QUERY>
                log_info(logger, "Query %d: Se recibe la Query. El path de operaciones es: %s", 
                         worker_request->query_request->query_id, 
                         worker_request->query_request->query_name);        
                break;
            case DESALOJO:
                log_warning(logger, "Worker: Solicitud de desalojo recibida del Master, PID: %d, PC: %d", worker_request->query_request->query_id, worker_request->query_request->pc);
                set_desalojo_status(1); // Indicar que la query debe finalizar
                break;
            case DISCONNECT:
                log_warning(logger, "Worker: Solicitud de desconexión recibida del Master");
                // Enviar ACK de desconexión al Master
                op_code_t ack_code = DISCONNECT_ACK;
                if (send(socket_master, &ack_code, sizeof(op_code_t), 0) == EXIT_FAILURE) {
                    log_error(logger, "Worker: Error al enviar ACK de desconexión al Master");
                } else {
                    log_debug(logger, "Worker: ACK de desconexión enviado al Master");
                }
                //set_connections_status(0); // Indicar que se debe cerrar la conexión
                break;
            default:
                log_warning(logger, "Worker: Op_code desconocido recibido del Master: %d", op_code);
                break;
        }
        
    }
    return EXIT_SUCCESS;
}

int worker_send_to_storage(t_worker_connections* connections, op_code_t op_code, void* data, size_t data_size)
{
    t_log* logger = connections->logger;
    int worker_id = connections->worker_id;
    int socket_storage = connections->socket_storage;

    log_debug(logger, "Worker %d: Enviando operación %d al Storage", worker_id, op_code);

    // Enviar op_code
    if (send(socket_storage, &op_code, sizeof(op_code_t), 0) == EXIT_FAILURE) {
        log_error(logger, "Worker %d: Error al enviar op_code al Storage", worker_id);
        return EXIT_FAILURE;
    }

    // Enviar datos si los hay
    if (data != NULL && data_size > 0) {
        if (send(socket_storage, data, data_size, 0) == EXIT_FAILURE) {
            log_error(logger, "Worker %d: Error al enviar datos al Storage", worker_id);
            return EXIT_FAILURE;
        }
    }

    // Recibo tamaño de bloque


    log_debug(logger, "Worker %d: Operación enviada exitosamente al Storage", worker_id);
    return EXIT_SUCCESS;
}

int worker_send_to_master(t_worker_connections* connections, int query_id, op_code_t response_type, void* data, size_t data_size)
{
    t_log* logger = connections->logger;
    int worker_id = connections->worker_id;
    int socket_master = connections->socket_master;

    log_debug(logger, "Worker %d: Enviando respuesta tipo %d al Master para Query %d", worker_id, response_type, query_id);

    // Enviar response_type
    if (send(socket_master, &response_type, sizeof(op_code_t), 0) == EXIT_FAILURE) {
        log_error(logger, "Worker %d: Error al enviar response_type al Master", worker_id);
        return EXIT_FAILURE;
    }

    // Enviar query_id
    if (send(socket_master, &query_id, sizeof(int), 0) == EXIT_FAILURE) {
        log_error(logger, "Worker %d: Error al enviar query_id al Master", worker_id);
        return EXIT_FAILURE;
    }

    // Enviar datos si los hay
    if (data != NULL && data_size > 0) {
        if (send(socket_master, data, data_size, 0) == EXIT_FAILURE) {
            log_error(logger, "Worker %d: Error al enviar datos al Master", worker_id);
            return EXIT_FAILURE;
        }
    }

    log_debug(logger, "Worker %d: Respuesta enviada exitosamente al Master", worker_id);
    return EXIT_SUCCESS;
}

int worker_handshake_storage(int socket_storage, int worker_id, t_log* logger)
{
    log_debug(logger, "Worker %d: Realizando handshake con Storage", worker_id);

    // Enviar handshake op_code
    op_code_t handshake = HANDSHAKEWORKER;
    if (send(socket_storage, &handshake, sizeof(op_code_t), 0) == EXIT_FAILURE) {
        log_error(logger, "Worker %d: Error al enviar handshake al Storage", worker_id);
        return EXIT_FAILURE;
    }

    // TODO: Enviar worker_id al Storage
    if (send(socket_storage, &worker_id, sizeof(int), 0) == EXIT_FAILURE) {
        log_error(logger, "Worker %d: Error al enviar worker_id al Storage", worker_id);
        return EXIT_FAILURE;
    }

    // TODO: Recibir confirmación y información del Storage (tamaño de bloque, etc.)

    log_debug(logger, "Worker %d: Handshake con Storage completado", worker_id);
    return EXIT_SUCCESS;
}

int worker_handshake_master(int socket_master, int worker_id, t_log* logger)
{
    log_debug(logger, "Worker %d: Realizando handshake con Master", worker_id);

    // Enviar handshake op_code
    op_code_t handshake = HANDSHAKEWORKER;
    if (send(socket_master, &handshake, sizeof(op_code_t), 0) == EXIT_FAILURE) {
        log_error(logger, "Worker %d: Error al enviar handshake al Master", worker_id);
        return EXIT_FAILURE;
    }

    // Enviar worker_id al Master
    if (send(socket_master, &worker_id, sizeof(int), 0) == EXIT_FAILURE) {
        log_error(logger, "Worker %d: Error al enviar worker_id al Master", worker_id);
        return EXIT_FAILURE;
    }

    // TODO: Recibir confirmación del Master

    log_debug(logger, "Worker %d: Handshake con Master completado", worker_id);
    return EXIT_SUCCESS;
}

int worker_receive_tam_bloque(int socket_storage, t_log* logger, int worker_id)
{
    log_debug(logger, "Worker %d: Esperando recibir tamaño de bloque desde Storage", worker_id);
    uint32_t tam_bloque;
    if (recv(socket_storage, &tam_bloque, sizeof(uint32_t), 0) <= 0) {
        log_error(logger, "Worker %d: Error al recibir tamaño de bloque desde Storage", worker_id);
        return EXIT_FAILURE;
    }
    set_config_tam_bloque(tam_bloque);
    log_info(logger, "Worker %d: Tamaño de bloque recibido desde Storage: %u bytes", worker_id, tam_bloque);
    return EXIT_SUCCESS;
}