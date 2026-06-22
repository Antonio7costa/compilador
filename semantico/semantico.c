#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "semantico.h"

Simbolo *tabela_simbolos = NULL; 
int escopo_atual = 0;            

void entrar_escopo() {
    escopo_atual++;
}

void sair_escopo() {
    while (tabela_simbolos != NULL && tabela_simbolos->escopo == escopo_atual) {
        Simbolo *remover = tabela_simbolos;
        tabela_simbolos = tabela_simbolos->proximo;
        free(remover);
    }   
    escopo_atual--;
}

Simbolo* buscar_simbolo(const char *nome, int linha) {
    Simbolo *atual = tabela_simbolos;
    
    while (atual != NULL) {
        if (strcmp(atual->nome, nome) == 0) {
            return atual;
        }
        atual = atual->proximo;
    }
    
    printf("\n>>> [ERRO SEMANTICO] Linha %d: Variavel '%s' não declarada! <<<\n", linha, nome);
    exit(1);
}

void inserir_simbolo(const char *nome, TipoDado tipo, int linha) {
    Simbolo *atual = tabela_simbolos;
    while (atual != NULL && atual->escopo == escopo_atual) {
        if (strcmp(atual->nome, nome) == 0) {
            printf("\n>>> [ERRO SEMANTICO] Linha %d: Variavel '%s' ja declarada neste escopo! <<<\n", linha, nome);
            exit(1);
        }
        atual = atual->proximo;
    }

    Simbolo *novo = (Simbolo *)malloc(sizeof(Simbolo));
    strcpy(novo->nome, nome);
    novo->escopo = escopo_atual;
    novo->tipo = tipo;
    novo->proximo = tabela_simbolos;
    tabela_simbolos = novo; 
}

TipoDado obter_tipo_do_no(NoAST *no) {
    if (no == NULL) return TIPO_DESCONHECIDO;

    if (no->tipo == AST_NUMERO) {
        if (strchr(no->valor, '.') != NULL) return TIPO_FLOAT;
        return TIPO_INT;
    }
    
    if (no->tipo == AST_TEXTO) return TIPO_STRING;
    
    if (no->tipo == AST_VARIAVEL) {
        Simbolo *sim = buscar_simbolo(no->valor, no->linha);
        return sim->tipo;
    }
    
    if (no->tipo == AST_EXPRESSAO) {
        return no->tipo_dado;
    }
    
    return TIPO_DESCONHECIDO;
}



void analisador_semantico(NoAST *no) {
    if (no == NULL) return;

    switch(no->tipo) {
        case AST_DECLARACAO: { 
            TipoDado tipo_decl = TIPO_DESCONHECIDO;
            if (strcmp(no->valor, "int") == 0) tipo_decl = TIPO_INT;
            else if (strcmp(no->valor, "float") == 0) tipo_decl = TIPO_FLOAT;
            
            inserir_simbolo(no->filho1->valor, tipo_decl, no->linha);
            
            if (no->filho2 != NULL) {
                analisador_semantico(no->filho2);
                TipoDado tipo_valor = obter_tipo_do_no(no->filho2);
                
                if (tipo_decl == TIPO_INT && tipo_valor == TIPO_FLOAT) {
                    printf("[AVISO SEMANTICO] Linha %d: Atribuindo 'float' a uma variavel 'int'.\n", no->linha);
                } else if (tipo_decl == TIPO_INT && tipo_valor == TIPO_STRING) {
                    printf("\n>>> [ERRO SEMANTICO] Linha %d: Não é possivel guardar um texto em variavel 'int'! <<<\n", no->linha);
                    exit(1);
                }
            }
            break;
        }

        case AST_ATRIBUICAO: {
            Simbolo *var = buscar_simbolo(no->filho1->valor, no->linha);
            analisador_semantico(no->filho2);
            
            TipoDado tipo_da_conta = obter_tipo_do_no(no->filho2);
            
            if (var->tipo == TIPO_INT && tipo_da_conta == TIPO_FLOAT) {
                printf("[AVISO SEMANTICO] Linha %d: Atribuindo 'float' a variavel 'int' (%s).\n", no->linha, var->nome);
            }
            break;
        }

        case AST_VARIAVEL:
            buscar_simbolo(no->valor, no->linha);
            break;

        case AST_EXPRESSAO: {
            analisador_semantico(no->filho1);
            analisador_semantico(no->filho2);
            
            TipoDado tipo_esq = obter_tipo_do_no(no->filho1);
            TipoDado tipo_dir = obter_tipo_do_no(no->filho2);

            if (tipo_esq == TIPO_STRING || tipo_dir == TIPO_STRING) {
                printf("\n>>> [ERRO SEMANTICO] Linha %d: Nao eh possivel fazer operacao matematica com textos! <<<\n", no->linha);
                exit(1);
            }
            
            if (tipo_esq == TIPO_FLOAT || tipo_dir == TIPO_FLOAT) {
                no->tipo_dado = TIPO_FLOAT; 
            } else {
                no->tipo_dado = TIPO_INT; 
            }
            break;
        }

        case AST_BLOCO:
            entrar_escopo();
            analisador_semantico(no->filho1); 
            sair_escopo();
            break;

        case AST_IF:
            analisador_semantico(no->filho1); 
            analisador_semantico(no->filho2); 
            if (no->filho3) analisador_semantico(no->filho3); 
            break;

        case AST_PRINT:
            analisador_semantico(no->filho1);
            break;

        case AST_NUMERO:
        case AST_TEXTO:
        case AST_PROGRAMA:
            if (no->filho1) analisador_semantico(no->filho1);
            break;
    }

    analisador_semantico(no->proximo); 
}
