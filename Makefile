# Nome do nosso compilador e das flags (avisos e debug)
CC = gcc
CFLAGS = -Wall -g

# Nome do arquivo executável final
TARGET = meu_compilador

# Lista de todos os arquivos .c do nosso projeto
SRCS = main.c lexico/lexico.c sintatico/sintatico.c semantico/semantico.c

# Regra principal (o que acontece quando digitamos só 'make')
all: $(TARGET)

# Como o computador deve construir o executável
$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

# Regra para limpar os arquivos gerados (útil para enviar pro GitHub)
clean:
	rm -f $(TARGET)