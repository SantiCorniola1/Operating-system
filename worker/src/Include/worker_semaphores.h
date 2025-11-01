#ifndef WORKER_SEMAPHORES_H
#define WORKER_SEMAPHORES_H

#include "Include/worker_main.h"
#include <semaphore.h>



void init_worker_semaphores();

void destroy_worker_semaphores();

void wait_query_request();

void signal_query_request();


#endif /* WORKER_SEMAPHORES_H */