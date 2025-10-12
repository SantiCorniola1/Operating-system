#ifndef STORAGE_METADATA_H
#define STORAGE_METADATA_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <commons/string.h>
#include <commons/log.h>
#include "storage_concurrency.h"

// Constants for metadata
#define METADATA_FILES_DAT "files.dat"

// Function declarations for metadata management
void escribir_metadata_archivo(char *punto_montaje, int numero_archivo, void *contenido, size_t tamano, t_log *logger);
void *leer_metadata_archivo(char *punto_montaje, int numero_archivo, size_t *tamano_leido, t_log *logger);
void crear_metadata_archivo(char *punto_montaje, int numero_archivo, size_t tamano_inicial, t_log *logger);
void eliminar_metadata_archivo(char *punto_montaje, int numero_archivo, t_log *logger);

#endif // STORAGE_METADATA_H
