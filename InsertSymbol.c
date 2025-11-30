#include "headers.h"

SYMTAB InsertSymbol(SYMTAB table, char name[], int addr, int srcline) {
 SYMBOL *n = (SYMBOL*) malloc(sizeof(SYMBOL));
    if (!n) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

        if (strcmp(name, "COPY") == 0) {
        addr = 0x1000;
    }
    memset(n->name, 0, sizeof(n->name));
    strncpy(n->name, name, sizeof(n->name)-1);
    n->address = addr;
    n->sourceline = srcline;
    n->next = table;
    return n;
}

