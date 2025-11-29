#ifndef MEMORY_STRUCTURE_H
#define MEMORY_STRUCTURE_H

#include "Include/worker_main.h"
#include "Include/worker_config.h"
#include <commons/collections/dictionary.h>
#include "Include/Files/query_functions.h"
#include <stdbool.h>
#include <stdint.h>
#include <pthread.h>

typedef struct {
    void*  memory_space;          // RAM contigua (un único malloc)
    uint32_t total_size;          // Tamaño total de RAM
    uint32_t page_size;           // Tamaño de página = block size de Storage
    uint32_t frame_count;         // Cantidad de marcos
    bool*   frame_bitmap;         // true=ocupado / false=libre
    pthread_mutex_t memory_mutex; // Mutex global de RAM
} real_memory_space_t;

// Identifica una página lógica de un File:Tag
typedef struct {
    char* file;      // nombre file (heap-dup)
    char* tag;       // nombre tag (heap-dup)
    uint32_t page;   // nro de página lógica (dentro del File:Tag)
} page_id_t;

// Entrada de la “tabla global” (presencia por File:Tag)
typedef struct {
    page_id_t id;
    int32_t   frame;       // índice de marco si está presente, -1 si no
    bool      present;
    bool      modified;    // dirty
    bool      use;         // bit de uso (CLOCK-M)
    uint64_t  last_use_ts; // timestamp lógico p/ LRU
} page_entry_t;

// Inicialización y destrucción del espacio real
int  create_real_memory_space();
void destroy_real_memory_space(void);

// Gestión de marcos (físicos)
int   reserve_frame(void);
void  release_frame(uint32_t frame_index);
void* memory_frame_ptr(uint32_t frame_index);

// Accesos con retardo
int memory_read (uint32_t frame_index, uint32_t offset, uint32_t length, void* buffer, uint32_t query_id, t_log* logger);
int memory_write(uint32_t frame_index, uint32_t offset, const void* data, uint32_t length, uint32_t query_id, t_log* logger);

// Capa de paginación a demanda
void   mm_set_algorithm_clockm(bool enabled);
int    mm_get_or_load_page(const char* file, const char* tag, uint32_t logical_page, page_entry_t** output, uint32_t query_id,
                                  t_worker_connections* connections, t_log* logger);
int    mm_flush_file_tag(const char* file, const char* tag, t_worker_connections* connections, uint32_t query_id, t_log* logger);
int   mm_flush_all(t_worker_connections* connections, uint32_t query_id, t_log* logger);
void   mm_remove_all(uint32_t query_id, t_log* logger); // útil en shutdown

// void   mm_memory_reset_space(uint32_t query_id, t_log* logger);

// Helpers de dirección lógica
typedef struct {
    uint32_t logical_page;
    uint32_t in_page_offset;
    uint32_t length_in_this_page;
} page_slice_t;

// Divide un rango [base, size] en segmentos de páginas
// Devuelve t_list* de page_slice_t* (libera el caller).
t_list* split_in_pages(uint32_t base, uint32_t size);

#endif // MEMORY_STRUCTURE_H
