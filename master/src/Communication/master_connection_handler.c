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

        default:
            log_warning(logger, "Op_code desconocido recibido: %d", op_code);
            break;
        }
    }

    if(socket_conexion != -1) {
        // Si salimos del bucle por error en recv, cerramos el socket
        //aca manejo la desconexion del cliente, checkear si es QC o Worker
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
    log_error(logger, "Error al recibir tamaño de query_path");
    return -1;
}

// Reservar memoria para el path
char* query_path = malloc(query_size);
if (!query_path) {
    log_error(logger, "Error al reservar memoria para query_path");
    return -1;
}

// Recibir el path
if (recv(socket_conexion, query_path, query_size, MSG_WAITALL) <= 0) {
    log_error(logger, "Error al recibir query_path");
    free(query_path);
    return -1;
}

// Recibir la prioridad
if (recv(socket_conexion, &prioridad, sizeof(int), MSG_WAITALL) <= 0) {
    log_error(logger, "Error al recibir prioridad");
    free(query_path);
    return -1;
}

log_debug(logger, "Handshake Query Control - query_size: %i, query_path: %s, prioridad: %i", 
         query_size, query_path, prioridad);

querys_conectadas_t* new_query = add_to_query_control_connected_list(socket_conexion, prioridad, query_path);
printf("New Query added with PID %d\n", new_query->pid);
add_to_ready_queue(new_query, logger);
print_query_control_connected_list(logger);

// Ahora podés trabajar con query_path y prioridad
// ... asignar ID, encolar, etc.







free(query_path); // liberalo cuando ya no lo necesites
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
