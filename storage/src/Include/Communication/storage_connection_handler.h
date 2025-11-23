#ifndef STORAGE_CONNECTION_HANDLER_H_
#define STORAGE_CONNECTION_HANDLER_H_

#include "../../../../utils/src/utils/utils.h"
#include "utils/Server/Include/server_connection.h"
#include <commons/log.h>
#include <pthread.h>

// Estructura para mantener información del worker conectado
typedef struct {
  int worker_id;
  int socket_conexion;
  t_log *logger;
} t_worker_info;

/**
 * @brief Procesa las conexiones entrantes de workers
 * @param args Argumentos de la conexión (t_conexion_args*)
 * @return void
 */
void storage_process_connections(void *args);

/**
 * @brief Maneja el handshake con Worker
 * @param logger Logger para registrar eventos
 * @param socket_conexion Socket de la conexión
 * @return int ID del worker si es exitoso, -1 en caso de error
 */
int storage_handle_worker_handshake(t_log *logger, int socket_conexion);

/**
 * @brief Procesa operaciones del filesystem solicitadas por workers
 * @param worker_info Información del worker
 * @param op_code Código de operación recibido
 * @return int 0 si es exitoso, -1 en caso de error
 */
int storage_handle_filesystem_operation(t_worker_info *worker_info,
                                        op_code_t op_code);

/**
 * @brief Maneja la desconexión de un worker
 * @param logger Logger para registrar eventos
 * @param worker_id ID del worker que se desconecta
 * @param socket_conexion Socket de la conexión
 */
void storage_handle_worker_disconnect(t_log *logger, int worker_id,
                                      int socket_conexion);


//agregar descripcion

void handle_create_file(t_worker_info *worker_info, t_log *logger);
void truncate_file(t_worker_info *worker_info, t_log *logger);
void handle_write_file(t_worker_info *worker_info, t_log *logger); 
void handle_read_file(t_worker_info *worker_info, t_log *logger);  
void handle_tag_file(t_worker_info *worker_info, t_log *logger);
void handle_commit_file(t_worker_info *worker_info, t_log *logger);
void handle_delete_file(t_worker_info *worker_info, t_log *logger);
#endif /* STORAGE_CONNECTION_HANDLER_H_ */
