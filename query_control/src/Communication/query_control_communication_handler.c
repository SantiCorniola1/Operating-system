#include "../Include/Communication/query_control_communication_handler.h"
#include <sys/stat.h>

int query_control_handshake_master(int socket_master, t_log* logger)
{
    log_debug(logger, "Query Control realizando handshake con Master");

    // Enviar handshake op_code
    op_code_t handshake = HANDSHAKEQC;
    if (send(socket_master, &handshake, sizeof(op_code_t), 0) == -1) {
        log_error(logger, "Error al enviar handshake al Master");
        return -1;
    }

    // TODO: Recibir confirmación del Master si es necesario

    log_debug(logger, "Handshake con Master completado");
    return 0;
}

int query_control_process_read_message(t_query_control_connection* connection, void* data, size_t data_size)
{
    t_log* logger = connection->logger;

    // TODO: Procesar datos de lectura según protocolo definido
    // Ejemplo: File:Tag y contenido leído

    log_info(logger, "## Lectura realizada: Archivo <File:Tag>, contenido: <CONTENIDO>");

    return 0;
}

int query_control_process_finish_message(t_query_control_connection* connection, char* motivo)
{
    t_log* logger = connection->logger;

    log_info(logger, "## Query Finalizada - %s", motivo);

    return 0;
}

int query_control_validate_query_file(char* query_path, t_log* logger)
{
    struct stat file_stat;

    if (stat(query_path, &file_stat) == 0) {
        if (S_ISREG(file_stat.st_mode)) {
            log_debug(logger, "Archivo de query validado: %s", query_path);
            return 0;
        } else {
            log_error(logger, "El path especificado no es un archivo regular: %s", query_path);
            return -1;
        }
    } else {
        log_error(logger, "No se puede acceder al archivo de query: %s", query_path);
        return -1;
    }
}
