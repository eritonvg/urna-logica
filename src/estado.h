/* estado.h - P8/RQ09/RQ11, Fases 3/4. Cormen 22.1/20.1:
   espaco de estados sobre o grafo; regras do EP (nao sao do livro).
   Portas sao funcao das pistas, logo nao acrescentam informacao a chave.
   Faixas: posicao 0..99, pistas 0..3, energia 0..99. */
#ifndef ESTADO_H
#define ESTADO_H
#include "grafo.h"
typedef struct { int posicao; unsigned int pistas; int energia; } Estado;
/* Valida faixas e posicao existente em g; 1/0, O(1). */
int estado_valido(const Grafo *g, Estado e);
/* Cria estado inicial coletando pista de inicio; 1/0 em *saida, O(1).
   Recusa inicio trancado; nao altera saida em erro. */
int estado_inicial(const Grafo *g, Estado *saida);
/* Chave (pistas*100+energia)*100+posicao; -1 em faixa invalida.
   Base 100 generaliza a formula do design a 100 vertices sem colisao.
   Retorno long (maximo 39999), O(1). */
long chave_estado(Estado e);
/* UNICA regra de movimento para jogador/solver. 1/0 e motivo em buf/cap;
   NULL/0 permite ignorar motivo. Nao muda estado. O(grau(posicao)). */
int movimento_valido(const Grafo *g, Estado e, int destino, char *buf, size_t cap);
/* Valida, gasta uma energia e coleta pista em *saida; 1/0, saida intacta
   na falha. Mesma complexidade de movimento_valido. */
int aplicar_movimento(const Grafo *g, Estado e, int destino, Estado *saida,
                      char *buf, size_t cap);
/* Destino com AUTENTICACAO, estado valido: 1; senao 0. O(1). */
int eh_objetivo(const Grafo *g, Estado e);
/* Grava sucessores alfabeticos em saida de capacidade cap (ate100).
   Retorna quantidade ou -1 invalido/espaco insuficiente; O(grau^2),
   pois cada aplicar chama a regra publica. Nao grava se cap insuficiente. */
int gerar_sucessores(const Grafo *g, Estado e, Estado *saida, int cap);
#endif
