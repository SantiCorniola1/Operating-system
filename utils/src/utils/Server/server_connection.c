#include "utils/Server/Include/server_connection.h"
#include <netdb.h>
#include <pthread.h>
#include "../utils.h"

int create_server_socket(const char* port, t_log* logger) {
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        log_error(logger, "Error al crear socket servidor");
        return -1;
    }
    
    // Configurar opciones del socket
    int opt = 1;
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        log_error(logger, "Error al configurar opciones del socket");
        close(server_socket);
        return -1;
    }
    

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(atoi(port));
    
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        log_error(logger, "Error al hacer bind del socket");
        close(server_socket);
        return -1;
    }
    
    if (listen(server_socket, 10) < 0) {
        log_error(logger, "Error al escuchar en el socket");
        close(server_socket);
        return -1;
    }
    
    log_debug(logger, "Servidor iniciado en puerto %s", port);
    return server_socket;
}

// // Acepta una conexión entrante
int wait_clients(t_log *logger, int socket_servidor)
{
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


