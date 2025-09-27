#ifndef WORKER_MESSAGE_SERIALIZATION_H_
#define WORKER_MESSAGE_SERIALIZATION_H_

#include "Include/worker_main.h"

int deserialize_query(t_query_request* query_request, t_worker_connections* connections);

#endif /* WORKER_MESSAGE_SERIALIZATION_H_ */