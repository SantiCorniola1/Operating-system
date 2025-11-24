#ifndef MASTER_CONNECTION_HANDLER_H_
#define MASTER_CONNECTION_HANDLER_H_

#include <commons/log.h>
#include <pthread.h>
#include "utils/utils.h"
#include "utils/Server/Include/server_connection.h"
#include "Include/Communication/query_control_list.h"
#include "Include/Communication/workers_list.h"
#include "Include/planificador.h"
#include "Include/aging.h"


/**
 * @brief Procesa las conexiones entrantes de clientes (Query Control y Workers)
 * @param args Argumentos de la conexión (t_conexion_args*)
 * @return void
 */
void master_process_connections(void *args);

/**
 * @brief Maneja el handshake con Query Control
 * @param logger Logger para registrar eventos
 * @param socket_conexion Socket de la conexión
 * @return int Resultado del handshake (0 éxito, -1 error)
 */
int master_handle_query_control_handshake(t_log *logger, int socket_conexion);

/**
 * @brief Maneja el handshake con Worker
 * @param logger Logger para registrar eventos
 * @param socket_conexion Socket de la conexión
 * @return int Resultado del handshake (0 éxito, -1 error)
 */
int master_handle_worker_handshake(t_log *logger, int socket_conexion);

#endif /* MASTER_CONNECTION_HANDLER_H_ */
