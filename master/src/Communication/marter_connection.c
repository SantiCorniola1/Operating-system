#include "../Include/Communication/master_connection.h"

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
        log_info(logger, "Cliente conectado");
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

        pthread_create(&thread, NULL, (void *)master_process_connections, (void *)args);
        pthread_detach(thread);
        return 1;
    }
    
    return 0;
}

void master_process_connections(void *args)
{
    t_conexion_args *conexion_args = (t_conexion_args *)args;
    t_log *logger = conexion_args->logger;
    int socket_conexion = conexion_args->socket_conexion;
    free(conexion_args);
    log_debug(logger, "Nueva conexión establecida");

    op_code_t op_code;

    while (socket_conexion != -1)
    {
        // Log para diagnosticar qué datos se están recibiendo
        log_debug(logger,"[DEBUG] Master esperando op_code en socket %d\n", socket_conexion);

        
        if (recv(socket_conexion, &op_code, sizeof(op_code_t), 0) == 0)
        {
            log_error(logger, "Error al recibir el mensaje del cliente, desconectando...");
            return;
        }

        // Log detallado del op_code recibido
        log_debug(logger,"[DEBUG] Master recibió op_code: %d (0x%x)\n", op_code, op_code);

        
        switch (op_code) // Procesa las conexiones entrantes
        {
        case HANDSHAKEQC:
            log_debug(logger, "Handshake recibido de Query Control");
            // Aquí puedes agregar la lógica para manejar el handshake con QC
            break;
        
        case HANDSHAKEWORKER:
            log_debug(logger, "Handshake recibido de WORKER");
            // Aquí puedes agregar la lógica para manejar el handshake con WORKER
            break;
        
        default:
            break;
        }
    }
}
