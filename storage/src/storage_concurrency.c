#include "Include/storage_concurrency.h"

// Define los mutex globales
pthread_mutex_t hash_index_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t bitmap_mutex = PTHREAD_MUTEX_INITIALIZER;

void inicializar_mutex(void)
{
    pthread_mutex_init(&hash_index_mutex, NULL);
    pthread_mutex_init(&bitmap_mutex, NULL);
}

void destruir_mutex(void)
{
    pthread_mutex_destroy(&hash_index_mutex);
    pthread_mutex_destroy(&bitmap_mutex);
}
