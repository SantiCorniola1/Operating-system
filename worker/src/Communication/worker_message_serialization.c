#include "Include/Communication/worker_message_serialization.h"

int deserialize_query(t_query_request* query_request, int socket_master)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer));

    // Recibir tamaño del stream
    ssize_t bytes = recv(socket_master, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    if (bytes <= 0)
    {
        set_connections_status(0);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Recibir stream
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    bytes = recv(socket_master, paquete->buffer->stream, paquete->buffer->stream_size, 0);
    if (bytes <= 0)
    {
        set_connections_status(0);
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Deserializar query_id, tamaño de nombre de la query, nombre de la query y PC
    
    uint32_t offset = 0;
    memcpy(&query_request->query_id, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    uint32_t query_name_length = 0;
    memcpy(&query_name_length, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    query_request->query_name = malloc(query_name_length + 1);
    memcpy(query_request->query_name, paquete->buffer->stream + offset, query_name_length);
    query_request->query_name[query_name_length] = '\0';
    offset += query_name_length;

    memcpy(&query_request->pc, paquete->buffer->stream + offset, sizeof(uint32_t));

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}


int serialize_create_instruction(int storage_socket, char *file_name, char *file_tag, uint32_t query_id)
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
    paquete->buffer->stream_size = sizeof(uint32_t) + file_name_length + sizeof(uint32_t) + file_tag_length + sizeof(uint32_t);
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
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t) + file_name_length + file_tag_length, &query_id, sizeof(uint32_t));
    // Enviar op_code
    if (send(storage_socket, &(paquete->op_code), sizeof(op_code_t), MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar tamaño del stream
    if (send(storage_socket, &(paquete->buffer->stream_size), sizeof(uint32_t), MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar stream
    if (send(storage_socket, paquete->buffer->stream, paquete->buffer->stream_size, MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

int serialize_query(int master_socket, uint32_t pid, uint32_t pc)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete) return EXIT_FAILURE;

    paquete->buffer = malloc(sizeof(t_buffer));
    if (!paquete->buffer) {
        free(paquete);
        return EXIT_FAILURE;
    }

    // Stream: pid (uint32_t) + pc (uint32_t)
    paquete->buffer->stream_size = sizeof(uint32_t) + sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream) {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar pid y pc
    uint32_t offset = 0;
    memcpy(paquete->buffer->stream + offset, &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, &pc, sizeof(uint32_t));

    // Enviar tamaño del stream
    if (send(master_socket, &(paquete->buffer->stream_size), sizeof(uint32_t), MSG_NOSIGNAL) == -1) {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar stream
    if (send(master_socket, paquete->buffer->stream, paquete->buffer->stream_size, MSG_NOSIGNAL) == -1) {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Liberar memoria
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}

int serialize_commit_instruction(int storage_socket, char *file_name, char *file_tag, uint32_t query_id)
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
    paquete->buffer->stream_size = sizeof(uint32_t) + file_name_length + sizeof(uint32_t) + file_tag_length + sizeof(uint32_t);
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
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t) + file_name_length + file_tag_length, &query_id, sizeof(uint32_t));

    // Enviar op_code
    if (send(storage_socket, &(paquete->op_code), sizeof(op_code_t), MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar tamaño del stream
    if (send(storage_socket, &(paquete->buffer->stream_size), sizeof(uint32_t), MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar stream
    if (send(storage_socket, paquete->buffer->stream, paquete->buffer->stream_size, MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

int serialize_delete_instruction(int storage_socket, char *file_name, char *file_tag, uint32_t query_id)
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
    paquete->buffer->stream_size = sizeof(uint32_t) + file_name_length + sizeof(uint32_t) + file_tag_length + sizeof(uint32_t);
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
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t) + file_name_length + file_tag_length, &query_id, sizeof(uint32_t));

    // Enviar op_code
    if (send(storage_socket, &(paquete->op_code), sizeof(op_code_t), MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar tamaño del stream
    if (send(storage_socket, &(paquete->buffer->stream_size), sizeof(uint32_t), MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar stream
    if (send(storage_socket, paquete->buffer->stream, paquete->buffer->stream_size, MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

int serialize_truncate_instruction(int storage_socket, char *file_name, char *file_tag, uint32_t size, uint32_t query_id)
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
    paquete->buffer->stream_size = sizeof(uint32_t) + file_name_length + sizeof(uint32_t) + file_tag_length + sizeof(uint32_t) + sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar file_name_length, file_name, file_tag_length, file_tag, size, query_id
    memcpy(paquete->buffer->stream, &file_name_length, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + sizeof(uint32_t), file_name, file_name_length);
    memcpy(paquete->buffer->stream + sizeof(uint32_t) + file_name_length, &file_tag_length, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t) + file_name_length, file_tag, file_tag_length);
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t) + file_name_length + file_tag_length, &size, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + 3 * sizeof(uint32_t) + file_name_length + file_tag_length, &query_id, sizeof(uint32_t));

    // Enviar op_code
    if (send(storage_socket, &(paquete->op_code), sizeof(op_code_t), MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar tamaño del stream
    if (send(storage_socket, &(paquete->buffer->stream_size), sizeof(uint32_t), MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Enviar stream
    if (send(storage_socket, paquete->buffer->stream, paquete->buffer->stream_size, MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

int serialize_tag_instruction(int storage_socket, char *file_name, char *file_tag, char *new_file_name, char *new_file_tag, uint32_t query_id)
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
                                  sizeof(uint32_t) + new_file_name_length + sizeof(uint32_t) + new_file_tag_length + sizeof(uint32_t);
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
    offset += new_file_tag_length;
    memcpy(paquete->buffer->stream + offset, &query_id, sizeof(uint32_t));

    // Enviar op_code
    if (send(storage_socket, &(paquete->op_code), sizeof(op_code_t), MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar tamaño del stream
    if (send(storage_socket, &(paquete->buffer->stream_size), sizeof(uint32_t), MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar stream
    if (send(storage_socket, paquete->buffer->stream, paquete->buffer->stream_size, MSG_NOSIGNAL) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

int serialize_read_block (int sock, const char* file, const char* tag, uint32_t block, uint32_t query_id) {
    t_paquete* p = malloc(sizeof(t_paquete));
    p->op_code = OP_READ_BLOCK; // Set the appropriate op_code
    p->buffer = malloc(sizeof(t_buffer));

    uint32_t lf = strlen(file), lt = strlen(tag);
    p->buffer->stream_size = sizeof(uint32_t)+lf + sizeof(uint32_t)+lt + sizeof(uint32_t) + sizeof(uint32_t);
    p->buffer->stream = malloc(p->buffer->stream_size);

    uint32_t off=0;
    memcpy(p->buffer->stream+off, &lf, sizeof(uint32_t)); off+=4;
    memcpy(p->buffer->stream+off, file, lf); off+=lf;
    memcpy(p->buffer->stream+off, &lt, sizeof(uint32_t)); off+=4;
    memcpy(p->buffer->stream+off, tag, lt); off+=lt;
    memcpy(p->buffer->stream+off, &block, sizeof(uint32_t));
    off += sizeof(uint32_t);
    memcpy(p->buffer->stream+off, &query_id, sizeof(uint32_t));

    if (send(sock, &p->op_code, sizeof(op_code_t), MSG_NOSIGNAL) == -1) return EXIT_FAILURE;
    if (send(sock, &p->buffer->stream_size, sizeof(uint32_t), MSG_NOSIGNAL) == -1) return EXIT_FAILURE;
    if (send(sock, p->buffer->stream, p->buffer->stream_size, MSG_NOSIGNAL) == -1) return EXIT_FAILURE;

    return EXIT_SUCCESS;
}

int serialize_write_block(int sock, const char* file, const char* tag, uint32_t block,
                          const void* data, uint32_t size, uint32_t query_id) {
    t_paquete* p = malloc(sizeof(t_paquete));
    p->op_code = OP_WRITE_BLOCK;
    p->buffer = malloc(sizeof(t_buffer));

    uint32_t lf=strlen(file), lt=strlen(tag);
    p->buffer->stream_size = sizeof(uint32_t)+lf + sizeof(uint32_t)+lt
                           + sizeof(uint32_t) /*block*/ + sizeof(uint32_t) /*size*/ + size + sizeof(uint32_t);
    p->buffer->stream = malloc(p->buffer->stream_size);

    uint32_t off=0;
    memcpy(p->buffer->stream+off,&lf,4); off+=4; memcpy(p->buffer->stream+off,file,lf); off+=lf;
    memcpy(p->buffer->stream+off,&lt,4); off+=4; memcpy(p->buffer->stream+off,tag,lt); off+=lt;
    memcpy(p->buffer->stream+off,&block,4); off+=4;
    memcpy(p->buffer->stream+off,&size,4);  off+=4;
    memcpy(p->buffer->stream+off,data,size);
    off += size;
    memcpy(p->buffer->stream+off, &query_id, sizeof(uint32_t));

    if (send(sock,&p->op_code,sizeof(op_code_t),MSG_NOSIGNAL)==-1) return EXIT_FAILURE;
    if (send(sock,&p->buffer->stream_size,sizeof(uint32_t),MSG_NOSIGNAL)==-1) return EXIT_FAILURE;
    if (send(sock,p->buffer->stream,p->buffer->stream_size,MSG_NOSIGNAL)==-1) return EXIT_FAILURE;
    return EXIT_SUCCESS;
}

int serialize_read_to_master(int worker_socket, const void* data, char * file_tag) {
    t_paquete* p = malloc(sizeof(t_paquete));
    p->op_code = ENVIO_READ;
    p->buffer = malloc(sizeof(t_buffer));

    uint32_t lt=strlen(file_tag);
    p->buffer->stream_size = sizeof(uint32_t) /*tag length*/ + lt
                           + sizeof(uint32_t) /*data size*/ + strlen(data);
    p->buffer->stream = malloc(p->buffer->stream_size);

    uint32_t off=0;
    memcpy(p->buffer->stream+off,&lt,4); off+=4; memcpy(p->buffer->stream+off,file_tag,lt); off+=lt;
    uint32_t data_size = (uint32_t)strlen(data);
    memcpy(p->buffer->stream+off,&data_size,4); off+=4;
    memcpy(p->buffer->stream+off,data,data_size);

    if (send(worker_socket,&p->op_code,sizeof(op_code_t),MSG_NOSIGNAL)==-1) return EXIT_FAILURE;
    if (send(worker_socket,&p->buffer->stream_size,sizeof(uint32_t),MSG_NOSIGNAL)==-1) return EXIT_FAILURE;
    if (send(worker_socket,p->buffer->stream,p->buffer->stream_size,MSG_NOSIGNAL)==-1) return EXIT_FAILURE;
    free(p->buffer->stream);
    free(p->buffer);
    free(p);
    return EXIT_SUCCESS;
}

int recv_block_exact(int sock, void* dest, uint32_t size) {
    uint32_t recvd = 0;
    while (recvd < size) {
        int n = recv(sock, (uint8_t*)dest + recvd, size - recvd, 0);
        if (n <= 0) return EXIT_FAILURE;
        recvd += (uint32_t)n;
    }
    return EXIT_SUCCESS;
}