#include "../../Include/storage_path_utils.h"
#include <commons/string.h>

// Constantes del filesystem
#define PHYSICAL_BLOCKS_DIR "physical_blocks"
#define FILES_DIR "files"
#define METADATA_FILE "metadata.config"

char *generar_path_bloque_fisico(char *punto_montaje, int bloque_numero)
{
    return string_from_format("%s/%s/block%04d.dat", punto_montaje, PHYSICAL_BLOCKS_DIR, bloque_numero);
}

char *generar_path_file_tag(char *punto_montaje, char *nombre_file, char *nombre_tag)
{
    return string_from_format("%s/%s/%s/%s", punto_montaje, FILES_DIR, nombre_file, nombre_tag);
}

char *generar_path_file_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag)
{
    return string_from_format("%s/%s/%s/%s/%s", punto_montaje, FILES_DIR, nombre_file, nombre_tag, METADATA_FILE);
}

