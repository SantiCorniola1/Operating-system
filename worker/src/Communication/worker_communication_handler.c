#include "../Include/Communication/worker_communication_handler.h"

// void* worker_handle_master_communication(void* connections_ptr)
// {
//     t_worker_connections* connections = (t_worker_connections*)connections_ptr;
//     t_log* logger = connections->logger;
//     int worker_id = connections->worker_id;
//     int socket_master = connections->socket_master;

//     log_debug(logger, "Worker %d: Iniciando hilo de comunicación con Master", worker_id);

//     op_code_t op_code;

//     while (socket_master != -1) {
//         log_debug(logger, "Worker %d: Esperando mensaje del Master", worker_id);

//         if (recv(socket_master, &op_code, sizeof(op_code_t), 0) <= 0) {
//             log_error(logger, "Worker %d: Error al recibir mensaje del Master, desconectando...", worker_id);
//             break;
//         }

//         log_debug(logger, "Worker %d: Recibió op_code %d del Master", worker_id, op_code);

//         switch (op_code) {
//             // TODO: Implementar manejo de diferentes tipos de mensajes del Master
//             // - Ejecución de query
//             // - Desalojo de query
//             // - Solicitud de estado
//             default:
//                 log_warning(logger, "Worker %d: Op_code no reconocido del Master: %d", worker_id, op_code);
//                 break;
//         }
//     }

//     log_debug(logger, "Worker %d: Finalizando comunicación con Master", worker_id);
//     return NULL;
// }

// int worker_process_query(t_worker_connections* connections, int query_id, char* query_path, int program_counter)
// {
//     t_log* logger = connections->logger;
//     int worker_id = connections->worker_id;

//     log_info(logger, "## Query %d: Se recibe la Query. El path de operaciones es: %s", query_id, query_path);

//     // TODO: Implementar procesamiento de query
//     // 1. Leer archivo de query desde query_path
//     // 2. Parsear instrucciones desde program_counter
//     // 3. Ejecutar instrucciones una por una
//     // 4. Comunicarse con Storage para operaciones de filesystem
//     // 5. Enviar resultados al Master

//     log_debug(logger, "Worker %d: Procesando Query %d desde PC %d", worker_id, query_id, program_counter);

//     // Placeholder: simular procesamiento exitoso
//     return 0;
// }

int worker_send_to_storage(t_worker_connections* connections, op_code_t op_code, void* data, size_t data_size)
{
    t_log* logger = connections->logger;
    int worker_id = connections->worker_id;
    int socket_storage = connections->socket_storage;

    log_debug(logger, "Worker %d: Enviando operación %d al Storage", worker_id, op_code);

    // Enviar op_code
    if (send(socket_storage, &op_code, sizeof(op_code_t), 0) == -1) {
        log_error(logger, "Worker %d: Error al enviar op_code al Storage", worker_id);
        return -1;
    }

    // Enviar datos si los hay
    if (data != NULL && data_size > 0) {
        if (send(socket_storage, data, data_size, 0) == -1) {
            log_error(logger, "Worker %d: Error al enviar datos al Storage", worker_id);
            return -1;
        }
    }

    log_debug(logger, "Worker %d: Operación enviada exitosamente al Storage", worker_id);
    return 0;
}

int worker_send_to_master(t_worker_connections* connections, int query_id, op_code_t response_type, void* data, size_t data_size)
{
    t_log* logger = connections->logger;
    int worker_id = connections->worker_id;
    int socket_master = connections->socket_master;

    log_debug(logger, "Worker %d: Enviando respuesta tipo %d al Master para Query %d", worker_id, response_type, query_id);

    // Enviar response_type
    if (send(socket_master, &response_type, sizeof(op_code_t), 0) == -1) {
        log_error(logger, "Worker %d: Error al enviar response_type al Master", worker_id);
        return -1;
    }

    // Enviar query_id
    if (send(socket_master, &query_id, sizeof(int), 0) == -1) {
        log_error(logger, "Worker %d: Error al enviar query_id al Master", worker_id);
        return -1;
    }

    // Enviar datos si los hay
    if (data != NULL && data_size > 0) {
        if (send(socket_master, data, data_size, 0) == -1) {
            log_error(logger, "Worker %d: Error al enviar datos al Master", worker_id);
            return -1;
        }
    }

    log_debug(logger, "Worker %d: Respuesta enviada exitosamente al Master", worker_id);
    return 0;
}

int worker_handshake_storage(int socket_storage, int worker_id, t_log* logger)
{
    log_debug(logger, "Worker %d: Realizando handshake con Storage", worker_id);

    // Enviar handshake op_code
    op_code_t handshake = HANDSHAKEWORKER;
    if (send(socket_storage, &handshake, sizeof(op_code_t), 0) == -1) {
        log_error(logger, "Worker %d: Error al enviar handshake al Storage", worker_id);
        return -1;
    }

    // TODO: Enviar worker_id al Storage
    if (send(socket_storage, &worker_id, sizeof(int), 0) == -1) {
        log_error(logger, "Worker %d: Error al enviar worker_id al Storage", worker_id);
        return -1;
    }

    // TODO: Recibir confirmación y información del Storage (tamaño de bloque, etc.)

    log_debug(logger, "Worker %d: Handshake con Storage completado", worker_id);
    return 0;
}

int worker_handshake_master(int socket_master, int worker_id, t_log* logger)
{
    log_debug(logger, "Worker %d: Realizando handshake con Master", worker_id);

    // Enviar handshake op_code
    op_code_t handshake = HANDSHAKEWORKER;
    if (send(socket_master, &handshake, sizeof(op_code_t), 0) == -1) {
        log_error(logger, "Worker %d: Error al enviar handshake al Master", worker_id);
        return -1;
    }

    // Enviar worker_id al Master
    if (send(socket_master, &worker_id, sizeof(int), 0) == -1) {
        log_error(logger, "Worker %d: Error al enviar worker_id al Master", worker_id);
        return -1;
    }

    // TODO: Recibir confirmación del Master

    log_debug(logger, "Worker %d: Handshake con Master completado", worker_id);
    return 0;
}
