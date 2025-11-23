#include <utils/utils.h>
#include "Include/Communication/storage_message_serialization.h"
#include <sys/socket.h>
#include <string.h>

//esta se usa para create, commit, delete
int deserialize_file_instruction(int socket_master, t_info_file* instr)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer));

    // --- Recibir tamaño del stream ---
    ssize_t bytes = recv(socket_master, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    if (bytes <= 0)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // --- Recibir stream ---
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    bytes = recv(socket_master, paquete->buffer->stream, paquete->buffer->stream_size, 0);
    if (bytes <= 0)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // ========== DESERIALIZACIÓN ==========
    uint32_t offset = 0;

    // ---- file_name_length ----
    uint32_t file_name_length = 0;
    memcpy(&file_name_length, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // ---- file_name ----
    instr->file_name = malloc(file_name_length + 1);
    memcpy(instr->file_name, paquete->buffer->stream + offset, file_name_length);
    instr->file_name[file_name_length] = '\0';
    offset += file_name_length;

    // ---- file_tag_length ----
    uint32_t file_tag_length = 0;
    memcpy(&file_tag_length, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // ---- file_tag ----
    instr->file_tag = malloc(file_tag_length + 1);
    memcpy(instr->file_tag, paquete->buffer->stream + offset, file_tag_length);
    instr->file_tag[file_tag_length] = '\0';
    offset += file_tag_length;

    // ---- query_id ----
    memcpy(&instr->query_id, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // --- Liberar paquete temporal ---
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}

int deserialize_truncate_instruction(int socket_master, t_truncate_file* instr)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer));

    // Recibir tamaño del stream
    ssize_t bytes = recv(socket_master, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    if (bytes <= 0)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Recibir stream completo
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    bytes = recv(socket_master, paquete->buffer->stream, paquete->buffer->stream_size, 0);
    if (bytes <= 0)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // ----- DESERIALIZACIÓN -----
    uint32_t offset = 0;

    // file_name_length
    uint32_t file_name_length;
    memcpy(&file_name_length, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // file_name
    instr->file_name = malloc(file_name_length + 1);
    memcpy(instr->file_name, paquete->buffer->stream + offset, file_name_length);
    instr->file_name[file_name_length] = '\0';
    offset += file_name_length;

    // file_tag_length
    uint32_t file_tag_length;
    memcpy(&file_tag_length, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // file_tag
    instr->file_tag = malloc(file_tag_length + 1);
    memcpy(instr->file_tag, paquete->buffer->stream + offset, file_tag_length);
    instr->file_tag[file_tag_length] = '\0';
    offset += file_tag_length;

    // size
    memcpy(&instr->size, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // query_id
    memcpy(&instr->query_id, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // Liberar paquete
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}

int deserialize_tag_instruction(int socket_master, t_tag_file* instr)
{
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer));

    // Recibir tamaño del stream
    ssize_t bytes = recv(socket_master, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    if (bytes <= 0)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Recibir stream completo
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    bytes = recv(socket_master, paquete->buffer->stream, paquete->buffer->stream_size, 0);
    if (bytes <= 0)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // ----- DESERIALIZACIÓN -----
    uint32_t offset = 0;

    // file_name_length
    uint32_t file_name_length;
    memcpy(&file_name_length, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    instr->file_name = malloc(file_name_length + 1);
    memcpy(instr->file_name, paquete->buffer->stream + offset, file_name_length);
    instr->file_name[file_name_length] = '\0';
    offset += file_name_length;

    // file_tag_length
    uint32_t file_tag_length;
    memcpy(&file_tag_length, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    instr->file_tag = malloc(file_tag_length + 1);
    memcpy(instr->file_tag, paquete->buffer->stream + offset, file_tag_length);
    instr->file_tag[file_tag_length] = '\0';
    offset += file_tag_length;

    // new_file_name_length
    uint32_t new_file_name_length;
    memcpy(&new_file_name_length, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    instr->new_file_name = malloc(new_file_name_length + 1);
    memcpy(instr->new_file_name, paquete->buffer->stream + offset, new_file_name_length);
    instr->new_file_name[new_file_name_length] = '\0';
    offset += new_file_name_length;

    // new_file_tag_length
    uint32_t new_file_tag_length;
    memcpy(&new_file_tag_length, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    instr->new_file_tag = malloc(new_file_tag_length + 1);
    memcpy(instr->new_file_tag, paquete->buffer->stream + offset, new_file_tag_length);
    instr->new_file_tag[new_file_tag_length] = '\0';
    offset += new_file_tag_length;

    // query_id
    memcpy(&instr->query_id, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // Liberar paquete
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}

int deserialize_read_file(int socket_master, t_read_file* instr)
{
    // Asignación de memoria para el paquete temporal (Necesaria para recibir el stream)
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer));

    // --- 1. Recibir tamaño del stream ---
    ssize_t bytes = recv(socket_master, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    if (bytes <= 0)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // --- 2. Recibir stream completo ---
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    bytes = recv(socket_master, paquete->buffer->stream, paquete->buffer->stream_size, 0);
    if (bytes <= 0)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // ========== DESERIALIZACIÓN DE CAMPOS ==========
    uint32_t offset = 0;
    uint32_t file_name_length = 0;
    uint32_t file_tag_length = 0;

    // 1. file_name_length
    memcpy(&file_name_length, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // 2. file_name
    instr->file_name = malloc(file_name_length + 1);
    memcpy(instr->file_name, paquete->buffer->stream + offset, file_name_length);
    instr->file_name[file_name_length] = '\0';
    offset += file_name_length;

    // 3. file_tag_length
    memcpy(&file_tag_length, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // 4. file_tag
    instr->file_tag = malloc(file_tag_length + 1);
    memcpy(instr->file_tag, paquete->buffer->stream + offset, file_tag_length);
    instr->file_tag[file_tag_length] = '\0';
    offset += file_tag_length;
    
    // 5. logical_block
    memcpy(&instr->logical_block, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // 6. query_id
    memcpy(&instr->query_id, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // --- Liberar paquete temporal ---
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}

int deserialize_write_file(int socket_master, t_write_file* instr)
{
    // Asignación de memoria para el paquete temporal (Necesaria para recibir el stream)
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer));

    // --- 1. Recibir tamaño del stream ---
    ssize_t bytes = recv(socket_master, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    if (bytes <= 0)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // --- 2. Recibir stream completo ---
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    bytes = recv(socket_master, paquete->buffer->stream, paquete->buffer->stream_size, 0);
    if (bytes <= 0)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // ========== DESERIALIZACIÓN DE CAMPOS ==========
    uint32_t offset = 0;
    uint32_t file_name_length = 0;
    uint32_t file_tag_length = 0;
    
    // 1. file_name_length
    memcpy(&file_name_length, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // 2. file_name
    instr->file_name = malloc(file_name_length + 1);
    memcpy(instr->file_name, paquete->buffer->stream + offset, file_name_length);
    instr->file_name[file_name_length] = '\0';
    offset += file_name_length;

    // 3. file_tag_length
    memcpy(&file_tag_length, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // 4. file_tag
    instr->file_tag = malloc(file_tag_length + 1);
    memcpy(instr->file_tag, paquete->buffer->stream + offset, file_tag_length);
    instr->file_tag[file_tag_length] = '\0';
    offset += file_tag_length;
    
    // 5. logical_block
    memcpy(&instr->logical_block, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // 6. data_size
    memcpy(&instr->data_size, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // 7. data 
    instr->data = malloc(instr->data_size);
    memcpy(instr->data, paquete->buffer->stream + offset, instr->data_size);
    offset += instr->data_size;
    
    // 8. query_id
    memcpy(&instr->query_id, paquete->buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // --- Liberar paquete temporal ---
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}