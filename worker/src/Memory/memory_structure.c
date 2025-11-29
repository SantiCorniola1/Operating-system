#include "Include/Memory/memory_structure.h"
#include "Include/Communication/worker_message_serialization.h"
#include <commons/collections/list.h>
#include <commons/string.h>
#include <string.h>
#include "Include/Files/query_functions.h"


real_memory_space_t* memory_space; 

// --- Estado global de MMU ---
static t_list* page_table = NULL;  // lista de page_entry_t*
static bool use_clockm = false;
static uint32_t clock_hand = 0;    // puntero de reloj

// --- tiempo lógico para LRU (contador incremental) ---
static uint64_t logical_time = 0;  // 
static inline uint64_t next_tick(void) { return ++logical_time; } // 

static int validate_access(uint32_t frame_index, uint32_t offset, uint32_t length);
static void wait_memory_delay(void);

int create_real_memory_space() {
    uint32_t total_size = config_tam_memoria();
    uint32_t page_size = config_tam_bloque();
    memory_space = malloc(sizeof(real_memory_space_t));
    if (memory_space == NULL)
    {
        return EXIT_FAILURE;
    }
    
    // Alocar el espacio contiguo de memoria
    memory_space->memory_space = malloc(total_size);
    if (memory_space->memory_space == NULL) {
        free(memory_space);
        return EXIT_FAILURE;
    }
    
    // Inicializar la memoria con ceros
    memset(memory_space->memory_space, 0, total_size);
    
    memory_space->total_size = total_size;
    memory_space->page_size = page_size;
    memory_space->frame_count = total_size / page_size;
    if (total_size % page_size != 0) {
        memory_space->frame_count++; // Asegurar que haya un marco para el resto
    }
    
    // Crear bitmap de marcos
    memory_space->frame_bitmap = calloc(memory_space->frame_count, sizeof(bool));
    if (memory_space->frame_bitmap == NULL) {
        free(memory_space->memory_space);
        free(memory_space);
        return EXIT_FAILURE;
    }
    
    // Inicializar mutex
    if (pthread_mutex_init(&memory_space->memory_mutex, NULL) != 0) {
        free(memory_space->frame_bitmap);
        free(memory_space->memory_space);
        free(memory_space);
        return EXIT_FAILURE;
    }
    
    return EXIT_SUCCESS;
}

void destroy_real_memory_space(void) {
    if (memory_space == NULL) {
        return;
    }

    pthread_mutex_destroy(&memory_space->memory_mutex);
    free(memory_space->frame_bitmap);
    free(memory_space->memory_space);
    free(memory_space);
    memory_space = NULL;
}

int reserve_frame(void) {
    if (memory_space == NULL) {
        return -1;
    }

    pthread_mutex_lock(&memory_space->memory_mutex);
    for (uint32_t i = 0; i < memory_space->frame_count; i++) {
        if (!memory_space->frame_bitmap[i]) {
            memory_space->frame_bitmap[i] = true;
            pthread_mutex_unlock(&memory_space->memory_mutex);
            return (int)i;
        }
    }
    pthread_mutex_unlock(&memory_space->memory_mutex);
    return -1;
}

void release_frame(uint32_t frame_index) {
    if (memory_space == NULL || frame_index >= memory_space->frame_count) {
        return;
    }

    pthread_mutex_lock(&memory_space->memory_mutex);
    memory_space->frame_bitmap[frame_index] = false;
    memset((uint8_t*)memory_space->memory_space + frame_index * memory_space->page_size, 0, memory_space->page_size);
    pthread_mutex_unlock(&memory_space->memory_mutex);
}

void* memory_frame_ptr(uint32_t frame_index) {
    if (memory_space == NULL || frame_index >= memory_space->frame_count) {
        return NULL;
    }

    return (uint8_t*)memory_space->memory_space + frame_index * memory_space->page_size;
}

int memory_read(uint32_t frame_index, uint32_t offset, uint32_t length, void* buffer, uint32_t query_id, t_log* logger) {
    if (memory_space == NULL || buffer == NULL || validate_access(frame_index, offset, length) != 0) {
        return EXIT_FAILURE;
    }

    wait_memory_delay();
    pthread_mutex_lock(&memory_space->memory_mutex);
    memcpy(buffer, (uint8_t*)memory_space->memory_space + frame_index * memory_space->page_size + offset, length);
    pthread_mutex_unlock(&memory_space->memory_mutex);

    // Log Obligatorio: "Lectura/Escritura Memoria: “Query <QUERY_ID>: Acción: <LEER / ESCRIBIR> - Dirección Física: <DIRECCION_FISICA> - Valor: <VALOR LEIDO / ESCRITO>”."
    log_info(logger, "## Query %d: - Acción: LEER - Dirección Física: %d - Valor: %s", query_id, frame_index * memory_space->page_size + offset, (char*)buffer);

    return EXIT_SUCCESS;
}

int memory_write(uint32_t frame_index, uint32_t offset, const void* data, uint32_t length, uint32_t query_id, t_log* logger) {
    if (memory_space == NULL || data == NULL || validate_access(frame_index, offset, length) != 0) {
        return EXIT_FAILURE;
    }

    wait_memory_delay();
    pthread_mutex_lock(&memory_space->memory_mutex);
    memcpy((uint8_t*)memory_space->memory_space + frame_index * memory_space->page_size + offset, data, length);
    pthread_mutex_unlock(&memory_space->memory_mutex);
    // Log Obligatorio: "Lectura/Escritura Memoria: “Query <QUERY_ID>: Acción: <LEER / ESCRIBIR> - Dirección Física: <DIRECCION_FISICA> - Valor: <VALOR LEIDO / ESCRITO>”."
    log_info(logger, "## Query %d: - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s", query_id, frame_index * memory_space->page_size + offset, (char*)data);
    return EXIT_SUCCESS;
}

static int validate_access(uint32_t frame_index, uint32_t offset, uint32_t length) {
    if (frame_index >= memory_space->frame_count) {
        return -1;
    }

    uint64_t end = (uint64_t)offset + (uint64_t)length;
    if (end > memory_space->page_size) {
        return -1;
    }

    return 0;
}

static void wait_memory_delay(void) {
    uint32_t delay_ms = config_retardo_memoria();
    if (delay_ms > 0) {
        usleep((useconds_t)delay_ms * 1000);
    }
}
// ================= Página =================

// --- búsqueda en tabla global ---
static page_entry_t* find_entry(const char* file, const char* tag, uint32_t page) {
    for (int i = 0; i < list_size(page_table); ++i) {
        page_entry_t* e = list_get(page_table, i);
        if (!strcmp(e->id.file, file) && !strcmp(e->id.tag, tag) && e->id.page == page)
            return e;
    }
    return NULL;
}

// --- crear (si no existe) entrada no presente ---
static page_entry_t* ensure_entry(const char* file, const char* tag, uint32_t page) {
    page_entry_t* e = find_entry(file, tag, page);
    if (e) return e;
    e = calloc(1, sizeof(page_entry_t));
    e->id.file  = strdup(file);
    e->id.tag   = strdup(tag);
    e->id.page  = page;
    e->frame    = -1;
    e->present  = false;
    e->modified = false;
    e->use      = false;
    e->last_use_ts = 0;
    list_add(page_table, e);
    return e;
}

// --- víctima por LRU ---
static int victim_lru_index(void) {
    int victim_idx = -1; uint64_t best = UINT64_MAX;
    for (int i = 0; i < list_size(page_table); ++i) {
        page_entry_t* e = list_get(page_table, i);
        if (e->present && (e->last_use_ts < best)) {
            best = e->last_use_ts; victim_idx = i;
        }
    }
    return victim_idx;
}

// --- víctima por CLOCK-M (segunda oportunidad modificado) ---
static int victim_clockm_index(void) {
    int n = list_size(page_table);
    if (n == 0) return -1;

    // Contar páginas presentes
    int present_count = 0;
    for (int i = 0; i < n; ++i) {
        page_entry_t* e = list_get(page_table, i);
        if (e->present) present_count++;
    }
    if (present_count == 0) return -1;

    for (int pass = 0; pass < 4; ++pass) {
        for (int scanned = 0; scanned < n; ++scanned) {
            int idx = (clock_hand + scanned) % n;
            page_entry_t* e = list_get(page_table, idx);
            
            if (! e->present) continue;

            bool target_modified = (pass == 1 || pass == 3);
            
            if (e->use) {
                // En pasadas 1 y 3, limpiamos el bit use
                if (pass >= 1) {
                    e->use = false;
                }
                continue;
            }

            // use == 0, verificar modified
            if (e->modified == target_modified || pass >= 2) {
                // Pasadas 0 y 2: queremos modified=0
                // Pasadas 1 y 3: queremos modified=1
                // En pasadas 2+, si use=0 y no encontramos antes, aceptamos cualquiera
                if ((pass < 2 && e->modified == target_modified) || 
                    (pass >= 2 && ! e->modified) ||
                    (pass == 3)) {
                    clock_hand = (idx + 1) % n;
                    return idx;  // Devolver el índice real
                }
            }
        }
    }
    
    return -1;
}

// --- escribir víctima sucia a Storage (bloque lógico -> físico en Storage) ---
static int writeback(page_entry_t* e, t_worker_connections* connections, uint32_t query_id, t_log* logger) {
    void* src = memory_frame_ptr((uint32_t)e->frame);
    if (!src) return EXIT_FAILURE;

    if (serialize_write_block(connections->socket_storage, e->id.file, e->id.tag, e->id.page,
                              src, memory_space->page_size, query_id) != EXIT_SUCCESS) {
        log_error(logger, "Writeback falló %s:%s page=%u", e->id.file, e->id.tag, e->id.page);
        return EXIT_FAILURE;
    }

    int storage_response = recieve_response_from_storage(connections, logger);
    if (storage_response != EXIT_SUCCESS) {
        return storage_response;
    }

    e->modified = false;
    return EXIT_SUCCESS;
}

// --- cargar página desde Storage a un marco ---
static int load_from_storage(page_entry_t* e, t_worker_connections* connections, uint32_t query_id, t_log* logger) {
    int frame = reserve_frame();
    if (frame < 0) {
        // seleccionar víctima global
        int victim_idx = use_clockm ? victim_clockm_index() : victim_lru_index();
        if (victim_idx < 0) return EXIT_FAILURE;
        page_entry_t* v = list_get(page_table, victim_idx);

        int writeback_result = EXIT_SUCCESS;
        if (v->modified) {
            writeback_result = writeback(v, connections, query_id, logger);
            if (writeback_result != EXIT_SUCCESS) {
                return writeback_result;
            }
        }

        // log Obligatorio: “Query <QUERY_ID>: Se libera el Marco: <NUMERO_MARCO> perteneciente al - File: <FILE> - Tag: <TAG>”.
        log_info(logger, "## Query %d: Se libera el Marco: %d perteneciente al - File: %s - Tag: %s",
                 query_id, v->frame, v->id.file, v->id.tag);

        // Log Obligatorio: “## Query <QUERY_ID>: Se reemplaza la página <File1:Tag1>/<NUM_PAG1> por la <File2:Tag2><NUM_PAG2>”
        log_info(logger, "## Query %d: Se reemplaza la página %s:%s/%u por la %s:%s/%u",
                 query_id,
                 v->id.file, v->id.tag, v->id.page,
                 e->id.file, e->id.tag, e->id.page);
        frame = v->frame;

        v->frame = -1;     
        v->present = false;
        v->use = false;
        v->last_use_ts = 0;
        
    }

    // pedir bloque lógico al Storage
    void* dest = memory_frame_ptr((uint32_t)frame);
    if (!dest) return EXIT_FAILURE;

    log_debug(logger, "Cargando página %s:%s page=%u en frame %d", e->id.file, e->id.tag, e->id.page, frame);

    if (serialize_read_block(connections->socket_storage, e->id.file, e->id.tag, e->id.page, query_id) != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }

    int storage_response = recieve_response_from_storage(connections, logger);
    if (storage_response != EXIT_SUCCESS) return storage_response;
    

    // Recibir el bloque (page_size bytes)
    if (recv_block_exact(connections->socket_storage, dest, memory_space->page_size) != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }

    e->frame = frame;
    e->present = true;
    e->use = true;
    e->modified = false;
    e->last_use_ts = next_tick();

    // Log Obligatorio: “Query <QUERY_ID>: - Memoria Add - File: <FILE> - Tag: <TAG> - Pagina: <NUMERO_PAGINA> - Marco: <NUMERO_MARCO>”
    log_info(logger, "## Query %d: - Memoria Add - File: %s - Tag: %s - Pagina: %u - Marco: %d",
             query_id, e->id.file, e->id.tag, e->id.page, frame);

    // Log Obligatorio: “Query <QUERY_ID>: Se asigna el Marco: <NUMERO_MARCO> a la Página: <NUMERO_PAGINA> perteneciente al - File: <FILE> - Tag: <TAG>”
    log_info(logger, "## Query %d: Se asigna el Marco: %d a la Página: %u perteneciente al - File: %s - Tag: %s",
             query_id, frame, e->id.page, e->id.file, e->id.tag);

    return EXIT_SUCCESS;
}

void mm_set_algorithm_clockm(bool enabled) { 
    printf("Cambio a Clock");
    use_clockm = enabled; }

int mm_get_or_load_page(const char* file, const char* tag, uint32_t logical_page, page_entry_t** output, uint32_t query_id,
                                  t_worker_connections* connections, t_log* logger)
{
    if (!page_table) page_table = list_create();
    page_entry_t* e = ensure_entry(file, tag, logical_page);
    if (!e->present) {
        // Log Obligatorio: “Query <QUERY_ID>: - Memoria Miss - File: <FILE> - Tag: <TAG> - Pagina: <NUMERO_PAGINA>”
        log_info(logger, "## Query %d: - Memoria Miss - File: %s - Tag: %s - Pagina: %u",
                 query_id, e->id.file, e->id.tag, e->id.page);

        int load_result = load_from_storage(e, connections, query_id, logger);
        if (load_result != EXIT_SUCCESS) return load_result;
    }
    e->use = true;
    e->last_use_ts = next_tick(); //
    *output = e;
    return EXIT_SUCCESS;
}

int mm_flush_file_tag(const char* file, const char* tag, t_worker_connections* connections, uint32_t query_id, t_log* logger) {
    if (!page_table) return EXIT_SUCCESS;
    for (int i = 0; i < list_size(page_table); ++i) {
        page_entry_t* e = list_get(page_table, i);
        if (!strcmp(e->id.file, file) && !strcmp(e->id.tag, tag) && e->present && e->modified) {
            int writeback_result = writeback(e, connections, query_id, logger);
            if (writeback_result != EXIT_SUCCESS) return writeback_result;
        }
    }
    return EXIT_SUCCESS;
}

int mm_flush_all(t_worker_connections* connections, uint32_t query_id, t_log* logger) {
    if (!page_table) return EXIT_SUCCESS;
    for (int i = 0; i < list_size(page_table); ++i) {
        page_entry_t* e = list_get(page_table, i);
        if (e->present && e->modified) {
            int writeback_result = writeback(e, connections, query_id, logger);
            if (writeback_result != EXIT_SUCCESS) return writeback_result;
        }
    }
    return EXIT_SUCCESS;
}

void mm_remove_all(uint32_t query_id, t_log* logger) {
    if (!page_table) return;
    for (int i = 0; i < list_size(page_table); ++i) {
        page_entry_t* e = list_get(page_table, i);
        // log Obligatorio: “Query <QUERY_ID>: Se libera el Marco: <NUMERO_MARCO> perteneciente al - File: <FILE> - Tag: <TAG>”.
        if (e->present && e->frame >= 0) {
            log_info(logger, "## Query %d: Se libera el Marco: %d perteneciente al - File: %s - Tag: %s",
                     query_id, e->frame, e->id.file, e->id.tag);
            release_frame((uint32_t)e->frame);
        }
        free(e->id.file); free(e->id.tag);
        free(e);
    }
    list_destroy(page_table);
    page_table = NULL;
}

// void mm_memory_reset_space(uint32_t query_id, t_log* logger) {
//     if (!memory_space) return;

//     pthread_mutex_lock(&memory_space->memory_mutex);
//     memset(memory_space->memory_space, 0, memory_space->total_size);
//     memset(memory_space->frame_bitmap, 0, memory_space->frame_count * sizeof(bool));
//     pthread_mutex_unlock(&memory_space->memory_mutex);

//     if (!page_table) return;
//     for (int i = 0; i < list_size(page_table); ++i) {
//         page_entry_t* e = list_get(page_table, i);
//         // log Obligatorio: “Query <QUERY_ID>: Se libera el Marco: <NUMERO_MARCO> perteneciente al - File: <FILE> - Tag: <TAG>”.
//         log_info(logger, "## Query %d: Se libera el Marco: %d perteneciente al - File: %s - Tag: %s",
//                  query_id, e->frame, e->id.file, e->id.tag);
                 
       
//         e->present = false;
//         e->modified = false;
//         e->use = false;
//         e->last_use_ts = 0;

//     }
// }

// --- slicing por páginas ---
t_list* split_in_pages(uint32_t base, uint32_t size) {
    t_list* parts = list_create();
    uint32_t page_size = config_tam_bloque();
    uint32_t remaining = size, pos = base;
    while (remaining > 0) {
        uint32_t lp = pos / page_size;
        uint32_t off = pos % page_size;
        uint32_t take = (remaining < (page_size - off)) ? remaining : (page_size - off);
        page_slice_t* s = malloc(sizeof(page_slice_t));
        s->logical_page = lp; s->in_page_offset = off; s->length_in_this_page = take;
        list_add(parts, s);
        pos += take; remaining -= take;
    }
    return parts;
}
