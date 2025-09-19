#include "../../Include/Communication/storage_connection_handler.h"

// Variable global para contar workers conectados (thread-safe con mutex)
static int workers_conectados = 0;
static pthread_mutex_t mutex_workers = PTHREAD_MUTEX_INITIALIZER;

void storage_process_connections(void *args)
{
    t_conexion_args *conexion_args = (t_conexion_args *)args;
    t_log *logger = conexion_args->logger;
    int socket_conexion = conexion_args->socket_conexion;
    free(conexion_args);

    log_debug(logger, "Nueva conexión establecida en socket %d", socket_conexion);

    op_code_t op_code;
    int worker_id = -1;              // Inicializar worker_id
    t_worker_info worker_info = {0}; // Inicializar estructura

    while (socket_conexion != -1)
    {
        // Log para diagnosticar qué datos se están recibiendo
        log_debug(logger, "[DEBUG] Storage esperando op_code en socket %d", socket_conexion);

        if (recv(socket_conexion, &op_code, sizeof(op_code_t), 0) <= 0)
        {
            log_error(logger, "Error al recibir el mensaje del cliente en socket %d, desconectando...", socket_conexion);
            break;
        }

        // Log detallado del op_code recibido
        log_debug(logger, "[DEBUG] Storage recibió op_code: %d (0x%x) en socket %d", op_code, op_code, socket_conexion);

        switch (op_code) // Procesa las conexiones entrantes
        {
        case HANDSHAKEWORKER:
            log_debug(logger, "## Se conecta un Worker");
            worker_id = storage_handle_worker_handshake(logger, socket_conexion);
            if (worker_id != -1)
            {
                log_debug(logger, "Handshake con Worker completado exitosamente");

                // Crear estructura de información del worker
                worker_info.worker_id = worker_id;
                worker_info.socket_conexion = socket_conexion;
                worker_info.logger = logger;

                // Incrementar contador de workers conectados
                pthread_mutex_lock(&mutex_workers);
                workers_conectados++;
                log_debug(logger, "##Se conecta el Worker %d - Cantidad de Workers: %d", worker_id, workers_conectados);
                pthread_mutex_unlock(&mutex_workers);
            }
            else
            {
                log_error(logger, "Error en handshake con Worker");
            }
            break;

        default:
            if (worker_id != -1)
            {
                // Procesar operación del filesystem para worker ya conectado
                if (storage_handle_filesystem_operation(&worker_info, op_code) != 0)
                {
                    log_error(logger, "Error procesando operación %d del Worker %d", op_code, worker_id);
                    // Continuar procesando otras operaciones en lugar de desconectar
                }
            }
            else
            {
                log_warning(logger, "Op_code recibido antes del handshake: %d", op_code);
            }
            break;
        }
    }

    // Manejar desconexión del worker si se había conectado
    if (worker_id != -1)
    {
        storage_handle_worker_disconnect(logger, worker_id, socket_conexion);
    }
    else
    {
        // Cerrar socket al finalizar si no hubo handshake
        close(socket_conexion);
        log_debug(logger, "Conexión cerrada para socket %d", socket_conexion);
    }
}

int storage_handle_worker_handshake(t_log *logger, int socket_conexion)
{
    log_debug(logger, "Procesando handshake con Worker en socket %d", socket_conexion);

    // TODO: Recibir ID del worker del mensaje
    int worker_id;

    if (recv(socket_conexion, &worker_id, sizeof(int), MSG_WAITALL) <= 0)
    {
        log_error(logger, "Error al recibir worker_id");

        return -1;
    }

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
    switch (op_code)
    {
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
