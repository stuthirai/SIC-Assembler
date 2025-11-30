#include "headers.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

int main(int argc, char* argv[]) {
    FILE *fp;
    char line[1024], lineCopy[1024];
    char *token;
    char *search = " \t\n\r";

    int SourceLine = 0;
    int LocationCounter = 0;
    int started = 0;
    int hasError = 0;

    SYMTAB table = NULL;

    if (argc != 2) {
        printf("ERROR: USAGE is %s <filename>\n", argv[0]);
        return -1;
    }

    fp = fopen(argv[1], "r");
    if (!fp) {
        printf("Error: %s could not be opened for reading\n", argv[1]);
        return -1;
    }
        while ((fgets(line, 1023, fp) != NULL) && hasError == 0) {
        SourceLine++;
        //===================================================
      strcpy(lineCopy, line);

        lineCopy[strcspn(lineCopy, "\n")] = 0;

        int isBlank = 1;
        for (int i = 0; line[i] != '\0'; i++) {
            if (!isspace((unsigned char)line[i])) {
                isBlank = 0;
                break;
            }
        }
        if (isBlank) {
            printf("ASSEMBLY ERROR:\n%s\nLine %d: Blank lines are not allowed\n",
                   lineCopy, SourceLine);
            hasError = 1;
            break;
        }

        // Skip comment lines
        if (line[0] == '#') {
            continue;
        }
        //===================================================
        /*if (line[0] == '#' || line[0] == '\0' || line[0] == '\n') {
            if (line[0] == '\n') {
                printf("ERROR: Blank lines are not allowed\n");
                 hasError = 1;
            }
            continue;
        }*/

       // strcpy(lineCopy, line);
        token = strtok(line, search);

        char label[20] = "";
        char *opcode = NULL;
        char *operand = NULL;

        if (!token) continue;

        // Check if first token is a label (not an opcode/directive)
        if (!isAnOpcode(token) && !isADirective(token)) {
            strcpy(label, token);
            token = strtok(NULL, search); // next token is opcode
            opcode = token;
            operand = (opcode) ? strtok(NULL, search) : NULL;

            if (label[0] && SymbolIsValid(label)) {
                if (SymbolExists(table, label)) {
                    printf("ERROR: DUPLICATE SYMBOL %s\n", label);
                    hasError = 1;
                    break;
                }
                table = InsertSymbol(table, label, LocationCounter, SourceLine);
            } else if (!SymbolIsValid(label)) {
                              printf("ERROR: Invalid symbol name %s\n", label);
                hasError = 1;
                break;
            }
        } else {
            // first token is opcode
            opcode = token;
            operand = strtok(NULL, search);
        }

        if (!opcode) continue;

        // Process opcode or directive
        if (isAnOpcode(opcode)) {
            LocationCounter += 3;
        } else if (isADirective(opcode)) {
            if (strcmp(opcode, "START") == 0) {
                if (!operand) {
                    printf("ERROR: START missing operand\n");
                    hasError = 1;
                    break;
                }
                LocationCounter = (int)strtol(operand, NULL, 16);
                started = 1;
                if (LocationCounter >= 0x8000) {
                    printf("ERROR: Program starts at hex %X. No room left in SIC memory\n", LocationCounter);
                    hasError = 1;
                    break;
                }
            } else if (strcmp(opcode, "WORD") == 0) {
                            LocationCounter += 3;
            } else if (strcmp(opcode, "RESW") == 0) {
                if (operand) LocationCounter += 3 * atoi(operand);
            } else if (strcmp(opcode, "RESB") == 0) {
                if (operand) LocationCounter += atoi(operand);
            } else if (strcmp(opcode, "BYTE") == 0) {
                if (!operand) {
                    printf("ERROR: BYTE missing operand\n");
                    hasError = 1;
                    break;
                }
                if (operand[0] == 'C' && operand[1] == '\'')
                    LocationCounter += (int)strlen(operand) - 3;
                else if (operand[0] == 'X' && operand[1] == '\'')
                    LocationCounter += ((int)strlen(operand) - 3 + 1) / 2;
                else {
                    printf("ERROR: Invalid BYTE operand\n");
                    hasError = 1;
                    break;
                }
            } else if (strcmp(opcode, "END") == 0) {
                break;
            }
        } else {
            printf("ERROR: Invalid opcode or directive at line %d: %s\n", SourceLine, opcode);
            hasError = 1;
            break;
        }
        if (LocationCounter >= 0x8000) {
                      printf("ASSEMBLY ERROR:\n%s\nLine %d: Program Does not fit in SIC Memory\n",
                   lineCopy, SourceLine);
            hasError = 1;
            break;
        }
    }

    fclose(fp);

    if (!started) {
        printf("ERROR: Missing START directive\n");
        hasError = 1;
    }

    if (!hasError) {
        PrintSymbols(table);
    }

    DestroySymbols(table);
    return hasError ? -1 : 0;
}
