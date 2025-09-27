#ifndef WORKER_MAIN_H_
#define WORKER_MAIN_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <commons/config.h>
#include <commons/log.h>
#include <pthread.h>
#include "utils/utils.h"

// Estructura para mantener las conexiones del worker
typedef struct {
    int socket_storage;
    int socket_master;
    int worker_id;
    t_log* logger;
} t_worker_connections;

// Estructura para representar una query recibida
typedef struct {
    uint32_t query_id;
    char* query_name;
    int pc;
} t_query_request;




#endif /* WORKER_MAIN_H_ */