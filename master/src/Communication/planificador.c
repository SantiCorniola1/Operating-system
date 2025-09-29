#include "../Include/planificador.h"


static t_queue *READY_queue;
static t_queue *EXEC_queue;
static t_queue *EXIT_queue;

pthread_mutex_t mutex_ready;
pthread_mutex_t mutex_exec;
pthread_mutex_t mutex_exit;

// Semáforo para señalizar al planificador
sem_t planificador_sem;

void initialize_state_queues_and_mutexes(t_log *logger)
{
    // Inicializar colas
    READY_queue = queue_create();
    EXEC_queue = queue_create();
    EXIT_queue = queue_create();
    
    // Inicializar semáforo del planificador
    if (sem_init(&planificador_sem, 0, 0) != 0) {
        log_error(logger, "Error inicializando semáforo del planificador");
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
    if (READY_queue)
    {
        queue_destroy(READY_queue);
        READY_queue = NULL;
    }
    if (EXEC_queue)
    {
        queue_destroy(EXEC_queue);
        EXEC_queue = NULL;
    }
    log_debug(logger, "Estructuras de estado, semáforos y mutexes destruidos correctamente");

}

void add_to_exit_queue(querys_conectadas_t *pcb, t_log *logger)
{

    pthread_mutex_lock(&mutex_exit);
    queue_push(EXIT_queue, pcb);
    pthread_mutex_unlock(&mutex_exit);

    log_debug(logger, "PID: %i agregado a la cola EXIT.", pcb->pid);

}

void add_to_ready_queue(querys_conectadas_t *pcb,t_log *logger)
{
    pthread_mutex_lock(&mutex_ready);
    queue_push(READY_queue, pcb);
    pthread_mutex_unlock(&mutex_ready);
    log_debug(logger, "PID: %i agregado a la cola READY.", pcb->pid);
    sem_post_planificador();
    
}

void add_to_ready_queue_without_post(querys_conectadas_t *pcb,t_log *logger)
{
    pthread_mutex_lock(&mutex_ready);
    queue_push(READY_queue, pcb);
    pthread_mutex_unlock(&mutex_ready);
    log_debug(logger, "PID: %i agregado a la cola READY.", pcb->pid);
   
    
}

void add_to_exec_queue(querys_conectadas_t *pcb,t_log *logger  )
{
    pthread_mutex_lock(&mutex_exec);
    queue_push(EXEC_queue, pcb);
    pthread_mutex_unlock(&mutex_exec);
    log_debug(logger, "PID: %i agregado a la cola EXEC.", pcb->pid);
}



// Función auxiliar para obtener el siguiente proceso según FIFO
static querys_conectadas_t* get_next_process_fifo(t_log *logger) {
    pthread_mutex_lock(&mutex_ready);
    if (queue_is_empty(READY_queue)) {
        pthread_mutex_unlock(&mutex_ready);
        return NULL;
    }
    querys_conectadas_t* next_process = queue_pop(READY_queue);
    pthread_mutex_unlock(&mutex_ready);
    log_debug(logger, "FIFO: Seleccionado proceso PID %d", next_process->pid);
    return next_process;
}

// Función auxiliar para obtener el siguiente proceso según Prioridades
static querys_conectadas_t* get_next_process_priority(t_log *logger) {
    pthread_mutex_lock(&mutex_ready);
    if (queue_is_empty(READY_queue)) {
        pthread_mutex_unlock(&mutex_ready);
        return NULL;
    }

    t_list* ready_list = list_create();
    t_queue* temp_queue = queue_create();
    querys_conectadas_t* selected = NULL;
    int highest_priority = -1;
    
    // Copiar elementos de la cola a la lista y a una cola temporal
    while (!queue_is_empty(READY_queue)) {
        querys_conectadas_t* current = queue_pop(READY_queue);
        list_add(ready_list, current);
        queue_push(temp_queue, current);
    }
    
    // Restaurar la cola original
    while (!queue_is_empty(temp_queue)) {
        queue_push(READY_queue, queue_pop(temp_queue));
    }
    queue_destroy(temp_queue);
    int selected_index = -1;

    // Buscar el proceso con mayor prioridad
    for (int i = 0; i < list_size(ready_list); i++) {
        querys_conectadas_t* current = list_get(ready_list, i);
        if (current->prioridad > highest_priority) {
            highest_priority = current->prioridad;
            selected = current;
            selected_index = i;
        }
    }

    if (selected != NULL) {
        list_remove(ready_list, selected_index);
        queue_clean(READY_queue);
        for (int i = 0; i < list_size(ready_list); i++) {
            queue_push(READY_queue, list_get(ready_list, i));
        }
    }

    list_destroy(ready_list);
    pthread_mutex_unlock(&mutex_ready);
    
    if (selected) {
        log_debug(logger, "Priority: Seleccionado proceso PID %d con prioridad %d", 
                 selected->pid, selected->prioridad);
    }
    
    return selected;
}

// Función para verificar si una query puede ser ejecutada
static bool can_execute_query(querys_conectadas_t* query, t_log* logger) {
    workers_conectados_t* available_worker = find_available_worker();
    if (!available_worker) {
        log_debug(logger, "No hay workers disponibles para ejecutar la query PID %d", query->pid);
        return false;
    }
    return true;
}

// Función para ejecutar una query en un worker
static void execute_query(querys_conectadas_t* query, t_log* logger) {
    workers_conectados_t* worker = find_available_worker();
    if (worker!=NULL) {
        assign_query_to_worker(worker, query->pid);
        query->socket_worker_asociado = worker->socket;
        add_to_exec_queue(query, logger);
        log_info(logger, "Query PID %d asignada al worker %d", query->pid, worker->id);
        
        // Aquí deberías enviar el mensaje al worker para que ejecute la query
        // send_query_to_worker(worker->socket, query);
    }
}

bool is_ready_queue_empty() {
    pthread_mutex_lock(&mutex_ready);
    bool is_empty = queue_is_empty(READY_queue);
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

void process_ready_queue(const char* algoritmo, t_log* logger) {
    querys_conectadas_t* next_process = NULL;
    
    if (strcmp(algoritmo, "FIFO") == 0) {
        next_process = get_next_process_fifo(logger);
    } else if (strcmp(algoritmo, "PRIORIDADES") == 0) {
        next_process = get_next_process_priority(logger);
    } else {
        log_error(logger, "Algoritmo de planificación desconocido: %s", algoritmo);
        return;
    }

    if (next_process == NULL) {
        log_debug(logger, "No hay procesos para ejecutar en READY");
        return;
    }
    printf("Proceso seleccionado PID %d con prioridad %d\n", next_process->pid, next_process->prioridad);

    if (can_execute_query(next_process, logger)) {
        printf("Ejecutando proceso PID %d\n", next_process->pid);
        execute_query(next_process, logger);
    } else {
        // Si no se puede ejecutar, devolver a READY
        printf("No se puede ejecutar proceso PID %d, devolviendo a READY\n", next_process->pid);
        add_to_ready_queue_without_post(next_process, logger);
        
    }
}

void *short_term_scheduler_loop(void *void_args) {
    sts_args_t *actual_args = (sts_args_t *)void_args;
    t_log *logger = actual_args->logger;
    t_master_config *config = actual_args->master_config;
    const char* algoritmo = config->algoritmo_planificacion;

    log_debug(logger, "STS: Iniciado con algoritmo: %s", algoritmo);

    while (*(actual_args->running_flag)) {
        if (!should_continue_execution(actual_args->running_flag, logger)) {
            break;
        }

        
        sem_wait(&planificador_sem);

        log_debug(logger, "STS: Activación recibida. Procesando cola READY...");

        if (!is_ready_queue_empty()) {
            process_ready_queue(algoritmo, logger);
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





