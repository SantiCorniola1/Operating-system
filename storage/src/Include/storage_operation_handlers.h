#ifndef STORAGE_OPERATION_HANDLERS_H_
#define STORAGE_OPERATION_HANDLERS_H_

#include <commons/log.h>

// Estructura para mantener información del worker conectado
typedef struct
{
    int worker_id;
    int socket_conexion;
    t_log *logger;
} t_worker_info;

/**
 * @brief Maneja la operación CREATE de archivo
 * @param worker_info Información del worker
 * @param logger Logger para registrar eventos
 */
void handle_create_file(t_worker_info *worker_info, t_log *logger);

/**
 * @brief Maneja la operación TRUNCATE de archivo
 * @param worker_info Información del worker
 * @param logger Logger para registrar eventos
 */
void handle_truncate_file(t_worker_info *worker_info, t_log *logger);

/**
 * @brief Maneja la operación WRITE de bloque
 * @param worker_info Información del worker
 * @param logger Logger para registrar eventos
 */
void handle_write_file(t_worker_info *worker_info, t_log *logger);

/**
 * @brief Maneja la operación READ de bloque
 * @param worker_info Información del worker
 * @param logger Logger para registrar eventos
 */
void handle_read_file(t_worker_info *worker_info, t_log *logger);

/**
 * @brief Maneja la operación TAG (copia de File:Tag)
 * @param worker_info Información del worker
 * @param logger Logger para registrar eventos
 */
void handle_tag_file(t_worker_info *worker_info, t_log *logger);

/**
 * @brief Maneja la operación COMMIT con deduplicación
 * @param worker_info Información del worker
 * @param logger Logger para registrar eventos
 */
void handle_commit_file(t_worker_info *worker_info, t_log *logger);

/**
 * @brief Maneja la operación DELETE de File:Tag
 * @param worker_info Información del worker
 * @param logger Logger para registrar eventos
 */
void handle_delete_file(t_worker_info *worker_info, t_log *logger);

#endif /* STORAGE_OPERATION_HANDLERS_H_ */

