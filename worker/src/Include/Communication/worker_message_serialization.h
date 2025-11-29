#ifndef WORKER_MESSAGE_SERIALIZATION_H_
#define WORKER_MESSAGE_SERIALIZATION_H_

#include "Include/worker_main.h"
#include "Include/worker_config.h"
#include "Include/worker_flags.h"


int deserialize_query(t_query_request* query_request, int socket_master);

int serialize_query(int master_socket, uint32_t pid, uint32_t pc);
int serialize_create_instruction(int storage_socket, char *file_name, char *file_tag, uint32_t query_id);
int serialize_truncate_instruction(int storage_socket, char *file_name, char *file_tag, uint32_t size, uint32_t query_id);
int serialize_tag_instruction(int storage_socket, char *file_name, char *file_tag, char *new_file_name, char *new_file_tag, uint32_t query_id);
int serialize_commit_instruction(int storage_socket, char *file_name, char *file_tag, uint32_t query_id);
int serialize_delete_instruction(int storage_socket, char *file_name, char *file_tag, uint32_t query_id);

int serialize_read_block (int storage_socket, const char* file, const char* tag, uint32_t logical_block, uint32_t query_id);
int serialize_write_block(int storage_socket, const char* file, const char* tag, uint32_t logical_block,
                          const void* data, uint32_t size, uint32_t query_id);
int recv_block_exact(int storage_socket, void* dest, uint32_t size);
int serialize_read_to_master(int worker_socket, const void* data, char * file_tag);



#endif /* WORKER_MESSAGE_SERIALIZATION_H_ */