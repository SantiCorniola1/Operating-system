#ifndef WORKER_MAIN_H_
#define WORKER_MAIN_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <commons/config.h>
#include <commons/log.h>
#include <pthread.h>
#include <commons/collections/list.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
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

typedef struct {
    int instruction;
    char* param1;
    char* param2;
    char* param3;
    char* param4;
} t_instruction;

typedef struct {
    int socket_master;
    t_query_request* query_request;
    t_log* logger;
} t_worker_request;

typedef enum
{
    READ= 1,
    WRITE= 2,
    CREATE= 3,
    DELETE= 4,
    TRUNCATE= 5,
    TAG= 6,
    COMMIT= 7,
    FLUSH= 8,
    END= 9

} inst_codes_t;


#define EXIT_WITH_ERROR 2

#endif /* WORKER_MAIN_H_ */