#ifndef QUERY_CONTROL_COMMUNICATION_HANDLER_H_
#define QUERY_CONTROL_COMMUNICATION_HANDLER_H_

#include <commons/log.h>
#include "utils/utils.h"
#include "query_control_connection.h"

/**
 * @brief Realiza handshake con el Master
 * @param socket_master Socket de conexión con Master
 * @param logger Logger para registrar eventos
 * @return int 0 si es exitoso, -1 en caso de error
 */
int query_control_handshake_master(int socket_master, t_log* logger);

/**
 * @brief Procesa un mensaje de lectura recibido del Master
 * @param connection Estructura de conexión del query control
 * @param data Datos del mensaje
 * @param data_size Tamaño de los datos
 * @return int 0 si es exitoso, -1 en caso de error
 */
int query_control_process_read_message(t_query_control_connection* connection, void* data, size_t data_size);

/**
 * @brief Procesa un mensaje de finalización recibido del Master
 * @param connection Estructura de conexión del query control
 * @param motivo Motivo de la finalización
 * @return int 0 si es exitoso, -1 en caso de error
 */
int query_control_process_finish_message(t_query_control_connection* connection, char* motivo);

/**
 * @brief Valida que el archivo de query existe
 * @param query_name Path del archivo de query
 * @param logger Logger para registrar eventos
 * @return int 0 si existe, -1 si no existe
 */
int query_control_validate_query_file(char* query_name, t_log* logger);

#endif /* QUERY_CONTROL_COMMUNICATION_HANDLER_H_ */
