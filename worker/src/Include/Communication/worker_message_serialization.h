#ifndef WORKER_MESSAGE_SERIALIZATION_H_
#define WORKER_MESSAGE_SERIALIZATION_H_

#include "Include/worker_main.h"
#include "Include/worker_config.h"
#include "Include/worker_flags.h"

int deserialize_query(t_query_request* query_request, int socket_master);

int serialize_query(t_query_request* query_request, int socket_master);
int serialize_create_instruction(int storage_socket, char *file_name, char *file_tag);
int serialize_truncate_instruction(int storage_socket, char *file_name, char *file_tag, uint32_t size);
int serialize_tag_instruction(int storage_socket, char *file_name, char *file_tag, char *new_file_name, char *new_file_tag);
int serialize_commit_instruction(int storage_socket, char *file_name, char *file_tag);
int serialize_delete_instruction(int storage_socket, char *file_name, char *file_tag);


#endif /* WORKER_MESSAGE_SERIALIZATION_H_ */