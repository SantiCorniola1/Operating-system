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

    uint32_t base = (uint32_t)atoi(instruction->param3);
    uint32_t size = (uint32_t)atoi(instruction->param4);

    t_list* parts = split_in_pages(base, size);
    void* out = malloc(size);
    uint32_t written = 0;

    // -------------------------------------HARDCODE--------------------------------------------

    // Concateno el file y tag para enviar al master 
    char* contenido_prueba = malloc(strlen("Santi Puto") + 1);
    strcpy(contenido_prueba, "Santi Puto");
    char* tag_file2 = malloc(strlen(instruction->param1) + strlen(instruction->param2) + 2);
    strcpy(tag_file2, instruction->param1);
    strcat(tag_file2, ":");
    strcat(tag_file2, instruction->param2);

    // enviar al master
    if (serialize_read_to_master(connections->socket_master, contenido_prueba, tag_file2) != EXIT_SUCCESS) {
        log_error(logger, "Error al enviar datos leídos al Master");
        for (int i=0;i<list_size(parts);++i) free(list_get(parts,i));
        list_destroy(parts);
        free(out);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
    // --------------------------------------------------------------------------------------
    for (int i = 0; i < list_size(parts); ++i) {
        page_slice_t* s = list_get(parts, i);
        page_entry_t* pe = mm_get_or_load_page(instruction->param1, instruction->param2, s->logical_page, connections->socket_storage, logger);
        if (!pe) 
        { 
            log_error(logger, "READ: no se pudo cargar pag %u", s->logical_page); 
            if (parts) { for (int i=0;i<list_size(parts);++i) free(list_get(parts,i)); list_destroy(parts); }
            if (out) free(out);
            return EXIT_FAILURE; 
        }

        // retardo y copia
        if (memory_read((uint32_t)pe->frame, s->in_page_offset, s->length_in_this_page, (uint8_t*)out + written) != EXIT_SUCCESS) {
            if (parts) { for (int i=0;i<list_size(parts);++i) free(list_get(parts,i)); list_destroy(parts); }
            if (out) free(out);
            return EXIT_FAILURE;
        }

        // log acceso físico (opcional/DEBUG) y avance
        log_info(logger, "Query %d: Acción: LEER - Dirección Física: frame=%d+%u - Valor: <bin:%u bytes>",
                 connections->worker_id, pe->frame, s->in_page_offset, s->length_in_this_page); // :contentReference[oaicite:13]{index=13}

        written += s->length_in_this_page;
    }

    // Concateno el file y tag para enviar al master 
    char* tag_file = malloc(strlen(instruction->param1) + strlen(instruction->param2) + 2);
    strcpy(tag_file, instruction->param1);
    strcat(tag_file, ":");
    strcat(tag_file, instruction->param2);

    // enviar al master
    if (serialize_read_to_master(connections->socket_master, out, tag_file) != EXIT_SUCCESS) {
        log_error(logger, "Error al enviar datos leídos al Master");
        for (int i=0;i<list_size(parts);++i) free(list_get(parts,i));
        list_destroy(parts);
        free(out);
        return EXIT_FAILURE;
    }

    // logs mínimos
    log_info(logger, "## Query %d: - Instrucción realizada: READ", connections->worker_id); // :contentReference[oaicite:14]{index=14}

    // cleanup
    for (int i=0;i<list_size(parts);++i) free(list_get(parts,i));
    list_destroy(parts);
    free(out);
    return EXIT_SUCCESS;
}

int inst_write(t_instruction* instruction, t_worker_connections* connections, t_log* logger) {
    // WRITE <FILE> <TAG> <BASE> <CONTENIDO>
    sleep(5);
    log_debug(logger, "Ejecutando función inst_write");
    return EXIT_SUCCESS;
    uint32_t base = (uint32_t)atoi(instruction->param3);
    char* contenido = malloc(strlen(instruction->param4) + 1);
    strcpy(contenido, instruction->param4);
    uint32_t size = (uint32_t)strlen(contenido);

    t_list* parts = split_in_pages(base, size);
    uint32_t consumed = 0;

    for (int i = 0; i < list_size(parts); ++i) {
        page_slice_t* s = list_get(parts, i);
        page_entry_t* pe = mm_get_or_load_page(instruction->param1, instruction->param2, s->logical_page, connections->socket_storage, logger);
        if (!pe) 
        { 
            log_error(logger, "WRITE: no se pudo cargar pag %u", s->logical_page); 
            if (parts) { for (int i=0;i<list_size(parts);++i) free(list_get(parts,i)); list_destroy(parts); }
            return EXIT_FAILURE; 
        }

        if (memory_write((uint32_t)pe->frame, s->in_page_offset, (const uint8_t*)contenido + consumed, s->length_in_this_page) != EXIT_SUCCESS) {
            if (parts) { for (int i=0;i<list_size(parts);++i) free(list_get(parts,i)); list_destroy(parts); }
            return EXIT_FAILURE;
        }

        // marcar dirty + logs
        pe->modified = true;
        log_info(logger, "Query %d: Acción: ESCRIBIR - Dirección Física: frame=%d+%u - Valor: <bin:%u bytes>",
                 connections->worker_id, pe->frame, s->in_page_offset, s->length_in_this_page); // :contentReference[oaicite:15]{index=15}

        consumed += s->length_in_this_page;
    }

    log_info(logger, "## Query %d: - Instrucción realizada: WRITE", connections->worker_id); // :contentReference[oaicite:16]{index=16}

    for (int i=0;i<list_size(parts);++i) free(list_get(parts,i));
    list_destroy(parts);
    return EXIT_SUCCESS;
}

int inst_delete(t_instruction* instruction, t_worker_connections* connections, t_log* logger) {
    // Implementación específica para DELETE
    log_debug(logger, "Ejecutando función inst_delete con parámetros: %s, %s, %s, %s",
           instruction->param1 ? instruction->param1 : "NULL",
           instruction->param2 ? instruction->param2 : "NULL",
           instruction->param3 ? instruction->param3 : "NULL",
           instruction->param4 ? instruction->param4 : "NULL");
    return EXIT_SUCCESS;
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
    return EXIT_SUCCESS;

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
    return EXIT_SUCCESS;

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
    return EXIT_SUCCESS;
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
    return EXIT_SUCCESS;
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
    // FLUSH <FILE:TAG>
    log_debug(logger, "Ejecutando función inst_flush con parámetros: %s, %s, %s, %s",
           instruction->param1 ? instruction->param1 : "NULL",
           instruction->param2 ? instruction->param2 : "NULL",
           instruction->param3 ? instruction->param3 : "NULL",
           instruction->param4 ? instruction->param4 : "NULL");
    return EXIT_SUCCESS;

    if (mm_flush_file_tag(instruction->param1, instruction->param2, connections->socket_storage, logger) != EXIT_SUCCESS) {
        log_error(logger, "FLUSH: fallo al persistir %s:%s", instruction->param1, instruction->param2);
        return EXIT_FAILURE;
    }

    log_info(logger, "## Query %d: - Instrucción realizada: FLUSH", connections->worker_id); // :contentReference[oaicite:17]{index=17}
    return EXIT_SUCCESS;
}
int inst_end(t_instruction* instruction, t_worker_connections* connections, t_log* logger) {
    // Implementación específica para END
    op_code_t end_code = END_COMAND;
    log_debug(logger, "Ejecutando función inst_end con parámetros: %s, %s, %s, %s",
           instruction->param1 ? instruction->param1 : "NULL",
           instruction->param2 ? instruction->param2 : "NULL",
           instruction->param3 ? instruction->param3 : "NULL",
           instruction->param4 ? instruction->param4 : "NULL");
    set_query_exit_status(1); // Indicar que la query debe finalizar
    if(send(connections->socket_master, &end_code, sizeof(op_code_t), 0) == -1) {
        log_error(logger, "Worker %d: Error al enviar OP_CODE al Master", connections->worker_id);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

int receive_response_from_storage(t_worker_connections* connections, t_log* logger) {
    int socket_storage = connections->socket_storage;
    int worker_id = connections->worker_id;

    op_code_t response_code;

    // Recibir op_code de respuesta del Storage
    if (recv(socket_storage, &response_code, sizeof(op_code_t), 0) <= 0) {
        log_error(logger, "Worker %d: Error al recibir op_code de respuesta del Storage o conexión cerrada", worker_id);
        return EXIT_FAILURE; // Indicar error
    }

    log_debug(logger, "Worker %d: Op_code de respuesta %d recibido del Storage", worker_id, response_code);

    switch (response_code) {
        case TAG_INEXISTENTE:
            log_warning(logger, "Worker %d: Tag inexistente recibido del Storage", worker_id);
            break;
        case TAG_PREEXISTENTE:
            log_warning(logger, "Worker %d: Tag preexistente recibido del Storage", worker_id);

            break;
        case ESPACIO_INSUFICIENTE:
            log_warning(logger, "Worker %d: Espacio insuficiente recibido del Storage", worker_id);
            break;
        case ESCRITURA_NO_PERMITIDA:    
            log_warning(logger, "Worker %d: Escritura no permitida recibido del Storage", worker_id);
            break;
        case LECTURA_O_ESCRITURA_FUERA_DE_LIMITE:
            log_warning(logger, "Worker %d: Lectura o escritura fuera de límite recibido del Storage", worker_id);
            break;
        default:
            log_debug(logger, "Worker %d: Respuesta del Storage procesada correctamente", worker_id);
            return EXIT_SUCCESS;
            break;
    }
    if(send(connections->socket_master, &response_code, sizeof(op_code_t), 0) == -1) {
        log_error(logger, "Worker %d: Error al enviar OP_CODE al Master", worker_id);
        return EXIT_FAILURE;
    }
    set_query_exit_status(1); // Terminar la ejecución de la query    
    return EXIT_SUCCESS;
}


// void split_file_tag(const char* param, char** file, char** tag) {
//     char* p = strdup(param);
//     char* sep = strchr(p, ':');
//     *sep = '\0';
//     *file = strdup(p);
//     *tag  = strdup(sep+1);
//     free(p);
// }

