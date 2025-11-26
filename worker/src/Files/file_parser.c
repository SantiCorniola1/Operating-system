#include "Include/Files/File_parser.h"

int map_instruction_code(const char* code_str);

int parse_file(t_query_request* query_request, t_list* query_instructions) {

    // Armo el path
    size_t len = strlen(config_path_queries()) + strlen(query_request->query_name) + 2;
    char query_path[len];
    snprintf(query_path, sizeof(query_path), "%s/%s", config_path_queries(), query_request->query_name);

    printf("Parsing file at path: %s\n", query_path);

    FILE* file = fopen(query_path, "r");
    if (file == NULL) {
        perror("Error al abrir el archivo de la query");
        return EXIT_FAILURE;
    }

    char line[256];
    int line_number = 0;

    while (fgets(line, sizeof(line), file)) {

        // Saco el \n final si está
        line[strcspn(line, "\n")] = '\0';

        // Tokenizo
        char* token = strtok(line, " ");
        if (token == NULL) {
            line_number++;
            continue;
        }

        // Reservo e inicializo en cero por si faltan params
        t_instruction* instruction = calloc(1, sizeof(t_instruction));
        if (!instruction) {
            perror("calloc");
            fclose(file);
            return EXIT_FAILURE;
        }

        instruction->instruction = map_instruction_code(token);

        // IMPORTANTE: duplicar cada token (strdup) para que no apunte a 'line'
        char* p1 = strtok(NULL, " :");
        char* p2 = strtok(NULL, " :");
        char* p3 = strtok(NULL, " :");
        char* p4 = strtok(NULL, " :");

        instruction->param1 = p1 ? strdup(p1) : NULL;
        instruction->param2 = p2 ? strdup(p2) : NULL;
        instruction->param3 = p3 ? strdup(p3) : NULL;
        instruction->param4 = p4 ? strdup(p4) : NULL;

        list_add(query_instructions, instruction);

        line_number++;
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

char *get_instruction_string(int instruction_code) {
    switch (instruction_code) {
        case READ: return "READ";
        case WRITE: return "WRITE";
        case CREATE: return "CREATE";
        case DELETE: return "DELETE";
        case TRUNCATE: return "TRUNCATE";
        case TAG: return "TAG";
        case COMMIT: return "COMMIT";
        case FLUSH: return "FLUSH";
        case END: return "END";
        default: return "UNKNOWN";
    }
}
