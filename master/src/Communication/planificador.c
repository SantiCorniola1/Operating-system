#include "../Include/planificador.h"


static t_queue *READY_queue;
static t_queue *EXEC_queue;
static t_queue *EXIT_queue;

pthread_mutex_t mutex_ready;
pthread_mutex_t mutex_exec;
pthread_mutex_t mutex_exit;

void initialize_state_queues_and_mutexes(t_log *logger)
{
    // Inicializar colas
    READY_queue = queue_create();
    EXEC_queue = queue_create();
    EXIT_queue = queue_create();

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
    
}

void add_to_exec_queue(querys_conectadas_t *pcb,t_log *logger  )
{
    pthread_mutex_lock(&mutex_exec);
    queue_push(EXEC_queue, pcb);
    pthread_mutex_unlock(&mutex_exec);
    log_debug(logger, "PID: %i agregado a la cola EXEC.", pcb->pid);
}

















void process_ready_queue(t_log *logger,char* algoritmo_corto_plazo)
{
    log_debug(logger, "STS: Verificando cola READY con algoritmo: %s.", algoritmo_corto_plazo);

    if (strcmp(algoritmo_corto_plazo, "FIFO") == 0)
    {
        //execute_process_fifo(logger);
    }
    else if (strcmp(algoritmo_corto_plazo, "PRIORIDADES") == 0)
    {
        //execute_process_prioridades(logger);
    }
   
    else
    {
        log_error(logger, "STS: Algoritmo de planificación no reconocido: %s", algoritmo_corto_plazo);
    }
    
}