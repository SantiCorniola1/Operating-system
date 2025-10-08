#include "Include/Files/query_functions.h"

int process_instruction(t_instruction* instruction, t_worker_connections* connections) {

    switch (instruction->instruction) {
        case READ:
            // Lógica para READ
            printf("Procesando READ con parámetros: %s, %s, %s, %s\n",
                   instruction->param1 ? instruction->param1 : "NULL",
                   instruction->param2 ? instruction->param2 : "NULL",
                   instruction->param3 ? instruction->param3 : "NULL",
                   instruction->param4 ? instruction->param4 : "NULL");
            break;
        case WRITE:
            // Lógica para WRITE
            printf("Procesando WRITE con parámetros: %s, %s, %s, %s\n",
                   instruction->param1 ? instruction->param1 : "NULL",
                   instruction->param2 ? instruction->param2 : "NULL",
                   instruction->param3 ? instruction->param3 : "NULL",
                   instruction->param4 ? instruction->param4 : "NULL");
            break;
        // Agregar más casos según las instrucciones definidas
        case DELETE:
            // Lógica para DELETE
            printf("Procesando DELETE con parámetros: %s, %s, %s, %s\n",
                   instruction->param1 ? instruction->param1 : "NULL",
                   instruction->param2 ? instruction->param2 : "NULL",
                   instruction->param3 ? instruction->param3 : "NULL",
                   instruction->param4 ? instruction->param4 : "NULL");
            break;
        case CREATE:
            // Lógica para CREATE
            printf("Procesando CREATE con parámetros: %s, %s, %s, %s\n",
                   instruction->param1 ? instruction->param1 : "NULL",
                   instruction->param2 ? instruction->param2 : "NULL",
                   instruction->param3 ? instruction->param3 : "NULL",
                   instruction->param4 ? instruction->param4 : "NULL");
            break;
        case TRUNCATE:
            // Lógica para TRUNCATE
            printf("Procesando TRUNCATE con parámetros: %s, %s, %s, %s\n",
                   instruction->param1 ? instruction->param1 : "NULL",
                   instruction->param2 ? instruction->param2 : "NULL",
                   instruction->param3 ? instruction->param3 : "NULL",
                   instruction->param4 ? instruction->param4 : "NULL");
            break;
        case TAG:
            // Lógica para TAG
            printf("Procesando TAG con parámetros: %s, %s, %s, %s\n",
                   instruction->param1 ? instruction->param1 : "NULL",
                   instruction->param2 ? instruction->param2 : "NULL",
                   instruction->param3 ? instruction->param3 : "NULL",
                   instruction->param4 ? instruction->param4 : "NULL");
            break;
        case COMMIT:
            // Lógica para COMMIT
            printf("Procesando COMMIT con parámetros: %s, %s, %s, %s\n",
                   instruction->param1 ? instruction->param1 : "NULL",
                   instruction->param2 ? instruction->param2 : "NULL",
                   instruction->param3 ? instruction->param3 : "NULL",
                   instruction->param4 ? instruction->param4 : "NULL");
            break;
        case FLUSH:
            // Lógica para FLUSH
            printf("Procesando FLUSH con parámetros: %s, %s, %s, %s\n",
                   instruction->param1 ? instruction->param1 : "NULL",
                   instruction->param2 ? instruction->param2 : "NULL",
                   instruction->param3 ? instruction->param3 : "NULL",
                   instruction->param4 ? instruction->param4 : "NULL");
            break;
        case END:
            // Lógica para END
            printf("Procesando END con parámetros: %s, %s, %s, %s\n",
                   instruction->param1 ? instruction->param1 : "NULL",
                   instruction->param2 ? instruction->param2 : "NULL",
                   instruction->param3 ? instruction->param3 : "NULL",
                   instruction->param4 ? instruction->param4 : "NULL");
            break;
        default:
            printf("Instrucción desconocida: %d\n", instruction->instruction);
            return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}


