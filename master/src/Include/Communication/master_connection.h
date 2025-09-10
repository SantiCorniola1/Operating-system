#ifndef MASTER_CONNECTIONS_H_
#define MASTER_CONNECTIONS_H_

#include <commons/log.h>
#include <pthread.h>
#include "utils/utils.h"
#include "utils/Server/Include/server_connection.h"

/**
 * @brief Maneja las conexiones entrantes de clientes creando hilos separados
 * @param logger Logger para registrar eventos
 * @param socket_servidor Socket del servidor
 * @return int 1 si se manejó correctamente, 0 en caso de error
 */
int master_handle_clients(t_log *logger, int socket_servidor);

/**
 * @brief Espera por nuevas conexiones de clientes
 * @param logger Logger para registrar eventos
 * @param socket_servidor Socket del servidor
 * @return int Socket de la nueva conexión, -1 en caso de error
 */
int master_wait_clients(t_log *logger, int socket_servidor);

#endif /* MASTER_CONNECTIONS_H_ */