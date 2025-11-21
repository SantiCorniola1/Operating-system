#include "../Include/Communication/query_control_list.h"

static t_list *query_control_connected_list = NULL; 

static int id = 0;

static pthread_mutex_t m_query_control = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t id_mutex = PTHREAD_MUTEX_INITIALIZER;

void init_query_control_connected_list() {
    if (query_control_connected_list == NULL) {
        query_control_connected_list = list_create();
        if (query_control_connected_list == NULL) {
            perror("Fallo al crear lista de Query Control");
        }
    }
}

querys_conectadas_t* add_to_query_control_connected_list(int socket, int prioridad, char* query_name) {
    querys_conectadas_t *new_query_entry = malloc(sizeof(querys_conectadas_t));
    if (new_query_entry == NULL) {
        perror("Fallo al asignar memoria para la nueva entrada de Query");
        return NULL;
    }

    pthread_mutex_lock(&id_mutex);
    new_query_entry->pid = id;
    id++;
    pthread_mutex_unlock(&id_mutex);

    new_query_entry->prioridad = prioridad;
    new_query_entry->query_socket = socket;
    new_query_entry->pc = 0;
    new_query_entry->socket_worker_asociado = -1;   // -1 = no asociado
    new_query_entry->query_name = strdup(query_name); // Copia del path
    if (new_query_entry->query_name == NULL) {
        perror("Fallo al asignar memoria para query_name");
        free(new_query_entry);
        return NULL;
    }

    pthread_mutex_lock(&m_query_control);
    list_add(query_control_connected_list, new_query_entry);
    pthread_mutex_unlock(&m_query_control);
    return new_query_entry;
}

void print_query_control_connected_list(t_log* logger) {
    pthread_mutex_lock(&m_query_control);

    if (query_control_connected_list == NULL || list_is_empty(query_control_connected_list)) {
        log_debug(logger, "QueryControl: la lista está vacía.");
        pthread_mutex_unlock(&m_query_control);
        return;
    }

    int sz = list_size(query_control_connected_list);
    log_debug(logger, "QueryControl: cantidad de elementos = %d", sz);

    for (int i = 0; i < sz; i++) {
        querys_conectadas_t* q = list_get(query_control_connected_list, i);
        if (!q) {
            log_debug(logger, "  [%d] <NULL>", i);
            continue;
        }
        log_debug(logger,
                  "  [%d] PID=%d | Prioridad=%d | Socket Query=%d | Socket Worker=%d | Path=%s",
                  i,
                  q->pid,
                  q->prioridad,
                  q->query_socket,
                  q->socket_worker_asociado,
                  q->query_name ? q->query_name : "(null)");
    }

    pthread_mutex_unlock(&m_query_control);
}

querys_conectadas_t* find_query_by_socket(int socket) {
    pthread_mutex_lock(&m_query_control);

    for (int i = 0; i < list_size(query_control_connected_list); i++) {
        querys_conectadas_t* query = list_get(query_control_connected_list, i);
        if (query->query_socket == socket) {
            pthread_mutex_unlock(&m_query_control);
            return query;
        }
    }
    
    pthread_mutex_unlock(&m_query_control);
    return NULL;
}

querys_conectadas_t* find_query_by_pid(int pid) {
    pthread_mutex_lock(&m_query_control);

    for (int i = 0; i < list_size(query_control_connected_list); i++) {
        querys_conectadas_t* query = list_get(query_control_connected_list, i);
        if (query->pid == pid) {
            pthread_mutex_unlock(&m_query_control);
            return query;
        }
    }
    
    pthread_mutex_unlock(&m_query_control);
    return NULL;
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

        log_debug(logger,
            "Aging aplicado a PID %d: Prioridad %d -> %d (tiempo en READY: %.2f ms, cada %d ms)",
            pcb->pid,
            old_priority,
            pcb->prioridad,
            diff_ms,
            aging_time_ms
        );
    }
}


int find_socket_worker_by_query_socket(int socket_query) {
    pthread_mutex_lock(&m_query_control);

    for (int i = 0; i < list_size(query_control_connected_list); i++) {
        querys_conectadas_t* query = list_get(query_control_connected_list, i);
        if (query->query_socket == socket_query) {
            int socket_worker = query->socket_worker_asociado;
            pthread_mutex_unlock(&m_query_control);
            return socket_worker;
        }
    }
    
    pthread_mutex_unlock(&m_query_control);
    return -1; // No encontrado
}