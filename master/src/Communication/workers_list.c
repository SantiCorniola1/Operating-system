#include "../Include/Communication/workers_list.h"

static t_list *workers_list = NULL; 
static int worker_id = 0;

static pthread_mutex_t workers_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t worker_id_mutex = PTHREAD_MUTEX_INITIALIZER;


void init_workers_list() {
    if (workers_list == NULL) {
        workers_list = list_create();
        if (workers_list == NULL) {
            perror("Fallo al crear lista de Workers");
        }
    }
}

workers_conectados_t* add_to_workers_list(int socket,int id) {
    workers_conectados_t *new_worker_entry = malloc(sizeof(workers_conectados_t));
    if (new_worker_entry == NULL) {
        perror("Fallo al asignar memoria para la nueva entrada de Worker");
        return NULL;
    }

    new_worker_entry->id = id;
    new_worker_entry->socket = socket;
    new_worker_entry->is_available = true;
    new_worker_entry->assigned_query = -1;  // -1 = no hay query asignada

    pthread_mutex_lock(&workers_mutex);
    list_add(workers_list, new_worker_entry);
    pthread_mutex_unlock(&workers_mutex);
    sem_post_planificador();
    
    return new_worker_entry;
}

int count_workers() {
    pthread_mutex_lock(&workers_mutex);
    int count = list_size(workers_list);
    pthread_mutex_unlock(&workers_mutex);
    return count;
}

void print_workers_list(t_log* logger) {
    pthread_mutex_lock(&workers_mutex);

    if (workers_list == NULL || list_is_empty(workers_list)) {
        log_debug(logger, "Workers: la lista está vacía.");
        pthread_mutex_unlock(&workers_mutex);
        return;
    }

    int sz = list_size(workers_list);
    log_debug(logger, "Workers: cantidad de elementos = %d", sz);

    for (int i = 0; i < sz; i++) {
        workers_conectados_t* w = list_get(workers_list, i);
        if (!w) {
            log_debug(logger, "  [%d] <NULL>", i);
            continue;
        }
        log_debug(logger,
                  "  [%d] ID=%d | Socket=%d | Disponible=%s | Query Asignada=%d",
                  i,
                  w->id,
                  w->socket,
                  w->is_available ? "Si" : "No",
                  w->assigned_query);
    }

    pthread_mutex_unlock(&workers_mutex);
}

workers_conectados_t* find_worker_by_socket(int socket) {
    pthread_mutex_lock(&workers_mutex);
    
    workers_conectados_t* found_worker = NULL;
    for (int i = 0; i < list_size(workers_list); i++) {
        workers_conectados_t* worker = list_get(workers_list, i);
        if (worker->socket == socket) {
            found_worker = worker;
            break;
        }
    }
    
    pthread_mutex_unlock(&workers_mutex);
    return found_worker;
}

workers_conectados_t* find_worker_by_id(int id) {
    pthread_mutex_lock(&workers_mutex);
    
    workers_conectados_t* found_worker = NULL;
    for (int i = 0; i < list_size(workers_list); i++) {
        workers_conectados_t* worker = list_get(workers_list, i);
        if (worker->id == id) {
            found_worker = worker;
            break;
        }
    }
    
    pthread_mutex_unlock(&workers_mutex);
    return found_worker;
}

workers_conectados_t* find_available_worker() {
    pthread_mutex_lock(&workers_mutex);
    
    workers_conectados_t* available_worker = NULL;
    for (int i = 0; i < list_size(workers_list); i++) {
        workers_conectados_t* worker = list_get(workers_list, i);
        if (worker->is_available) {
            available_worker = worker;
            break;
        }
    }
    
    pthread_mutex_unlock(&workers_mutex);
    return available_worker;
}

int find_query_assigned_to_worker(int workwer_socket) {
    pthread_mutex_lock(&workers_mutex);
    
    int assigned_query = -1;
    for (int i = 0; i < list_size(workers_list); i++) {
        workers_conectados_t* worker = list_get(workers_list, i);
        if (worker->socket == workwer_socket) {
            assigned_query = worker->assigned_query;
            break;
        }
    }
    
    pthread_mutex_unlock(&workers_mutex);
    return assigned_query;
    
    
}

void remove_worker_by_socket(int socket) {
    pthread_mutex_lock(&workers_mutex);
    
    for (int i = 0; i < list_size(workers_list); i++) {
        workers_conectados_t* worker = list_get(workers_list, i);
        if (worker->socket == socket) {
            list_remove(workers_list, i);
            free(worker);
            break;
        }
    }
    
    pthread_mutex_unlock(&workers_mutex);
}

void remove_worker_by_id(int id) {
    pthread_mutex_lock(&workers_mutex);
    
    for (int i = 0; i < list_size(workers_list); i++) {
        workers_conectados_t* worker = list_get(workers_list, i);
        if (worker->id == id) {
            list_remove(workers_list, i);
            free(worker);
            break;
        }
    }
    
    pthread_mutex_unlock(&workers_mutex);
}

void set_worker_availability(int id, bool available) {
    pthread_mutex_lock(&workers_mutex);
    
    workers_conectados_t* worker = find_worker_by_id(id);
    if (worker != NULL) {
        worker->is_available = available;
    }
    
    pthread_mutex_unlock(&workers_mutex);
}

void assign_query_to_worker(workers_conectados_t* worker, int query_pid) {
    pthread_mutex_lock(&workers_mutex);
    
   
    if (worker != NULL) {
        worker->assigned_query = query_pid;
        worker->is_available = false;
    }
    
    pthread_mutex_unlock(&workers_mutex);
}

void unassign_query_from_worker(int worker_socket) {
    pthread_mutex_lock(&workers_mutex);
    
    workers_conectados_t* worker = find_worker_by_socket(worker_socket);
    if (worker != NULL) {
        worker->assigned_query = -1;
        worker->is_available = true;
    }
    
    pthread_mutex_unlock(&workers_mutex);
}

void destroy_workers_list() {
    pthread_mutex_lock(&workers_mutex);
    
    if (workers_list != NULL) {
        list_destroy_and_destroy_elements(workers_list, free);
        workers_list = NULL;
    }
    
    pthread_mutex_unlock(&workers_mutex);
}
