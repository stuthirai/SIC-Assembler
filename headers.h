#ifndef HEADERS_H
#define HEADERS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

struct symbol_linked_list {
    char name[7];
  int address;
    int sourceline;
    struct symbol_linked_list *next;
};
typedef struct symbol_linked_list SYMBOL;
typedef SYMBOL *SYMTAB;

/* Pass 1 helpers */
SYMTAB InsertSymbol(SYMTAB table, char name[], int addr, int srcline);
void PrintSymbols(SYMTAB table);
void DestroySymbols(SYMTAB table);
int SymbolExists(SYMTAB table, char name[]);
int SymbolIsValid(char *name);
int isAnOpcode(char *token);
int isADirective(char *token);

/*Pass 2 helpers */
int GetSymbolAddress(SYMTAB table, const char *name);
int getOpcodeValue(const char *mnemonic);

int Pass2(const char *srcFilename, SYMTAB table, const char *progName, int startAddress, int programLength);

#endif /* HEADERS_H */