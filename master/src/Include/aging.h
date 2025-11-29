#ifndef AGING_H_
#define AGING_H_

#include <unistd.h> // usleep
#include "Include/planificador.h"

typedef struct {
    t_log* logger;
    t_master_config* master_config;
    bool* running_flag;
    int aging_time;
} aging_args_t;

void* aging_loop(void* arg);
void post_sem_aging();

#endif  // AGING_H_