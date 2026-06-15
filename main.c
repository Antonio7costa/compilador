#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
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

typedef enum {
    ESTADO_INICIAL,
    ESTADO_LENDO_ID_OU_PALAVRA,
    ESTADO_LENDO_NUMERO,
    ESTADO_LENDO_LITERAL,
    ESTADO_LENDO_OPERADOR,
    ESTADO_LENDO_BARRA,
    ESTADO_LENDO_COMENTARIO_LINHA,
    ESTADO_LENDO_COMENTARIO_BLOCO,    
    ESTADO_FECHANDO_COMENTARIO_BLOCO, 
    ESTADO_CONCLUIDO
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
                    // Fim de arquivo
                    token.linha = *linha_atual;
                    token.coluna = *coluna_atual;
                    token.tipo = TOKEN_EOF;
                    strcpy(token.lexema, "EOF");
                    estado = ESTADO_CONCLUIDO;
                    break;
                }

                if (isspace(c)) {
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                    continue;
                }

                token.linha = *linha_atual;
                token.coluna = *coluna_atual;

                if (isalpha(c) || c == '_') {
                    estado = ESTADO_LENDO_ID_OU_PALAVRA;
                    token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } 
                else if (isdigit(c)) {
                    estado = ESTADO_LENDO_NUMERO;
                    token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } 
                else if (c == '"') {
                    estado = ESTADO_LENDO_LITERAL;
                    token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } 
                else if (c == '/') {
                    estado = ESTADO_LENDO_BARRA;
                    token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                }
                else if (c == '+' || c == '-' || c == '*' || c == '%' || 
                         c == '<' || c == '>' || c == '=' || c == '!' || 
                         c == '&' || c == '|') {
                    estado = ESTADO_LENDO_OPERADOR;
                    token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                }
                else if (eh_separador(c)) {
                    token.tipo = TOKEN_SEPARADOR;
                    token.lexema[i++] = c;
                    token.lexema[i] = '\0';
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                    estado = ESTADO_CONCLUIDO;
                } 
                else {
                    token.tipo = TOKEN_DESCONHECIDO;
                    token.lexema[i++] = c;
                    token.lexema[i] = '\0';
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                    estado = ESTADO_CONCLUIDO;
                }
                break;

            case ESTADO_LENDO_ID_OU_PALAVRA:
                if (isalnum(c) || c == '_') {
                    token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } else {
                    token.lexema[i] = '\0';
                    if (eh_palavra_reservada(token.lexema)) {
                        token.tipo = TOKEN_PALAVRA_RESERVADA;
                    } else {
                        token.tipo = TOKEN_IDENTIFICADOR;
                    }
                    estado = ESTADO_CONCLUIDO;
                }
                break;

            case ESTADO_LENDO_NUMERO:
                if (isdigit(c)) {
                    token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } else {
                    token.lexema[i] = '\0';
                    token.tipo = TOKEN_NUMERO;
                    estado = ESTADO_CONCLUIDO;
                }
                break;

            case ESTADO_LENDO_LITERAL:
                if (c != '"' && c != '\0') {
                    token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } else {
                    if (c == '"') {
                        token.lexema[i++] = c;
                        avancar_ponteiro(codigo, linha_atual, coluna_atual);
                    }
                    token.lexema[i] = '\0';
                    token.tipo = TOKEN_LITERAL;
                    estado = ESTADO_CONCLUIDO;
                }
                break;

            case ESTADO_LENDO_OPERADOR:
                if ( (token.lexema[0] == '+' && (c == '+' || c == '=')) ||
                     (token.lexema[0] == '-' && (c == '-' || c == '=')) ||
                     (token.lexema[0] == '&' && c == '&') ||
                     (token.lexema[0] == '|' && c == '|') ||
                     ((token.lexema[0] == '<' || token.lexema[0] == '>' || 
                       token.lexema[0] == '=' || token.lexema[0] == '!' || 
                       token.lexema[0] == '*' || token.lexema[0] == '%') && c == '=') ) {
                    
                    token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                }
                token.lexema[i] = '\0';
                token.tipo = TOKEN_OPERADOR;
                estado = ESTADO_CONCLUIDO;
                break;

            case ESTADO_LENDO_BARRA:
                if (c == '/') {
                    token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                    estado = ESTADO_LENDO_COMENTARIO_LINHA;
                } else if (c == '*') {
                    token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                    estado = ESTADO_LENDO_COMENTARIO_BLOCO;
                } else if (c == '=') {
                    token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                    token.tipo = TOKEN_OPERADOR;
                    estado = ESTADO_CONCLUIDO;
                } else {
                    token.tipo = TOKEN_OPERADOR;
                    estado = ESTADO_CONCLUIDO;
                }
                break;

            case ESTADO_LENDO_COMENTARIO_LINHA:
                if (c == '\n' || c == '\0') {
                    token.lexema[i] = '\0';
                    token.tipo = TOKEN_COMENTARIO;
                    estado = ESTADO_CONCLUIDO;
                } else {
                    if (i < 255) token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                }
                break;

            case ESTADO_LENDO_COMENTARIO_BLOCO:
                if (c == '\0') {
                    token.lexema[i] = '\0';
                    token.tipo = TOKEN_DESCONHECIDO; 
                    estado = ESTADO_CONCLUIDO;
                } else if (c == '*') {
                    if (i < 255) token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                    estado = ESTADO_FECHANDO_COMENTARIO_BLOCO;
                } else {
                    if (i < 255) token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                }
                break;

            case ESTADO_FECHANDO_COMENTARIO_BLOCO:
                if (c == '/') {
                    if (i < 255) token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                    token.lexema[i] = '\0';
                    token.tipo = TOKEN_COMENTARIO;
                    estado = ESTADO_CONCLUIDO;
                } else if (c == '*') {
                    if (i < 255) token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                } else if (c == '\0') {
                    token.lexema[i] = '\0';
                    token.tipo = TOKEN_DESCONHECIDO;
                    estado = ESTADO_CONCLUIDO;
                } else {
                    if (i < 255) token.lexema[i++] = c;
                    avancar_ponteiro(codigo, linha_atual, coluna_atual);
                    estado = ESTADO_LENDO_COMENTARIO_BLOCO;
                }
                break;
        }
    }

    return token;
}

void imprimir_token(Token t) {
    const char *nomes_tipos[] = {
        "PAL_RESERVADA", "IDENTIFICADOR", "LITERAL", 
        "OPERADOR", "SEPARADOR", "COMENTARIO", "NUMERO", 
        "DESCONHECIDO", "EOF"
    };
    
    printf("[L:%02d C:%02d] %-15s | %s\n", t.linha, t.coluna, nomes_tipos[t.tipo], t.lexema);
}



typedef struct {
    Token token_atual;
    const char *codigo;
    int linha;
    int coluna;
} Parser;

void parse_expressao(Parser *p);
void parse_declaracao(Parser *p);
void parse_print(Parser *p);
void parse_comando(Parser *p);
void parse_bloco(Parser *p);
void parse_if(Parser *p);
void parse_programa(Parser *p);


void consumir_token(Parser *p) {
    do {
        p->token_atual = obter_proximo_token(&(p->codigo), &(p->linha), &(p->coluna));
    } while (p->token_atual.tipo == TOKEN_COMENTARIO);
}

void erro_sintatico(Parser *p, const char *esperado) {
    printf("\n[ERRO SINTÁTICO] Linha %d, Coluna %d: Esperava '%s', mas encontrou '%s' <<<\n", 
           p->token_atual.linha, p->token_atual.coluna, esperado, p->token_atual.lexema);
}

void match_lexema(Parser *p, const char *esperado) {
    if (strcmp(p->token_atual.lexema, esperado) == 0) {
        consumir_token(p);
    } else {
        erro_sintatico(p, esperado);
    }
}

void match_tipo(Parser *p, TipoToken tipo_esperado, const char *nome_esperado) {
    if (p->token_atual.tipo == tipo_esperado) {
        consumir_token(p);
    } else {
        erro_sintatico(p, nome_esperado);
    }
}

void parse_expressao(Parser *p) {
    if (p->token_atual.tipo == TOKEN_NUMERO || 
        p->token_atual.tipo == TOKEN_IDENTIFICADOR || 
        p->token_atual.tipo == TOKEN_LITERAL) {
        consumir_token(p);
    } 
    else {
        erro_sintatico(p, "expressao (numero, variavel ou texto)");
    }

    if (p->token_atual.tipo == TOKEN_OPERADOR) {
        consumir_token(p);
        if (p->token_atual.tipo == TOKEN_NUMERO || 
            p->token_atual.tipo == TOKEN_IDENTIFICADOR || 
            p->token_atual.tipo == TOKEN_LITERAL) {
            consumir_token(p);
        } else {
            erro_sintatico(p, "segundo termo da expressao");
        }
    }
}

void parse_declaracao(Parser *p) {
    
    consumir_token(p);
    
    match_tipo(p, TOKEN_IDENTIFICADOR, "nome da variavel");
    
    if (p->token_atual.tipo == TOKEN_OPERADOR && strcmp(p->token_atual.lexema, "=") == 0) {
        consumir_token(p);
        parse_expressao(p);
    }
    
    match_lexema(p, ";");
}

void parse_print(Parser *p) {
    consumir_token(p);
    match_lexema(p, "(");
    parse_expressao(p);
    match_lexema(p, ")");
    match_lexema(p, ";");
}

void parse_bloco(Parser *p) {
    match_lexema(p, "{");

    while (strcmp(p->token_atual.lexema, "}") != 0 && p->token_atual.tipo != TOKEN_EOF) {
        parse_comando(p);
    }
    
    match_lexema(p, "}");
}

void parse_if(Parser *p) {
    consumir_token(p);
    
    match_lexema(p, "(");
    parse_expressao(p);
    match_lexema(p, ")");
    
    parse_bloco(p);
    
    if (p->token_atual.tipo == TOKEN_PALAVRA_RESERVADA && strcmp(p->token_atual.lexema, "else") == 0) {
        consumir_token(p);
        parse_bloco(p);
    }
}

void parse_comando(Parser *p) {
    if (p->token_atual.tipo == TOKEN_PALAVRA_RESERVADA) {
        if (strcmp(p->token_atual.lexema, "int") == 0 || strcmp(p->token_atual.lexema, "float") == 0) {
            parse_declaracao(p);
        } 
        else if (strcmp(p->token_atual.lexema, "print") == 0) {
            parse_print(p);
        }
        else if (strcmp(p->token_atual.lexema, "if") == 0) {
            parse_if(p);
        }
        else {
            erro_sintatico(p, "comando conhecido (int, float, print, if, else)");
        }
    } else {
        erro_sintatico(p, "declaracao ou comando");
    }
}

void parse_programa(Parser *p) {
    consumir_token(p);
    
    while (p->token_atual.tipo != TOKEN_EOF) {
        parse_comando(p);
    }
    
    printf("\nAnalise Sintática concluída!\n");
}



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

    parse_programa(&parser);

    free(codigo_fonte);

    return 0;
}