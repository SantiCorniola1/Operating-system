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