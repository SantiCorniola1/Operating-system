#include "../../Include/Communication/storage_connection_handler.h"
#include "../../Include/Communication/storage_message_serialization.h"
#include "../../Include/storage_operation_handlers.h"
#include "../../Include/storage_init.h"
#include "../../Include/storage_config.h"
#include <sys/socket.h>
#include <unistd.h>
#include <pthread.h>

// Variable global para contar workers conectados (thread-safe con mutex)
static int workers_conectados = 0;
static pthread_mutex_t mutex_workers = PTHREAD_MUTEX_INITIALIZER;

// Declaración externa del superblock
extern t_superblock *superblock;

void storage_process_connections(void *args)
{
    t_conexion_args *conexion_args = (t_conexion_args *)args;
    t_log *logger = conexion_args->logger;
    int socket_conexion = conexion_args->socket_conexion;
    free(conexion_args);

    log_debug(logger, "Nueva conexión establecida en socket %d", socket_conexion);

    op_code_t op_code;
    int worker_id = -1;
    t_worker_info worker_info = {0};

    while (socket_conexion != -1)
    {
        log_debug(logger, "[DEBUG] Storage esperando op_code en socket %d", socket_conexion);

        if (recv(socket_conexion, &op_code, sizeof(op_code_t), 0) <= 0)
        {
            log_error(logger, "Error al recibir el mensaje del cliente en socket %d, desconectando...", socket_conexion);
            break;
        }

        log_debug(logger, "[DEBUG] Storage recibió op_code: %d (0x%x) en socket %d", op_code, op_code, socket_conexion);

        switch (op_code)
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

    int worker_id;

    if (recv(socket_conexion, &worker_id, sizeof(int), MSG_WAITALL) <= 0)
    {
        log_error(logger, "Error al recibir worker_id");
        return -1;
    }

    log_debug(logger, "Handshake con Worker %d completado", worker_id);

    if (superblock == NULL && !leer_superblock(config->punto_montaje, logger))
    {
        log_error(logger, "No se pudo leer el superbloque para responder handshake");
        return -1;
    }

    uint32_t block_size = (uint32_t)superblock->block_size;
    if (send(socket_conexion, &block_size, sizeof(uint32_t), 0) <= 0)
    {
        log_error(logger, "Error al enviar block_size al Worker %d", worker_id);
        return -1;
    }

    return worker_id;
}

int storage_handle_filesystem_operation(t_worker_info *worker_info, op_code_t op_code)
{
    t_log *logger = worker_info->logger;
    int worker_id = worker_info->worker_id;

    log_debug(logger, "Procesando operación del filesystem %d para Worker %d", op_code, worker_id);

    switch (op_code)
    {
    case OP_CREATE:
        log_debug(logger, "## Worker %d solicita CREAR archivo", worker_id);
        handle_create_file(worker_info, logger);
        break;

    case OP_TRUNCATE:
    log_debug(logger, "## Worker %d solicita TRUNCAR archivo", worker_id);
        handle_truncate_file(worker_info, logger);
        break;

    case OP_WRITE:
    case OP_WRITE_BLOCK:
        log_debug(logger, "## Worker %d solicita ESCRIBIR archivo", worker_id);
        handle_write_file(worker_info, logger);
        break;

    case OP_READ:
    case OP_READ_BLOCK:
    log_debug(logger, "## Worker %d solicita LEER archivo", worker_id);
        handle_read_file(worker_info, logger);
        break;

    case OP_TAG:
    log_debug(logger, "## Worker %d solicita TAG archivo", worker_id);
        handle_tag_file(worker_info, logger);
        break;

    case OP_COMMIT:
    log_debug(logger, "## Worker %d solicita COMMIT archivo", worker_id);
        handle_commit_file(worker_info, logger);
        break;

    case OP_DELETE:
    log_debug(logger, "## Worker %d solicita ELIMINAR archivo", worker_id);
        handle_delete_file(worker_info, logger);
        break;

    default:
        log_warning(logger, "Operación del filesystem no reconocida: %d", op_code);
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
