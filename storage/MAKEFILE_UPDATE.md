# Actualización del Makefile para la Nueva Estructura

## 📋 Archivos Nuevos a Agregar

Debes agregar los siguientes archivos fuente al Makefile del módulo Storage:

```makefile
# Nuevos módulos creados durante la refactorización

# I/O de bloques físicos
SOURCES += src/Service/BlockIO/storage_block_io.c

# Utilidades de paths
SOURCES += src/Service/PathUtils/storage_path_utils.c

# Operaciones de hard links
SOURCES += src/Service/HardlinkOps/storage_hardlink_ops.c

# Operaciones de metadata
SOURCES += src/Service/MetadataOps/storage_metadata_ops.c

# Inicialización del filesystem
SOURCES += src/Service/Init/storage_init.c

# Retardos configurables
SOURCES += src/Service/Delays/storage_delays.c

# Handlers de operaciones
SOURCES += src/Service/OperationHandlers/storage_operation_handlers.c
```

## 🗂️ Estructura Completa de Fuentes

Si tu Makefile lista todos los archivos, aquí está la estructura completa actualizada:

```makefile
# === Storage Sources ===

# Main
SOURCES += src/main.c

# Config
SOURCES += src/Config/storage_config.c

# Communication
SOURCES += src/Service/Communication/storage_connection.c
SOURCES += src/Service/Communication/storage_connection_handler.c
SOURCES += src/Service/Communication/storage_message_serialization.c

# Filesystem (ahora es solo un wrapper)
SOURCES += src/Service/Filesystem/storage_filesystem.c
SOURCES += src/Service/Filesystem/storage_filesystem_utils.c

# === Nuevos Módulos Modulares ===

# Block I/O
SOURCES += src/Service/BlockIO/storage_block_io.c

# Path Utilities
SOURCES += src/Service/PathUtils/storage_path_utils.c

# Hard Link Operations
SOURCES += src/Service/HardlinkOps/storage_hardlink_ops.c

# Metadata Operations
SOURCES += src/Service/MetadataOps/storage_metadata_ops.c

# Filesystem Initialization
SOURCES += src/Service/Init/storage_init.c

# Delays
SOURCES += src/Service/Delays/storage_delays.c

# Operation Handlers
SOURCES += src/Service/OperationHandlers/storage_operation_handlers.c

# === Módulos Existentes (sin cambios) ===

# Bitmap
SOURCES += src/Service/Bitmap/storage_bitmap.c

# Blocks
SOURCES += src/Service/Blocks/storage_blocks.c

# Hash
SOURCES += src/Service/Hash/storage_hash.c

# Deduplication
SOURCES += src/Service/Deduplication/storage_deduplication.c

# Concurrency (si existe)
# SOURCES += src/Service/Concurrency/storage_concurrency_clean.c

# Metadata (módulos antiguos si existen)
# SOURCES += src/Service/Metadata/storage_metadata.c
# SOURCES += src/Service/Metadata/storage_metadata_new.c
```

## 🔍 Verificación

Después de actualizar el Makefile, verifica que compile correctamente:

```bash
cd /home/utnso/tp-2025-2c-LosPesimistasYSanti/storage
make clean
make
```

## ⚠️ Importante

1. **No elimines** `storage_filesystem_utils.c` - ahora actúa como wrapper de compatibilidad
2. **Mantén** todos los módulos existentes (Bitmap, Blocks, Hash, etc.)
3. **Agrega** solo los 7 nuevos archivos listados arriba

## 📦 Includes

El compilador debe poder encontrar los nuevos headers. Si usas flags de include, asegúrate de tener:

```makefile
INCLUDES += -Isrc/Include
INCLUDES += -Isrc/Include/Communication
```

## 🧪 Testing

Después de compilar, prueba que todo funcione:

```bash
# Iniciar Storage
./bin/storage storage.config

# En otra terminal, iniciar Worker
cd ../worker
./bin/worker worker.config

# Verificar logs de conexión y operaciones
```

## ✅ Checklist

- [ ] Actualizar Makefile con los 7 nuevos archivos
- [ ] `make clean`
- [ ] `make` (sin errores)
- [ ] Probar ejecución del Storage
- [ ] Verificar conexión con Worker
- [ ] Probar operaciones básicas (CREATE, WRITE, READ, etc.)

---

Si tienes errores de compilación, revisa que:
1. Todos los paths sean correctos
2. Los includes estén configurados
3. No falten dependencias (commons, pthread, etc.)

