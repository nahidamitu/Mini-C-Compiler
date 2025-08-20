// intermediate.c - Three Address Code generation
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { N_ASSIGN, N_BIN, N_ID, N_NUM } NodeType;
typedef struct Node {
    NodeType type;
    char op;
    char text[64];
    struct Node* left;
    struct Node* right;
} Node;

static int tempc = 0;
static FILE* out;

static char* gen(Node* n) {
    if (n->type == N_NUM || n->type == N_ID) {
        return strdup(n->text);
    }
    if (n->type == N_BIN) {
        char* a = gen(n->left);
        char* b = gen(n->right);
        char t[16]; sprintf(t,"t%d", ++tempc);
        fprintf(out,"%s = %s %c %s\n", t, a, n->op, b);
        free(a); free(b);
        return strdup(t);
    }
    if (n->type == N_ASSIGN) {
        char* r = gen(n->right);
        fprintf(out,"%s = %s\n", n->left->text, r);
        free(r);
        return NULL;
    }
    return NULL;
}

void write_tac(Node* root) {
    out = fopen("intermediate.txt","w");
    if (!out) return;
    tempc = 0;
    gen(root);
    fclose(out);
}
