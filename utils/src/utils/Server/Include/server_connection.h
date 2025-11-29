#ifndef SERVER_CONNECTION_H_
#define SERVER_CONNECTION_H_

// Standard C libraries
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <inttypes.h>
#include <unistd.h>
#include <semaphore.h>

// Commons libraries
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>
#include <commons/collections/list.h>

// Socket libraries
#include <sys/socket.h>

typedef struct
{
  t_log *logger;
  int socket_conexion;
  sem_t sem_ack;
} t_conexion_args;

int create_server_socket(char* port, t_log* logger);
int wait_clients(t_log *logger, int socket_servidor);
// int handle_clients(t_log *logger, int socket_servidor);
// void process_connections(void *args);
// void close_connections(t_log *logger, int socket, t_config *config);

#endif /* SERVER_CONNECTION_H_ */