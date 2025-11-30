#include "headers.h"
#include <string.h>

int isADirective(char *token) {
    if (token == NULL) return 0;
    static const char *directives[] = {"START","END","WORD","BYTE","RESW","RESB"};
    int n = sizeof(directives) / sizeof(directives[0]);
    for (int i = 0; i < n; ++i) {
        if (strcmp(token, directives[i]) == 0) return 1;
    }
    return 0;
}