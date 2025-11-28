#ifndef QUERY_FUNCTIONS_H_
#define QUERY_FUNCTIONS_H_

#include "Include/worker_main.h"
#include "Include/Communication/worker_message_serialization.h"
#include "Include/worker_flags.h"
#include "Include/Memory/memory_structure.h"

// Función para procesar una instrucción
int process_instruction(t_instruction* instruction, t_worker_connections* connections, uint32_t query_id, t_log* logger);

int inst_read(t_instruction* instruction, t_worker_connections* connections, uint32_t query_id, t_log* logger);
int inst_write(t_instruction* instruction, t_worker_connections* connections, uint32_t query_id, t_log* logger);
int inst_delete(t_instruction* instruction, t_worker_connections* connections, uint32_t query_id, t_log* logger);
int inst_create(t_instruction* instruction, t_worker_connections* connections, uint32_t query_id, t_log* logger);
int inst_truncate(t_instruction* instruction, t_worker_connections* connections, uint32_t query_id, t_log* logger);
int inst_tag(t_instruction* instruction, t_worker_connections* connections, uint32_t query_id, t_log* logger);
int inst_commit(t_instruction* instruction, t_worker_connections* connections, uint32_t query_id, t_log* logger);
int inst_flush(t_instruction* instruction, t_worker_connections* connections, uint32_t query_id, t_log* logger);
int inst_end(t_instruction* instruction, t_worker_connections* connections, uint32_t query_id, t_log* logger);
int recieve_response_from_storage(t_worker_connections* connections, t_log* logger);



#endif /* QUERY_FUNCTIONS_H_ */
