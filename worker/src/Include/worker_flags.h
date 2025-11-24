#ifndef WORKER_FLAGS_H_
#define WORKER_FLAGS_H_

#include "Include/worker_main.h"

int get_connections_status();
void set_connections_status(int status);

int get_query_exit_status();
void set_query_exit_status(int status);

int get_desalojo_status();  
void set_desalojo_status(int status);

int get_query_control_disconnected_status();
void set_query_control_disconnected_status(int status);

#endif /* WORKER_FLAGS_H_ */