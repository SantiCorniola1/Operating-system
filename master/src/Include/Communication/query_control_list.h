#ifndef QUERY_CONTROL_LIST_H_
#define QUERY_CONTROL_LIST_H_

#include <commons/log.h>
#include <pthread.h>
#include <semaphore.h>
#include "utils/utils.h"
#include <stdlib.h>                   // Para malloc
#include <commons/collections/list.h> // Para t_list y funciones de lista
#include <time.h>
#include <math.h>




typedef struct
{
    int pid; 
    int prioridad;
    int pc;
    int query_socket; 
    int socket_worker_asociado; 
    struct timespec ready_last_ts;
    char* query_name; //es solo el nombre del conjunto de instrucciones
} querys_conectadas_t;

void init_query_control_connected_list();
querys_conectadas_t* add_to_query_control_connected_list(int socket, int prioridad, char* query_name) ;
void print_query_control_connected_list(t_log* logger);
querys_conectadas_t* find_query_by_socket(int socket);
querys_conectadas_t* find_query_by_pid(int pid);
void recalculate_priorities_in_ready(int aging_time, t_log* logger);
int find_socket_worker_by_query_socket(int socket_query);
int count_query_control_connected_list();


#endif  // QUERY_CONTROL_LIST_H_