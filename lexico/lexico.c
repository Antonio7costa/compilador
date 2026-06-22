#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "lexico.h"

typedef enum {
    ESTADO_INICIAL, ESTADO_LENDO_ID_OU_PALAVRA, ESTADO_LENDO_NUMERO,
    ESTADO_LENDO_LITERAL, ESTADO_LENDO_OPERADOR, ESTADO_LENDO_BARRA,
    ESTADO_LENDO_COMENTARIO_LINHA, ESTADO_LENDO_COMENTARIO_BLOCO,    
    ESTADO_FECHANDO_COMENTARIO_BLOCO, ESTADO_CONCLUIDO
} EstadoAutomato;

const char *palavras_reservadas[] = {
    "int", "float", "if", "else", "while", "return", "void", "for", "print", NULL
};

bool eh_palavra_reservada(const char *str) {
    for (int i = 0; palavras_reservadas[i] != NULL; i++) {
        if (strcmp(str, palavras_reservadas[i]) == 0) return true;
    }
    return false;
}

bool eh_separador(char c) {
    return c == '(' || c == ')' || c == '{' || c == '}' || 
           c == '[' || c == ']' || c == ';' || c == ',';
}

void avancar_ponteiro(const char **codigo, int *linha_atual, int *coluna_atual) {
    if (**codigo == '\n') {
        (*linha_atual)++;      
        (*coluna_atual) = 1;   
    } else {
        (*coluna_atual)++;     
    }
    (*codigo)++;             
}

Token obter_proximo_token(const char **codigo, int *linha_atual, int *coluna_atual) {
    Token token;
    token.lexema[0] = '\0';
    int i = 0;
    EstadoAutomato estado = ESTADO_INICIAL;

    while (estado != ESTADO_CONCLUIDO) {
        char c = **codigo;

        switch (estado) {
            case ESTADO_INICIAL:
                if (c == '\0') {
                    token.linha = *linha_atual; token.coluna = *coluna_atual;
                    token.tipo = TOKEN_EOF; strcpy(token.lexema, "EOF");
                    estado = ESTADO_CONCLUIDO; break;
                }
                if (isspace(c)) {
                    avancar_ponteiro(codigo, linha_atual, coluna_atual); continue;
                }
                token.linha = *linha_atual; token.coluna = *coluna_atual;

                if (isalpha(c) || c == '_') {
                    estado = ESTADO_LENDO_ID_OU_PALAVRA; token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } else if (isdigit(c)) {
                    estado = ESTADO_LENDO_NUMERO; token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } else if (c == '"') {
                    estado = ESTADO_LENDO_LITERAL; token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } else if (c == '/') {
                    estado = ESTADO_LENDO_BARRA; token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } else if (c == '+' || c == '-' || c == '*' || c == '%' || c == '<' || c == '>' || c == '=' || c == '!' || c == '&' || c == '|') {
                    estado = ESTADO_LENDO_OPERADOR; token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } else if (eh_separador(c)) {
                    token.tipo = TOKEN_SEPARADOR; token.lexema[i++] = c; token.lexema[i] = '\0';
                    avancar_ponteiro(codigo, linha_atual, coluna_atual); estado = ESTADO_CONCLUIDO;
                } else {
                    token.tipo = TOKEN_DESCONHECIDO; token.lexema[i++] = c; token.lexema[i] = '\0';
                    avancar_ponteiro(codigo, linha_atual, coluna_atual); estado = ESTADO_CONCLUIDO;
                }
                break;

            case ESTADO_LENDO_ID_OU_PALAVRA:
                if (isalnum(c) || c == '_') {
                    token.lexema[i++] = c; avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } else {
                    token.lexema[i] = '\0';
                    token.tipo = eh_palavra_reservada(token.lexema) ? TOKEN_PALAVRA_RESERVADA : TOKEN_IDENTIFICADOR;
                    estado = ESTADO_CONCLUIDO;
                }
                break;

            case ESTADO_LENDO_NUMERO:
                if (isdigit(c)) {
                    token.lexema[i++] = c; avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } else {
                    token.lexema[i] = '\0'; token.tipo = TOKEN_NUMERO; estado = ESTADO_CONCLUIDO;
                }
                break;

            case ESTADO_LENDO_LITERAL:
                if (c != '"' && c != '\0') {
                    token.lexema[i++] = c; avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } else {
                    if (c == '"') { token.lexema[i++] = c; avancar_ponteiro(codigo, linha_atual, coluna_atual); }
                    token.lexema[i] = '\0'; token.tipo = TOKEN_LITERAL; estado = ESTADO_CONCLUIDO;
                }
                break;

            case ESTADO_LENDO_OPERADOR:
                if ((token.lexema[0] == '+' && (c == '+' || c == '=')) || (token.lexema[0] == '-' && (c == '-' || c == '=')) ||
                    (token.lexema[0] == '&' && c == '&') || (token.lexema[0] == '|' && c == '|') ||
                    ((token.lexema[0] == '<' || token.lexema[0] == '>' || token.lexema[0] == '=' || token.lexema[0] == '!' || token.lexema[0] == '*' || token.lexema[0] == '%') && c == '=')) {
                    token.lexema[i++] = c; avancar_ponteiro(codigo, linha_atual, coluna_atual);
                }
                token.lexema[i] = '\0'; token.tipo = TOKEN_OPERADOR; estado = ESTADO_CONCLUIDO;
                break;

            case ESTADO_LENDO_BARRA:
                if (c == '/') {
                    token.lexema[i++] = c; avancar_ponteiro(codigo, linha_atual, coluna_atual); estado = ESTADO_LENDO_COMENTARIO_LINHA;
                } else if (c == '*') {
                    token.lexema[i++] = c; avancar_ponteiro(codigo, linha_atual, coluna_atual); estado = ESTADO_LENDO_COMENTARIO_BLOCO;
                } else if (c == '=') {
                    token.lexema[i++] = c; avancar_ponteiro(codigo, linha_atual, coluna_atual); token.tipo = TOKEN_OPERADOR; estado = ESTADO_CONCLUIDO;
                } else {
                    token.tipo = TOKEN_OPERADOR; estado = ESTADO_CONCLUIDO;
                }
                break;

            case ESTADO_LENDO_COMENTARIO_LINHA:
                if (c == '\n' || c == '\0') {
                    token.lexema[i] = '\0'; 
                    token.tipo = TOKEN_COMENTARIO; 
                    estado = ESTADO_CONCLUIDO;
                } else {
                    if (i < 255) {
                        token.lexema[i++] = c;
                    }
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                }
                break;

            case ESTADO_LENDO_COMENTARIO_BLOCO:
                if (c == '\0') {
                    token.lexema[i] = '\0'; 
                    token.tipo = TOKEN_DESCONHECIDO; 
                    estado = ESTADO_CONCLUIDO;
                } else if (c == '*') {
                    if (i < 255) {
                        token.lexema[i++] = c;
                    }
                    avancar_ponteiro(codigo, linha_atual, coluna_atual); 
                    estado = ESTADO_FECHANDO_COMENTARIO_BLOCO;
                } else {
                    if (i < 255) {
                        token.lexema[i++] = c;
                    }
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                }
                break;

            case ESTADO_FECHANDO_COMENTARIO_BLOCO:
                if (c == '/') {
                    if (i < 255) {
                        token.lexema[i++] = c;
                    }
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                    token.lexema[i] = '\0'; 
                    token.tipo = TOKEN_COMENTARIO; 
                    estado = ESTADO_CONCLUIDO;
                } else if (c == '*') {
                    if (i < 255) {
                        token.lexema[i++] = c;
                    }
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } else if (c == '\0') {
                    token.lexema[i] = '\0'; 
                    token.tipo = TOKEN_DESCONHECIDO; 
                    estado = ESTADO_CONCLUIDO;
                } else {
                    if (i < 255) {
                        token.lexema[i++] = c;
                    }
                    avancar_ponteiro(codigo, linha_atual, coluna_atual); 
                    estado = ESTADO_LENDO_COMENTARIO_BLOCO;
                }
                break;
                
            case ESTADO_CONCLUIDO:
                break;
        }
    }

    return token;
}