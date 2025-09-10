#include "../Include/Communication/storage_connection_handler.h"

// Variable global para contar workers conectados (thread-safe con mutex)
static int workers_conectados = 0;
static pthread_mutex_t mutex_workers = PTHREAD_MUTEX_INITIALIZER;

void storage_process_connections(void *args)
{
    t_conexion_args *conexion_args = (t_conexion_args *)args;
    t_log *logger = conexion_args->logger;
    int socket_conexion = conexion_args->socket_conexion;
    free(conexion_args);

    log_debug(logger, "Nueva conexión de worker establecida en socket %d", socket_conexion);

    // Realizar handshake con el worker
    int worker_id = storage_handle_worker_handshake(logger, socket_conexion);
    if (worker_id == -1) {
        log_error(logger, "Error en handshake con worker, cerrando conexión");
        close(socket_conexion);
        return;
    }

    // Crear estructura de información del worker
    t_worker_info worker_info = {
        .worker_id = worker_id,
        .socket_conexion = socket_conexion,
        .logger = logger
    };

    // Incrementar contador de workers conectados
    pthread_mutex_lock(&mutex_workers);
    workers_conectados++;
    log_info(logger, "##Se conecta el Worker %d - Cantidad de Workers: %d", worker_id, workers_conectados);
    pthread_mutex_unlock(&mutex_workers);

    op_code_t op_code;

    // Loop principal para procesar operaciones del worker
    while (socket_conexion != -1)
    {
        log_debug(logger, "[DEBUG] Storage esperando operación del Worker %d en socket %d", worker_id, socket_conexion);

        if (recv(socket_conexion, &op_code, sizeof(op_code_t), 0) <= 0)
        {
            log_info(logger, "Worker %d se desconectó", worker_id);
            break;
        }

        log_debug(logger, "[DEBUG] Storage recibió op_code: %d (0x%x) del Worker %d", op_code, op_code, worker_id);

        // Procesar la operación del filesystem
        if (storage_handle_filesystem_operation(&worker_info, op_code) != 0) {
            log_error(logger, "Error procesando operación %d del Worker %d", op_code, worker_id);
            // Continuar procesando otras operaciones en lugar de desconectar
        }
    }

    // Manejar desconexión del worker
    storage_handle_worker_disconnect(logger, worker_id, socket_conexion);
}

int storage_handle_worker_handshake(t_log *logger, int socket_conexion)
{
    log_debug(logger, "Procesando handshake con Worker en socket %d", socket_conexion);

    op_code_t op_code;
    if (recv(socket_conexion, &op_code, sizeof(op_code_t), 0) <= 0) {
        log_error(logger, "Error al recibir handshake del worker");
        return -1;
    }

    if (op_code != HANDSHAKEWORKER) {
        log_error(logger, "Op_code de handshake inválido recibido: %d", op_code);
        return -1;
    }

    // TODO: Recibir ID del worker del mensaje
    // Por ahora, generar un ID simple basado en el socket
    int worker_id = socket_conexion % 1000; // ID temporal basado en socket

    log_debug(logger, "Handshake con Worker %d completado", worker_id);

    // TODO: Enviar confirmación de handshake al worker
    // TODO: Enviar información del filesystem (tamaño de bloque, etc.)

    return worker_id;
}

int storage_handle_filesystem_operation(t_worker_info *worker_info, op_code_t op_code)
{
    t_log *logger = worker_info->logger;
    int worker_id = worker_info->worker_id;

    log_debug(logger, "Procesando operación del filesystem %d para Worker %d", op_code, worker_id);

    // TODO: Implementar operaciones específicas del filesystem
    switch (op_code) {
        case HANDSHAKEWORKER:
            // Ya manejado en handshake
            break;
        default:
            log_warning(logger, "Operación del filesystem no implementada: %d", op_code);
            // TODO: Implementar operaciones:
            // - CREATE_FILE
            // - TRUNCATE_FILE
            // - WRITE_BLOCK
            // - READ_BLOCK
            // - TAG_FILE
            // - COMMIT_FILE
            // - DELETE_FILE
            break;
    }

    return 0;
}

void storage_handle_worker_disconnect(t_log *logger, int worker_id, int socket_conexion)
{
    // Decrementar contador de workers conectados
    pthread_mutex_lock(&mutex_workers);
    workers_conectados--;
    log_info(logger, "##Se desconecta el Worker %d - Cantidad de Workers: %d", worker_id, workers_conectados);
    pthread_mutex_unlock(&mutex_workers);

    // Cerrar socket
    close(socket_conexion);
    log_debug(logger, "Conexión cerrada para Worker %d (socket %d)", worker_id, socket_conexion);
}
