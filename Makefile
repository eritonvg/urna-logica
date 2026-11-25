# Urna Logica: jogo integrado, testes e demonstracao reproduzivel.
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pedantic -g
CPPFLAGS = -Isrc -Itests
LDFLAGS =
BIN = build
NOMES = aleatorio registro ordenacao pilha fila lista triagem grafo estado avl busca usuario relatorio jogo integracao
EXECUTAVEIS = $(addprefix $(BIN)/teste_,$(NOMES))

all: urna

testes: $(EXECUTAVEIS)

$(EXECUTAVEIS): src/tela.h

$(BIN)/teste_usuario: tests/teste_usuario.c tests/apoio.h src/usuario.c src/usuario.h src/aleatorio.c src/aleatorio.h | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_usuario.c src/usuario.c src/aleatorio.c $(LDFLAGS)

FONTES = $(filter-out src/main.c,$(wildcard src/*.c))
HEADERS = $(wildcard src/*.h)
urna: src/main.c $(FONTES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ src/main.c $(FONTES) $(LDFLAGS)

$(BIN)/teste_relatorio: tests/teste_relatorio.c tests/apoio.h $(FONTES) $(HEADERS) | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_relatorio.c $(FONTES) $(LDFLAGS)

$(BIN)/teste_integracao: tests/teste_integracao.c tests/apoio.h $(FONTES) $(HEADERS) | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_integracao.c $(FONTES) $(LDFLAGS)

$(BIN)/teste_jogo: tests/teste_jogo.c tests/apoio.h $(FONTES) $(HEADERS) | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_jogo.c $(FONTES) $(LDFLAGS)

$(BIN):
	mkdir -p $(BIN)

$(BIN)/teste_aleatorio: tests/teste_aleatorio.c tests/apoio.h src/aleatorio.c src/aleatorio.h | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_aleatorio.c src/aleatorio.c $(LDFLAGS)

$(BIN)/teste_registro: tests/teste_registro.c tests/apoio.h src/registro.c src/registro.h src/aleatorio.c src/aleatorio.h | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_registro.c src/registro.c src/aleatorio.c $(LDFLAGS)

$(BIN)/teste_ordenacao: tests/teste_ordenacao.c tests/apoio.h src/ordenacao.c src/ordenacao.h src/registro.c src/registro.h src/aleatorio.c src/aleatorio.h | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_ordenacao.c src/ordenacao.c src/registro.c src/aleatorio.c $(LDFLAGS)

$(BIN)/teste_pilha: tests/teste_pilha.c tests/apoio.h src/pilha.c src/pilha.h | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_pilha.c src/pilha.c $(LDFLAGS)

$(BIN)/teste_fila: tests/teste_fila.c tests/apoio.h src/fila.c src/fila.h | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_fila.c src/fila.c $(LDFLAGS)

$(BIN)/teste_lista: tests/teste_lista.c tests/apoio.h src/lista.c src/lista.h | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_lista.c src/lista.c $(LDFLAGS)

$(BIN)/teste_triagem: tests/teste_triagem.c tests/apoio.h src/triagem.c src/triagem.h src/fila.c src/fila.h src/pilha.c src/pilha.h src/lista.c src/lista.h | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_triagem.c src/triagem.c src/fila.c src/pilha.c src/lista.c $(LDFLAGS)

$(BIN)/teste_grafo: tests/teste_grafo.c tests/apoio.h src/grafo.c src/grafo.h src/aleatorio.c src/aleatorio.h | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_grafo.c src/grafo.c src/aleatorio.c $(LDFLAGS)

$(BIN)/teste_estado: tests/teste_estado.c tests/apoio.h src/estado.c src/estado.h src/grafo.c src/grafo.h src/aleatorio.c src/aleatorio.h | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_estado.c src/estado.c src/grafo.c src/aleatorio.c $(LDFLAGS)

BUSCA_FONTES = src/busca.c src/estado.c src/grafo.c src/aleatorio.c src/avl.c src/fila.c src/pilha.c
BUSCA_HEADERS = src/busca.h src/estado.h src/grafo.h src/aleatorio.h src/avl.h src/fila.h src/pilha.h
$(BIN)/teste_busca: tests/teste_busca.c tests/apoio.h $(BUSCA_FONTES) $(BUSCA_HEADERS) | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_busca.c $(BUSCA_FONTES) $(LDFLAGS)

$(BIN)/teste_avl: tests/teste_avl.c tests/apoio.h src/avl.c src/avl.h | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_avl.c src/avl.c $(LDFLAGS)

test: testes
	./$(BIN)/teste_aleatorio
	./$(BIN)/teste_registro
	./$(BIN)/teste_ordenacao
	./$(BIN)/teste_pilha
	./$(BIN)/teste_fila
	./$(BIN)/teste_lista
	./$(BIN)/teste_triagem
	./$(BIN)/teste_grafo
	./$(BIN)/teste_estado
	./$(BIN)/teste_avl
	./$(BIN)/teste_busca
	./$(BIN)/teste_usuario
	./$(BIN)/teste_relatorio
	./$(BIN)/teste_jogo
	./$(BIN)/teste_integracao

demo: urna
	rm -f dados/usuarios_demo_temporario.txt
	./urna --usuarios dados/usuarios_demo_temporario.txt < dados/demo_completa.txt; codigo=$$?; rm -f dados/usuarios_demo_temporario.txt; exit $$codigo

# Artefatos separados: flags diferentes nunca reutilizam o binario normal.
sanitize:
	$(MAKE) BIN=build_san CFLAGS="$(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer" LDFLAGS="$(LDFLAGS) -fsanitize=address,undefined -no-pie" test

clean:
	rm -rf build build_san urna urna.exe

.PHONY: all testes test sanitize demo clean
