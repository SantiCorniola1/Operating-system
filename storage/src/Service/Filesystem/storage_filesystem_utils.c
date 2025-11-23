#include "../../Include/storage_filesystem_utils.h"

// Este archivo ahora solo actúa como un wrapper que incluye todos los módulos
// especializados La funcionalidad real ha sido modularizada en:
// - storage_init.c: Inicialización del filesystem
// - storage_metadata_ops.c: Operaciones de metadata
// - storage_hardlink_ops.c: Operaciones de hard links
// - storage_path_utils.c: Generación de paths
// - storage_block_io.c: I/O de bloques físicos
// - storage_delays.c: Retardos configurables

// Este archivo se mantiene por compatibilidad con el header existente
// pero toda la funcionalidad está en los módulos especializados
