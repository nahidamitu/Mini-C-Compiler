// optimize.c - Constant folding and simple cleanup
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static int isnum(const char* s) {
    for (int i=0;s[i];++i) if (!isdigit((unsigned char)s[i])) return 0;
    return 1;
}

void optimize_tac() {
    FILE* fi = fopen("intermediate.txt","r");
    FILE* fo = fopen("optimized.txt","w");
    if (!fi || !fo) { if (fi) fclose(fi); if (fo) fclose(fo); return; }
    char line[256];
    while (fgets(line,sizeof(line),fi)) {
        // try to match: tN = A op B
        char lhs[32], a[64], b[64], op;
        if (sscanf(line,"%31s = %63s %c %63s", lhs, a, &op, b) == 4) {
            // strip possible trailing newline on b
            size_t L = strlen(b);
            if (L && (b[L-1]=='\n' || b[L-1]=='\r')) b[L-1]=0;
            if (isnum(a) && isnum(b)) {
                long av = strtol(a,NULL,10), bv = strtol(b,NULL,10), rv=0;
                switch(op){ case '+': rv=av+bv; break; case '-': rv=av-bv; break; case '*': rv=av*bv; break; case '/': rv=bv?av/bv:0; break;}
                fprintf(fo,"%s = %ld    // constant folded\n", lhs, rv);
                continue;
            }
        }
        fputs(line,fo);
    }
    fclose(fi); fclose(fo);
}
