#include "Include/Memory/memory_structure.h"

real_memory_space_t* memory_space;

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