#include "Include/Memory/memory_structure.h"

real_memory_space_t* memory_space;

static int validate_access(uint32_t frame_index, uint32_t offset, uint32_t length);
static void wait_memory_delay(void);

int create_real_memory_space(uint32_t page_size) {
    uint32_t total_size = config_tam_memoria();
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

int memory_read(uint32_t frame_index, uint32_t offset, uint32_t length, void* buffer) {
    if (memory_space == NULL || buffer == NULL || validate_access(frame_index, offset, length) != 0) {
        return EXIT_FAILURE;
    }

    wait_memory_delay();
    pthread_mutex_lock(&memory_space->memory_mutex);
    memcpy(buffer, (uint8_t*)memory_space->memory_space + frame_index * memory_space->page_size + offset, length);
    pthread_mutex_unlock(&memory_space->memory_mutex);
    return EXIT_SUCCESS;
}

int memory_write(uint32_t frame_index, uint32_t offset, const void* data, uint32_t length) {
    if (memory_space == NULL || data == NULL || validate_access(frame_index, offset, length) != 0) {
        return EXIT_FAILURE;
    }

    wait_memory_delay();
    pthread_mutex_lock(&memory_space->memory_mutex);
    memcpy((uint8_t*)memory_space->memory_space + frame_index * memory_space->page_size + offset, data, length);
    pthread_mutex_unlock(&memory_space->memory_mutex);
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