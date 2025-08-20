// parser.c - Recursive Descent Parser building a basic AST and writing a tree listing
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef enum { T_ID=0, T_NUM=1, T_OP=2, T_ASSIGN=3, T_LP=4, T_RP=5, T_SC=6, T_END=7 } TokenType;

typedef struct {
    TokenType type;
    char lexeme[64];
    int position;
} Token;

typedef enum { N_ASSIGN, N_BIN, N_ID, N_NUM } NodeType;

typedef struct Node {
    NodeType type;
    char op;
    char text[64];
    struct Node* left;
    struct Node* right;
} Node;

static Token* toks;
static int tokpos;

static Token* peek() { return &toks[tokpos]; }
static Token* consume() { return &toks[tokpos++]; }
static void expect(TokenType t) { if (peek()->type != t) { fprintf(stderr,"Syntax error near token %s\n", peek()->lexeme); exit(1);} }

// forward decls
static Node* parse_expr();

static Node* make_node(NodeType t, const char* text, char op, Node* l, Node* r) {
    Node* n = (Node*)calloc(1,sizeof(Node));
    n->type = t; n->op = op;
    if (text) strncpy(n->text,text,63);
    n->left = l; n->right = r;
    return n;
}

static Node* parse_factor() {
    if (peek()->type == T_NUM) {
        Token* t = consume();
        return make_node(N_NUM, t->lexeme, 0, NULL, NULL);
    }
    if (peek()->type == T_ID) {
        Token* t = consume();
        return make_node(N_ID, t->lexeme, 0, NULL, NULL);
    }
    if (peek()->type == T_LP) {
        consume();
        Node* e = parse_expr();
        expect(T_RP); consume();
        return e;
    }
    fprintf(stderr,"Unexpected token %s\n", peek()->lexeme);
    exit(1);
}

static Node* parse_term() {
    Node* n = parse_factor();
    while (peek()->type == T_OP && (peek()->lexeme[0]=='*' || peek()->lexeme[0]=='/')) {
        char op = consume()->lexeme[0];
        Node* r = parse_factor();
        n = make_node(N_BIN, NULL, op, n, r);
    }
    return n;
}

static Node* parse_expr() {
    Node* n = parse_term();
    while (peek()->type == T_OP && (peek()->lexeme[0]=='+' || peek()->lexeme[0]=='-')) {
        char op = consume()->lexeme[0];
        Node* r = parse_term();
        n = make_node(N_BIN, NULL, op, n, r);
    }
    return n;
}

static Node* parse_statement() {
    // ID = expr [;]
    Token* id = peek(); expect(T_ID); consume();
    expect(T_ASSIGN); consume();
    Node* e = parse_expr();
    if (peek()->type == T_SC) consume();
    Node* a = make_node(N_ASSIGN, id->lexeme, '=', make_node(N_ID,id->lexeme,0,NULL,NULL), e);
    return a;
}

Node* parse_program(Token* tokens) {
    toks = tokens; tokpos = 0;
    Node* first = parse_statement();
    return first;
}

static void print_tree(Node* n, FILE* f, int depth) {
    if (!n) return;
    for (int i=0;i<depth;i++) fprintf(f,"  ");
    switch(n->type) {
        case N_ASSIGN: fprintf(f,"=\n"); break;
        case N_BIN: fprintf(f,"%c\n", n->op); break;
        case N_ID: fprintf(f,"%s\n", n->text); break;
        case N_NUM: fprintf(f,"%s\n", n->text); break;
    }
    print_tree(n->left,f,depth+1);
    print_tree(n->right,f,depth+1);
}

void write_parse_tree(Node* root) {
    FILE* f = fopen("parse_tree.txt","w");
    if (!f) return;
    print_tree(root,f,0);
    fclose(f);
}
