#include "headers.h"
#include <string.h>

int SymbolExists(SYMTAB table, char name[]) {
    SYMTAB cur = table;
    while (cur) {
        if (strcmp(cur->name, name) == 0) return 1;
        cur = cur->next;
    }
    return 0;
}