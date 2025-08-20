// generate_html.c - bundles results into output.html (simple static report)
#include <stdio.h>
#include <stdlib.h>

static void emit_section(FILE* fo, const char* title, const char* path) {
    FILE* fi = fopen(path, "r");
    fprintf(fo,"<section><h2>%s</h2><pre>", title);
    if (!fi) { fprintf(fo,"(missing %s)", path); }
    else {
        int c; while ((c=fgetc(fi))!=EOF) fputc(c, fo);
        fclose(fi);
    }
    fprintf(fo,"</pre></section>\n");
}

int main() {
    FILE* fo = fopen("output.html","w");
    if (!fo) return 1;
    fprintf(fo,"<!doctype html><meta charset='utf-8'><title>PhaseFlow Report</title><style>body{font-family:Segoe UI;max-width:900px;margin:40px auto;background:#f6f8ff} h1{color:#334} section{background:#fff;padding:16px;margin:16px 0;border-radius:10px;box-shadow:0 4px 18px rgba(0,0,0,.05)} pre{background:#0d1117;color:#e6edf3;padding:12px;border-radius:8px;overflow:auto}</style><h1>PhaseFlow Compiler Report</h1>");
    emit_section(fo,"Tokens","tokens.txt");
    emit_section(fo,"Symbol/Semantic Table","syntax_semantic.txt");
    emit_section(fo,"Parse Tree","parse_tree.txt");
    emit_section(fo,"Intermediate Code (TAC)","intermediate.txt");
    emit_section(fo,"Optimized TAC","optimized.txt");
    emit_section(fo,"Generated Assembly","codegen.asm");
    fclose(fo);
    return 0;
}
