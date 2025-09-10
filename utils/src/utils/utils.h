#ifndef UTILS_H_
#define UTILS_H_

#include <stdlib.h>
#include <stdio.h>
#include <commons/log.h>
#include <commons/config.h>
#include <unistd.h>
#include <stdint.h>
#include <pthread.h>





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
    HANDSHAKESTORAGE= 4
    

} op_code_t;

char *get_config(char *path, char *value, t_log *logger);
//void *serialize_message(t_log *logger, void *mensaje, uint32_t data_size, op_code_t op_code, int socket_conexion);
//void *deserialize_message(int socket_conection, t_log *logger);

#endif
