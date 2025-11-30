#include "headers.h"

void DestroySymbols(SYMTAB table) {
    while (table) {
        SYMTAB next = table->next;
        free(table);
        table = next;
    }
}