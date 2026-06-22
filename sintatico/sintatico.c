#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sintatico.h"

NoAST* criar_no(TipoNoAST tipo, const char *valor, int linha) {
    NoAST *no = (NoAST *)malloc(sizeof(NoAST));
    no->tipo = tipo; 
    strcpy(no->valor, valor); 
    no->linha = linha;
    no->filho1 = NULL; 
    no->filho2 = NULL; 
    no->filho3 = NULL; 
    no->proximo = NULL;
    
    no->tipo_dado = TIPO_DESCONHECIDO;
    
    return no;
}

void consumir_token(Parser *p) {
    do { p->token_atual = obter_proximo_token(&(p->codigo), &(p->linha), &(p->coluna)); } 
    while (p->token_atual.tipo == TOKEN_COMENTARIO);
}

void erro_sintatico(Parser *p, const char *esperado) {
    printf("\n[ERRO SINTATICO] Linha %d: Esperava '%s', encontrou '%s'\n", p->token_atual.linha, esperado, p->token_atual.lexema);
}

void match_lexema(Parser *p, const char *esperado) {
    if (strcmp(p->token_atual.lexema, esperado) == 0) consumir_token(p);
    else erro_sintatico(p, esperado);
}

void match_tipo(Parser *p, TipoToken tipo_esperado, const char *nome_esperado) {
    if (p->token_atual.tipo == tipo_esperado) consumir_token(p);
    else erro_sintatico(p, nome_esperado);
}

NoAST* parse_expressao(Parser *p);
NoAST* parse_declaracao(Parser *p);
NoAST* parse_print(Parser *p);
NoAST* parse_comando(Parser *p);
NoAST* parse_bloco(Parser *p);
NoAST* parse_if(Parser *p);

NoAST* parse_expressao(Parser *p) {
    NoAST *termo1 = NULL;
    if (p->token_atual.tipo == TOKEN_NUMERO) { termo1 = criar_no(AST_NUMERO, p->token_atual.lexema, p->token_atual.linha); consumir_token(p); } 
    else if (p->token_atual.tipo == TOKEN_IDENTIFICADOR) { termo1 = criar_no(AST_VARIAVEL, p->token_atual.lexema, p->token_atual.linha); consumir_token(p); }
    else if (p->token_atual.tipo == TOKEN_LITERAL) { termo1 = criar_no(AST_TEXTO, p->token_atual.lexema, p->token_atual.linha); consumir_token(p); } 
    else erro_sintatico(p, "expressao");

    if (p->token_atual.tipo == TOKEN_OPERADOR) {
        NoAST *no_op = criar_no(AST_EXPRESSAO, p->token_atual.lexema, p->token_atual.linha);
        consumir_token(p); no_op->filho1 = termo1;
        
        if (p->token_atual.tipo == TOKEN_NUMERO) { no_op->filho2 = criar_no(AST_NUMERO, p->token_atual.lexema, p->token_atual.linha); consumir_token(p); } 
        else if (p->token_atual.tipo == TOKEN_IDENTIFICADOR) { no_op->filho2 = criar_no(AST_VARIAVEL, p->token_atual.lexema, p->token_atual.linha); consumir_token(p); } 
        else if (p->token_atual.tipo == TOKEN_LITERAL) { no_op->filho2 = criar_no(AST_TEXTO, p->token_atual.lexema, p->token_atual.linha); consumir_token(p); } 
        else erro_sintatico(p, "segundo termo");
        return no_op;
    }
    return termo1; 
}

NoAST* parse_declaracao(Parser *p) {
    NoAST *no = criar_no(AST_DECLARACAO, p->token_atual.lexema, p->token_atual.linha);
    consumir_token(p);
    
    no->filho1 = criar_no(AST_VARIAVEL, p->token_atual.lexema, p->token_atual.linha);
    match_tipo(p, TOKEN_IDENTIFICADOR, "nome da variavel");
    
    if (p->token_atual.tipo == TOKEN_OPERADOR && strcmp(p->token_atual.lexema, "=") == 0) {
        consumir_token(p); 
        no->filho2 = parse_expressao(p);
    }
    
    match_lexema(p, ";"); 
    return no;
}

NoAST* parse_print(Parser *p) {
    NoAST *no = criar_no(AST_PRINT, "print", p->token_atual.linha);
    consumir_token(p); match_lexema(p, "("); no->filho1 = parse_expressao(p); match_lexema(p, ")"); match_lexema(p, ";");
    return no;
}

NoAST* parse_bloco(Parser *p) {
    NoAST *no_bloco = criar_no(AST_BLOCO, "bloco", p->token_atual.linha);
    match_lexema(p, "{");
    NoAST *atual = NULL;

    while (strcmp(p->token_atual.lexema, "}") != 0 && p->token_atual.tipo != TOKEN_EOF) {
        NoAST *comando = parse_comando(p);
        if (no_bloco->filho1 == NULL) { no_bloco->filho1 = comando; atual = comando; } 
        else { atual->proximo = comando; atual = comando; }
    }
    match_lexema(p, "}"); return no_bloco;
}

NoAST* parse_if(Parser *p) {
    NoAST *no = criar_no(AST_IF, "if", p->token_atual.linha);
    consumir_token(p); match_lexema(p, "("); no->filho1 = parse_expressao(p); match_lexema(p, ")");
    no->filho2 = parse_bloco(p);
    
    if (p->token_atual.tipo == TOKEN_PALAVRA_RESERVADA && strcmp(p->token_atual.lexema, "else") == 0) {
        consumir_token(p); no->filho3 = parse_bloco(p);
    }
    return no;
}

NoAST* parse_comando(Parser *p) {
    if (p->token_atual.tipo == TOKEN_PALAVRA_RESERVADA) {
        if (strcmp(p->token_atual.lexema, "int") == 0 || strcmp(p->token_atual.lexema, "float") == 0) return parse_declaracao(p);
        else if (strcmp(p->token_atual.lexema, "print") == 0) return parse_print(p);
        else if (strcmp(p->token_atual.lexema, "if") == 0) return parse_if(p);
        else erro_sintatico(p, "comando conhecido (int, float, print, if)");
    } else erro_sintatico(p, "declaracao ou comando");
    return NULL;
}

NoAST* parse_programa(Parser *p) {
    NoAST *raiz = criar_no(AST_PROGRAMA, "programa", p->token_atual.linha);
    consumir_token(p);
    NoAST *atual = NULL;

    while (p->token_atual.tipo != TOKEN_EOF) {
        NoAST *comando = parse_comando(p);
        if (raiz->filho1 == NULL) { raiz->filho1 = comando; atual = comando; } 
        else { atual->proximo = comando; atual = comando; }
    }
    printf("Análise Sintática concluída!\n\n");
    return raiz;
}