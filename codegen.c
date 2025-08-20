// codegen.c - simple assembly code generation from optimized TAC
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void write_asm(void) {
    FILE* fi = fopen("optimized.txt", "r");
    FILE* fo = fopen("codegen.asm", "w");
    if (!fi || !fo) { if (fi) fclose(fi); if (fo) fclose(fo); return; }

    char line[256];
    while (fgets(line, sizeof(line), fi)) {
        // skip empty lines
        if (strlen(line) < 2) continue;

        char lhs[32], rhs[128];
        if (sscanf(line, "%31s = %127[^\n]", lhs, rhs) == 2) {
            // check if rhs is a binary operation
            char a[64], b[64], op;
            if (sscanf(rhs, "%63s %c %63s", a, &op, b) == 3) {
                // generate simple assembly
                fprintf(fo, "LOAD R1, %s\n", a);
                switch(op) {
                    case '+': fprintf(fo, "ADD R1, %s\n", b); break;
                    case '-': fprintf(fo, "SUB R1, %s\n", b); break;
                    case '*': fprintf(fo, "MUL R1, %s\n", b); break;
                    case '/': fprintf(fo, "DIV R1, %s\n", b); break;
                }
                fprintf(fo, "STORE %s, R1\n\n", lhs);
            } else {
                // simple assignment
                fprintf(fo, "MOV %s, %s\n\n", lhs, rhs);
            }
        }
    }

    fclose(fi);
    fclose(fo);
}
