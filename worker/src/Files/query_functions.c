#include "Include/Files/query_functions.h"

int process_instruction(t_instruction* instruction, t_worker_connections* connections, t_log* logger) {

    switch (instruction->instruction) {
        case READ:
            if (inst_read(instruction, connections, logger) != EXIT_SUCCESS) {
                return EXIT_FAILURE;
            }
            
            break;
        case WRITE:
            if (inst_write(instruction, connections, logger) != EXIT_SUCCESS) {
                return EXIT_FAILURE;
            }
            break;
        case TAG:
            if (inst_tag(instruction, connections, logger) != EXIT_SUCCESS) {
                return EXIT_FAILURE;
            }
            break;
        case COMMIT:
            if (inst_commit(instruction, connections, logger) != EXIT_SUCCESS) {
                return EXIT_FAILURE;
            }
            break;
        case FLUSH:
            if (inst_flush(instruction, connections, logger) != EXIT_SUCCESS) {
                return EXIT_FAILURE;
            }
            break;
        case DELETE:
            if (inst_delete(instruction, connections, logger) != EXIT_SUCCESS) {
                return EXIT_FAILURE;
            }
            break;
        case CREATE:
            if (inst_create(instruction, connections, logger) != EXIT_SUCCESS) {
                return EXIT_FAILURE;
            }
            break;
        case TRUNCATE:
            if (inst_truncate(instruction, connections, logger) != EXIT_SUCCESS) {
                return EXIT_FAILURE;
            }
            break;

        case END:
            if (inst_end(instruction, connections, logger) != EXIT_SUCCESS) {
                return EXIT_FAILURE;
            }
            break;
        default:
            printf("Instrucción desconocida: %d\n", instruction->instruction);
            return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}


int inst_read(t_instruction* instruction, t_worker_connections* connections, t_log* logger) {
    // Implementación específica para READ
    log_debug(logger, "Ejecutando función inst_read con parámetros: %s, %s, %s, %s",
             instruction->param1 ? instruction->param1 : "NULL",
             instruction->param2 ? instruction->param2 : "NULL",
             instruction->param3 ? instruction->param3 : "NULL",
           instruction->param4 ? instruction->param4 : "NULL");
    return EXIT_SUCCESS;
}
int inst_write(t_instruction* instruction, t_worker_connections* connections, t_log* logger) {
    // Implementación específica para WRITE
    log_debug(logger, "Ejecutando función inst_write con parámetros: %s, %s, %s, %s",
           instruction->param1 ? instruction->param1 : "NULL",
           instruction->param2 ? instruction->param2 : "NULL",
           instruction->param3 ? instruction->param3 : "NULL",
           instruction->param4 ? instruction->param4 : "NULL");
    return EXIT_SUCCESS;
}
int inst_delete(t_instruction* instruction, t_worker_connections* connections, t_log* logger) {
    // Implementación específica para DELETE
    log_debug(logger, "Ejecutando función inst_delete con parámetros: %s, %s, %s, %s",
           instruction->param1 ? instruction->param1 : "NULL",
           instruction->param2 ? instruction->param2 : "NULL",
           instruction->param3 ? instruction->param3 : "NULL",
           instruction->param4 ? instruction->param4 : "NULL");
    if (serialize_delete_instruction(connections->socket_storage, instruction->param1, instruction->param2) != EXIT_SUCCESS) {
        log_error(logger, "Error al serializar la instrucción DELETE");
        return EXIT_FAILURE;
    }

    log_debug(logger, "Instrucción DELETE procesada correctamente");

    return EXIT_SUCCESS;
}
int inst_create(t_instruction* instruction, t_worker_connections* connections, t_log* logger) {
    // Implementación específica para CREATE

    log_debug(logger, "Ejecutando función inst_create con parámetros: %s, %s, %s, %s",
           instruction->param1 ? instruction->param1 : "NULL",
           instruction->param2 ? instruction->param2 : "NULL",
           instruction->param3 ? instruction->param3 : "NULL",
           instruction->param4 ? instruction->param4 : "NULL");
    if (serialize_create_instruction(connections->socket_storage, instruction->param1, instruction->param2) != EXIT_SUCCESS) {
        log_error(logger, "Error al serializar la instrucción CREATE");
        return EXIT_FAILURE;
    }

    log_debug(logger, "Instrucción CREATE procesada correctamente");
    return EXIT_SUCCESS;
}
int inst_truncate(t_instruction* instruction, t_worker_connections* connections, t_log* logger) {
    // Implementación específica para TRUNCATE
    log_debug(logger, "Ejecutando función inst_truncate con parámetros: %s, %s, %s, %s",
           instruction->param1 ? instruction->param1 : "NULL",
           instruction->param2 ? instruction->param2 : "NULL",
           instruction->param3 ? instruction->param3 : "NULL",
           instruction->param4 ? instruction->param4 : "NULL");
    uint32_t size = atoi(instruction->param3);
    if (serialize_truncate_instruction(connections->socket_storage, instruction->param1, instruction->param2, size) != EXIT_SUCCESS) {
        log_error(logger, "Error al serializar la instrucción TRUNCATE");
        return EXIT_FAILURE;
    }
    log_debug(logger, "Instrucción TRUNCATE procesada correctamente");
    return EXIT_SUCCESS;
}
int inst_tag(t_instruction* instruction, t_worker_connections* connections, t_log* logger) {
    // Implementación específica para TAG
    log_debug(logger, "Ejecutando función inst_tag con parámetros: %s, %s, %s, %s",
           instruction->param1 ? instruction->param1 : "NULL",
           instruction->param2 ? instruction->param2 : "NULL",
           instruction->param3 ? instruction->param3 : "NULL",
           instruction->param4 ? instruction->param4 : "NULL");

    if (serialize_tag_instruction(connections->socket_storage, instruction->param1, instruction->param2, instruction->param3, instruction->param4) != EXIT_SUCCESS) {
        log_error(logger, "Error al serializar la instrucción TAG");
        return EXIT_FAILURE;
    }
    log_debug(logger, "Instrucción TAG procesada correctamente");
    return EXIT_SUCCESS;
}

int inst_commit(t_instruction* instruction, t_worker_connections* connections, t_log* logger) {
    // Implementación específica para COMMIT
    log_debug(logger, "Ejecutando función inst_commit con parámetros: %s, %s, %s, %s",
           instruction->param1 ? instruction->param1 : "NULL",
           instruction->param2 ? instruction->param2 : "NULL",
           instruction->param3 ? instruction->param3 : "NULL",
           instruction->param4 ? instruction->param4 : "NULL");
    
    if (inst_flush(instruction, connections, logger) != EXIT_SUCCESS) {
        log_error(logger, "Error al ejecutar FLUSH antes de COMMIT");
        return EXIT_FAILURE;
    }

    if (serialize_commit_instruction(connections->socket_storage, instruction->param1, instruction->param2) != EXIT_SUCCESS)
    {
        log_error(logger, "Error al serializar la instrucción COMMIT");
        return EXIT_FAILURE;
    }
    log_debug(logger, "Instrucción COMMIT procesada correctamente");
    return EXIT_SUCCESS;
}
int inst_flush(t_instruction* instruction, t_worker_connections* connections, t_log* logger) {
    // Implementación específica para FLUSH
    log_debug(logger, "Ejecutando función inst_flush con parámetros: %s, %s, %s, %s",
           instruction->param1 ? instruction->param1 : "NULL",
           instruction->param2 ? instruction->param2 : "NULL",
           instruction->param3 ? instruction->param3 : "NULL",
           instruction->param4 ? instruction->param4 : "NULL");
    return EXIT_SUCCESS;
}
int inst_end(t_instruction* instruction, t_worker_connections* connections, t_log* logger) {
    // Implementación específica para END
    log_debug(logger, "Ejecutando función inst_end con parámetros: %s, %s, %s, %s",
           instruction->param1 ? instruction->param1 : "NULL",
           instruction->param2 ? instruction->param2 : "NULL",
           instruction->param3 ? instruction->param3 : "NULL",
           instruction->param4 ? instruction->param4 : "NULL");

    set_query_exit_status(0); // Indicar que la query debe finalizar
    return EXIT_SUCCESS;
}