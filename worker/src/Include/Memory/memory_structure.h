#ifndef MEMORY_STRUCTURE_H
#define MEMORY_STRUCTURE_H

#include "Include/worker_main.h"
#include "Include/worker_config.h"

typedef struct {
    void* memory_space;           // Puntero al espacio contiguo de memoria
    uint32_t total_size;          // Tamaño total de la memoria
    uint32_t page_size;           // Tamaño de cada página
    uint32_t frame_count;         // Cantidad total de marcos
    bool* frame_bitmap;           // Bitmap para marcos libres/ocupados
    pthread_mutex_t memory_mutex; // Mutex para acceso concurrente
    

} real_memory_space_t;

int create_real_memory_space(uint32_t page_size);

#endif // MEMORY_STRUCTURE_H