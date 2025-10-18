#include "Include/Communication/worker_message_serialization.h"

int deserialize_query(t_query_request* query_request, t_worker_connections* connections)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer));

    // Recibir op_code
    ssize_t bytes = recv(connections->socket_master, &(paquete->op_code), sizeof(op_code_t), 0);
    if (bytes <= 0)
    {
        log_error(connections->logger, "Error al recibir op_code o conexión cerrada");
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    if (paquete->op_code != QUERY_REQUEST)
    {
        log_error(connections->logger, "Error: el op_code recibido no es QUERY_REQUEST");
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Recibir tamaño del stream
    bytes = recv(connections->socket_master, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    if (bytes <= 0)
    {
        log_error(connections->logger, "Error al recibir stream_size o conexión cerrada");
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Recibir stream
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    bytes = recv(connections->socket_master, paquete->buffer->stream, paquete->buffer->stream_size, 0);
    if (bytes <= 0)
    {
        log_error(connections->logger, "Error al recibir stream o conexión cerrada");
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Deserializar query_id, tamaño de nombre de la query, nombre de la query y PC
    
    memcpy(&query_request->query_id, paquete->buffer->stream, sizeof(uint32_t));

    uint32_t query_name_length;
    memcpy(&query_name_length, paquete->buffer->stream, sizeof(uint32_t));

    query_request->query_name = malloc(query_name_length + 1);
    memcpy(query_request->query_name, paquete->buffer->stream + sizeof(uint32_t), query_name_length);
    query_request->query_name[query_name_length] = '\0';
    
    memcpy(&(query_request->pc), paquete->buffer->stream + sizeof(uint32_t) + query_name_length, sizeof(uint32_t));

    // Creo el Path de la Query
    size_t len = strlen(config_path_queries()) 
           + strlen(query_request->query_name) 
           + 2; // 1 para '/', 1 para '\0'
    char query_path[len];
    snprintf(query_path, sizeof(query_path), "%s/%s", config_path_queries(), query_request->query_name);

    // Log Obligatorio ## Query <QUERY_ID>: Se recibe la Query. El path de operaciones es: <PATH_QUERY>
    log_info(connections->logger, "Query %d: Se recibe la Query. El path de operaciones es: %s", query_request->query_id, query_path);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}


int serialize_create_instruction(int storage_socket, char *file_name, char *file_tag, t_log *logger)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete)
        return EXIT_FAILURE;

    paquete->op_code = OP_CREATE;
    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer)
    {
        free(paquete);
        return EXIT_FAILURE;
    }

    uint32_t file_name_length = strlen(file_name);
    uint32_t file_tag_length = strlen(file_tag);

    // Calcular el tamaño del stream
    paquete->buffer->stream_size = sizeof(uint32_t) + file_name_length + sizeof(uint32_t) + file_tag_length;
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar file_name_length, file_name, file_tag_length y file_tag
    memcpy(paquete->buffer->stream, &file_name_length, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + sizeof(uint32_t), file_name, file_name_length);
    memcpy(paquete->buffer->stream + sizeof(uint32_t) + file_name_length, &file_tag_length, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t) + file_name_length, file_tag, file_tag_length);

    // Enviar op_code
    if (send(storage_socket, &(paquete->op_code), sizeof(op_code_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar tamaño del stream
    if (send(storage_socket, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar stream
    if (send(storage_socket, paquete->buffer->stream, paquete->buffer->stream_size, 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    log_debug(logger, "Instrucción CREATE serializada y enviada: file_name='%s', file_tag='%s'", file_name, file_tag);

    return EXIT_SUCCESS;
}

int serialize_commit_instruction(int storage_socket, char *file_name, char *file_tag, t_log *logger)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete)
        return EXIT_FAILURE;

    paquete->op_code = OP_COMMIT;
    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer)
    {
        free(paquete);
        return EXIT_FAILURE;
    }

    uint32_t file_name_length = strlen(file_name);
    uint32_t file_tag_length = strlen(file_tag);

    // Calcular el tamaño del stream
    paquete->buffer->stream_size = sizeof(uint32_t) + file_name_length + sizeof(uint32_t) + file_tag_length;
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar file_name_length, file_name, file_tag_length y file_tag
    memcpy(paquete->buffer->stream, &file_name_length, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + sizeof(uint32_t), file_name, file_name_length);
    memcpy(paquete->buffer->stream + sizeof(uint32_t) + file_name_length, &file_tag_length, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t) + file_name_length, file_tag, file_tag_length);

    // Enviar op_code
    if (send(storage_socket, &(paquete->op_code), sizeof(op_code_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar tamaño del stream
    if (send(storage_socket, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar stream
    if (send(storage_socket, paquete->buffer->stream, paquete->buffer->stream_size, 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    log_debug(logger, "Instrucción COMMIT serializada y enviada: file_name='%s', file_tag='%s'", file_name, file_tag);

    return EXIT_SUCCESS;
}

int serialize_delete_instruction(int storage_socket, char *file_name, char *file_tag, t_log *logger)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete)
        return EXIT_FAILURE;

    paquete->op_code = OP_DELETE;
    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer)
    {
        free(paquete);
        return EXIT_FAILURE;
    }

    uint32_t file_name_length = strlen(file_name);
    uint32_t file_tag_length = strlen(file_tag);

    // Calcular el tamaño del stream
    paquete->buffer->stream_size = sizeof(uint32_t) + file_name_length + sizeof(uint32_t) + file_tag_length;
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar file_name_length, file_name, file_tag_length y file_tag
    memcpy(paquete->buffer->stream, &file_name_length, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + sizeof(uint32_t), file_name, file_name_length);
    memcpy(paquete->buffer->stream + sizeof(uint32_t) + file_name_length, &file_tag_length, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t) + file_name_length, file_tag, file_tag_length);

    // Enviar op_code
    if (send(storage_socket, &(paquete->op_code), sizeof(op_code_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar tamaño del stream
    if (send(storage_socket, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar stream
    if (send(storage_socket, paquete->buffer->stream, paquete->buffer->stream_size, 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    log_debug(logger, "Instrucción DELETE serializada y enviada: file_name='%s', file_tag='%s'", file_name, file_tag);

    return EXIT_SUCCESS;
}

int serialize_truncate_instruction(int storage_socket, char *file_name, char *file_tag, uint32_t size, t_log *logger)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete)
        return EXIT_FAILURE;

    paquete->op_code = OP_TRUNCATE;
    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer)
    {
        free(paquete);
        return EXIT_FAILURE;
    }

    uint32_t file_name_length = strlen(file_name);
    uint32_t file_tag_length = strlen(file_tag);

    // Calcular el tamaño del stream
    paquete->buffer->stream_size = sizeof(uint32_t) + file_name_length + sizeof(uint32_t) + file_tag_length + sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar file_name_length, file_name, file_tag_length, file_tag y size
    memcpy(paquete->buffer->stream, &file_name_length, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + sizeof(uint32_t), file_name, file_name_length);
    memcpy(paquete->buffer->stream + sizeof(uint32_t) + file_name_length, &file_tag_length, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t) + file_name_length, file_tag, file_tag_length);
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t) + file_name_length + file_tag_length, &size, sizeof(uint32_t));

    // Enviar op_code
    if (send(storage_socket, &(paquete->op_code), sizeof(op_code_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar tamaño del stream
    if (send(storage_socket, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar stream
    if (send(storage_socket, paquete->buffer->stream, paquete->buffer->stream_size, 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    log_debug(logger, "Instrucción TRUNCATE serializada y enviada: file_name='%s', file_tag='%s', size=%u", file_name, file_tag, size);

    return EXIT_SUCCESS;
}

int serialize_tag_instruction(int storage_socket, char *file_name, char *file_tag, char *new_file_name, char *new_file_tag, t_log *logger)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete)
        return EXIT_FAILURE;

    paquete->op_code = OP_TAG;
    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer)
    {
        free(paquete);
        return EXIT_FAILURE;
    }

    uint32_t file_name_length = strlen(file_name);
    uint32_t file_tag_length = strlen(file_tag);
    uint32_t new_file_name_length = strlen(new_file_name);
    uint32_t new_file_tag_length = strlen(new_file_tag);

    // Calcular el tamaño del stream
    paquete->buffer->stream_size = sizeof(uint32_t) + file_name_length + sizeof(uint32_t) + file_tag_length +
                                  sizeof(uint32_t) + new_file_name_length + sizeof(uint32_t) + new_file_tag_length;
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar los datos
    uint32_t offset = 0;
    memcpy(paquete->buffer->stream + offset, &file_name_length, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, file_name, file_name_length);
    offset += file_name_length;
    memcpy(paquete->buffer->stream + offset, &file_tag_length, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, file_tag, file_tag_length);
    offset += file_tag_length;
    memcpy(paquete->buffer->stream + offset, &new_file_name_length, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, new_file_name, new_file_name_length);
    offset += new_file_name_length;
    memcpy(paquete->buffer->stream + offset, &new_file_tag_length, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, new_file_tag, new_file_tag_length);

    // Enviar op_code
    if (send(storage_socket, &(paquete->op_code), sizeof(op_code_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar tamaño del stream
    if (send(storage_socket, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar stream
    if (send(storage_socket, paquete->buffer->stream, paquete->buffer->stream_size, 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    log_debug(logger, "Instrucción TAG serializada y enviada: file_name='%s', file_tag='%s', new_file_name='%s', new_file_tag='%s'", file_name, file_tag, new_file_name, new_file_tag);

    return EXIT_SUCCESS;
}