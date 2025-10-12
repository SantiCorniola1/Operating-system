#ifndef STORAGE_CONCURRENCY_H_
#define STORAGE_CONCURRENCY_H_

#include <pthread.h>
#include <commons/log.h>

// Mutex para operaciones concurrentes
extern pthread_mutex_t hash_index_mutex;
extern pthread_mutex_t bitmap_mutex;

/**
 * @brief Inicializa los mutex para operaciones concurrentes
 */
void inicializar_mutex(void);

/**
 * @brief Destruye los mutex
 */
void destruir_mutex(void);

#endif
