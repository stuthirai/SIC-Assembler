#include "headers.h"
#include <string.h>

int isAnOpcode(char *token) {
    if (token == NULL) return 0;
         const char *opcodes[] = {
        "ADD","AND","COMP","DIV","J","JEQ","JGT","JLT","JSUB",
        "LDA","LDCH","LDL","LDX","MUL","OR","RD","RSUB","STA",
        "STCH","STL","STX","SUB","TD","TIX","WD","LDCH","STCH"
    };
    int n = sizeof(opcodes)/sizeof(opcodes[0]);
    for (int i = 0; i < n; ++i) {
        if (strcmp(token, opcodes[i]) == 0) return 1;
    }
    return 0;
}