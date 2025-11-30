#include "headers.h"
void PrintSymbols(SYMTAB table) {

if (!table) return;


    SYMTAB prev = NULL, cur = table, next;
    while (cur) {
        next = cur->next;
        cur->next = prev;
        prev = cur;
        cur = next;
    }


    SYMTAB t = prev;
    while (t) {
        printf("%-6s %04X\n", t->name, t->address);
        t = t->next;
    }
}