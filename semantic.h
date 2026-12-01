#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

typedef struct {
    int line;
    int col;
    char msg[256];
} SemanticError;

typedef struct {
    SemanticError *items;
    int count;
    int cap;
} SemanticErrors;

typedef struct {
    char *name;
    char *category;
    char *type;
    int scope;
    int line;
    int col;
    int param_count;
    char **params;
} SemanticSymbol;

typedef struct {
    SemanticSymbol *items;
    int count;
    int cap;
} SemanticSymbols;

void semantic_check(AST *root, SemanticErrors *errors, SemanticSymbols *symbols);
void semantic_print_symbols(const SemanticSymbols *symbols);
void semantic_symbols_free(SemanticSymbols *symbols);
void semantic_errors_free(SemanticErrors *errors);

#endif
