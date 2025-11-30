#include "headers.h"
#include <string.h>

int GetSymbolAddress(SYMTAB table, const char *name) {
    SYMTAB cur = table;
    while (cur) {
        if (strcmp(cur->name, name) == 0) {
            return cur->address;
        }
        cur = cur->next;
    }
    return -1;
}
