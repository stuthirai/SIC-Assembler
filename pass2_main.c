#include "headers.h"

#define MAX_TEXT_BYTES 30   
typedef struct modrec {
    int addr;      
    int len;     
    struct modrec *next;
} MODREC;

static int isHexDigit(char c) {
    return (c >= '0' && c <= '9') ||
           (c >= 'A' && c <= 'F') ||
           (c >= 'a' && c <= 'f');
}

static int isValidHexString(const char *s) {
    if (!s || *s == '\0') return 0;
    int len = (int)strlen(s);
    if (len % 2 != 0) return 0;  
    for (int i = 0; i < len; ++i) {
        if (!isHexDigit((unsigned char)s[i])) return 0;
    }
    return 1;
}

int Pass2(const char *srcFilename,
          SYMTAB table,
          const char *progName,
          int startAddress,
          int programLength)
{
    FILE *src = fopen(srcFilename, "r");
    if (!src) {
        printf("Error: %s could not be opened for reading in Pass 2\n", srcFilename);
        return -1;
    }

    char objName[512];
    snprintf(objName, sizeof(objName), "%s.obj", srcFilename);

    char tmpName[520];
    snprintf(tmpName, sizeof(tmpName), "%s.tmp", objName);

    FILE *obj = fopen(tmpName, "w");
    if (!obj) {
        fclose(src);
        printf("Error: could not create object file %s\n", tmpName);
        return -1;
    }

    char progNamePadded[7];
    memset(progNamePadded, ' ', 6);
    progNamePadded[6] = '\0';
    if (progName && progName[0] != '\0') {
        size_t pn = strlen(progName);
        if (pn > 6) pn = 6;
        memcpy(progNamePadded, progName, pn);
    }

    fprintf(obj, "H%-6s%06X%06X\n",
            progNamePadded,
            startAddress & 0xFFFFFF,
            programLength & 0xFFFFFF);

    MODREC *modHead = NULL;
    MODREC *modTail = NULL;

    int LocationCounter = 0;
    int started = 0;
    int SourceLine = 0;
    int hasError = 0;
    int execStartAddr = startAddress; 

    char line[1024];
    char lineCopy[1024];
    const char *search = " \t\n\r";

    while (!hasError && fgets(line, sizeof(line), src) != NULL) {
        SourceLine++;
        strcpy(lineCopy, line);
        lineCopy[strcspn(lineCopy, "\n")] = 0;

        if (line[0] == '#') {
            continue;
        }
        int onlySpace = 1;
        for (int i = 0; line[i] != '\0'; ++i) {
            if (!isspace((unsigned char)line[i])) {
                onlySpace = 0;
                break;
            }
        }
        if (onlySpace) {
            continue;
        }

        char *token = strtok(line, search);
        if (!token) continue;

        char label[20] = "";
        char *opcode = NULL;
        char *operand = NULL;

        if (!isAnOpcode(token) && !isADirective(token)) {
            strcpy(label, token);
            token = strtok(NULL, search);
            opcode = token;

            if (opcode) {
                char *temp = strstr(lineCopy, opcode);
                if (temp) {
                    temp += strlen(opcode);
                    while (*temp == ' ' || *temp == '\t') temp++;
                    operand = temp;
                } else {
                    operand = strtok(NULL, search);
                }
            } else {
                operand = NULL;
            }
        } else {
            opcode = token;
            char *temp = strstr(lineCopy, opcode);
            if (temp) {
                temp += strlen(opcode);
                while (*temp == ' ' || *temp == '\t') temp++;
                operand = temp;
            } else {
                operand = strtok(NULL, search);
            }
        }
        if (operand) {
            char *endTrim = operand + strlen(operand) - 1;
            while (endTrim >= operand && isspace((unsigned char)*endTrim)) {
                *endTrim = '\0';
                endTrim--;
            }
        }

        if (!opcode) continue;

        if (isADirective(opcode)) {
            if (strcmp(opcode, "START") == 0) {
                if (operand) {
                    LocationCounter = (int)strtol(operand, NULL, 16);
                } else {
                    LocationCounter = startAddress;
                }
                started = 1;
                continue;
            }
            else if (strcmp(opcode, "END") == 0) {
                if (operand && operand[0] != '\0') {
                    int addr = GetSymbolAddress(table, operand);
                    if (addr >= 0) {
                        execStartAddr = addr;
                    }
                }
                break;
            }
            else if (strcmp(opcode, "WORD") == 0) {
                if (!operand) {
                    printf("ASSEMBLY ERROR:\n%s\nLine %d: WORD missing operand\n",
                           lineCopy, SourceLine);
                    hasError = 1;
                    break;
                }

                int currAddr = LocationCounter;
                long value = strtol(operand, NULL, 10);
                unsigned long uval = (unsigned long)value & 0xFFFFFF;

                char objCode[7];
                sprintf(objCode, "%06lX", uval);
                int objBytes = 3;

                fprintf(obj, "T%06X%02X%s\n",
                        currAddr & 0xFFFFFF,
                        objBytes & 0xFF,
                        objCode);
                MODREC *m = (MODREC *)malloc(sizeof(MODREC));

                if (!m) {
                    fprintf(stderr, "Out of memory for modification record\n");
                    hasError = 1;
                    break;
                }
                m->addr = currAddr;
                m->len  = 4;
                m->next = NULL;
                if (!modHead) modHead = m;
                else modTail->next = m;
                modTail = m;

                LocationCounter += 3;
            }
            else if (strcmp(opcode, "BYTE") == 0) {
                if (!operand) {
                    printf("ASSEMBLY ERROR:\n%s\nLine %d: BYTE missing operand\n",
                           lineCopy, SourceLine);
                    hasError = 1;
                    break;
                }

                int currAddr = LocationCounter;
                char objCode[2 * 256 + 1];
                objCode[0] = '\0';
                int totalBytes = 0;

                if (operand[0] == 'C' && operand[1] == '\'') {
                    char *p3 = operand + 2;
                    char *end3 = strchr(p3, '\'');
                    if (!end3) {
                        printf("ASSEMBLY ERROR:\n%s\nLine %d: Invalid BYTE constant\n",
                               lineCopy, SourceLine);
                        hasError = 1;
                        break;
                    }
                    for (char *q3 = p3; q3 < end3; ++q3) {
                        unsigned char ch = (unsigned char)*q3;
                        char buf[3];
                        sprintf(buf, "%02X", ch);
                        strcat(objCode, buf);
                        totalBytes++;
                    }
                } else if (operand[0] == 'X' && operand[1] == '\'') {
                    char *p3 = operand + 2;
                    char *end3 = strchr(p3, '\'');
                    if (!end3) {
                        printf("ASSEMBLY ERROR:\n%s\nLine %d: Invalid hex constant (missing closing quote)\n",
                               lineCopy, SourceLine);
                        hasError = 1;
                        break;
                    }
                    char hexStr[256];
                    int lenHex = (int)(end3 - p3);
                    if (lenHex >= (int)sizeof(hexStr)) lenHex = sizeof(hexStr) - 1;
                    memcpy(hexStr, p3, lenHex);
                    hexStr[lenHex] = '\0';

                    if (!isValidHexString(hexStr)) {
                        printf("ASSEMBLY ERROR:\n%s\nLine %d: Invalid hex constant\n",
                               lineCopy, SourceLine);
                        hasError = 1;
                        break;
                    }
                    strcat(objCode, hexStr);
                    totalBytes = lenHex / 2;
                } else {
                    printf("ASSEMBLY ERROR:\n%s\nLine %d: Invalid BYTE operand\n",
                           lineCopy, SourceLine);
                    hasError = 1;
                    break;
                }
                if (totalBytes > 0) {
                    int remaining   = totalBytes;
                    int offsetBytes = 0;
                    while (remaining > 0) {
                        int chunkBytes   = (remaining > MAX_TEXT_BYTES) ? MAX_TEXT_BYTES : remaining;
                        int chunkHexLen  = chunkBytes * 2;
                        char chunkHex[2 * MAX_TEXT_BYTES + 1];

                        memcpy(chunkHex,
                               objCode + offsetBytes * 2,
                               chunkHexLen);
                        chunkHex[chunkHexLen] = '\0';

                        fprintf(obj, "T%06X%02X%s\n",
                                (currAddr + offsetBytes) & 0xFFFFFF,
                                chunkBytes & 0xFF,
                                chunkHex);

                        remaining   -= chunkBytes;
                        offsetBytes += chunkBytes;
                    }
                }

                LocationCounter += totalBytes;
            }
            else if (strcmp(opcode, "RESW") == 0) {
                if (operand) {
                    int words = atoi(operand);
                    LocationCounter += 3 * words;
                }
            }
            else if (strcmp(opcode, "RESB") == 0) {
                if (operand) {
                    int bytes = atoi(operand);
                    LocationCounter += bytes;
                }
            }
            else {
                printf("ASSEMBLY ERROR:\n%s\nLine %d: Unknown directive %s in Pass 2\n",
                       lineCopy, SourceLine, opcode);
                hasError = 1;
                break;
            }
        }
        else if (isAnOpcode(opcode)) {
            if (!started) {
                LocationCounter = startAddress;
                started = 1;
            }

            int currAddr = LocationCounter;
            int opVal = OpcodeValue(opcode);
            if (opVal < 0) {
                printf("ASSEMBLY ERROR:\n%s\nLine %d: Invalid opcode %s in Pass 2\n",
                       lineCopy, SourceLine, opcode);
                hasError = 1;
                break;
            }

            int xBit = 0;
            int targetAddr = 0;
            int needsModification = 0;

            if (strcmp(opcode, "RSUB") == 0) {
                targetAddr = 0;
                needsModification = 0;
            } else {
                if (!operand) {
                    printf("ASSEMBLY ERROR:\n%s\nLine %d: Missing operand for %s\n",
                           lineCopy, SourceLine, opcode);
                    hasError = 1;
                    break;
                }

                char opbuf[64];
                strncpy(opbuf, operand, sizeof(opbuf) - 1);
                opbuf[sizeof(opbuf) - 1] = '\0';
                char *comma2 = strchr(opbuf, ',');
                if (comma2) {
                    *comma2 = '\0';
                    char *pp2 = comma2 + 1;
                    while (*pp2 == ' ' || *pp2 == '\t') pp2++;
                    if (*pp2 == 'X') {
                        pp2++;
                        while (*pp2 == ' ' || *pp2 == '\t') pp2++;
                        if (*pp2 == '\0') {
                            xBit = 1;
                        } else {
                            printf("ASSEMBLY ERROR:\n%s\nLine %d: Invalid indexed operand %s\n",
                                   lineCopy, SourceLine, operand);
                            hasError = 1;
                            break;
                        }
                    } else {
                        printf("ASSEMBLY ERROR:\n%s\nLine %d: Invalid indexed operand %s\n",
                               lineCopy, SourceLine, operand);
                        hasError = 1;
                        break;
                    }
                }

                int addr2 = GetSymbolAddress(table, opbuf);
                if (addr2 < 0) {
                    printf("ASSEMBLY ERROR:\n%s\nLine %d: Undefined symbol %s\n",
                           lineCopy, SourceLine, opbuf);
                    hasError = 1;
                    break;
                }
                targetAddr = addr2;
                needsModification = 1;
            }

            int addrField = targetAddr & 0x7FFF;
            if (xBit) {
                addrField |= 0x8000;
            }

            int objVal = ((opVal & 0xFF) << 16) | (addrField & 0xFFFF);

            char objCode[7];
            sprintf(objCode, "%06X", objVal);
            int objBytes = 3;

            /* one T record per instruction */
            fprintf(obj, "T%06X%02X%s\n",
                    currAddr & 0xFFFFFF,
                    objBytes & 0xFF,
                    objCode);

            if (needsModification) {
                MODREC *m2 = (MODREC *)malloc(sizeof(MODREC));
                if (!m2) {
                    fprintf(stderr, "Out of memory for modification record\n");
                    hasError = 1;
                    break;
                }
                m2->addr = currAddr + 1;  
                m2->len  = 4;             
                m2->next = NULL;
                if (!modHead) modHead = m2;
                else modTail->next = m2;
                modTail = m2;
            }

            LocationCounter += 3;
        }
        else {
            printf("ASSEMBLY ERROR:\n%s\nLine %d: Invalid opcode or directive %s in Pass 2\n",
                   lineCopy, SourceLine, opcode);
            hasError = 1;
            break;
        }
    } 

    if (!hasError) {
        MODREC *m = modHead;
        while (m) {
            fprintf(obj, "M%06X%02X+%s\n",
                    m->addr & 0xFFFFFF,
                    m->len,
                    progNamePadded);
            m = m->next;
        }
        fprintf(obj, "E%06X\n", execStartAddr & 0xFFFFFF);
    }

    MODREC *mcur = modHead;
    while (mcur) {
        MODREC *next = mcur->next;
        free(mcur);
        mcur = next;
    }

    fclose(src);
    fclose(obj);

    if (hasError) {
        remove(tmpName);
        return -1;
    }

    if (rename(tmpName, objName) != 0) {
        printf("Error: could not rename %s to %s\n", tmpName, objName);
        remove(tmpName);
        return -1;
    }

    return 0;
}
