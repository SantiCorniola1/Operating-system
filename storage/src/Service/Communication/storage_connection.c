#include "../../Include/Communication/storage_connection.h"
#include "../../Include/Communication/storage_connection_handler.h"

int storage_wait_clients(t_log *logger, int socket_servidor)
{
    log_debug(logger, "Storage esperando conexiones de workers...");
    int socket_conexion = accept(socket_servidor, NULL, NULL);
    if (socket_conexion == -1)
    {
        log_error(logger, "Error al aceptar la conexión entrante en storage");
    }
    else
    {
        log_info(logger, "Worker conectado al storage");
    }
    return socket_conexion;
}

// Atiende a los workers en hilos separados
int storage_handle_clients(t_log *logger, int socket_servidor)
{
    int socket_conexion = storage_wait_clients(logger, socket_servidor);

    if (socket_conexion != -1)
    {
        pthread_t thread;
        t_conexion_args *args = malloc(sizeof(t_conexion_args));
        if (args == NULL)
        {
            log_error(logger, "Error al asignar memoria para argumentos de conexión");
            close(socket_conexion);
            return 0;
        }

        args->logger = logger;
        args->socket_conexion = socket_conexion;

        if (pthread_create(&thread, NULL, (void *)storage_process_connections, (void *)args) != 0)
        {
            log_error(logger, "Error al crear hilo para worker");
            free(args);
            close(socket_conexion);
            return 0;
        }

        pthread_detach(thread);
        return 1;
    }

    return 0;
}
