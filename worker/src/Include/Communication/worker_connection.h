#ifndef WORKER_CONNECTION_H_
#define WORKER_CONNECTION_H_

#include <commons/log.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include "utils/utils.h"
#include "utils/Client/include/client_connection.h"

// Estructura para mantener las conexiones del worker
typedef struct {
    int socket_storage;
    int socket_master;
    int worker_id;
    t_log* logger;
} t_worker_connections;

/**
 * @brief Inicializa las conexiones del worker
 * @param worker_id ID del worker
 * @param ip_storage IP del módulo Storage
 * @param puerto_storage Puerto del módulo Storage
 * @param ip_master IP del módulo Master
 * @param puerto_master Puerto del módulo Master
 * @param logger Logger para registrar eventos
 * @return t_worker_connections* Estructura con las conexiones, NULL en caso de error
 */
t_worker_connections* worker_init_connections(int worker_id, char* ip_storage, char* puerto_storage,
                                            char* ip_master, char* puerto_master, t_log* logger);

/**
 * @brief Conecta al worker con el módulo Storage
 * @param ip_storage IP del Storage
 * @param puerto_storage Puerto del Storage
 * @param worker_id ID del worker
 * @param logger Logger para registrar eventos
 * @return int Socket de conexión con Storage, -1 en caso de error
 */
int worker_connect_to_storage(char* ip_storage, char* puerto_storage, int worker_id, t_log* logger);

/**
 * @brief Conecta al worker con el módulo Master
 * @param ip_master IP del Master
 * @param puerto_master Puerto del Master
 * @param worker_id ID del worker
 * @param logger Logger para registrar eventos
 * @return int Socket de conexión con Master, -1 en caso de error
 */
int worker_connect_to_master(char* ip_master, char* puerto_master, int worker_id, t_log* logger);

/**
 * @brief Cierra todas las conexiones del worker
 * @param connections Estructura de conexiones del worker
 */
void worker_close_connections(t_worker_connections* connections);

#endif /* WORKER_CONNECTION_H_ */
