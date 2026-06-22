#include <stdio.h>
#include <stdlib.h>

#include "lexico/lexico.h"
#include "sintatico/sintatico.h"
#include "semantico/semantico.h"

int main() {
    FILE *arquivo = fopen("codigo_teste.txt", "r");
    if (arquivo == NULL) {
        printf("Erro: Arquivo nao encontrado!\n");
        return 1;
    }

    fseek(arquivo, 0, SEEK_END);
    long tamanho_arquivo = ftell(arquivo);
    rewind(arquivo);

    char *codigo_fonte = (char *)malloc(tamanho_arquivo + 1);
    if (codigo_fonte == NULL) {
        printf("Erro de memoria!\n");
        fclose(arquivo);
        return 1;
    }

    size_t bytes_lidos = fread(codigo_fonte, 1, tamanho_arquivo, arquivo);
    codigo_fonte[bytes_lidos] = '\0'; 
    fclose(arquivo); 

    Parser parser;
    parser.codigo = codigo_fonte;
    parser.linha = 1;
    parser.coluna = 1;

    NoAST *raiz_da_arvore = parse_programa(&parser);

    printf("--------------------------------------\n");
    printf("Iniciando Análise Semântica...\n");
    analisador_semantico(raiz_da_arvore);
    printf("--------------------------------------\n");
    
    printf("[SUCESSO] Compilacao finalizada!\n");

    free(codigo_fonte);
    return 0;
}