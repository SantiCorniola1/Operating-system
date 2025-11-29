#ifndef UTILS_H_
#define UTILS_H_

#include <stdlib.h>
#include <stdio.h>
#include <commons/log.h>
#include <commons/config.h>
#include <unistd.h>
#include <stdint.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/socket.h>

// MSG_NOSIGNAL no existe en macOS, definirlo si no está disponible
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif






/**
 * @brief Imprime un saludo por consola
 * @param quien Módulo desde donde se llama a la función
 * @return No devuelve nada
 */
typedef enum
{

    // Handshake types 
    HANDSHAKEQC= 1,
    HANDSHAKEMASTER= 2,
    HANDSHAKEWORKER= 3,
    HANDSHAKESTORAGE= 4,

    // 
    QUERY_REQUEST = 10,

    // Instruction types
    OP_READ= 20,
    OP_WRITE= 21,
    OP_CREATE= 22,
    OP_DELETE= 23,
    OP_TRUNCATE= 24,
    OP_TAG= 25,
    OP_COMMIT= 26,
    OP_FLUSH= 27,
    OP_END= 28,

    DESALOJO=49,
    ENVIO_READ=50,
    END_COMAND=51,
    TAG_INEXISTENTE=52,
    TAG_PREEXISTENTE=53,
    ESPACIO_INSUFICIENTE=54,
    ESCRITURA_NO_PERMITIDA=55,
    LECTURA_O_ESCRITURA_FUERA_DE_LIMITE=56,
    DISC=57,
    OPERACION_OK=58,
    FILE_PREEXISTENTE=59,
    
    // A definir
    OP_READ_BLOCK = 80,
    OP_WRITE_BLOCK = 81,

    CLOSE_CONNECTION = 100,
    DISCONNECT = 101,
    DISCONNECT_ACK = 102
    

    

} op_code_t;

typedef struct
{
    uint32_t stream_size;
    void *stream; // Payload

} t_buffer;

typedef struct
{
    op_code_t op_code; // Update to use op_code_t
    t_buffer *buffer;
} t_paquete;

char *get_config(char *path, char *value, t_log *logger);
// void *serialize_message(t_log *logger, void *mensaje, uint32_t data_size, op_code_t op_code, int socket_conexion);
// void *deserialize_message(int socket_conection, t_log *logger);

#endif
