#include "../Include/Communication/query_control_connection.h"
#include "../Include/Communication/query_control_communication_handler.h"

t_query_control_connection* query_control_init_connection(char* ip_master, char* puerto_master,
                                                        char* query_name, int prioridad, t_log* logger)
{
    log_info(logger, "Inicializando conexión Query Control");

    // Validar que el archivo de query existe
    if (query_control_validate_query_file(query_name, logger) != 0) {
        log_error(logger, "El archivo de query no existe: %s", query_name);
        return NULL;
    }

    t_query_control_connection* connection = malloc(sizeof(t_query_control_connection));
    if (connection == NULL) {
        log_error(logger, "Error al asignar memoria para conexión del query control");
        return NULL;
    }

    // Inicializar estructura
    connection->socket_master = -1;
    connection->prioridad = prioridad;
    connection->logger = logger;

    // Copiar strings
    connection->query_name = malloc(strlen(query_name) + 1);
    connection->ip_master = malloc(strlen(ip_master) + 1);
    connection->puerto_master = malloc(strlen(puerto_master) + 1);

    if (connection->query_name == NULL ||connection->ip_master == NULL || connection->puerto_master == NULL) {
        log_error(logger, "Error al asignar memoria para strings de conexión");
        query_control_close_connection(connection);
        return NULL;
    }

    strcpy(connection->query_name, query_name);
    strcpy(connection->ip_master, ip_master);
    strcpy(connection->puerto_master, puerto_master);

    // Conectar al Master
    connection->socket_master = query_control_connect_to_master(ip_master, puerto_master, logger);
    if (connection->socket_master == -1) {
        log_error(logger, "Error al conectar con el Master");
        query_control_close_connection(connection);
        return NULL;
    }

    log_info(logger, "Query Control inicializado correctamente");
    return connection;
}

int query_control_connect_to_master(char* ip_master, char* puerto_master, t_log* logger)
{
    log_debug(logger, "Query Control intentando conectar a Master en %s:%s", ip_master, puerto_master);

    // Crear socket cliente
    int socket_master;
    if (create_socket_client(logger, ip_master, puerto_master, &socket_master) == -1) {
        log_error(logger, "Error al crear socket cliente para Master");
        return -1;
    }

    // Realizar handshake con Master
    if (query_control_handshake_master(socket_master, logger) != 0) {
        log_error(logger, "Error en handshake con Master");
        close(socket_master);
        return -1;
    }

    log_info(logger, "## Conexión al Master exitosa. IP: %s, Puerto: %s", ip_master, puerto_master);
    return socket_master;
}

int query_control_send_query(t_query_control_connection* connection)
{
    t_log* logger = connection->logger;
    int socket_master = connection->socket_master;

    log_debug(logger, "Enviando query al Master: %s con prioridad %d", connection->query_name, connection->prioridad);

    // TODO: Definir protocolo de envío de query
    // Por ahora enviar path y prioridad como strings simples

    // Enviar tamaño del path
    int path_size = strlen(connection->query_name) + 1;
    if (send(socket_master, &path_size, sizeof(int), 0) == -1) {
        log_error(logger, "Error al enviar tamaño del path de query");
        return -1;
    }

    // Enviar path de la query
    if (send(socket_master, connection->query_name, path_size, 0) == -1) {
        log_error(logger, "Error al enviar path de query");
        return -1;
    }

    // Enviar prioridad
    if (send(socket_master, &connection->prioridad, sizeof(int), 0) == -1) {
        log_error(logger, "Error al enviar prioridad");
        return -1;
    }

    log_info(logger, "## Solicitud de ejecución de Query: %s, prioridad: %d",
             connection->query_name, connection->prioridad);

    return 0;
}

int query_control_wait_for_messages(t_query_control_connection* connection)
{
    t_log* logger = connection->logger;
    int socket_master = connection->socket_master;

    log_debug(logger, "Query Control esperando mensajes del Master");

    op_code_t op_code;

    while (socket_master != -1) {
        log_debug(logger, "Esperando mensaje del Master...");

        if (recv(socket_master, &op_code, sizeof(op_code_t), 0) <= 0) {
            log_error(logger, "Error al recibir mensaje del Master o conexión cerrada");
            break;
        }

        log_debug(logger, "Recibido op_code: %d del Master", op_code);

        switch (op_code) {
            
            
            case ENVIO_READ:

                log_debug(logger, "## Mensaje de lectura recibido");
                int msg_size;
                if (recv(socket_master, &msg_size, sizeof(int), MSG_WAITALL) <= 0) 
                {
                    log_error(logger, "Error al recibir tamaño de query_name");
                    return -1;
                }

                char* msg = malloc(msg_size);
                if (!msg) {
                    log_error(logger, "Error al reservar memoria para query_name");
                    return -1;
                }

                if (recv(socket_master, msg, msg_size, MSG_WAITALL) <= 0) {
                    log_error(logger, "Error al recibir msg");
                    free(msg);
                    return -1;
                }

                log_info(logger, "Mensaje de lectura recibido del Master: %s", msg);
                break;

                default:
                    log_warning(logger, "Op_code no reconocido del Master: %d", op_code);
                    // TODO: Procesar diferentes tipos de mensajes
                    break;

                case DISC:

                    recv_exit_notifications(socket_master, logger);
                    

                    close(socket_master);
                    socket_master = -1; // Salir del bucle
                    break;
        }
    }

    return 0;
}

void query_control_close_connection(t_query_control_connection* connection)
{
    if (connection != NULL) {
        if (connection->socket_master != -1) {
            close(connection->socket_master);
            log_debug(connection->logger, "Conexión con Master cerrada");
        }

        if (connection->query_name != NULL) {
            free(connection->query_name);
        }

        if (connection->ip_master != NULL) {
            free(connection->ip_master);
        }

        if (connection->puerto_master != NULL) {
            free(connection->puerto_master);
        }

        log_info(connection->logger, "Query Control: Conexión cerrada y recursos liberados");
        free(connection);
    }
}

void recv_exit_notifications(int socket,t_log* logger) {
   
    int msg_size;
    if (recv(socket, &msg_size, sizeof(int), 0) == -1) {
        log_error(logger, "Error al recibir tamaño del mensaje de exit");
        return;
    }

    char* mensaje = malloc(msg_size);
    if (mensaje == NULL) {
        log_error(logger, "Error al asignar memoria para mensaje de exit");
        return;
    }

    if (recv(socket, mensaje, msg_size, 0) == -1) {
        log_error(logger, "Error al recibir mensaje de exit");
        free(mensaje);
        return;
    }

    log_info(logger, "Finalización de la Query: “## Query Finalizada - <%s>”", mensaje);
    free(mensaje);
}