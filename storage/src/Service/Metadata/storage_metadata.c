// #include "Include/storage_metadata.h"

// void escribir_metadata_archivo(char *punto_montaje, int numero_archivo, void *contenido, size_t tamano, t_log *logger)
// {
//     char *metadata_path = string_from_format("%s/%s", punto_montaje, METADATA_FILES_DAT);

//     FILE *file = fopen(metadata_path, "ab+");
//     if (!file)
//     {
//         log_error(logger, "Error al abrir archivo de metadata para escritura: %s", metadata_path);
//         free(metadata_path);
//         return;
//     }

//     // Por simplicidad, escribimos la metadata al final del archivo
//     // Asumiendo que cada entrada de metadata tiene un tamano fijo o variable
//     fseek(file, numero_archivo * sizeof(int), SEEK_SET); // Posicionarse en la entrada del archivo

//     size_t bytes_escritos = fwrite(contenido, 1, tamano, file);
//     if (bytes_escritos != tamano)
//     {
//         log_error(logger, "Error al escribir metadata para archivo %d", numero_archivo);
//     }
//     else
//     {
//         log_debug(logger, "Metadata escrita para archivo %d (tamano: %zu bytes)", numero_archivo, tamano);
//     }

//     fclose(file);
//     free(metadata_path);
// }

// void *leer_metadata_archivo(char *punto_montaje, int numero_archivo, size_t *tamano_leido, t_log *logger)
// {
//     char *metadata_path = string_from_format("%s/%s", punto_montaje, METADATA_FILES_DAT);

//     FILE *file = fopen(metadata_path, "rb");
//     if (!file)
//     {
//         log_error(logger, "Error al abrir archivo de metadata: %s", metadata_path);
//         free(metadata_path);
//         return NULL;
//     }

//     // Obtener tamano del archivo de metadata
//     fseek(file, 0, SEEK_END);
//     long tamano_total = ftell(file);
//     fseek(file, 0, SEEK_SET);

//     // Verificar que el numero de archivo existe
//     if (numero_archivo * sizeof(int) >= tamano_total)
//     {
//         log_warning(logger, "Archivo %d no existe en metadata", numero_archivo);
//         fclose(file);
//         free(metadata_path);
//         return NULL;
//     }

//     // Por simplicidad, asumimos que cada entrada tiene un tamano maximo
//     fseek(file, numero_archivo * sizeof(int), SEEK_SET);
//     char *buffer = malloc(1024); // Tamano maximo de metadata por archivo
//     if (!buffer)
//     {
//         log_error(logger, "Error al asignar memoria para metadata");
//         fclose(file);
//         free(metadata_path);
//         return NULL;
//     }

//     size_t bytes_leidos = fread(buffer, 1, 1024, file);
//     if (bytes_leidos == 0)
//     {
//         log_warning(logger, "No se pudo leer metadata para archivo %d", numero_archivo);
//         free(buffer);
//         fclose(file);
//         free(metadata_path);
//         return NULL;
//     }

//     if (tamano_leido)
//     {
//         *tamano_leido = bytes_leidos;
//     }

//     log_debug(logger, "Metadata leida para archivo %d (tamano: %zu bytes)", numero_archivo, bytes_leidos);

//     fclose(file);
//     free(metadata_path);
//     return buffer;
// }

// void crear_metadata_archivo(char *punto_montaje, int numero_archivo, size_t tamano_inicial, t_log *logger)
// {
//     char *metadata_path = string_from_format("%s/%s", punto_montaje, METADATA_FILES_DAT);

//     FILE *file = fopen(metadata_path, "ab+");
//     if (!file)
//     {
//         log_error(logger, "Error al crear archivo de metadata: %s", metadata_path);
//         free(metadata_path);
//         return;
//     }

//     // En una implementacion real, esto incluiria nombre, tamano, bloques, timestamps, etc.
//     // Por ahora, solo creamos una entrada basica
//     fseek(file, numero_archivo * sizeof(int), SEEK_SET);

//     int metadata_inicial = 0; // Placeholder para metadata inicial
//     size_t bytes_escritos = fwrite(&metadata_inicial, sizeof(int), 1, file);
//     if (bytes_escritos != 1)
//     {
//         log_error(logger, "Error al crear metadata inicial para archivo %d", numero_archivo);
//     }
//     else
//     {
//         log_debug(logger, "Metadata inicial creada para archivo %d", numero_archivo);
//     }

//     fclose(file);
//     free(metadata_path);
// }

// void eliminar_metadata_archivo(char *punto_montaje, int numero_archivo, t_log *logger)
// {
//     char *metadata_path = string_from_format("%s/%s", punto_montaje, METADATA_FILES_DAT);

//     FILE *file = fopen(metadata_path, "r+b");
//     if (!file)
//     {
//         log_error(logger, "Error al abrir archivo de metadata para eliminacion: %s", metadata_path);
//         free(metadata_path);
//         return;
//     }

//     // Marcar la entrada como eliminada (escribir ceros o un marcador especial)
//     fseek(file, numero_archivo * sizeof(int), SEEK_SET);
//     int marcador_eliminado = -1; // Marcador para archivo eliminado
//     size_t bytes_escritos = fwrite(&marcador_eliminado, sizeof(int), 1, file);

//     if (bytes_escritos != 1)
//     {
//         log_error(logger, "Error al marcar archivo %d como eliminado", numero_archivo);
//     }
//     else
//     {
//         log_info(logger, "Archivo %d marcado como eliminado", numero_archivo);
//     }

//     fclose(file);
//     free(metadata_path);
// }

// // Esta funcion puede expandirse para incluir mas informacion de metadata
// void mostrar_metadata_archivo(char *punto_montaje, int numero_archivo, t_log *logger)
// {
//     size_t tamano_leido = 0;
//     void *metadata = leer_metadata_archivo(punto_montaje, numero_archivo, &tamano_leido, logger);

//     if (metadata)
//     {
//         log_info(logger, "Metadata para archivo %d: tamano %zu bytes", numero_archivo, tamano_leido);

//         // Aqui podriamos interpretar y mostrar la estructura de metadata
//         // Por ejemplo: nombre, tamano del archivo, lista de bloques, etc.

//         free(metadata);
//     }
//     else
//     {
//         log_warning(logger, "No se encontro metadata para archivo %d", numero_archivo);
//     }
// }
