
#include "../Include/aging.h"

static sem_t sem_aging;


void* aging_loop(void* arg) {

    t_log* logger = ((aging_args_t*)arg)->logger;
    t_master_config* cfg = ((aging_args_t*)arg)->master_config;
    bool* running = ((aging_args_t*)arg)->running_flag;

    if (sem_init(&sem_aging, 0, 0) != 0) {
        log_error(logger, "Error inicializando semáforo de desalojo");
        exit(EXIT_FAILURE);
    }

    if (cfg == NULL) {
        log_error(logger, "Aging thread: configuración NULL. Terminando hilo de aging.");
        return NULL;
    }

    int aging_ms = cfg->tiempo_aging; // TIEMPO_AGING en ms

    if (aging_ms <= 0) {
        log_warning(logger, "Aging thread: TIEMPO_AGING inválido (%d ms). Hilo de aging no se ejecutará.", aging_ms);
        return NULL;
    }



    log_debug(logger, "Aging thread iniciado con intervalo %d ms", aging_ms);

    sem_wait(&sem_aging);

    while (*running) {
        // Dormir por el intervalo de aging (ms)
        log_debug(logger, "Aging thread: durmiendo por %d ms", aging_ms);
        usleep((useconds_t)aging_ms * 1000);
        log_debug(logger, "Aging thread: despertando para recalcular prioridades");

        if (!*running) break;

        // Recalcular prioridades en READY
        recalculate_priorities_in_ready(aging_ms, logger);

        // Despertar al planificador para que procese cambios de prioridad
        sem_post(&planificador_sem);
    }

    log_debug(logger, "Aging thread finalizado");
    return NULL;
}

void post_sem_aging() {
    sem_post(&sem_aging);
}

void calculate_new_priority(querys_conectadas_t* pcb, struct timespec actual_time, int aging_time_ms, t_log* logger) {
    if (aging_time_ms <= 0) {
        log_warning(logger, "Tiempo de aging inválido (%d ms). No se aplicará aging.", aging_time_ms);
        return;
    }

    log_debug(logger, "Calculando nueva prioridad para PID %d con prioridad actual %d", pcb->pid, pcb->prioridad);
    // Calcular diferencia en milisegundos entre actual_time y ready_last_ts
    double diff_ms = (actual_time.tv_sec - pcb->ready_last_ts.tv_sec) * 1000.0
                   + (actual_time.tv_nsec - pcb->ready_last_ts.tv_nsec) / 1e6;
    log_debug(logger, "Tiempo en READY para PID %d: %.2f ms", pcb->pid, diff_ms);

    if (diff_ms >= aging_time_ms) {
        int increments = (int)(diff_ms / aging_time_ms);
        int old_priority = pcb->prioridad;

        // Disminuir prioridad (aumentar "importancia")
        pcb->prioridad -= increments;

        // Asegurar que no baje de 0
        if (pcb->prioridad < 0)
            pcb->prioridad = 0;

        if(old_priority != pcb->prioridad){
        log_info(logger, "Cambio de prioridad de Query: “##<%i> Cambio de prioridad: <%i> - <%i>”", 
                 pcb->pid, old_priority, pcb->prioridad);
        }        

    }
}