#include "../Include/planificador.h"
#include <sys/socket.h>



static t_list *READY_list; 
static t_list *EXEC_list;
static t_queue *EXIT_queue;

pthread_mutex_t mutex_ready;
pthread_mutex_t mutex_exec;
pthread_mutex_t mutex_exit;

// Semáforo para señalizar al planificador
sem_t planificador_sem;
static sem_t sem_desalojo;

void initialize_state_queues_and_mutexes(t_log *logger)
{
    // Inicializar colas
    READY_list = list_create();
    EXEC_list = list_create();
    EXIT_queue = queue_create();
    
    // Inicializar semáforo del planificador
    if (sem_init(&planificador_sem, 0, 0) != 0) {
        log_error(logger, "Error inicializando semáforo del planificador");
        exit(EXIT_FAILURE);
    }

     if (sem_init(&sem_desalojo, 0, 0) != 0) {
        log_error(logger, "Error inicializando semáforo de desalojo");
        exit(EXIT_FAILURE);
    }

     if (pthread_mutex_init(&mutex_exit, NULL) != 0)
    {
        perror("Error inicializando mutex_exit");
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_ready, NULL) != 0)
    {
        perror("Error inicializando mutex_ready");
        pthread_mutex_destroy(&mutex_exit);
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_exec, NULL) != 0)
    {
        perror("Error inicializando mutex_exec");
        pthread_mutex_destroy(&mutex_exit);
        pthread_mutex_destroy(&mutex_ready);
        exit(EXIT_FAILURE);
    }

}

void destroy_state_queues_and_mutexes(t_log *logger)
{
    // Destruir semáforo
    sem_destroy(&planificador_sem);
    
    pthread_mutex_destroy(&mutex_exit);
    pthread_mutex_destroy(&mutex_ready);
    pthread_mutex_destroy(&mutex_exec);

    if (EXIT_queue)
    {
        queue_destroy(EXIT_queue);
        EXIT_queue = NULL;
    }
    if (READY_list)
    {
        list_destroy(READY_list);
        READY_list = NULL;
    }
    if (EXEC_list)
    {
        list_destroy(EXEC_list);
        EXEC_list = NULL;
    }
    log_debug(logger, "Estructuras de estado, semáforos y mutexes destruidos correctamente");

}

void add_to_exit_queue(querys_conectadas_t *pcb, t_log *logger)
{
    pcb->socket_worker_asociado = -1; // Desasociar del worker
    pthread_mutex_lock(&mutex_exit);
    queue_push(EXIT_queue, pcb);
    pthread_mutex_unlock(&mutex_exit);

    log_debug(logger, "PID: %i agregado a la cola EXIT.", pcb->pid);

}

void add_to_READY_list(querys_conectadas_t *pcb,t_log *logger)
{
    pcb->socket_worker_asociado = -1;
    pthread_mutex_lock(&mutex_ready);
    list_add(READY_list, pcb);
    clock_gettime(CLOCK_MONOTONIC, &pcb->ready_last_ts);
    pthread_mutex_unlock(&mutex_ready);
    log_debug(logger, "PID: %i agregado a la cola READY.", pcb->pid);
    sem_post(&planificador_sem);

}

void add_to_READY_list_without_post(querys_conectadas_t *pcb,t_log *logger)
{
    pcb->socket_worker_asociado = -1;
    pthread_mutex_lock(&mutex_ready);
    list_add(READY_list, pcb);
    pthread_mutex_unlock(&mutex_ready);
    log_debug(logger, "PID: %i agregado a la cola READY.", pcb->pid);
   
}


void add_to_EXEC_list(querys_conectadas_t *pcb,t_log *logger  )
{
    pthread_mutex_lock(&mutex_exec);
    list_add(EXEC_list, pcb);
    pthread_mutex_unlock(&mutex_exec);
    log_debug(logger, "PID: %i agregado a la cola EXEC.", pcb->pid);
}

void print_exec_list(t_log *logger) {
    pthread_mutex_lock(&mutex_exec);
    log_debug(logger, "Contenido de la cola EXEC:");
    for (int i = 0; i < list_size(EXEC_list); i++) {
        querys_conectadas_t* pcb = list_get(EXEC_list, i);
        log_debug(logger, "  PID: %i, Prioridad: %i, Query Path: %s", pcb->pid, pcb->prioridad, pcb->query_name);
    }
    pthread_mutex_unlock(&mutex_exec);
}

querys_conectadas_t *peek_from_READY_list()
{
    pthread_mutex_lock(&mutex_ready);
    if (list_is_empty(READY_list)) {
        pthread_mutex_unlock(&mutex_ready);
        return NULL;
    }
    querys_conectadas_t* pcb = list_get(READY_list, 0);
    pthread_mutex_unlock(&mutex_ready);
    return pcb;
}

bool is_query_in_ready_list(int pid) {
    pthread_mutex_lock(&mutex_ready);
    for (int i = 0; i < list_size(READY_list); i++) {
        querys_conectadas_t* pcb = list_get(READY_list, i);
        if (pcb->pid == pid) {
            pthread_mutex_unlock(&mutex_ready);
            return true;
        }
    }
    pthread_mutex_unlock(&mutex_ready);
    return false;
}

bool is_query_in_exec_list(int pid) {
    pthread_mutex_lock(&mutex_exec);
    for (int i = 0; i < list_size(EXEC_list); i++) {
        querys_conectadas_t* pcb = list_get(EXEC_list, i);
        if (pcb->pid == pid) {
            pthread_mutex_unlock(&mutex_exec);
            return true;
        }
    }
    pthread_mutex_unlock(&mutex_exec);
    return false;
}

querys_conectadas_t* find_query_in_exec_list(int pid, t_log* logger) {
    pthread_mutex_lock(&mutex_exec);
    querys_conectadas_t* found_query = NULL;
    
    for (int j = 0; j < list_size(EXEC_list); j++) {
        querys_conectadas_t* current = list_get(EXEC_list, j);
        if (current->pid == pid) {
            found_query = current;
            break;
        }
    }
    
    pthread_mutex_unlock(&mutex_exec);
    
    if (found_query) {
        log_debug(logger, "Query PID %d encontrada en EXEC con prioridad %d", 
                 found_query->pid, found_query->prioridad);
    }
    
    return found_query;
}

void recalculate_priorities_in_ready(int aging_time, t_log* logger) {
    pthread_mutex_lock(&mutex_ready);
    log_debug(logger, "ARRANCO Recalculando prioridades en READY con aging_time %d ms", aging_time);
    struct timespec current_time;
    clock_gettime(CLOCK_MONOTONIC, &current_time);
    for (int i = 0; i < list_size(READY_list); i++) {
        querys_conectadas_t* pcb = list_get(READY_list, i);
        if (pcb) {
            calculate_new_priority(pcb, current_time, aging_time, logger);
        }
    }
     pthread_mutex_unlock(&mutex_ready);
}


// Función auxiliar para obtener el siguiente proceso según FIFO
static querys_conectadas_t* get_next_process_fifo(t_log *logger) {
    pthread_mutex_lock(&mutex_ready);
    if (list_is_empty(READY_list)) {
        pthread_mutex_unlock(&mutex_ready);
        return NULL;
    }
    querys_conectadas_t* pcb = list_get(READY_list, 0);
    pthread_mutex_unlock(&mutex_ready);
    log_debug(logger, "FIFO: Seleccionado proceso PID %d con prioridad %d", 
             pcb->pid, pcb->prioridad);
    return pcb;
}

static querys_conectadas_t* get_next_process_priority(int aging_time, t_log *logger) { 
    // Primero verificamos si hay elementos en READY
    pthread_mutex_lock(&mutex_ready);
    if (list_is_empty(READY_list)) {
        pthread_mutex_unlock(&mutex_ready);
        return NULL;
    }

    // Si existe al menos un worker libre, devolvemos el proceso de READY con mayor prioridad
    workers_conectados_t* free_worker = find_available_worker();
    if (free_worker != NULL) {
        // Seleccionar el de mayor prioridad en READY
        int highest_priority_index = 0;
        querys_conectadas_t* highest_priority_ready = list_get(READY_list, 0);
        for (int i = 1; i < list_size(READY_list); i++) {
            querys_conectadas_t* pcb = list_get(READY_list, i);
            if (pcb->prioridad < highest_priority_ready->prioridad) {
                highest_priority_ready = pcb;
                highest_priority_index = i;
            }
        }

        querys_conectadas_t* selected_pcb = list_get(READY_list, highest_priority_index);
        log_debug(logger, "PRIORIDADES: Worker libre encontrado (socket %d). Seleccionado proceso de READY PID %d con prioridad %d", 
                  free_worker->socket, selected_pcb->pid, selected_pcb->prioridad);

        pthread_mutex_unlock(&mutex_ready);
        return selected_pcb;
    }

    // No hay worker libre: proceder como antes comparando con EXEC
    pthread_mutex_lock(&mutex_exec);

    // Primero encontramos el proceso con mayor prioridad en EXEC
    querys_conectadas_t* highest_priority_exec = NULL;
    if (!list_is_empty(EXEC_list)) {
        highest_priority_exec = list_get(EXEC_list, 0);
        for (int i = 1; i < list_size(EXEC_list); i++) {
            querys_conectadas_t* pcb = list_get(EXEC_list, i);
            if (pcb->prioridad > highest_priority_exec->prioridad) {
                highest_priority_exec = pcb;
            }
        }
        log_debug(logger, "PRIORIDADES: Menor prioridad en EXEC - PID %d con prioridad %d", 
                 highest_priority_exec->pid, highest_priority_exec->prioridad);
    }

    // Ahora buscamos el proceso con mayor prioridad en READY (ya sabemos que no está vacío)
    int highest_priority_index = 0;
    querys_conectadas_t* highest_priority_ready = list_get(READY_list, 0);
    for (int i = 1; i < list_size(READY_list); i++) {
        querys_conectadas_t* pcb = list_get(READY_list, i);
        if (pcb->prioridad < highest_priority_ready->prioridad) {
            highest_priority_ready = pcb;
            highest_priority_index = i;
        }
    }

    // Si hay un proceso en EXEC con mayor prioridad, no seleccionamos ninguno de READY
    if (highest_priority_exec != NULL && 
        highest_priority_exec->prioridad <= highest_priority_ready->prioridad) {
        log_debug(logger, "PRIORIDADES: Proceso en EXEC tiene mayor prioridad, no se selecciona ninguno de READY");
        pthread_mutex_unlock(&mutex_ready);
        pthread_mutex_unlock(&mutex_exec);
        return NULL;
    }

    // Si llegamos aquí, seleccionamos el proceso de READY
    querys_conectadas_t* selected_pcb = list_get(READY_list, highest_priority_index);
    log_debug(logger, "PRIORIDADES: Seleccionado proceso de READY PID %d con prioridad %d", 
             selected_pcb->pid, selected_pcb->prioridad);

    pthread_mutex_unlock(&mutex_ready);
    pthread_mutex_unlock(&mutex_exec);
    return selected_pcb;
}

// Función para verificar si una query puede ser ejecutada
static bool can_execute_query(querys_conectadas_t* query, char* algoritmo, t_log* logger) {
    if (query == NULL) {
        log_error(logger, "Query NULL en can_execute_query");
        return false;
    }

    // Para FIFO, solo verificamos si hay workers disponibles
    if (strcmp(algoritmo, "FIFO") == 0) {
        workers_conectados_t* available_worker = find_available_worker();
        if (!available_worker) {
            log_debug(logger, "No hay workers disponibles para ejecutar la query PID %d", query->pid);
            return false;
        }
        return true;
    } 
    // Para PRIORIDADES
    else if (strcmp(algoritmo, "PRIORIDADES") == 0) {
        log_debug(logger, "Verificando si se puede ejecutar la query PID %d con algoritmo PRIORIDADES", query->pid);
        // Verificar si el proceso ya está siendo ejecutado

        if (is_query_in_exec_list(query->pid)) {
            return false;
        }
        log_debug(logger, "La query PID %d no está siendo ejecutada actualmente", query->pid);

        workers_conectados_t* available_worker = find_available_worker();
        log_debug(logger, "Buscando worker disponible para ejecutar la query PID %d", query->pid);

        if (available_worker != NULL) {
            log_debug(logger, "Hay workers disponibles para ejecutar la query PID %d", query->pid);
            return true;
        } else {
            log_debug(logger, "No hay workers disponibles para ejecutar la query PID asi que voy a buscar desalojarlo %d", query->pid);
            // No hay worker libre: buscar worker con query de menor prioridad para desalojo
            workers_conectados_t* worker_to_preempt = find_worker_with_lowest_priority_query(query, logger);

            log_debug(logger, "Worker seleccionado para posible desalojo: %d", 
                      worker_to_preempt ? worker_to_preempt->socket : -1);
            //TODO santi hoy: me parece que esta funcion de find worker_with_lowest_priority_query no está devolviendo nada 

            if (worker_to_preempt) {
                log_debug(logger, "Iniciando desalojo en worker %d para ejecutar PID %d con mayor prioridad",
                         worker_to_preempt->id, query->pid);

               
            op_code_t op_code = DESALOJO;
            if (send(worker_to_preempt->socket, &op_code, sizeof(op_code_t), MSG_NOSIGNAL) == -1) {
                log_error(logger, "PID %d: error al enviar op_code", query->pid);
                return;
            }
                

                // Esperar confirmación de desalojo
                log_debug(logger, "Esperando confirmación de desalojo del worker %d que tiene query PID %d",
                          worker_to_preempt->id,
                          find_query_assigned_to_worker(worker_to_preempt->socket));
                sem_wait(&sem_desalojo);
                log_debug(logger, "Desalojo confirmado para worker %d", worker_to_preempt->id);
                return true;
            } else {
                log_debug(logger, "No hay workers para ejecutar PID %d y no se encontró candidato para desalojo", query->pid);
                return false;
            }
        }
    }

    log_error(logger, "Algoritmo de planificación desconocido: %s", algoritmo);
    return false;
}


// Función para ejecutar una query en un worker
static void execute_query(querys_conectadas_t* query, t_log* logger) {
    workers_conectados_t* worker = find_available_worker();
    if (worker != NULL && query != NULL) {
        assign_query_to_worker(worker, query->pid);
        query->socket_worker_asociado = worker->socket;
        remove_from_READY_list_by_pid(query->pid, logger); 
        add_to_EXEC_list(query, logger);
        print_exec_list(logger);
        if (send_query_to_worker(worker->socket, query, logger) == EXIT_FAILURE) {
            log_error(logger, "Error al enviar la query PID %d al worker %d", query->pid, worker->id);
        } else {
            log_info(logger, "Envío de Query a Worker: ## Se envía la Query <%d> (<%d>) al Worker <%d>", query->pid, query->prioridad, worker->id);
        }
    }
}

// ...existing code...
static int serialize_and_send_query(int socket_worker, querys_conectadas_t* query, t_log* logger) {
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete){
        return EXIT_FAILURE;
    }

    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer)
    {
        free(paquete);
        return EXIT_FAILURE;
    }

    uint32_t query_name_length = strlen(query->query_name);

    // Calcular el tamaño del stream
    paquete->buffer->stream_size = sizeof(uint32_t) + sizeof(uint32_t) + query_name_length + sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar PID, tamaño de nombre de la query, nombre de la query y PC
    memcpy(paquete->buffer->stream, &query->pid, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + sizeof(uint32_t), &query_name_length, sizeof(uint32_t));
    //printf("query_name_enviado: %s\n", query->query_name);
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t), query->query_name, query_name_length);
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t) + query_name_length, &query->pc, sizeof(uint32_t));

    if(socket_worker == -1) {
        log_error(logger, "Socket de Worker inválido para enviar la query PID %d", query->pid);
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar tamaño del stream
    if (send(socket_worker, &(paquete->buffer->stream_size), sizeof(uint32_t), MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar stream
    if (send(socket_worker, paquete->buffer->stream, paquete->buffer->stream_size, MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}


int send_query_to_worker(int socket_worker, querys_conectadas_t* query, t_log* logger) {
    log_debug(logger, "Serializando y enviando query PID %d al worker %d", query->pid, socket_worker);

    op_code_t op_code = QUERY_REQUEST;
    if (send(socket_worker, &op_code, sizeof(op_code_t), MSG_NOSIGNAL) == -1) {
        log_error(logger, "PID %d: error al enviar op_code", query->pid);
        return EXIT_FAILURE;
    }

    if (serialize_and_send_query(socket_worker, query, logger) == EXIT_FAILURE) {
        log_error(logger, "PID %d: error al serializar query", query->pid);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}



querys_conectadas_t* remove_from_READY_list_by_pid(int pid, t_log* logger) {
    pthread_mutex_lock(&mutex_ready);
    for (int i = 0; i < list_size(READY_list); i++) {
        querys_conectadas_t* pcb = list_get(READY_list, i);
        if (pcb->pid == pid) {
            list_remove(READY_list, i);
            pthread_mutex_unlock(&mutex_ready);
            log_debug(logger, "PID: %i removido de la cola READY.", pid);
            return pcb;
        }
    }
    pthread_mutex_unlock(&mutex_ready);
    log_warning(logger, "PID: %i no encontrado en la cola READY.", pid);
    return NULL;
}


querys_conectadas_t* remove_from_EXEC_list_by_pid(int pid, t_log* logger) {
    pthread_mutex_lock(&mutex_exec);
    for (int i = 0; i < list_size(EXEC_list); i++) {
        querys_conectadas_t* pcb = list_get(EXEC_list, i);
        if (pcb->pid == pid) {
            list_remove(EXEC_list, i);
            pthread_mutex_unlock(&mutex_exec);
            log_debug(logger, "PID: %i removido de la cola EXEC.", pid);
            return pcb;
        }
    }
    pthread_mutex_unlock(&mutex_exec);
    log_warning(logger, "PID: %i no encontrado en la cola EXEC.", pid);
    return NULL;
}

bool is_READY_list_empty() {
    pthread_mutex_lock(&mutex_ready);
    bool is_empty = list_is_empty(READY_list);
    pthread_mutex_unlock(&mutex_ready);
    return is_empty;
}

static bool should_continue_execution(bool* kernel_running_flag, t_log* logger) {
    if (!(*kernel_running_flag)) {
        log_debug(logger, "Se recibió señal de finalización");
        return false;
    }
    return true;
}

void process_READY_list(char* algoritmo,int aging_time, t_log* logger) {
    querys_conectadas_t* next_process = NULL;
    
    if (strcmp(algoritmo, "FIFO") == 0) {
        next_process = get_next_process_fifo(logger);
    } else if (strcmp(algoritmo, "PRIORIDADES") == 0) {
        log_debug(logger, "Procesando READY con algoritmo PRIORIDADES");
        next_process = get_next_process_priority(aging_time,logger);
    } else {
        log_error(logger, "Algoritmo de planificación desconocido: %s", algoritmo);
        return;
    }

    if (next_process == NULL) {
        log_debug(logger, "No hay procesos que pueda ejecutar en READY");
        return;
    }
    //printf("Proceso seleccionado PID %d con prioridad %d\n", next_process->pid, next_process->prioridad);
    

    if (can_execute_query(next_process,algoritmo, logger)) {
        //printf("Ejecutando proceso PID %d\n", next_process->pid);
        execute_query(next_process, logger);
    } else {
       
        //printf("No se puede ejecutar proceso PID %d, devolviendo a READY\n", next_process->pid);

    }
}


void *short_term_scheduler_loop(void *void_args) {
    sts_args_t *actual_args = (sts_args_t *)void_args;
    t_log *logger = actual_args->logger;
    t_master_config *config = actual_args->master_config;
    char* algoritmo = actual_args->algoritmo;
    int aging_time = actual_args->aging_time;

    log_debug(logger, "STS: Iniciado con algoritmo: %s", algoritmo);

    while (*(actual_args->running_flag)) {
        if (!should_continue_execution(actual_args->running_flag, logger)) {
            break;
        }

        
        sem_wait(&planificador_sem);

        log_debug(logger, "STS: Activación recibida. Procesando cola READY con algoritmo %s...",algoritmo);

        if (!is_READY_list_empty()) {
            process_READY_list(algoritmo,aging_time, logger);
        } else {
            log_debug(logger, "No hay elementos en READY");
        }
        
    }

    log_debug(logger, "STS: Finalizando planificador de corto plazo");
    return NULL;
}


void sem_post_planificador() {
    sem_post(&planificador_sem);
}


void sem_post_desalojo() {
    sem_post(&sem_desalojo);
}


