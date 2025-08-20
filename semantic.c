// semantic.c - Simple symbol mapping and warnings
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef struct {
    char idname[64];
    char vartype[16];
} SymRow;

static SymRow rows[256];
static int rc = 0;

void sem_add(const char* var) {
    for (int i=0;i<rc;i++) if (strcmp(rows[i].idname,var)==0) return;
    strcpy(rows[rc].idname,var);
    strcpy(rows[rc].vartype,"float");
    rc++;
}

void sem_write_table() {
    FILE* f = fopen("syntax_semantic.txt","a");
    if (!f) return;
    fprintf(f,"\n# Variable Mapping (from parser)\n");
    for(int i=0;i<rc;i++) fprintf(f,"%d\t%s\t%s\n", i+1, rows[i].idname, rows[i].vartype);
    fclose(f);
}
