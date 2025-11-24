#ifndef STORAGE_MESSAGE_DESERIALIZATION_H
#define STORAGE_MESSAGE_DESERIALIZATION_H

#include <stdint.h>

/*
 * Estructura usada por:
 *   - CREATE
 *   - DELETE
 *   - COMMIT
 * 
 * Deserializada por: deserialize_file_instruction()
 */
typedef struct {
    char* file_name;
    char* file_tag;
    uint32_t query_id;
} t_info_file;

/*
 * Estructura usada por:
 *   - TRUNCATE
 * 
 * Deserializada por: deserialize_truncate_instruction()
 */
typedef struct {
    char* file_name;
    char* file_tag;
    uint32_t size;
    uint32_t query_id;
} t_truncate_file;

/*
 * Estructura usada por:
 *   - TAG
 * 
 * Deserializada por: deserialize_tag_instruction()
 */
typedef struct {
    char* file_name;
    char* file_tag;
    char* new_file_name;
    char* new_file_tag;
    uint32_t query_id;
} t_tag_file;

/*
 * Estructura usada por:
 *   - READ
 * 
 * Deserializada por: deserialize_read_file()
 */
typedef struct {
    char* file_name;
    char* file_tag;
    uint32_t logical_block;
    uint32_t query_id;
} t_read_file;

/*
 * Estructura usada por:
 *   - WRITE
 * 
 * Deserializada por: deserialize_write_file()
 */
typedef struct {
    char* file_name;
    char* file_tag;
    uint32_t logical_block;
    uint32_t data_size;
    void* data;
    uint32_t query_id;
} t_write_file;

/*
 * Declaraciones de funciones de deserialización
 */

int deserialize_file_instruction(int socket_master, t_info_file* instr);

int deserialize_truncate_instruction(int socket_master, t_truncate_file* instr);

int deserialize_tag_instruction(int socket_master, t_tag_file* instr);

int deserialize_write_file(int socket_master, t_write_file* instr);

int deserialize_read_file(int socket_master, t_read_file* instr);

#endif // STORAGE_MESSAGE_DESERIALIZATION_H
