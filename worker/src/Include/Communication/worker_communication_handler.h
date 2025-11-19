#ifndef WORKER_COMMUNICATION_HANDLER_H_
#define WORKER_COMMUNICATION_HANDLER_H_

#include <commons/log.h>
#include <pthread.h>
#include "utils/utils.h"
#include "worker_connection.h"
#include "Include/worker_config.h"
#include "Include/worker_flags.h"
#include "Include/Communication/worker_message_serialization.h"
#include "Include/worker_semaphores.h"
#include "Include/worker_main.h"

/**
 * @brief Maneja la comunicación con el Master en un hilo separado
 * @param connections Estructura de conexiones del worker
 * @return void* NULL
 */
void* worker_handle_master_communication(void* connections);

/**
 * @brief Procesa una query recibida del Master
 * @param connections Estructura de conexiones del worker
 * @param query_id ID de la query
 * @param query_path Path de la query
 * @param program_counter Contador de programa para reanudar
 * @return int 0 si es exitoso, -1 en caso de error
 */
int worker_process_query(t_worker_connections* connections, int query_id, char* query_path, int program_counter);

/**
 * @brief Envía una operación al Storage
 * @param connections Estructura de conexiones del worker
 * @param op_code Código de operación
 * @param data Datos de la operación
 * @param data_size Tamaño de los datos
 * @return int 0 si es exitoso, -1 en caso de error
 */
int worker_send_to_storage(t_worker_connections* connections, op_code_t op_code, void* data, size_t data_size);

/**
 * @brief Envía una respuesta al Master
 * @param connections Estructura de conexiones del worker
 * @param query_id ID de la query
 * @param response_type Tipo de respuesta
 * @param data Datos de la respuesta
 * @param data_size Tamaño de los datos
 * @return int 0 si es exitoso, -1 en caso de error
 */
int worker_send_to_master(t_worker_connections* connections, int query_id, op_code_t response_type, void* data, size_t data_size);

/**
 * @brief Realiza handshake con el Storage
 * @param socket_storage Socket de conexión con Storage
 * @param worker_id ID del worker
 * @param logger Logger para registrar eventos
 * @return int 0 si es exitoso, -1 en caso de error
 */
int worker_handshake_storage(int socket_storage, int worker_id, t_log* logger);

/**
 * @brief Realiza handshake con el Master
 * @param socket_master Socket de conexión con Master
 * @param worker_id ID del worker
 * @param logger Logger para registrar eventos
 * @return int 0 si es exitoso, -1 en caso de error
 */
int worker_handshake_master(int socket_master, int worker_id, t_log* logger);

int worker_receive_tam_bloque(int socket_storage, t_log* logger, int worker_id);

int worker_wait_for_master_requests(t_worker_request* worker_request);

#endif /* WORKER_COMMUNICATION_HANDLER_H_ */
