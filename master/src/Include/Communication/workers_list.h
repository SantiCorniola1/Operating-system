#ifndef WORKER_LIST_H_
#define WORKER_LIST_H_

#include <commons/log.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>
#include "utils/utils.h"
#include <stdlib.h>
#include <commons/collections/list.h>
#include "query_control_list.h"
#include "../planificador.h"

typedef struct {
    int id;
    int socket;
    bool is_available;
    int assigned_query;  // ID de la query asignada, -1 si no hay ninguna
} workers_conectados_t;

// Inicialización y destrucción
void init_workers_list();
void destroy_workers_list();

// Operaciones básicas
workers_conectados_t* add_to_workers_list(int socket,int id);
void remove_worker_by_socket(int socket);
workers_conectados_t* find_worker_by_socket(int socket);
workers_conectados_t* find_worker_by_id(int id);
workers_conectados_t* find_available_worker();
int find_query_assigned_to_worker(int workwer_socket);
workers_conectados_t* find_worker_with_lowest_priority_query(querys_conectadas_t* new_query, t_log* logger);
bool is_query_being_executed(querys_conectadas_t* query, t_log* logger);

// Gestión de estados
void set_worker_availability(int socket, bool available);
void assign_query_to_worker(workers_conectados_t* worker, int query_pid);
void unassign_query_from_worker(int worker_socket);


// Debugging
void print_workers_list(t_log* logger);

int count_workers();



#endif  // WORKER_LIST_H_