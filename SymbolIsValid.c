#include "headers.h"

int SymbolIsValid(char *symbol) {
    if (!symbol || strlen(symbol) == 0) return 0;

    if (!isalpha((unsigned char)symbol[0])) return 0;

    int len = strlen(symbol);
    if (len > 6) return 0;

    for (int i = 0; i < len; i++) {
        if (!isalnum((unsigned char)symbol[i])) return 0;
    }

    const char *directives[] = {"START", "END", "WORD", "BYTE", "RESW", "RESB"};
    int n = sizeof(directives) / sizeof(directives[0]);
    for (int i = 0; i < n; i++) {
        if (strcmp(symbol, directives[i]) == 0)
            return 0;
    }

    return 1;
}