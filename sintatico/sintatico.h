#ifndef SINTATICO_H
#define SINTATICO_H

#include "../lexico/lexico.h"

// 1. O enum de tipos veio para cá, para o nó poder conhecê-lo
typedef enum {
    TIPO_INT,
    TIPO_FLOAT,
    TIPO_STRING,
    TIPO_VOID,
    TIPO_DESCONHECIDO
} TipoDado;

typedef enum {
    AST_PROGRAMA, AST_DECLARACAO, AST_ATRIBUICAO, AST_PRINT,
    AST_IF, AST_EXPRESSAO, AST_BLOCO, AST_VARIAVEL, AST_NUMERO, AST_TEXTO
} TipoNoAST;

typedef struct NoAST {
    TipoNoAST tipo;
    char valor[256];
    struct NoAST *filho1;
    struct NoAST *filho2;
    struct NoAST *filho3;
    struct NoAST *proximo;
    int linha;
    TipoDado tipo_dado; // <--- O NOVO CAMPO PARA O SEMÂNTICO ANOTAR!
} NoAST;

typedef struct {
    Token token_atual;
    const char *codigo;
    int linha;
    int coluna;
} Parser;

NoAST* parse_programa(Parser *p);

#endif