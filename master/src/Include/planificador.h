#ifndef PLANIFICADOR_H_
#define PLANIFICADOR_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <semaphore.h>
#include <commons/config.h>
#include <commons/log.h>
#include "utils/utils.h"
#include "../Include/Communication/query_control_list.h"
#include "../Include/Communication/workers_list.h"
#include "../Include/master_config.h"
#include <commons/collections/queue.h>
#include <commons/collections/list.h>
#include "../Include/aging.h"

// Estructura para los argumentos del planificador
typedef struct {
    t_log* logger;
    t_master_config* master_config;
    bool* running_flag;
    char* algoritmo;
    int aging_time;
} sts_args_t;

// Funciones de inicialización y destrucción
void initialize_state_queues_and_mutexes(t_log* logger);
void destroy_state_queues_and_mutexes(t_log* logger);

// Funciones de manejo de colas
void add_to_READY_list(querys_conectadas_t* pcb, t_log* logger);
void add_to_EXEC_list(querys_conectadas_t* pcb, t_log* logger);
void add_to_exit_queue(querys_conectadas_t* pcb, t_log* logger);

bool is_query_in_ready_list(int pid);
bool is_query_in_exec_list(int pid);

// Función principal del planificador
void* short_term_scheduler_loop(void* void_args);
void sem_post_planificador();
void sem_post_desalojo();

void print_exec_list(t_log *logger);
querys_conectadas_t* remove_from_READY_list_by_pid(int pid, t_log* logger);
querys_conectadas_t* remove_from_EXEC_list_by_pid(int pid, t_log* logger);
void add_to_READY_list_without_post(querys_conectadas_t *pcb,t_log *logger);
bool is_READY_list_empty();
bool is_EXEC_list_empty();
querys_conectadas_t* find_query_in_exec_list(int pid, t_log* logger);



// Variables externas
extern sem_t planificador_sem;

#endif  // PLANIFICADOR_H_