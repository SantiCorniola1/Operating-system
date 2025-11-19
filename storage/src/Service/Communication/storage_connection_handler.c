#include "../../Include/Communication/storage_connection_handler.h"
#include "../../Include/storage_filesystem_utils.h"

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
    bool hand_shake_realizado = false;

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

    switch (op_code) // recordar agregar por cada acceso a bloque Sleep(config.retardo_acceso_bloque);
    {
    case OP_CREATE:
        // agergar : Sleep(config.retardo_operacion);
        handle_create_file(worker_info, logger);
        break;

    case OP_TRUNCATE:
        // agergar : Sleep(config.retardo_operacion);
        break;

    case OP_WRITE:
        // agergar : Sleep(config.retardo_operacion);
        break;

    case OP_READ:
        // agergar : Sleep(config.retardo_operacion);
        break;

    case OP_TAG:
        // agergar : Sleep(config.retardo_operacion);
        break;

    case OP_COMMIT:
        // agergar : Sleep(config.retardo_operacion);
        break;
    case OP_DELETE:
        // agergar : Sleep(config.retardo_operacion);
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

// recv para usar mas facil
int recv_int(int socket)
{
    int value;
    if (recv(socket, &value, sizeof(int), MSG_WAITALL) <= 0)
    {
        return -1; // Error o desconexión
    }
    return value;
}

// ya lee el int antes
char *recv_string(int socket)
{
    int size = recv_int(socket);
    if (size <= 0)
    {
        return NULL;
    }

    char *buffer = malloc(size);
    if (recv(socket, buffer, size, MSG_WAITALL) <= 0)
    {
        free(buffer);
        return NULL;
    }

    return buffer;
}

// logica para manejar los case

// funcion para crear file
void handle_create_file(t_worker_info *worker_info, t_log *logger)
{
    char *file_tag = recv_string(worker_info->socket_conexion);
    if (file_tag == NULL)
    {
        log_error(logger, "Error en la informacion (file:tag) enviada por el worker: %d", worker_info->worker_id);
        return;
    }

    file_info info = separar_file_tag(file_tag);

    free(file_tag);

    char *nombre_file = info.file;
    char *tag = info.tag;

    int result = 0; // modificar porque no se que espera el worker, cuando respondan lo cambio por char * si hace falta
    if (!crear_sub_file(NULL,info.file, info.tag, logger)) // Arreglar
    {
        log_error(logger, "Error creando File %s:%s", info.file, info.tag);
        result = 0; // fallo
    }
    else
    {
        log_info(logger, "##<QUERY_ID> - File Creado %s:%s", info.file, info.tag);
        result = 1; // éxito
    }
    send(worker_info->socket_conexion, &result, sizeof(int), 0);

    free(nombre_file);
    free(tag);
}

void truncate_file(t_worker_info *worker_info, t_log *logger)
{
    // se recibe el file:tag
    char *file_tag = recv_string(worker_info->socket_conexion);
    if (file_tag == NULL)
    {
        log_error(logger, "Error en la informacion (file:tag) enviada por el worker: %d", worker_info->worker_id);
        return;
    }

    file_info info = separar_file_tag(file_tag);

    free(file_tag);

    char *nombre_file = info.file;
    char *tag = info.tag;

    // se recibe tamanio a truncar
    int tamanio_nuevo = recv_int(worker_info->socket_conexion);
    if (tamanio_nuevo == -1)
    {
        log_error(logger, "Error en la informacion (tamanio) enviada por el worker: %d", worker_info->worker_id);
        return;
    }

        free(nombre_file);
    free(tag);
}
