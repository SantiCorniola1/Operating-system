#ifndef QUERY_FUNCTIONS_H_
#define QUERY_FUNCTIONS_H_

#include "Include/worker_main.h"

// Función para procesar una instrucción
int process_instruction(t_instruction* instruction, t_worker_connections* connections);

#endif /* QUERY_FUNCTIONS_H_ */
