#ifndef QUERY_CONTROL_CONNECTION_H_
#define QUERY_CONTROL_CONNECTION_H_

#include <commons/log.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include "utils/utils.h"
#include "utils/Client/include/client_connection.h"

// Estructura para mantener la información de la query y conexión
typedef struct {
    int socket_master;
    char* query_name;
    int prioridad;
    t_log* logger;
    char* ip_master;
    char* puerto_master;
} t_query_control_connection;

/**
 * @brief Inicializa la conexión del query control con el master
 * @param ip_master IP del módulo Master
 * @param puerto_master Puerto del módulo Master
 * @param query_name Path del archivo de query
 * @param prioridad Prioridad de la query
 * @param logger Logger para registrar eventos
 * @return t_query_control_connection* Estructura con la conexión, NULL en caso de error
 */
t_query_control_connection* query_control_init_connection(char* ip_master, char* puerto_master,
                                                        char* query_name, int prioridad, t_log* logger);

/**
 * @brief Conecta al query control con el módulo Master
 * @param ip_master IP del Master
 * @param puerto_master Puerto del Master
 * @param logger Logger para registrar eventos
 * @return int Socket de conexión con Master, -1 en caso de error
 */
int query_control_connect_to_master(char* ip_master, char* puerto_master, t_log* logger);

/**
 * @brief Envía la query al Master
 * @param connection Estructura de conexión del query control
 * @return int 0 si es exitoso, -1 en caso de error
 */
int query_control_send_query(t_query_control_connection* connection);

/**
 * @brief Espera y procesa mensajes del Master
 * @param connection Estructura de conexión del query control
 * @return int 0 si es exitoso, -1 en caso de error
 */
int query_control_wait_for_messages(t_query_control_connection* connection);

/**
 * @brief Cierra la conexión del query control
 * @param connection Estructura de conexión del query control
 */
void query_control_close_connection(t_query_control_connection* connection);

#endif /* QUERY_CONTROL_CONNECTION_H_ */
