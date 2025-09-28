#include "Include/Files/File_parser.h"

int map_instruction_code(const char* code_str);

int parse_file(t_query_request* query_request, t_dictionary* query_instructions) {

    // Creo el Path de la Query
    size_t len = strlen(config_path_queries()) 
           + strlen(query_request->query_name) 
           + 2; // 1 para '/', 1 para '\0'
    char query_path[len];
    snprintf(query_path, sizeof(query_path), "%s/%s", config_path_queries(), query_request->query_name);

    FILE* file = fopen(query_path, "r");
    if (file == NULL) {
        perror("Error al abrir el archivo de la query");
        return EXIT_FAILURE;
    }

    char line[256];
    int line_number = 0;

    while (fgets(line, sizeof(line), file)) {
        line_number++;
        // Eliminar el salto de línea al final
        line[strcspn(line, "\n")] = 0;

        // Dividir la línea en tokens con el delimitador espacio y el dos puntos
        char* token = strtok(line, " ");
        if (token == NULL) {
            continue; // Línea vacía
        }

        t_instruction* instruction = malloc(sizeof(t_instruction));
        instruction->intruction = map_instruction_code(token);
        instruction->param1 = strtok(NULL, " :");
        instruction->param2 = strtok(NULL, " ");
        instruction->param3 = strtok(NULL, " ");
        instruction->param4 = strtok(NULL, " ");

        // Guardar la instrucción en el diccionario con el numero de linea como clave
        snprintf((char[12]){0}, 12, "%d", line_number);
        dictionary_put(query_instructions, (char[12]){0}, instruction);
        printf("Instrucción parseada: Instrucción %d, 1er Parametro %s, 2do Parametro %s, 3er Parametro %s, 4to Parametro %s\n",
            instruction->intruction, 
            instruction->param1 ? instruction->param1 : "NULL",
            instruction->param2 ? instruction->param2 : "NULL",
            instruction->param3 ? instruction->param3 : "NULL",
            instruction->param4 ? instruction->param4 : "NULL"
        );
    }

    fclose(file);
    return EXIT_SUCCESS;
}


int map_instruction_code(const char* code_str) {
    if (strcmp(code_str, "READ") == 0) return READ;
    if (strcmp(code_str, "WRITE") == 0) return WRITE;
    if (strcmp(code_str, "CREATE") == 0) return CREATE;
    if (strcmp(code_str, "DELETE") == 0) return DELETE;
    if (strcmp(code_str, "TRUNCATE") == 0) return TRUNCATE;
    if (strcmp(code_str, "TAG") == 0) return TAG;
    if (strcmp(code_str, "COMMIT") == 0) return COMMIT;
    if (strcmp(code_str, "FLUSH") == 0) return FLUSH;
    if (strcmp(code_str, "END") == 0) return END;
    return -1; // Código no reconocido
}
