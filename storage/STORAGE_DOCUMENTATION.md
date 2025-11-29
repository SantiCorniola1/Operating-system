# Documentación del Módulo Storage (DialFS)

Este documento detalla el funcionamiento interno del módulo **Storage**, el cual implementa un sistema de archivos distribuido simplificado (DialFS) utilizado por los Workers para persistir datos.

## 1. Inicialización y Configuración

El punto de entrada es `storage/src/main.c`. Al iniciar, el módulo realiza los siguientes pasos:

1.  **Carga de Configuración**: Lee `storage.config` para obtener parámetros como `PUERTO_ESCUCHA`, `PUNTO_MONTAJE`, `FRESH_START`, y los retardos.
2.  **Inicialización del Filesystem**:
    *   Si `FRESH_START = TRUE`:
        *   Limpia el directorio `PUNTO_MONTAJE`.
        *   Crea la estructura de directorios: `physical_blocks/`, `files/`.
        *   Crea `superblock.config` con el tamaño del FS y de los bloques.
        *   Crea `bitmap.bin` (mapeado en memoria) para gestionar bloques libres/ocupados.
        *   Crea `blocks_hash_index.config` vacío para la deduplicación.
        *   Genera los archivos de bloques físicos (`blockXXXX.dat`) llenos de ceros.
        *   Crea el archivo inicial `initial_file:BASE` con un bloque de ceros.
    *   Si `FRESH_START = FALSE`:
        *   Carga las estructuras existentes (`superblock`, `bitmap`, etc.) para retomar el estado anterior.
3.  **Servidor**: Inicia un servidor multihilo escuchando en `PUERTO_ESCUCHA` para recibir conexiones de los Workers.

## 2. Estructura del File System

El FS se organiza en el directorio definido por `PUNTO_MONTAJE`:

*   **`superblock.config`**: Define `FS_SIZE` y `BLOCK_SIZE`.
*   **`bitmap.bin`**: Bitarray donde cada bit representa un bloque físico (0=Libre, 1=Ocupado).
*   **`blocks_hash_index.config`**: Índice para deduplicación. Mapea Hash MD5 -> ID Bloque Físico (ej: `hash=block0001`).
*   **`physical_blocks/`**: Contiene los datos reales. Cada archivo `blockXXXX.dat` es un bloque físico de tamaño fijo.
*   **`files/`**: Espacio lógico.
    *   Cada archivo es un directorio (ej: `files/archivo1/`).
    *   Dentro, cada **Tag** es un subdirectorio (ej: `files/archivo1/tag1/`).
    *   **`metadata.config`**: Describe el archivo (Tamaño, Lista de Bloques, Estado `WORK_IN_PROGRESS` o `COMMITED`).
    *   **`logical_blocks/`**: Contiene archivos `000000.dat`, `000001.dat`, etc. Estos son **Hard Links** a los archivos en `physical_blocks/`.

## 3. Operaciones del Filesystem

Las operaciones son solicitadas por los Workers y procesadas en `storage_operation_handlers.c`.

### CREATE (`OP_CREATE`)
*   Crea la estructura de directorios para un nuevo `File:Tag`.
*   Genera `metadata.config` con tamaño 0 y estado `WORK_IN_PROGRESS`.
*   No asigna bloques inicialmente.

### TRUNCATE (`OP_TRUNCATE`)
*   Redimensiona un archivo.
*   **Agrandar**: Asigna nuevos bloques lógicos. Inicialmente, todos apuntan al **Bloque Físico 0** (bloque de ceros) mediante hard links.
*   **Achicar**: Elimina los últimos bloques lógicos. Si un bloque físico queda sin referencias (hard links), se marca como libre en el Bitmap.

### WRITE (`OP_WRITE`)
*   Escribe datos en un bloque lógico específico.
*   **Validación**: No permite escribir si el estado es `COMMITED`.
*   **Copy-On-Write (COW)**:
    *   Verifica cuántos hard links tiene el bloque físico actual (`st_nlink`).
    *   Si `st_nlink > 1` (el bloque es compartido, ej: es el bloque 0 o un bloque deduplicado):
        1.  Busca un bloque libre en el Bitmap.
        2.  Copia el contenido al nuevo bloque.
        3.  Actualiza el hard link del bloque lógico para apuntar al nuevo bloque físico.
        4.  Actualiza la metadata.
    *   Si `st_nlink == 1`: Escribe directamente en el bloque físico.

### READ (`OP_READ`)
*   Lee el contenido de un bloque lógico.
*   Resuelve el hard link para encontrar el bloque físico correspondiente y devuelve su contenido al Worker.

### TAG (`OP_TAG`)
*   Crea una nueva versión (Tag) de un archivo existente.
*   Copia la estructura de directorios y la metadata.
*   Crea nuevos hard links en `logical_blocks/` que apuntan a los **mismos bloques físicos** que el Tag original. Esto es eficiente ya que no duplica datos, solo referencias.

### COMMIT (`OP_COMMIT`)
*   Marca el archivo como `COMMITED` (inmutable).
*   **Deduplicación**:
    *   Calcula el Hash MD5 de cada bloque del archivo.
    *   Busca el hash en `blocks_hash_index.config`.
    *   **Si existe**: Elimina el bloque físico actual (si es único) y crea un hard link al bloque físico ya existente que tiene ese contenido.
    *   **Si no existe**: Registra el nuevo hash y su bloque físico en el índice.

### DELETE (`OP_DELETE`)
*   Elimina un `File:Tag`.
*   Borra los hard links en `logical_blocks/`.
*   Si al borrar un hard link, el contador de enlaces del bloque físico llega a 0 (nadie más lo usa), se marca el bloque como libre en el Bitmap.
*   Elimina directorios y metadata.

## 4. Gestión de Concurrencia y Retardos

*   **Conexiones**: Cada Worker es atendido en un hilo separado (`storage_connection_handler.c`).
*   **Mutex**:
    *   `mutex_workers`: Protege el contador de workers conectados.
    *   `bitmap_mutex`: Protege el acceso al archivo `bitmap.bin`.
    *   `hash_index_mutex`: Protege el acceso a `blocks_hash_index.config`.
*   **Retardos**:
    *   `RETARDO_OPERACION`: Se aplica al inicio de cada operación.
    *   `RETARDO_ACCESO_BLOQUE`: Se aplica por cada lectura/escritura a un bloque físico.

## 5. Diagrama de Flujo de Escritura (Ejemplo)

1.  Worker envía `OP_WRITE`.
2.  Storage verifica si `metadata.estado == COMMITED`. Si sí, error.
3.  Storage verifica si el bloque físico tiene `nlink > 1`.
    *   **Sí (COW)**: Reserva nuevo bloque -> Escribe datos -> Re-linkea bloque lógico -> Actualiza Metadata.
    *   **No**: Sobrescribe bloque físico actual.
4.  Responde `OK` al Worker.

 