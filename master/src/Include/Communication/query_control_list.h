#ifndef QUERY_CONTROL_LIST_H_
#define QUERY_CONTROL_LIST_H_

#include <commons/log.h>
#include <pthread.h>
#include <semaphore.h>
#include "utils/utils.h"
#include <stdlib.h>                   // Para malloc
#include <commons/collections/list.h> // Para t_list y funciones de lista



typedef struct
{
    int pid; 
    int prioridad;
    int query_socket; 
    int socket_worker_asociado; 
    char* query_path;
} querys_conectadas_t;

void init_query_control_connected_list();
querys_conectadas_t* add_to_query_control_connected_list(int socket, int prioridad, char* query_path) ;
void print_query_control_connected_list(t_log* logger);
querys_conectadas_t* find_query_by_socket(int socket);
querys_conectadas_t* find_query_by_pid(int pid);

#endif  // QUERY_CONTROL_LIST_H_