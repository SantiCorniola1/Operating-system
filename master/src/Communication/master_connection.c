#include "../Include/Communication/master_connection.h"
#include "../Include/Communication/master_connection_handler.h"

int master_wait_clients(t_log *logger, int socket_servidor)
{
    log_debug(logger, "Esperando conexiones entrantes...");
    int socket_conexion = accept(socket_servidor, NULL, NULL);
    if (socket_conexion == -1)
    {
        log_error(logger, "Error al aceptar la conexión entrante");
    }
    else
    {
        log_debug(logger, "Cliente conectado");
    }
    return socket_conexion;
}

// Atiende a los clientes en hilos separados
int master_handle_clients(t_log *logger, int socket_servidor)
{
    int socket_conexion = master_wait_clients(logger, socket_servidor);

    if (socket_conexion != -1)
    {
        pthread_t thread;
        t_conexion_args *args = malloc(sizeof(t_conexion_args));
        args->logger = logger;
        args->socket_conexion = socket_conexion;
        sem_t sem_ack;
        args->sem_ack = sem_ack;


        pthread_create(&thread, NULL, (void *)master_process_connections, (void *)args);
        pthread_detach(thread);
        return 1;
    }

    return 0;
}

