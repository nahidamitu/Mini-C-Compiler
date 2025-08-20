// lexer.c - Lexical Analysis
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

typedef enum { T_ID, T_NUM, T_OP, T_ASSIGN, T_LP, T_RP, T_SC, T_END } TokenType;

typedef struct {
    TokenType type;
    char lexeme[64];
    int position;
} Token;

typedef struct {
    char name[64];
    int id;
} Symbol;

static Symbol symbols[256];
static int symbol_count = 0;

static int find_symbol(const char* name) {
    for (int i = 0; i < symbol_count; ++i) if (strcmp(symbols[i].name, name) == 0) return symbols[i].id;
    return -1;
}

static int add_symbol(const char* name) {
    int id = find_symbol(name);
    if (id != -1) return id;
    strcpy(symbols[symbol_count].name, name);
    symbols[symbol_count].id = symbol_count + 1;
    symbol_count++;
    return symbol_count;
}

static void write_symbol_table() {
    FILE* f = fopen("syntax_semantic.txt","w");
    if (!f) return;
    fprintf(f, "# ID  Variable  Type\n");
    for (int i = 0; i < symbol_count; ++i) {
        fprintf(f, "id%d %s float\n", symbols[i].id, symbols[i].name);
    }
    fclose(f);
}

int lex(const char* src, Token* out) {
    int i = 0, pos = 0;
    while (src[i]) {
        if (isspace((unsigned char)src[i])) { i++; continue; }
        if (isalpha((unsigned char)src[i]) || src[i]=='_') {
            int j = 0; char buf[64]={0};
            while (isalnum((unsigned char)src[i]) || src[i]=='_') buf[j++] = src[i++];
            buf[j] = 0;
            add_symbol(buf);
            strcpy(out[pos].lexeme, buf);
            out[pos].type = T_ID;
            out[pos].position = pos;
            pos++;
            continue;
        }
        if (isdigit((unsigned char)src[i])) {
            int j = 0; char buf[64]={0};
            while (isdigit((unsigned char)src[i])) buf[j++] = src[i++];
            buf[j]=0;
            strcpy(out[pos].lexeme, buf);
            out[pos].type = T_NUM;
            out[pos].position = pos;
            pos++;
            continue;
        }
        char c = src[i++];
        switch(c) {
            case '+': case '-': case '*': case '/':
                out[pos].type = T_OP; out[pos].lexeme[0]=c; out[pos].lexeme[1]=0; out[pos].position=pos; pos++; break;
            case '=':
                out[pos].type = T_ASSIGN; out[pos].lexeme[0]=c; out[pos].lexeme[1]=0; out[pos].position=pos; pos++; break;
            case '(':
                out[pos].type = T_LP; out[pos].lexeme[0]=c; out[pos].lexeme[1]=0; out[pos].position=pos; pos++; break;
            case ')':
                out[pos].type = T_RP; out[pos].lexeme[0]=c; out[pos].lexeme[1]=0; out[pos].position=pos; pos++; break;
            case ';':
                out[pos].type = T_SC; out[pos].lexeme[0]=c; out[pos].lexeme[1]=0; out[pos].position=pos; pos++; break;
            default: break;
        }
    }
    out[pos].type = T_END; strcpy(out[pos].lexeme,""); out[pos].position = pos;
    // write tokens.txt
    FILE* t = fopen("tokens.txt","w");
    for (int k=0;k<pos;k++) {
        fprintf(t,"%d\t%s\t%d\n", out[k].type, out[k].lexeme, out[k].position);
    }
    fclose(t);
    write_symbol_table();
    return pos;
}

int map_identifier_to_id(const char* name) {
    int id = find_symbol(name);
    if (id == -1) id = add_symbol(name);
    return id;
}

void normalize_expression(const char* src) {
    // Writes a normalized expression with idN tokens
    FILE* f = fopen("normalized.txt","w");
    if (!f) return;
    int i=0;
    while (src[i]) {
        if (isspace((unsigned char)src[i])) { fputc(src[i++],f); continue; }
        if (isalpha((unsigned char)src[i])||src[i]=='_') {
            char buf[64]={0}; int j=0;
            while (isalnum((unsigned char)src[i])||src[i]=='_') buf[j++]=src[i++];
            buf[j]=0;
            int id = map_identifier_to_id(buf);
            fprintf(f,"id%d",id);
            continue;
        }
        int start=i;
        if (isdigit((unsigned char)src[i])) {
            while (isdigit((unsigned char)src[i])) i++;
            fwrite(src+start,1,i-start,f);
            continue;
        }
        fputc(src[i++],f);
    }
    fclose(f);
}
