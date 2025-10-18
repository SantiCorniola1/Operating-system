#ifndef WORKER_MESSAGE_SERIALIZATION_H_
#define WORKER_MESSAGE_SERIALIZATION_H_

#include "Include/worker_main.h"
#include "Include/worker_config.h"

int deserialize_query(t_query_request* query_request, t_worker_connections* connections);

int serialize_create_instruction(int storage_socket, char *file_name, char *file_tag, t_log *logger);
int serialize_truncate_instruction(int storage_socket, char *file_name, char *file_tag, uint32_t size, t_log *logger);
int serialize_tag_instruction(int storage_socket, char *file_name, char *file_tag, char *new_file_name, char *new_file_tag, t_log *logger);
int serialize_commit_instruction(int storage_socket, char *file_name, char *file_tag, t_log *logger);
int serialize_delete_instruction(int storage_socket, char *file_name, char *file_tag, t_log *logger);


#endif /* WORKER_MESSAGE_SERIALIZATION_H_ */