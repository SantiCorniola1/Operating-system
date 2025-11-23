#include "../Include/Communication/worker_connection.h"
#include "../Include/Communication/worker_communication_handler.h"
#include "../Include/worker_config.h"
#include "Include/worker_flags.h"

t_worker_connections* worker_init_connections(int worker_id, t_log* logger)
{
    log_debug(logger, "Inicializando conexiones para Worker %d", worker_id);

    t_worker_connections* connections = malloc(sizeof(t_worker_connections));
    if (connections == NULL) {
        log_error(logger, "Error al asignar memoria para conexiones del worker");
        return NULL;
    }

    connections->worker_id = worker_id;
    connections->logger = logger;
    connections->socket_storage = -1;
    connections->socket_master = -1;

    // PASO 1: Conectar al Storage primero 
    log_debug(logger, "Conectando Worker %d al Storage...", worker_id);
    set_config_tam_bloque(128); // Inicializo con 1 para evitar errores antes de la conexión
    // connections->socket_storage = worker_connect_to_storage(worker_id, logger);
    // if (connections->socket_storage == -1) {
    //     log_error(logger, "Error al conectar Worker %d al Storage", worker_id);
    //     free(connections);
    //     return NULL;
    // }

    // PASO 2: Conectar al Master después del Storage
    log_debug(logger, "Conectando Worker %d al Master...", worker_id);
    connections->socket_master = worker_connect_to_master(worker_id, logger);
    if (connections->socket_master == -1) {
        log_error(logger, "Error al conectar Worker %d al Master", worker_id);
        close(connections->socket_storage);
        free(connections);
        return NULL;
    }

    log_info(logger, "Worker %d conectado exitosamente a Storage y Master", worker_id);

    set_connections_status(1); // Conexiones exitosas

    return connections;
}

int worker_connect_to_storage(int worker_id, t_log* logger)
{
    char* ip_storage = config_ip_storage();
    char* puerto_storage = config_puerto_storage();
    log_debug(logger, "Worker %d intentando conectar a Storage en %s:%s", worker_id, ip_storage, puerto_storage);

    // Crear socket cliente
    int socket_storage;
    if (create_socket_client(logger, ip_storage, puerto_storage, &socket_storage) == -1) {
        log_error(logger, "Worker %d: Error al crear socket cliente para Storage", worker_id);
        return -1;
    }

    // Realizar handshake con Storage
    if (worker_handshake_storage(socket_storage, worker_id, logger) != 0) {
        log_error(logger, "Worker %d: Error en handshake con Storage", worker_id);
        close(socket_storage);
        return -1;
    }
    // Recibir tamaño de bloque
    if(worker_receive_tam_bloque(socket_storage,logger,worker_id) != 0){
        log_error(logger, "Worker %d: Error al recibir tamaño de bloque desde Storage", worker_id);
        close(socket_storage);
        return -1;
    }
    log_info(logger, "## Worker %d conectado exitosamente al Storage", worker_id);
    return socket_storage;
}

int worker_connect_to_master(int worker_id, t_log* logger)
{
    char* ip_master = config_ip_master();
    char* puerto_master = config_puerto_master();

    log_debug(logger, "Worker %d intentando conectar a Master en %s:%s", worker_id, ip_master, puerto_master);

    // Crear socket cliente
    int socket_master;
    if (create_socket_client(logger, ip_master, puerto_master, &socket_master) == -1) {
        log_error(logger, "Worker %d: Error al crear socket cliente para Master", worker_id);
        return -1;
    }

    // Realizar handshake con Master
    if (worker_handshake_master(socket_master, worker_id, logger) != 0) {
        log_error(logger, "Worker %d: Error en handshake con Master", worker_id);
        close(socket_master);
        return -1;
    }

    log_info(logger, "## Worker %d conectado exitosamente al Master", worker_id);
    return socket_master;
}

void worker_close_connections(t_worker_connections* connections)
{
    if (connections != NULL) {
        if (connections->socket_storage != -1) {
            close(connections->socket_storage);
            log_debug(connections->logger, "Worker %d: Conexión con Storage cerrada", connections->worker_id);
        }

        if (connections->socket_master != -1) {
            close(connections->socket_master);
            log_debug(connections->logger, "Worker %d: Conexión con Master cerrada", connections->worker_id);
        }

        log_info(connections->logger, "Worker %d: Todas las conexiones cerradas", connections->worker_id);
        free(connections);
    }
}
