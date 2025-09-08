#ifndef MASTER_CONNECTIONS_H_
#define MASTER_CONNECTIONS_H_
#include "../../utils/src/utils/utils.h"
#include "utils/Server/Include/server_connection.h"
// Forward declaration



int master_handle_clients(t_log *logger, int socket_servidor);
int master_wait_clients(t_log *logger, int socket_servidor);
void master_process_connections(void *args);

#endif /* MASTER_CONNECTIONS_H_ */