#include "../../Include/storage_operation_handlers.h"
#include "../../Include/Communication/storage_message_serialization.h"
#include "../../Include/storage_metadata_ops.h"
#include "../../Include/storage_hardlink_ops.h"
#include "../../Include/storage_path_utils.h"
#include "../../Include/storage_block_io.h"
#include "../../Include/storage_bitmap.h"
#include "../../Include/storage_hash.h"
#include "../../Include/storage_init.h"
#include "../../Include/storage_delays.h"
#include "../../Include/storage_config.h"
#include <commons/string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "utils/utils.h"
#include <dirent.h>
#include <sys/types.h>

#define INITIAL_FILE_NAME "initial_file"
#define INITIAL_TAG_NAME "BASE"
#define LOGICAL_BLOCKS_DIR "logical_blocks"
#define FILES_DIR "files"
#define METADATA_FILE "metadata.config"


// Función auxiliar para enviar datos completos
static int send_all(int socket_fd, const void *buffer, size_t length)
{
    size_t total_sent = 0;
    const char *bytes = buffer;

    while (total_sent < length)
    {
        ssize_t sent = send(socket_fd, bytes + total_sent, length - total_sent, MSG_NOSIGNAL);
        if (sent <= 0)
        {
            return -1;
        }
        total_sent += (size_t)sent;
    }

    return 0;
}

void handle_create_file(t_worker_info *worker_info, t_log *logger)
{
    t_info_file instr;
    int result = EXIT_FAILURE;

    if (deserialize_file_instruction(worker_info->socket_conexion, &instr))
    {
        log_error(logger, "Error deserializando CREATE del worker %d", worker_info->worker_id);
        send(worker_info->socket_conexion, &result, sizeof(op_code_t), MSG_NOSIGNAL);
        return;
    }

    aplicar_retardo_operacion();

    if (!crear_sub_file(config->punto_montaje, instr.file_name, instr.file_tag, logger))
    {
        log_error(logger, "Error creando File %s:%s", instr.file_name, instr.file_tag);
        result = FILE_PREEXISTENTE;
    }
    else
    {
        log_info(logger, "##%u - File Creado %s:%s", instr.query_id, instr.file_name, instr.file_tag);
        result = OPERACION_OK;
    }

    if (send(worker_info->socket_conexion, &result, sizeof(op_code_t), MSG_NOSIGNAL) <= 0)
    {
        log_error(logger, "No se pudo enviar resultado de CREATE al worker %d", worker_info->worker_id);
    }
    free(instr.file_name);
    free(instr.file_tag);
}

void handle_truncate_file(t_worker_info *worker_info, t_log *logger)
{
    t_truncate_file instr;
    int result = EXIT_FAILURE;

    if (deserialize_truncate_instruction(worker_info->socket_conexion, &instr) == EXIT_FAILURE)
    {
        log_error(logger, "Error deserializando TRUNCATE del worker %d", worker_info->worker_id);
        send(worker_info->socket_conexion, &result, sizeof(op_code_t), MSG_NOSIGNAL);
        return;
    }

    aplicar_retardo_operacion();

    int cantidad_bloques_actual = retornar_cant_bloques_file(config->punto_montaje, instr.file_name, instr.file_tag, logger);
    if (cantidad_bloques_actual < 0)
    {
        log_error(logger, "No se pudo obtener la cantidad de bloques para %s:%s", instr.file_name, instr.file_tag);

    }
    else
    {
        if (superblock == NULL )
        {
            log_error(logger, "No se pudo leer el superbloque para TRUNCATE");
        }
        else
        {
            if (instr.size % superblock->block_size != 0)
            {
                log_error(logger, "Tamaño inválido para TRUNCATE. Debe ser múltiplo de %d", superblock->block_size);
            }
            else
            {
                int cantidad_bloques_pedida = instr.size / superblock->block_size;

                if (cantidad_bloques_actual < cantidad_bloques_pedida)
                {
                    int bloques_a_agregar = cantidad_bloques_pedida - cantidad_bloques_actual;
                    if (agregar_bloques_file(config->punto_montaje, instr.file_name, instr.file_tag, cantidad_bloques_actual,
                                             bloques_a_agregar, logger, instr.query_id))
                    {
                        result = OPERACION_OK;
                    }
                    else {

                    }
                }
                else if (cantidad_bloques_actual > cantidad_bloques_pedida)
                {
                    int bloques_a_eliminar = cantidad_bloques_actual - cantidad_bloques_pedida;
                    if (eliminar_bloques_file(config->punto_montaje, instr.file_name, instr.file_tag, cantidad_bloques_actual,
                                              bloques_a_eliminar, logger, instr.query_id))
                    {
                        result = OPERACION_OK;
                    }
                }
                else
                {
                    log_info(logger, "El tamaño solicitado es igual al actual, no se realizan cambios - File: %s, Tag: %s", instr.file_name, instr.file_tag);
                    result = OPERACION_OK;
                }

                if (result == OPERACION_OK)
                {
                    log_info(logger, "##%u - File Truncado %s:%s - Tamaño: %u", instr.query_id, instr.file_name, instr.file_tag, instr.size);
                }
            }
        }
    }

    if (send(worker_info->socket_conexion, &result, sizeof(op_code_t), MSG_NOSIGNAL) <= 0)
    {
        log_error(logger, "No se pudo enviar resultado de TRUNCATE al worker %d", worker_info->worker_id);
    }

    free(instr.file_name);
    free(instr.file_tag);
}

void handle_write_file(t_worker_info *worker_info, t_log *logger)
{
    t_write_file instr = {0};
    op_code_t op_code;
    if (deserialize_write_file(worker_info->socket_conexion, &instr) == EXIT_FAILURE)
    {
        log_error(logger, "Error deserializando WRITE del worker %d", worker_info->worker_id);
        return;
    }

    aplicar_retardo_operacion();

    if (superblock == NULL)
    {
        log_error(logger, "No se pudo leer el superbloque para WRITE");
        goto cleanup;
    }

    size_t block_size = (size_t)superblock->block_size;
    if (instr.data_size != block_size)
    {
        log_error(logger, "WRITE inválido para %s:%s - data_size=%u, block_size=%zu",
                  instr.file_name, instr.file_tag, instr.data_size, block_size);
        goto cleanup;
    }

    t_file_metadata *metadata = leer_metadata(config->punto_montaje, instr.file_name, instr.file_tag, logger);
    if (metadata == NULL)
    {
        goto cleanup;
    }

    if (metadata->estado == COMMITED)
    {
        log_error(logger, "WRITE no permitido sobre %s:%s en estado COMMITED", instr.file_name, instr.file_tag);
        destruir_metadata(metadata);
        op_code = ESCRITURA_NO_PERMITIDA;
        if (send(worker_info->socket_conexion, &op_code, sizeof(op_code_t), MSG_NOSIGNAL) <= 0){
            log_error(logger, "No se pudo enviar resultado de WRITE al worker %d", worker_info->worker_id);
            return;
        }
        goto cleanup;
    }

    if (instr.logical_block >= (uint32_t)metadata->blocks_count)
    {
        log_error(logger, "WRITE fuera de rango para %s:%s - bloque %u (total %d)",
                  instr.file_name, instr.file_tag, instr.logical_block, metadata->blocks_count);
        destruir_metadata(metadata);
        op_code = LECTURA_O_ESCRITURA_FUERA_DE_LIMITE;
        if (send(worker_info->socket_conexion, &op_code, sizeof(op_code_t), MSG_NOSIGNAL) <= 0){
            log_error(logger, "No se pudo enviar resultado de WRITE al worker %d", worker_info->worker_id);
            return;
        }
        goto cleanup;
    }

    int bloque_fisico_actual = metadata->blocks[instr.logical_block];
    char *block_path = generar_path_bloque_fisico(config->punto_montaje, bloque_fisico_actual);
    if (block_path == NULL)
    {
        destruir_metadata(metadata);
        goto cleanup;
    }

    struct stat stat_buf;
    if (stat(block_path, &stat_buf) != 0)
    {
        log_error(logger, "No se pudo obtener información del bloque físico %d", bloque_fisico_actual);
        free(block_path);
        destruir_metadata(metadata);
        goto cleanup;
    }

    free(block_path);

    char *hash_viejo = NULL;
    char *contenido_viejo = NULL;

     if (stat_buf.st_nlink <= 1) {
        // si no está compartido, igual leemos/guardamos hash por si queda que eliminar
        contenido_viejo = leer_bloque_fisico(config->punto_montaje, bloque_fisico_actual, block_size, logger);
        if (contenido_viejo) {
            hash_viejo = calcular_hash_bloque(contenido_viejo, block_size, logger);
        }
    } else {
        // si está compartido, también queremos el hash viejo para poder eliminarlo
        contenido_viejo = leer_bloque_fisico(config->punto_montaje, bloque_fisico_actual, block_size, logger);
        if (contenido_viejo) {
            hash_viejo = calcular_hash_bloque(contenido_viejo, block_size, logger);
        }
    }
    
    int nuevo_bloque = procesar_bloque_con_deduplicacion(config->punto_montaje, instr.data,superblock->block_size, superblock->fs_size, logger,instr.query_id);
        
     if (nuevo_bloque == -1)
    {
        log_error(logger, "No se pudo procesar deduplicación para WRITE");
        op_code = ESPACIO_INSUFICIENTE;
        if (send(worker_info->socket_conexion, &op_code, sizeof(op_code_t), MSG_NOSIGNAL) <= 0) {
            log_error(logger, "No se pudo enviar resultado de WRITE al worker %d", worker_info->worker_id);
        }
        if (contenido_viejo) free(contenido_viejo);
        if (hash_viejo) free(hash_viejo);
        destruir_metadata(metadata);
        goto cleanup;
    }

    if(nuevo_bloque == bloque_fisico_actual)
    {
        log_info(logger, "##%u - WRITE reusó bloque físico %d por deduplicación", instr.query_id, nuevo_bloque);
    }
    else
    {
        int bloque_fisico_hardLink = eliminar_hard_link_bloque(config->punto_montaje, instr.file_name,instr.file_tag,instr.logical_block,logger);
    
        if (bloque_fisico_hardLink == -1)
        {
            log_error(logger, "No se pudo eliminar hardlink viejo en WRITE");
            if (contenido_viejo) free(contenido_viejo);
            if (hash_viejo) free(hash_viejo);
            destruir_metadata(metadata);
            goto cleanup;
        }

        if (!crear_hard_link_bloque(config->punto_montaje, instr.file_name, instr.file_tag, instr.logical_block, nuevo_bloque, logger, instr.query_id))
        {
            log_error(logger, "No se pudo crear hardlink al bloque deduplicado");
            if (contenido_viejo) free(contenido_viejo);
            if (hash_viejo) free(hash_viejo);
            destruir_metadata(metadata);
            goto cleanup;
        }

         char *path_viejo = generar_path_bloque_fisico(config->punto_montaje, bloque_fisico_actual);
        struct stat sb2;
        if (path_viejo == NULL) {
            log_warning(logger, "No se pudo generar path para bloque viejo %d", bloque_fisico_actual);
        } else {
            if (stat(path_viejo, &sb2) != 0) {
                // stat falla => el archivo físico fue borrado (no quedan links)
                if (hash_viejo) {
                    eliminar_hash_del_indice(config->punto_montaje, hash_viejo, logger);
                }
                marcar_bloque_libre(config->punto_montaje, bloque_fisico_actual,
                                    superblock->fs_size, superblock->block_size, logger, instr.query_id);
            } else {
                // existe: si ya no tiene otras referencias (<=1) => liberamos
                if (sb2.st_nlink <= 1) {
                    if (hash_viejo) {
                        eliminar_hash_del_indice(config->punto_montaje, hash_viejo, logger);
                    }
                    marcar_bloque_libre(config->punto_montaje, bloque_fisico_actual,
                                        superblock->fs_size, superblock->block_size, logger, instr.query_id);
                }
            }
            free(path_viejo);
        }

        // 4) Actualizar metadata local y persistir
        metadata->blocks[instr.logical_block] = nuevo_bloque;
        if (!escribir_metadata(config->punto_montaje, instr.file_name, instr.file_tag, metadata, logger))
        {
            log_error(logger, "No se pudo actualizar metadata para %s:%s luego del WRITE", instr.file_name, instr.file_tag);
            if (contenido_viejo) free(contenido_viejo);
            if (hash_viejo) free(hash_viejo);
            destruir_metadata(metadata);
            goto cleanup;
        }

        log_info(logger, "##%u - Bloque lógico %u ahora apunta a bloque físico %d (antes %d)",
                 instr.query_id, instr.logical_block, nuevo_bloque, bloque_fisico_actual);
    }   
    if (contenido_viejo) free(contenido_viejo);
    if (hash_viejo) free(hash_viejo);

    log_info(logger, "##%u - Bloque Lógico Escrito %s:%s - Número de Bloque: %u",
             instr.query_id, instr.file_name, instr.file_tag, instr.logical_block);

    op_code = OPERACION_OK;
    if (send(worker_info->socket_conexion, &op_code, sizeof(op_code_t), MSG_NOSIGNAL) <= 0){
        log_error(logger, "No se pudo enviar resultado de WRITE al worker %d", worker_info->worker_id);
    }

    destruir_metadata(metadata);

    cleanup:
    free(instr.file_name);
    free(instr.file_tag);
    free(instr.data);
}


void handle_read_file(t_worker_info *worker_info, t_log *logger)
{
    t_read_file instr = {0};
    void *block_content = NULL;
    char *physical_block_path = NULL;
    bool data_sent = false;
    bool send_placeholder = false;
    size_t block_size = 0;
    op_code_t op_code;

    if (deserialize_read_file(worker_info->socket_conexion, &instr) == EXIT_FAILURE)
    {
        log_error(logger, "Error deserializando READ del worker %d", worker_info->worker_id);
        return;
    }

    aplicar_retardo_operacion();

    if (superblock == NULL)
    {
        log_error(logger, "No se pudo leer el superbloque para READ");
        goto cleanup;
    }

    block_size = (size_t)superblock->block_size;

    int cant_bloques = retornar_cant_bloques_file(config->punto_montaje, instr.file_name, instr.file_tag, logger);
    if (cant_bloques < 0)
    {
        log_error(logger, "No se pudo obtener metadata para %s:%s", instr.file_name, instr.file_tag);
        send_placeholder = true;
        goto send_response;
    }

    if (instr.logical_block >= (uint32_t)cant_bloques)
    {
        log_error(logger, "Bloque lógico %u fuera de rango para %s:%s (tiene %d bloques)",
                  instr.logical_block, instr.file_name, instr.file_tag, cant_bloques);
        send_placeholder = true;
        
        op_code = LECTURA_O_ESCRITURA_FUERA_DE_LIMITE;
        if (send(worker_info->socket_conexion, &op_code, sizeof(op_code_t), MSG_NOSIGNAL) <= 0){
            log_error(logger, "No se pudo enviar resultado de WRITE al worker %d", worker_info->worker_id);
            return;
        }
        goto cleanup;
    }

    {
        int bloque_fisico = obtener_bloque_fisico_de_logico(config->punto_montaje, instr.file_name, instr.file_tag,
                                                             instr.logical_block, logger);
        if (bloque_fisico == -1)
        {
            send_placeholder = true;
            goto send_response;
        }

        aplicar_retardo_acceso_bloque();

        physical_block_path = generar_path_bloque_fisico(config->punto_montaje, bloque_fisico);
        FILE *block_file = fopen(physical_block_path, "rb");
        if (block_file == NULL)
        {
            log_error(logger, "No se pudo abrir el bloque físico %d (%s)", bloque_fisico, physical_block_path);
            send_placeholder = true;
            goto send_response;
        }

        block_content = malloc(block_size);
        if (block_content == NULL)
        {
            log_error(logger, "No se pudo asignar memoria para enviar bloque");
            fclose(block_file);
            send_placeholder = true;
            goto send_response;
        }

        size_t bytes_read = fread(block_content, 1, block_size, block_file);
        fclose(block_file);

        if (bytes_read < block_size)
        {
            log_warning(logger, "Lectura incompleta bloque %d: leídos %zu de %zu bytes. Rellenando con ceros.", bloque_fisico, bytes_read, block_size);
            memset((char *)block_content + bytes_read, 0, block_size - bytes_read);
        }

        log_info(logger, "DEBUG READ: Bloque=%d Path='%s' BytesLeidos=%zu", bloque_fisico, physical_block_path, bytes_read);
        
        // Imprimir primeros 50 bytes en Hex para verificar contenido real
        char hex_preview[151] = {0}; // 50 bytes * 3 chars + 1
        for(size_t i=0; i < bytes_read && i < 50; i++) {
            sprintf(hex_preview + (i*3), "%02X ", ((unsigned char*)block_content)[i]);
        }
        log_info(logger, "DEBUG CONTENT (Hex): %s", hex_preview);
        log_info(logger, "DEBUG CONTENT (String): %.*s", (int)bytes_read, (char *)block_content);

        op_code = OPERACION_OK;
        if(send(worker_info->socket_conexion, &op_code, sizeof(op_code_t), MSG_NOSIGNAL) <= 0){
            log_error(logger, "No se pudo enviar resultado de READ al worker %d", worker_info->worker_id); 
            goto cleanup;
        }

        if (send_all(worker_info->socket_conexion, block_content, block_size) == 0)
        {
            data_sent = true;
            log_info(logger, "##%u - Bloque Lógico Leído %s:%s - Número de Bloque: %u",
                     instr.query_id, instr.file_name, instr.file_tag, instr.logical_block);
        }
        else
        {
            log_error(logger, "Error enviando bloque leído al Worker %d", worker_info->worker_id);
        }
    }

send_response:
    if (!data_sent && send_placeholder && block_size > 0)
    {
        void *placeholder = calloc(1, block_size);
        if (placeholder != NULL)
        {
            op_code = OPERACION_OK;
            if(send(worker_info->socket_conexion, &op_code, sizeof(op_code_t), MSG_NOSIGNAL) <= 0){
                log_error(logger, "No se pudo enviar resultado de READ al worker %d", worker_info->worker_id);
                free(placeholder);
                goto cleanup;
            }
            send_all(worker_info->socket_conexion, placeholder, block_size);
            free(placeholder);
        }
    }

cleanup:
    free(physical_block_path);
    free(block_content);
    free(instr.file_name);
    free(instr.file_tag);
}

void handle_tag_file(t_worker_info *worker_info, t_log *logger)
{
    t_tag_file instr;
    int result = EXIT_FAILURE;

    if (deserialize_tag_instruction(worker_info->socket_conexion, &instr) == EXIT_FAILURE)
    {
        log_error(logger, "Error deserializando TAG del worker %d", worker_info->worker_id);
        send(worker_info->socket_conexion, &result, sizeof(op_code_t), MSG_NOSIGNAL);
        return;
    }

    aplicar_retardo_operacion();

    if (!existe_file_tag(config->punto_montaje, instr.file_name, instr.file_tag, logger))
    {
        log_error(logger, "TAG: El origen %s:%s no existe", instr.file_name, instr.file_tag);
        result = TAG_INEXISTENTE;
        goto response;
    }

    if (existe_file_tag(config->punto_montaje, instr.new_file_name, instr.new_file_tag, logger))
    {
        log_error(logger, "TAG: El destino %s:%s ya existe", instr.new_file_name, instr.new_file_tag);
        result= TAG_PREEXISTENTE;
        goto response;
    }

    {
        t_file_metadata *metadata_origen = leer_metadata(config->punto_montaje, instr.file_name, instr.file_tag, logger);
        if (metadata_origen == NULL)
        {
            goto response;
        }

        char *dest_file_dir = string_from_format("%s/%s/%s", config->punto_montaje, FILES_DIR, instr.new_file_name);
        if (mkdir(dest_file_dir, 0755) == -1 && errno != EEXIST)
        {
            log_error(logger, "No se pudo crear el File destino %s", dest_file_dir);
            free(dest_file_dir);
            destruir_metadata(metadata_origen);
            goto response;
        }

        char *dest_tag_path = string_from_format("%s/%s", dest_file_dir, instr.new_file_tag);
        if (mkdir(dest_tag_path, 0755) == -1)
        {
            if (errno == EEXIST)
            {
                log_error(logger, "TAG destino %s:%s ya existe", instr.new_file_name, instr.new_file_tag);
                result = TAG_PREEXISTENTE;
                
            }
            else
            {
                log_error(logger, "No se pudo crear el tag destino %s", dest_tag_path);
            }
            free(dest_file_dir);
            free(dest_tag_path);
            destruir_metadata(metadata_origen);
            goto response;
        }

        char *dest_logical_path = string_from_format("%s/%s", dest_tag_path, LOGICAL_BLOCKS_DIR);
        if (mkdir(dest_logical_path, 0755) == -1)
        {
            log_error(logger, "No se pudo crear el directorio logical_blocks en %s", dest_logical_path);
            rmdir(dest_tag_path);
            free(dest_logical_path);
            free(dest_tag_path);
            free(dest_file_dir);
            destruir_metadata(metadata_origen);
            goto response;
        }
        free(dest_logical_path);

        t_file_metadata metadata_dest;
        metadata_dest.tamanio = metadata_origen->tamanio;
        metadata_dest.blocks_count = metadata_origen->blocks_count;
        metadata_dest.estado = WORK_IN_PROGRESS;
        metadata_dest.blocks = NULL;

        if (metadata_dest.blocks_count > 0)
        {
            metadata_dest.blocks = malloc(sizeof(int) * metadata_dest.blocks_count);
            memcpy(metadata_dest.blocks, metadata_origen->blocks, sizeof(int) * metadata_dest.blocks_count);
        }

        if (!escribir_metadata(config->punto_montaje, instr.new_file_name, instr.new_file_tag, &metadata_dest, logger))
        {
            free(metadata_dest.blocks);
            destruir_metadata(metadata_origen);
            goto response;
        }

        for (int i = 0; i < metadata_origen->blocks_count; i++)
        {
            int bloque_fisico = metadata_origen->blocks[i];
            if (!crear_hard_link_bloque(config->punto_montaje, instr.new_file_name, instr.new_file_tag, i, bloque_fisico, logger, instr.query_id))
            {
                log_error(logger, "Error al crear hard link para bloque %d en TAG destino", i);
                free(metadata_dest.blocks);
                destruir_metadata(metadata_origen);
                goto response;
            }
            log_info(logger, "##%u - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico %d",
                     instr.query_id, instr.new_file_name, instr.new_file_tag, i, bloque_fisico);
        }

        free(metadata_dest.blocks);
        free(dest_tag_path);
        free(dest_file_dir);
        destruir_metadata(metadata_origen);
    }

    log_info(logger, "##%u - Tag creado %s:%s", instr.query_id, instr.new_file_name, instr.new_file_tag);
    result = OPERACION_OK;

    if (send(worker_info->socket_conexion, &result, sizeof(op_code_t), MSG_NOSIGNAL) <= 0)
    {
        log_error(logger, "No se pudo enviar resultado de TAG al worker %d", worker_info->worker_id);
    }
    free(instr.file_name);
    free(instr.file_tag);
    free(instr.new_file_name);
    free(instr.new_file_tag);
    return;

response:
    send(worker_info->socket_conexion, &result, sizeof(op_code_t), MSG_NOSIGNAL);
    free(instr.file_name);
    free(instr.file_tag);
    free(instr.new_file_name);
    free(instr.new_file_tag);
}

void handle_commit_file(t_worker_info *worker_info, t_log *logger)
{
    t_info_file instr;
    int result = TAG_PREEXISTENTE;

    if (deserialize_file_instruction(worker_info->socket_conexion, &instr) == EXIT_FAILURE)
    {
        log_error(logger, "Error deserializando COMMIT del worker %d", worker_info->worker_id);
        result=EXIT_FAILURE;
        return;
    }

    aplicar_retardo_operacion();

    if (!existe_file_tag(config->punto_montaje, instr.file_name, instr.file_tag, logger))
    {
        log_error(logger, "COMMIT: File:Tag %s:%s inexistente", instr.file_name, instr.file_tag);
        result=TAG_INEXISTENTE;
        goto response;
    }

    if (superblock == NULL)
    {
        log_error(logger, "No se pudo leer el superbloque para COMMIT");
        result=EXIT_FAILURE;
        goto response;
    }

    {
        t_file_metadata *metadata = leer_metadata(config->punto_montaje, instr.file_name, instr.file_tag, logger);
        if (metadata == NULL)
        {
            result=EXIT_FAILURE;
            goto response;
        }

        if (metadata->estado == COMMITED)
        {
            log_info(logger, "El File:Tag %s:%s ya se encuentra COMMITED", instr.file_name, instr.file_tag);
            destruir_metadata(metadata);
            result = OPERACION_OK;
            goto response;
        }

        size_t block_size = (size_t)superblock->block_size;
        bool error_commit = false;

        for (int i = 0; i < metadata->blocks_count && !error_commit; i++)
        {
            int bloque_fisico = metadata->blocks[i];
            aplicar_retardo_acceso_bloque();
            void *contenido = leer_bloque_fisico(config->punto_montaje, bloque_fisico, block_size, logger);
            if (contenido == NULL)
            {
                error_commit = true;
                break;
            }

            char *hash = calcular_hash_bloque(contenido, block_size, logger);
            if (hash == NULL)
            {
                free(contenido);
                error_commit = true;
                break;
            }

            int bloque_existente = buscar_bloque_por_hash(config->punto_montaje, hash, logger);

            if (bloque_existente == -1)
            {
                if (!agregar_hash_al_indice(config->punto_montaje, hash, bloque_fisico, logger))
                {
                    error_commit = true;
                }
            }
            else if (bloque_existente != bloque_fisico)
            {
                if (eliminar_hard_link_bloque(config->punto_montaje, instr.file_name, instr.file_tag, i, logger) == -1)
                {
                    error_commit = true;
                }
                else if (!crear_hard_link_bloque(config->punto_montaje, instr.file_name, instr.file_tag, i, bloque_existente, logger, instr.query_id))
                {
                    crear_hard_link_bloque(config->punto_montaje, instr.file_name, instr.file_tag, i, bloque_fisico, logger, instr.query_id);
                    error_commit = true;
                }
                else
                {
                    metadata->blocks[i] = bloque_existente;

                    char *physical_block_path = generar_path_bloque_fisico(config->punto_montaje, bloque_fisico);
                    if (physical_block_path != NULL)
                    {
                        struct stat stat_buf;
                        if (stat(physical_block_path, &stat_buf) == 0 && stat_buf.st_nlink == 1)
                        {
                            if (marcar_bloque_libre(config->punto_montaje, bloque_fisico, superblock->fs_size, superblock->block_size, logger, instr.query_id))
                            {
                                log_info(logger, "##%u - Bloque Físico Liberado - Número de Bloque: %d", instr.query_id, bloque_fisico);
                            }
                        }
                        free(physical_block_path);
                    }

                    log_info(logger, "##%u - %s:%s Bloque Lógico %d se reasigna de %d a %d",
                             instr.query_id, instr.file_name, instr.file_tag, i, bloque_fisico, bloque_existente);
                }
            }

            free(hash);
            free(contenido);
        }

        if (!error_commit)
        {
            metadata->estado = COMMITED;
            if (escribir_metadata(config->punto_montaje, instr.file_name, instr.file_tag, metadata, logger))
            {
        
                log_info(logger, "##%u - Commit de File:Tag %s:%s", instr.query_id, instr.file_name, instr.file_tag);
                result = OPERACION_OK;
                goto response;    
            }
            else
            {
                log_error(logger, "No se pudo escribir metadata tras el COMMIT de %s:%s", instr.file_name, instr.file_tag);
            }
        }

        destruir_metadata(metadata);
    }

response:

    if (send(worker_info->socket_conexion, &result, sizeof(op_code_t), MSG_NOSIGNAL) <= 0)
    {
        log_error(logger, "No se pudo enviar resultado de COMMIT al worker %d", worker_info->worker_id);
    }
    free(instr.file_name);
    free(instr.file_tag);
}

void handle_delete_file(t_worker_info *worker_info, t_log *logger)
{
    t_info_file instr;
    op_code_t result = EXIT_FAILURE;

    if (deserialize_file_instruction(worker_info->socket_conexion, &instr) == EXIT_FAILURE)
    {
        log_error(logger, "Error deserializando DELETE del worker %d", worker_info->worker_id);
        send(worker_info->socket_conexion, &result, sizeof(op_code_t), MSG_NOSIGNAL);
        return;
    }

    aplicar_retardo_operacion();

    if (strcmp(instr.file_name, INITIAL_FILE_NAME) == 0 && strcmp(instr.file_tag, INITIAL_TAG_NAME) == 0)
    {
        log_error(logger, "No se puede eliminar el tag protegido %s:%s", instr.file_name, instr.file_tag);
        goto response;
    }

    if (!existe_file_tag(config->punto_montaje, instr.file_name, instr.file_tag, logger))
    {
        log_error(logger, "DELETE: El File:Tag %s:%s no existe", instr.file_name, instr.file_tag);
        goto response;
    }

    if (superblock == NULL)
    {
        log_error(logger, "No se pudo leer el superbloque para DELETE");
        goto response;
    }

    {
        t_file_metadata *metadata = leer_metadata(config->punto_montaje, instr.file_name, instr.file_tag, logger);
        if (metadata == NULL)
        {
            goto response;
        }

        for (int i = metadata->blocks_count - 1; i >= 0; i--)
        {
            int bloque_fisico = eliminar_hard_link_bloque(config->punto_montaje, instr.file_name, instr.file_tag, i, logger);
            if (bloque_fisico == -1)
            {
                continue;
            }

            log_info(logger, "##%u - %s:%s Se eliminó el hard link del bloque lógico %d al bloque físico %d",
                     instr.query_id, instr.file_name, instr.file_tag, i, bloque_fisico);

            char *physical_block_path = generar_path_bloque_fisico(config->punto_montaje, bloque_fisico);
            if (physical_block_path != NULL)
            {
                struct stat stat_buf;
                if (stat(physical_block_path, &stat_buf) == 0 && stat_buf.st_nlink == 1)
                {
                    if (marcar_bloque_libre(config->punto_montaje, bloque_fisico, superblock->fs_size, superblock->block_size, logger, instr.query_id))
                    {
                        log_info(logger, "##%u - Bloque Físico Liberado - Número de Bloque: %d", instr.query_id, bloque_fisico);
                    }
                }
                free(physical_block_path);
            }
        }

        destruir_metadata(metadata);
    }

    {
        char *file_tag_path = generar_path_file_tag(config->punto_montaje, instr.file_name, instr.file_tag);
        char *logical_blocks_path = string_from_format("%s/%s", file_tag_path, LOGICAL_BLOCKS_DIR);
        char *metadata_path = string_from_format("%s/%s", file_tag_path, METADATA_FILE);

        remove(metadata_path);

        DIR *dir = opendir(logical_blocks_path);
            if (dir) {
                struct dirent *entry;
                    while ((entry = readdir(dir)) != NULL) {
                        if (entry->d_type == DT_REG) {
                            char *file_path = string_from_format("%s/%s", logical_blocks_path, entry->d_name);
                            remove(file_path);
                            free(file_path);
                        }
                    }
                closedir(dir);    
            }

        rmdir(logical_blocks_path);
        if (rmdir(file_tag_path) != 0)
        {
            log_warning(logger, "No se pudo eliminar completamente el directorio del tag %s:%s", instr.file_name, instr.file_tag);
        }

        free(metadata_path);
        free(logical_blocks_path);
        free(file_tag_path);
    }

    log_info(logger, "##%u - Tag Eliminado %s:%s", instr.query_id, instr.file_name, instr.file_tag);
    result = OPERACION_OK;

response:
    if (send(worker_info->socket_conexion, &result, sizeof(op_code_t), MSG_NOSIGNAL) <= 0)
    {
        log_error(logger, "No se pudo enviar resultado de DELETE al worker %d", worker_info->worker_id);
    }
    free(instr.file_name);
    free(instr.file_tag);
}

