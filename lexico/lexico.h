#ifndef LEXICO_H
#define LEXICO_H

#include <stdbool.h>

typedef enum {
    TOKEN_PALAVRA_RESERVADA,
    TOKEN_IDENTIFICADOR,
    TOKEN_LITERAL,
    TOKEN_OPERADOR,
    TOKEN_SEPARADOR,
    TOKEN_COMENTARIO,
    TOKEN_NUMERO,
    TOKEN_DESCONHECIDO,
    TOKEN_EOF
} TipoToken;

typedef struct {
    TipoToken tipo;
    char lexema[256];
    int linha;
    int coluna;
} Token;

Token obter_proximo_token(const char **codigo, int *linha_atual, int *coluna_atual);
void imprimir_token(Token t);

#endif