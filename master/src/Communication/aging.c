
#include "../Include/aging.h"

void* aging_loop(void* arg) {

    t_log* logger = ((aging_args_t*)arg)->logger;
    t_master_config* cfg = ((aging_args_t*)arg)->master_config;
    bool* running = ((aging_args_t*)arg)->running_flag;

    if (cfg == NULL) {
        log_error(logger, "Aging thread: configuración NULL. Terminando hilo de aging.");
        return NULL;
    }

    int aging_ms = cfg->tiempo_aging; // TIEMPO_AGING en ms

    if (aging_ms <= 0) {
        log_warning(logger, "Aging thread: TIEMPO_AGING inválido (%d ms). Hilo de aging no se ejecutará.", aging_ms);
        return NULL;
    }

    log_info(logger, "Aging thread iniciado con intervalo %d ms", aging_ms);

    //esperar a que entre un proceso a ready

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

    log_info(logger, "Aging thread finalizado");
    return NULL;
}