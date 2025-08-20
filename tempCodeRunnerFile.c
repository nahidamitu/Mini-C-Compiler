// main.c - Driver that runs all phases
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// from lexer.c
typedef struct { int type; char lexeme[64]; int position; } Token;
int lex(const char* src, Token* out);
void normalize_expression(const char* src);

// from parser.c
typedef struct Node Node;
Node* parse_program(Token* tokens);
void write_parse_tree(Node* root);

// from semantic.c
void sem_add(const char* var);
void sem_write_table(void);

// from intermediate.c
void write_tac(Node* root);

// from optimize.c
void optimize_tac(void);

// from codegen.c
void write_asm(void);

// from input.c
const char* get_input_source(void);

int main() {
    const char* src = get_input_source();
    Token tokens[1024];
    int n = lex(src, tokens);
    normalize_expression(src);
    // build parse tree
    Node* root = parse_program(tokens);
    write_parse_tree(root);
    // naive semantic: add IDs from tokens
    for (int i=0;i<n;i++) if (tokens[i].type==0) sem_add(tokens[i].lexeme);
    sem_write_table();
    // IR + opt + codegen
    write_tac(root);
    optimize_tac();
    write_asm();
    printf("Compilation complete. See tokens.txt, syntax_semantic.txt, parse_tree.txt, intermediate.txt, optimized.txt, codegen.asm\n");
    return 0;
}
