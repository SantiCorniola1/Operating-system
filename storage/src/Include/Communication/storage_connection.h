#ifndef STORAGE_CONNECTION_H_
#define STORAGE_CONNECTION_H_

#include <commons/log.h>
#include <pthread.h>
#include "utils/utils.h"
#include "utils/Server/Include/server_connection.h"

/**
 * @brief Maneja las conexiones entrantes de workers creando hilos separados
 * @param logger Logger para registrar eventos
 * @param socket_servidor Socket del servidor
 * @return int 1 si se manejó correctamente, 0 en caso de error
 */
int storage_handle_clients(t_log *logger, int socket_servidor);

/**
 * @brief Espera por nuevas conexiones de workers
 * @param logger Logger para registrar eventos
 * @param socket_servidor Socket del servidor
 * @return int Socket de la nueva conexión, -1 en caso de error
 */
int storage_wait_clients(t_log *logger, int socket_servidor);

#endif /* STORAGE_CONNECTION_H_ */
