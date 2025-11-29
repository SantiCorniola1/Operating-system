// #include "Include/storage_filesystem_utils.h"
// #include "Include/storage_config.h"

// /**
//  * @brief Programa de prueba para las utilidades de hash y deduplicación
//  */
// int main(int argc, char *argv[])
// {
//     if (argc != 2)
//     {
//         printf("Uso: %s <archivo_config>\n", argv[0]);
//         return 1;
//     }

//     // Inicializar logger
//     t_log *logger = log_create("test_hash.log", "TEST_HASH", true, LOG_LEVEL_DEBUG);
//     if (logger == NULL)
//     {
//         printf("Error al crear logger\n");
//         return 1;
//     }

//     // Inicializar configuración
//     t_storage_config *config = leer_config_storage(argv[1], logger);
//     if (config == NULL)
//     {
//         printf("Error al cargar configuración\n");
//         log_destroy(logger);
//         return 1;
//     }

//     // Leer superblock para obtener tamaños
//     t_superblock *superblock = leer_superblock(config->punto_montaje, logger);
//     if (superblock == NULL)
//     {
//         printf("Error al leer superblock - asegúrese de que el filesystem esté inicializado\n");
//         destruir_config_storage(config);
//         log_destroy(logger);
//         return 1;
//     }

//     // Inicializar mutex
//     inicializar_mutex();

//     log_info(logger, "=== INICIANDO PRUEBAS DE HASH Y DEDUPLICACIÓN ===");

//     // Test 1: Calcular hash de contenido
//     char *test_content = malloc(superblock->block_size);
//     memset(test_content, '0', superblock->block_size);

//     char *hash1 = calcular_hash_bloque(test_content, superblock->block_size, logger);
//     char *hash2 = calcular_hash_bloque(test_content, superblock->block_size, logger);

//     if (hash1 && hash2 && strcmp(hash1, hash2) == 0)
//     {
//         log_info(logger, "✅ Test 1 PASÓ: Hash consistente para mismo contenido");
//     }
//     else
//     {
//         log_error(logger, "❌ Test 1 FALLÓ: Hash inconsistente");
//     }

//     // Test 2: Buscar hash en índice
//     int bloque = buscar_bloque_por_hash(config->punto_montaje, hash1, logger);
//     if (bloque == 0) // El bloque 0 debe tener el mismo hash del contenido '0'
//     {
//         log_info(logger, "✅ Test 2 PASÓ: Hash encontrado en índice (bloque inicial)");
//     }
//     else
//     {
//         log_info(logger, "ℹ️ Test 2: Hash no encontrado en índice (resultado: %d)", bloque);
//     }

//     // Test 3: Agregar hash diferente al índice
//     char *test_content2 = malloc(superblock->block_size);
//     memset(test_content2, '1', superblock->block_size);
//     char *hash3 = calcular_hash_bloque(test_content2, superblock->block_size, logger);

//     if (agregar_hash_al_indice(config->punto_montaje, hash3, 5, logger))
//     {
//         log_info(logger, "✅ Test 3 PASÓ: Hash agregado al índice");
//     }
//     else
//     {
//         log_error(logger, "❌ Test 3 FALLÓ: Error al agregar hash");
//     }

//     // Test 4: Buscar hash en índice
//     bloque = buscar_bloque_por_hash(config->punto_montaje, hash3, logger);
//     if (bloque == 5)
//     {
//         log_info(logger, "✅ Test 4 PASÓ: Hash encontrado en índice");
//     }
//     else
//     {
//         log_error(logger, "❌ Test 4 FALLÓ: Hash no encontrado o bloque incorrecto");
//     }

//     // Test 5: Buscar bloque libre
//     int bloque_libre = buscar_bloque_libre(config->punto_montaje, superblock->fs_size, superblock->block_size, logger);
//     if (bloque_libre >= 0)
//     {
//         log_info(logger, "✅ Test 5 PASÓ: Bloque libre encontrado: %d", bloque_libre);
//     }
//     else
//     {
//         log_error(logger, "❌ Test 5 FALLÓ: No se encontró bloque libre");
//     }

//     // Test 6: Marcar bloque como ocupado y después como libre
//     if (marcar_bloque_ocupado(config->punto_montaje, bloque_libre, superblock->fs_size, superblock->block_size, logger))
//     {
//         log_info(logger, "✅ Test 6a PASÓ: Bloque marcado como ocupado");

//         if (marcar_bloque_libre(config->punto_montaje, bloque_libre, superblock->fs_size, superblock->block_size, logger))
//         {
//             log_info(logger, "✅ Test 6b PASÓ: Bloque marcado como libre");
//         }
//         else
//         {
//             log_error(logger, "❌ Test 6b FALLÓ: Error al marcar bloque como libre");
//         }
//     }
//     else
//     {
//         log_error(logger, "❌ Test 6a FALLÓ: Error al marcar bloque como ocupado");
//     }

//     // Test 7: Eliminar hash del índice
//     if (eliminar_hash_del_indice(config->punto_montaje, hash3, logger))
//     {
//         log_info(logger, "✅ Test 7 PASÓ: Hash eliminado del índice");
//     }
//     else
//     {
//         log_error(logger, "❌ Test 7 FALLÓ: Error al eliminar hash");
//     }

//     // Test 8: Verificar que el hash ya no está en el índice
//     bloque = buscar_bloque_por_hash(config->punto_montaje, hash3, logger);
//     if (bloque == -1)
//     {
//         log_info(logger, "✅ Test 8 PASÓ: Hash correctamente eliminado del índice");
//     }
//     else
//     {
//         log_error(logger, "❌ Test 8 FALLÓ: Hash aún encontrado en índice");
//     }

//     log_info(logger, "=== PRUEBAS FINALIZADAS ===");

//     // Cleanup
//     free(test_content);
//     free(test_content2);
//     if (hash1)
//         free(hash1);
//     if (hash2)
//         free(hash2);
//     if (hash3)
//         free(hash3);
//     destruir_superblock(superblock);
//     destruir_mutex();
//     destruir_config_storage(config);
//     log_destroy(logger);

//     return 0;
// }
