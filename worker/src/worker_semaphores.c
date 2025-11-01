#include "Include/worker_semaphores.h"

sem_t mutex_query_request;

void init_worker_semaphores() {
    sem_init(&mutex_query_request, 0, 0);
}

void destroy_worker_semaphores() {
    sem_destroy(&mutex_query_request);
}

void wait_query_request() {
    sem_wait(&mutex_query_request);
}

void signal_query_request() {
    sem_post(&mutex_query_request);
}
