#ifndef FILE_PARSER_H_
#define FILE_PARSER_H_

#include "Include/worker_main.h"
#include "Include/worker_config.h"

int parse_file(t_query_request* query_request, t_list* query_instructions);
char *get_instruction_string(int instruction_code);

#endif /* FILE_PARSER_H_ */