#ifndef SEMANTICO_H
#define SEMANTICO_H

#include "../sintatico/sintatico.h"

typedef struct Simbolo {
    char nome[256];
    int escopo;
    TipoDado tipo;
    struct Simbolo *proximo;
} Simbolo;

void analisador_semantico(NoAST *no);

#endif