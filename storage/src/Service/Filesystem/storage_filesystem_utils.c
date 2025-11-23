#include "Include/storage_filesystem_utils.h"
#include "../../Include/Communication/storage_connection_handler.h"
#include <commons/bitarray.h>
#include <errno.h>
#include <sys/mman.h>

t_superblock *superblock=NULL;

// ---funciones de inicialización---
bool crear_estructura_directorios(char *punto_montaje, t_log *logger)
{
    log_info(logger, "Creando estructura de directorios en: %s", punto_montaje);

    // Crear directorio raíz si no existe
    if (mkdir(punto_montaje, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio raíz: %s", punto_montaje);
            return false;
        }
    }

    // Crear directorio physical_blocks
    char *physical_blocks_path = string_from_format("%s/%s", punto_montaje, PHYSICAL_BLOCKS_DIR);
    if (mkdir(physical_blocks_path, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio physical_blocks: %s", physical_blocks_path);
            free(physical_blocks_path);
            return false;
        }
    }
    free(physical_blocks_path);

    // Crear directorio files
    char *files_path = string_from_format("%s/%s", punto_montaje, FILES_DIR);
    if (mkdir(files_path, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio files: %s", files_path);
            free(files_path);
            return false;
        }
    }
    free(files_path);

    log_info(logger, "Estructura de directorios creada exitosamente");
    return true;
}

bool crear_superblock(char *punto_montaje, t_log *logger)
{
    char *superblock_path = string_from_format("%s/%s", punto_montaje, SUPERBLOCK_FILE);

    // verificar si ya existe
    FILE *fileSuperBlock = fopen(superblock_path, "r");
    if (fileSuperBlock != NULL)
    {
        fclose(fileSuperBlock);
        free(superblock_path);
        return true;
    }

    // no existe entonces se crea
    fileSuperBlock = fopen(superblock_path, "w");
    if (fileSuperBlock == NULL)
    {
        log_error(logger, "Error al crear superblock: %s", superblock_path);
        free(superblock_path);
        return false;
    }

    // Escribir configuración inicial del superbloque
    fprintf(fileSuperBlock, "FS_SIZE=16384\n");   // 16KB por defecto
    fprintf(fileSuperBlock, "BLOCK_SIZE=1024\n"); // 1KB por bloque por defecto

    fclose(fileSuperBlock);
    free(superblock_path);

    log_info(logger, "Superblock creado: %s", superblock_path);
    return true;
}

bool crear_bitmap(char *punto_montaje, int fs_size, int block_size, t_log *logger)
{
    char *bitmap_path = string_from_format("%s/%s", punto_montaje, BITMAP_FILE);
    int total_blocks = fs_size / block_size;

    // Calcular tamaño necesario del bitmap (1 bit por bloque)
    int bitmap_size = (total_blocks + 7) / 8; // Redondear hacia arriba

    FILE *file = fopen(bitmap_path, "wb+");
    if (file == NULL)
    {
        log_error(logger, "Error al crear bitmap: %s", bitmap_path);
        free(bitmap_path);
        return false;
    }

    int fildes = fileno(file);                // descriptor para MMap -> esto hace que al usar mmap me busque en memoria el archivo
    if (ftruncate(fildes, bitmap_size) == -1) // se trunca al tamaño del bitmap
    {
        log_error(logger, "Error al truncar bitmap");
        fclose(file);
        free(bitmap_path);
        return false;
    }

    // se mapea en memoria
    void *mapeo = mmap(0, bitmap_size, PROT_WRITE | PROT_READ, MAP_SHARED, fildes, 0);
    if (mapeo == MAP_FAILED)
    {
        log_error(logger, "Error al mapear bitmap: %s", strerror(errno));
        fclose(file);
        free(bitmap_path);
        return false;
    }
    
    // creo la estructura para los bloques de memoria
    t_bitarray *manejador = bitarray_create_with_mode(mapeo, bitmap_size, LSB_FIRST);

    // inicializar bitmap con todos los bloques libres (en 0) en memoria virtual
    for (int i = 0; i < total_blocks; i++)
    {
        bitarray_clean_bit(manejador, i);
    }

    // sincroniza los datos -> guarda la info de memoria virtual a disco
    msync(mapeo, bitmap_size, MS_SYNC);

    bitarray_destroy(manejador);
    munmap(mapeo, bitmap_size);
    fclose(file);
    free(bitmap_path);

    log_info(logger, "Bitmap creado: %d bloques, %d bytes", total_blocks, bitmap_size);
    return true;
}

bool crear_blocks_hash_index(char *punto_montaje, t_log *logger)
{
    char *hash_index_path = string_from_format("%s/%s", punto_montaje, BLOCKS_HASH_INDEX_FILE);

    FILE *file = fopen(hash_index_path, "w");
    if (file == NULL)
    {
        log_error(logger, "Error al crear índice de hashes: %s", hash_index_path);
        free(hash_index_path);
        return false;
    }

    // Archivo vacío inicialmente
    fclose(file);
    free(hash_index_path);

    log_info(logger, "Índice de hashes creado: %s", hash_index_path);
    return true;
}

bool crear_bloques_fisicos(char *punto_montaje, int fs_size, int block_size, t_log *logger)
{
    int total_blocks = fs_size / block_size;

    log_info(logger, "Creando %d bloques físicos de %d bytes cada uno", total_blocks, block_size);

    for (int i = 0; i < total_blocks; i++)
    {
        char *bloque_path = generar_path_bloque_fisico(punto_montaje, i);

        FILE *file = fopen(bloque_path, "wb");
        if (file == NULL)
        {
            log_error(logger, "Error al crear bloque físico %d: %s", i, bloque_path);
            free(bloque_path);
            return false;
        }

        // Crear bloque vacío
        char *bloque_vacio = calloc(block_size, 1);
        if (bloque_vacio == NULL)
        {
            log_error(logger, "Error al asignar memoria para bloque %d", i);
            fclose(file);
            free(bloque_path);
            return false;
        }

        if (fwrite(bloque_vacio, 1, block_size, file) != (size_t)block_size)
        {
            log_error(logger, "Error al escribir bloque físico %d", i);
            fclose(file);
            free(bloque_vacio);
            free(bloque_path);
            return false;
        }

        fclose(file);
        free(bloque_vacio);
        free(bloque_path);
    }

    log_info(logger, "Bloques físicos creados exitosamente");
    return true;
}

bool crear_archivo_inicial(char *punto_montaje, int block_size, t_log *logger)
{
    // Crear directorio para el archivo inicial
    char *initial_file_path = string_from_format("%s/%s/%s", punto_montaje, FILES_DIR, INITIAL_FILE_NAME);
    if (mkdir(initial_file_path, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio del archivo inicial: %s", initial_file_path);
            free(initial_file_path);
            return false;
        }
    }

    // Crear directorio para el tag BASE
    char *initial_tag_path = string_from_format("%s/%s", initial_file_path, INITIAL_TAG_NAME);
    if (mkdir(initial_tag_path, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio del tag inicial: %s", initial_tag_path);
            free(initial_file_path);
            free(initial_tag_path);
            return false;
        }
    }

    // Crear directorio logical_blocks dentro del tag
    char *logical_blocks_path = string_from_format("%s/%s", initial_tag_path, LOGICAL_BLOCKS_DIR);
    if (mkdir(logical_blocks_path, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio logical_blocks: %s", logical_blocks_path);
            free(initial_file_path);
            free(initial_tag_path);
            free(logical_blocks_path);
            return false;
        }
    }

    // Crear archivo de metadata
    char *metadata_path = string_from_format("%s/%s", initial_tag_path, METADATA_FILE);
    FILE *file = fopen(metadata_path, "w");
    if (file == NULL)
    {
        log_error(logger, "Error al crear metadata inicial: %s", metadata_path);
        free(initial_file_path);
        free(initial_tag_path);
        free(logical_blocks_path);
        free(metadata_path);
        return false;
    }

    // Escribir metadata inicial con un bloque
    fprintf(file, "TAMAÑO=%d\n", block_size);
    fprintf(file, "BLOCKS=[0]\n");
    fprintf(file, "ESTADO=COMMITED\n");

    fclose(file);

    // Crear primer bloque lógico como hard link al bloque físico 0
    char *logical_block_path = string_from_format("%s/000000.dat", logical_blocks_path);
    char *physical_block_path = generar_path_bloque_fisico(punto_montaje, 0);

    // Escribir contenido inicial al bloque físico 0
    FILE *physical_file = fopen(physical_block_path, "wb");
    if (physical_file == NULL)
    {
        log_error(logger, "Error al abrir bloque físico 0: %s", physical_block_path);
        free(initial_file_path);
        free(initial_tag_path);
        free(logical_blocks_path);
        free(metadata_path);
        free(logical_block_path);
        free(physical_block_path);
        return false;
    }

    char *block_content = calloc(block_size, 1);
    memset(block_content, '0', block_size);
    fwrite(block_content, 1, block_size, physical_file);
    fclose(physical_file);

    int query_id_inicial= 0;
    if (!marcar_bloque_ocupado(punto_montaje, 0,superblock->fs_size, block_size, logger,query_id_inicial))
    {
     

        log_error(logger, "Error al marcar bloque 0 como ocupado en el bitmap");
     
    }

    // Crear hard link
    if (link(physical_block_path, logical_block_path) != 0)
    {
        log_error(logger, "Error al crear hard link: %s -> %s", physical_block_path, logical_block_path);
        free(block_content);
        free(initial_file_path);
        free(initial_tag_path);
        free(logical_blocks_path);
        free(metadata_path);
        free(logical_block_path);
        free(physical_block_path);
        return false;
    }

    // Agregar hash al índice
    char *hash = calcular_hash_bloque(block_content, block_size, logger);
    if (hash != NULL)
    {
        agregar_hash_al_indice(punto_montaje, hash, 0, logger);
        free(hash);
    }

    free(block_content);
    free(initial_file_path);
    free(initial_tag_path);
    free(logical_blocks_path);
    free(metadata_path);
    free(logical_block_path);
    free(physical_block_path);

    log_info(logger, "Archivo inicial creado: %s:%s", INITIAL_FILE_NAME, INITIAL_TAG_NAME);
    return true;
}

bool limpiar_filesystem(char *punto_montaje, t_log *logger)
{
    log_warning(logger, "Limpiando filesystem existente en: %s", punto_montaje);

    // Eliminar recursivamente todo el contenido
    char *command = string_from_format("rm -rf %s/*", punto_montaje);
    int result = system(command);

    free(command);

    if (result != 0)
    {
        log_error(logger, "Error al limpiar filesystem");
        return false;
    }

    log_info(logger, "Filesystem limpiado exitosamente");
    return true;
}

bool crear_sub_file(char *punto_montaje, char *nombre_file, char *tag_file, t_log *logger)
{

    // crea directorio , retorna false si ya existe
    char *sub_file = string_from_format("%s/%s/%s", punto_montaje, FILES_DIR, nombre_file);
    if (mkdir(sub_file, 0755) == -1)
    {
        if (errno == EEXIST)
        {
            log_error(logger, "El File %s ya existe", sub_file);
        }
        else
        {
            log_error(logger, "Error al crear directorio del File %s: %s", sub_file, strerror(errno));
        }
        free(sub_file);
        return false;
    }

    // crea directorio del tag
    char *tag_path = string_from_format("%s/%s", sub_file, tag_file);
    if (mkdir(tag_path, 0755) == -1)
    {
        if (errno != EEXIST)
        {
            log_error(logger, "Error al crear directorio del tag: %s", tag_path);
            free(sub_file);
            free(tag_path);
            return false;
        }
    }

    // crea directorio logical_blocks
    char *logical_blocks_path = string_from_format("%s/%s", tag_path, LOGICAL_BLOCKS_DIR);
    if (mkdir(logical_blocks_path, 0755) == -1)
    {
        log_error(logger, "Error al crear el directorio logical_blocks del tag: %s", tag_path);
        free(sub_file);
        free(tag_path);
        free(logical_blocks_path);
        return false;
    }

    // crea archivo metadata , se abre el archivo y se le dan los valores iniciales
    char *metadata_path = string_from_format("%s/%s", tag_path, METADATA_FILE);
    FILE *metadata_file = fopen(metadata_path, "w");
    if (metadata_file == NULL)
    {
        log_error(logger, "Error al crear el archivo Metadata del tag: %s", tag_path);
        free(sub_file);
        free(tag_path);
        free(logical_blocks_path);
        free(metadata_path);
        return false;
    }

    fprintf(metadata_file, "TAMAÑO=%d\n", 0);
    fprintf(metadata_file, "BLOCKS=[]\n");
    fprintf(metadata_file, "ESTADO=WORK_IN_PROGRESS\n");

    fclose(metadata_file);
    free(sub_file);
    free(tag_path);
    free(logical_blocks_path);
    free(metadata_path);

    return true;
}


// ---funciones de superblock---
bool leer_superblock(char *punto_montaje, t_log *logger)
{
    char *superblock_path = string_from_format("%s/%s", punto_montaje, SUPERBLOCK_FILE);

    t_config *config = config_create(superblock_path);
    if (config == NULL) 
    {
        log_error(logger, "Error al leer superblock: %s", superblock_path);
        free(superblock_path);
        return false;
    }

    superblock = malloc(sizeof(t_superblock));
    if (superblock == NULL)
    {
        log_error(logger, "Error al asignar memoria para superblock");
        config_destroy(config);
        free(superblock_path);
        return false;
    }

    superblock->fs_size = config_get_int_value(config, "FS_SIZE");
    superblock->block_size = config_get_int_value(config, "BLOCK_SIZE");

    config_destroy(config);
    free(superblock_path);

    log_debug(logger, "Superblock leído - FS_SIZE: %d, BLOCK_SIZE: %d",
              superblock->fs_size, superblock->block_size);

    return true;
}

void destruir_superblock(t_superblock *superblock)
{
    if (superblock != NULL)
    {
        free(superblock);
    }
}


//  ---funciones de metadata---
t_file_metadata *leer_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger)
{
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *metadata_path = string_from_format("%s/%s", file_tag_path, METADATA_FILE);

    t_config *config = config_create(metadata_path);
    if (config == NULL)
    {
        log_error(logger, "Error al leer metadata: %s", metadata_path);
        free(file_tag_path);
        free(metadata_path);
        return NULL;
    }

    t_file_metadata *metadata = malloc(sizeof(t_file_metadata));
    if (metadata == NULL)
    {
        log_error(logger, "Error al asignar memoria para metadata");
        config_destroy(config);
        free(file_tag_path);
        free(metadata_path);
        return NULL;
    }

    metadata->tamanio = config_get_int_value(config, "TAMANIO");

    // Leer lista de bloques
    char **blocks_str_array = config_get_array_value(config, "BLOCKS");
    if (blocks_str_array != NULL)
    {
        // Contar elementos
        int count = 0;
        while (blocks_str_array[count] != NULL)
        {
            count++;
        }

        metadata->blocks_count = count;
        metadata->blocks = malloc(sizeof(int) * count);

        for (int i = 0; i < count; i++)
        {
            metadata->blocks[i] = atoi(blocks_str_array[i]);
        }

        string_array_destroy(blocks_str_array);
    }
    else
    {
        metadata->blocks_count = 0;
        metadata->blocks = NULL;
    }

    // Leer estado
    char *estado_str = config_get_string_value(config, "ESTADO");
    if (strcmp(estado_str, "COMMITED") == 0)
    {
        metadata->estado = COMMITED;
    }
    else
    {
        metadata->estado = WORK_IN_PROGRESS;
    }

    config_destroy(config);
    free(file_tag_path);
    free(metadata_path);

    log_debug(logger, "Metadata leída - File: %s, Tag: %s, Tamaño: %d, Bloques: %d",
              nombre_file, nombre_tag, metadata->tamanio, metadata->blocks_count);

    return metadata;
}

bool escribir_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, t_file_metadata *metadata, t_log *logger)
{
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *metadata_path = string_from_format("%s/%s", file_tag_path, METADATA_FILE);

    FILE *file = fopen(metadata_path, "w");
    if (file == NULL)
    {
        log_error(logger, "Error al escribir metadata: %s", metadata_path);
        free(file_tag_path);
        free(metadata_path);
        return false;
    }

    fprintf(file, "TAMANIO=%d\n", metadata->tamanio);

    // Escribir lista de bloques
    fprintf(file, "BLOCKS=[");
    for (int i = 0; i < metadata->blocks_count; i++)
    {
        fprintf(file, "%d", metadata->blocks[i]);
        if (i < metadata->blocks_count - 1)
        {
            fprintf(file, ",");
        }
    }
    fprintf(file, "]\n");

    // Escribir estado
    if (metadata->estado == COMMITED)
    {
        fprintf(file, "ESTADO=COMMITED\n");
    }
    else
    {
        fprintf(file, "ESTADO=WORK_IN_PROGRESS\n");
    }

    fclose(file);
    free(file_tag_path);
    free(metadata_path);

    log_debug(logger, "Metadata escrita - File: %s, Tag: %s", nombre_file, nombre_tag);
    return true;
}

bool actualizar_tamanio_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, int nuevo_tamanio_bytes, t_log *logger)
{
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *metadata_path = string_from_format("%s/%s", file_tag_path, METADATA_FILE);

    t_config *config = config_create(metadata_path);
    if (config == NULL) {
        log_error(logger, "No se pudo abrir metadata para actualizar tamaño");
        free(file_tag_path);
        free(metadata_path);
        return false;
    }

    char nuevo_tam_str[20];
    sprintf(nuevo_tam_str, "%d", nuevo_tamanio_bytes);

    config_set_value(config, "TAMANIO", nuevo_tam_str);
    config_save(config);

    config_destroy(config);
    free(file_tag_path);
    free(metadata_path);

    log_info(logger,
        "Tamaño actualizado en metadata %s:%s -> %d bytes",
        nombre_file, nombre_tag, nuevo_tamanio_bytes);

    return true;
}


void agregar_bloque_a_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloque) {
    
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *metadata_path = string_from_format("%s/%s", file_tag_path, METADATA_FILE);

    t_config* metadata = config_create(metadata_path);
    if(metadata == NULL) {
        printf("Error al abrir metadata\n");
        free(file_tag_path);
        free(metadata_path);
        return;
    }

    char* blocks_actual = config_get_string_value(metadata, "BLOCKS");

    char* blocks_nuevo = agregar_bloque_a_lista(blocks_actual, bloque);

    config_set_value(metadata, "BLOCKS", blocks_nuevo);
    config_save(metadata);

    free(blocks_nuevo);
    config_destroy(metadata);
    free(file_tag_path);
    free(metadata_path);
}

char* agregar_bloque_a_lista(const char* blocks_str, int nuevo_bloque) {
    // blocks_str viene como "[1,2,3]"
    char* sin_brackets = string_substring(blocks_str, 1, strlen(blocks_str) - 2);

    // separar por comas
    char** block_tokens = string_split(sin_brackets, ",");

    // armar lista dinámica
    t_list* lista = list_create();

    for (int i = 0; block_tokens[i] != NULL; i++) {
        list_add(lista, strdup(block_tokens[i]));
    }

    // agregar número nuevo
    char nuevo_bloque_str[20]; // 20 porque alcanza para guardar un int
    sprintf(nuevo_bloque_str, "%d", nuevo_bloque);
    list_add(lista, strdup(nuevo_bloque_str));

    // reconstruir string en formato "[1,2,3]"
    char* resultado = string_new();
    string_append(&resultado, "[");

    for (int i = 0; i < list_size(lista); i++) {
        char* elem = list_get(lista, i);
        string_append(&resultado, elem);
        if (i < list_size(lista) - 1)
            string_append(&resultado, ",");
    }

    string_append(&resultado, "]");

    
    free(sin_brackets);
    string_iterate_lines(block_tokens, free);
    free(block_tokens);
    list_destroy_and_destroy_elements(lista, free);

    return resultado; 
}

bool remover_ultimo_bloque_de_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger)
{
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *metadata_path = string_from_format("%s/%s", file_tag_path, METADATA_FILE);

    t_config *config = config_create(metadata_path);
    if(config == NULL){
        log_error(logger, "No se pudo abrir metadata para remover último bloque");
        free(file_tag_path);
        free(metadata_path);
        return false;
    }

    char* blocks_actual = config_get_string_value(config, "BLOCKS");
    if(blocks_actual == NULL){
        log_error(logger, "Metadata sin campo BLOCKS");
        config_destroy(config);
        free(file_tag_path);
        free(metadata_path);
        return false;
    }

    // Tomar contenido sin brackets
    char* sin_brackets = string_substring(blocks_actual, 1, strlen(blocks_actual) - 2);
    
    char** block_tokens = string_split(sin_brackets, ",");

    t_list* lista = list_create();

    // Copiar todos menos el último (el remove correcto)
    int cantidad = 0;
    while(block_tokens[cantidad] != NULL) cantidad++;

    for(int i = 0; i < cantidad - 1; i++){
        list_add(lista, strdup(block_tokens[i]));
    }

    // vuelvo a poner el mismo formato
    char* resultado = string_new();
    string_append(&resultado, "[");

    for(int i = 0; i < list_size(lista); i++){
        char* elem = list_get(lista, i);
        string_append(&resultado, elem);
        if(i < list_size(lista) - 1)
            string_append(&resultado, ",");
    }

    string_append(&resultado, "]");


    config_set_value(config, "BLOCKS", resultado);
    config_save(config);


    free(resultado);
    free(sin_brackets);
    string_iterate_lines(block_tokens, free);
    free(block_tokens);
    list_destroy_and_destroy_elements(lista, free);
    config_destroy(config);
    free(file_tag_path);
    free(metadata_path);

    log_info(logger,
        "Se removió el último bloque lógico de la metadata %s:%s",
        nombre_file, nombre_tag);

    return true;
}

void destruir_metadata(t_file_metadata *metadata)
{
    if (metadata != NULL)
    {
        if (metadata->blocks != NULL)
        {
            free(metadata->blocks);
        }
        free(metadata);
    }
}



//ver
int contar_referencias_bloque(char *punto_montaje, int bloque_fisico, t_log *logger)
{
    // Implementación simplificada - cuenta las referencias en el filesystem
    // En una implementación completa, esto requeriría recorrer todas las
    // estructuras de archivos y contar los hard links al bloque físico

    log_debug(logger, "Contando referencias para bloque físico %d", bloque_fisico);

    // Por simplicidad, retornamos 1 (una referencia)
    // En una implementación real, se recorrería el directorio files/
    // y se contarían todos los hard links que apuntan a este bloque

    return 1;
}

bool    deduplicar_bloque(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloque_logico, int block_size, int fs_size, t_log *logger, uint32_t query_id)
{
    // Obtener bloque físico actual del bloque lógico
    int bloque_fisico_actual = obtener_bloque_fisico_de_logico(punto_montaje, nombre_file, nombre_tag, bloque_logico, logger);
    if (bloque_fisico_actual == -1)
    {
        log_error(logger, "Error al obtener bloque físico del bloque lógico %d", bloque_logico);
        return false;
    }

    // Leer contenido del bloque físico actual
    char *content = leer_bloque_fisico(punto_montaje, bloque_fisico_actual, block_size, logger);
    if (content == NULL)
    {
        log_error(logger, "Error al leer contenido del bloque físico %d", bloque_fisico_actual);
        return false;
    }

    // Calcular hash del contenido
    char *hash = calcular_hash_bloque(content, block_size, logger);
    if (hash == NULL)
    {
        log_error(logger, "Error al calcular hash del bloque");
        free(content);
        return false;
    }

    // Buscar si ya existe un bloque con este hash
    int bloque_fisico_existente = buscar_bloque_por_hash(punto_montaje, hash, logger);

    if (bloque_fisico_existente != -1 && bloque_fisico_existente != bloque_fisico_actual)
    {
        // Hay deduplicación posible
        log_info(logger, "## Bloque Deduplicado - Hash: %s - Bloque Físico Existente: %d",
                 hash, bloque_fisico_existente);

        // Eliminar hard link actual
        if (eliminar_hard_link_bloque(punto_montaje, nombre_file, nombre_tag, bloque_logico, logger) != -1)
        {
            // Crear nuevo hard link al bloque existente
            if (crear_hard_link_bloque(punto_montaje, nombre_file, nombre_tag, bloque_logico, bloque_fisico_existente, logger))
            {
                // Liberar bloque físico anterior si no tiene más referencias
                marcar_bloque_libre(punto_montaje, bloque_fisico_actual, fs_size, block_size, logger, query_id);

                // Eliminar hash del bloque anterior
                char *hash_actual = calcular_hash_bloque(content, block_size, logger);
                if (hash_actual != NULL)
                {
                    eliminar_hash_del_indice(punto_montaje, hash_actual, logger);
                    free(hash_actual);
                }
            }
        }
    }
    else
    {
        // No hay deduplicación, agregar hash al índice
        agregar_hash_al_indice(punto_montaje, hash, bloque_fisico_actual, logger);
    }

    free(content);
    free(hash);
    return true;
}
 

// ---generar paths---
char *generar_path_bloque_fisico(char *punto_montaje, int bloque_numero)
{
    return string_from_format("%s/%s/block%04d.dat", punto_montaje, PHYSICAL_BLOCKS_DIR, bloque_numero);
}

char *generar_path_file_tag(char *punto_montaje, char *nombre_file, char *nombre_tag)
{
    return string_from_format("%s/%s/%s/%s", punto_montaje, FILES_DIR, nombre_file, nombre_tag);
}

char *generar_path_file_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag)
{
    return string_from_format("%s/%s/%s/%s/%s", punto_montaje, FILES_DIR, nombre_file, nombre_tag, METADATA_FILE);
}


// ---funciones de hard link---

bool crear_hard_link_bloque(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloque_logico, int bloque_fisico, t_log *logger)
{
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *logical_blocks_path = string_from_format("%s/%s", file_tag_path, LOGICAL_BLOCKS_DIR);
    char *logical_block_path = string_from_format("%s/%06d.dat", logical_blocks_path, bloque_logico);
    char *physical_block_path = generar_path_bloque_fisico(punto_montaje, bloque_fisico);

    // Crear hard link
    if (link(physical_block_path, logical_block_path) != 0)
    {
        log_error(logger, "Error al crear hard link: %s -> %s", physical_block_path, logical_block_path);
        free(file_tag_path);
        free(logical_blocks_path);
        free(logical_block_path);
        free(physical_block_path);
        return false;
    }

    free(file_tag_path);
    free(logical_blocks_path);
    free(logical_block_path);
    free(physical_block_path);

    log_debug(logger, "Hard link creado: bloque lógico %d -> bloque físico %d", bloque_logico, bloque_fisico);
    return true;
}

int eliminar_hard_link_bloque(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloque_logico, t_log *logger)
{
    // Primero obtener el bloque físico al que apunta
    int bloque_fisico = obtener_bloque_fisico_de_logico(punto_montaje, nombre_file, nombre_tag, bloque_logico, logger);

    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *logical_blocks_path = string_from_format("%s/%s", file_tag_path, LOGICAL_BLOCKS_DIR);
    char *logical_block_path = string_from_format("%s/%06d.dat", logical_blocks_path, bloque_logico);

    if (unlink(logical_block_path) != 0)
    {
        log_error(logger, "Error al eliminar hard link: %s", logical_block_path);
        free(file_tag_path);
        free(logical_blocks_path);
        free(logical_block_path);
        return -1;
    }

    free(file_tag_path);
    free(logical_blocks_path);
    free(logical_block_path);

    log_debug(logger, "Hard link eliminado: bloque lógico %d (era bloque físico %d)", bloque_logico, bloque_fisico);
    return bloque_fisico;
}



int obtener_bloque_fisico_de_logico(char *punto_montaje, char *nombre_file, char *nombre_tag, int bloque_logico, t_log *logger)
{
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *logical_blocks_path = string_from_format("%s/%s", file_tag_path, LOGICAL_BLOCKS_DIR);
    char *logical_block_path = string_from_format("%s/%06d.dat", logical_blocks_path, bloque_logico);

    struct stat stat_buf;
    if (stat(logical_block_path, &stat_buf) != 0)
    {
        log_error(logger, "Error al obtener stat del bloque lógico %d", bloque_logico);
        free(file_tag_path);
        free(logical_blocks_path);
        free(logical_block_path);
        return -1;
    }

    // Buscar cuál bloque físico tiene el mismo inode
    int fs_size, block_size;

    fs_size = superblock->fs_size;
    block_size = superblock->block_size;
    destruir_superblock(superblock);

    int total_blocks = fs_size / block_size;
    for (int i = 0; i < total_blocks; i++)
    {
        char *physical_block_path = generar_path_bloque_fisico(punto_montaje, i);
        struct stat physical_stat;

        if (stat(physical_block_path, &physical_stat) == 0)
        {
            if (stat_buf.st_ino == physical_stat.st_ino)
            {
                free(physical_block_path);
                free(file_tag_path);
                free(logical_blocks_path);
                free(logical_block_path);
                return i;
            }
        }

        free(physical_block_path);
    }

    free(file_tag_path);
    free(logical_blocks_path);
    free(logical_block_path);

    log_error(logger, "No se encontró bloque físico para el bloque lógico %d", bloque_logico);
    return -1;
}

bool existe_file_tag(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger)
{
    char *file_tag_path = generar_path_file_tag(punto_montaje, nombre_file, nombre_tag);
    char *metadata_path = string_from_format("%s/%s", file_tag_path, METADATA_FILE);

    FILE *file = fopen(metadata_path, "r");
    bool existe = (file != NULL);

    if (file != NULL)
    {
        fclose(file);
    }

    free(file_tag_path);
    free(metadata_path);

    return existe;
}

int retornar_cant_bloques_file(char *punto_montaje, char *nombre_file, char *nombre_tag, t_log *logger)
 {
    char** bloques_asignados_str = NULL; 

    char *path_file_metadata = generar_path_file_metadata(punto_montaje, nombre_file, nombre_tag);
    if (path_file_metadata == NULL) {
    log_error(logger, "Error al entrar a la metadata en: %s", path_file_metadata);
    return -1;
    }

    t_config* config_metadata = config_create(path_file_metadata);
    if (config_metadata == NULL) {
        log_error(logger, "No se pudo abrir el archivo de metadata");
        free(path_file_metadata);
        return -1;
    }

    bloques_asignados_str = config_get_array_value(config_metadata, "BLOCKS");
     
    int cant_bloques = contar_bloques_asignados(bloques_asignados_str);

    string_array_destroy(bloques_asignados_str);
    config_destroy(config_metadata);
    free(path_file_metadata);

    return cant_bloques;
}

int contar_bloques_asignados(char **bloques_asignados_str) {
    if (bloques_asignados_str == NULL) 
    {
        return 0;
    }

    int count = 0;

    while (bloques_asignados_str[count] != NULL) 
    {
        count++;
    }

    return count;
}

// ---para trucar---
// agregar en .h
bool agregar_bloques_file(char *nombre_file, char *nombre_tag, int bloques_actual, int cantidad_agregar, t_log *logger, uint32_t query_id)
{
    int bloque_fisico_inicial = 0;   // siempre bloque físico 0 por el enunciado
    int i;

    for(i = 0; i < cantidad_agregar; i++)
    {
        int bloque_logico = bloques_actual + i;
        
        if(!crear_hard_link_bloque(config->punto_montaje, nombre_file, 
                                nombre_tag, bloque_logico, bloque_fisico_inicial, logger))
        {
            return false;
        }

        agregar_bloque_a_metadata(config->punto_montaje, nombre_file, 
                                    nombre_tag, bloque_fisico_inicial);

        log_info(logger,
                 "##%d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico %d",
                 query_id, nombre_file, nombre_tag, bloque_logico, bloque_fisico_inicial);
    }

    return true;
}

// agregar en .h
bool eliminar_bloques_file(char *nombre_file, char *nombre_tag, int bloques_actual, int cantidad_quitar, t_log *logger, uint32_t query_id)
{

    //================ AGERGAR ===========================
   //sacar hardlink del ultimo bloque logico
   //si no hay mas hardlinks a ese bloque -> marco  libre en bitmap

   //======================================================
   for(int i=0; i<cantidad_quitar; i++)
    {
        remover_ultimo_bloque_de_metadata(config->punto_montaje, nombre_file, nombre_tag, logger);
    }

    int nuevo_tamanio_bytes = (bloques_actual - cantidad_quitar) * superblock->block_size;

    actualizar_tamanio_metadata(config->punto_montaje, nombre_file, nombre_tag, nuevo_tamanio_bytes, logger);

    return true;
}


