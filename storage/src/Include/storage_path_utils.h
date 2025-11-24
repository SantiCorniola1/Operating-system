#ifndef STORAGE_PATH_UTILS_H_
#define STORAGE_PATH_UTILS_H_

/**
 * @brief Genera el path completo a un bloque físico
 * @param punto_montaje Directorio raíz del filesystem
 * @param bloque_numero Número del bloque
 * @return Path completo al bloque físico, debe ser liberado por el llamador
 */
char *generar_path_bloque_fisico(char *punto_montaje, int bloque_numero);

/**
 * @brief Genera el path completo a un directorio de File:Tag
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @return Path completo al directorio del tag, debe ser liberado por el llamador
 */
char *generar_path_file_tag(char *punto_montaje, char *nombre_file, char *nombre_tag);

/**
 * @brief Genera el path completo al archivo metadata de un File:Tag
 * @param punto_montaje Directorio raíz del filesystem
 * @param nombre_file Nombre del archivo
 * @param nombre_tag Nombre del tag
 * @return Path completo al archivo metadata, debe ser liberado por el llamador
 */
char *generar_path_file_metadata(char *punto_montaje, char *nombre_file, char *nombre_tag);

#endif /* STORAGE_PATH_UTILS_H_ */

