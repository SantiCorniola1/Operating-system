#include "Include/clear_structs.h"

void free_instruction(t_instruction* instr);

void free_instruction(t_instruction* instr) {
    if (!instr) return;

    free(instr->param1);
    free(instr->param2);
    free(instr->param3);
    free(instr->param4);

    free(instr);
}

void clear_instruction_list(t_list* list) {
    if (!list) return;

    list_destroy_and_destroy_elements(list, (void*) free_instruction);
}

void list_clean_instructions(t_list* list) {
    if (!list) return;

    for (int i = 0; i < list_size(list); i++) {
        t_instruction* instr = list_get(list, i);
        free_instruction(instr);
    }

    list_clean(list);   // Limpia los nodos, dejando size = 0
}
