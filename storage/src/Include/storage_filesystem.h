#ifndef STORAGE_FILESYSTEM_H_
#define STORAGE_FILESYSTEM_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/bitarray.h>
#include <commons/string.h>
#include "storage_config.h"

/**
 * @brief Inicializa el filesystem según la configuración
 * @param config Configuración del storage
 * @param logger Logger para registrar eventos
 * @return true si la inicialización fue exitosa, false en caso contrario
 */
bool inicializar_filesystem(t_storage_config *config, t_log *logger);

#endif
