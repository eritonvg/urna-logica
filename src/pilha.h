/* pilha.h - P3/RQ05, Fase 2 e futura DFS (RQ10).
   Cormen 10.1 STACK-EMPTY/PUSH/POP. Vetor dinamico proprio de int. */
#ifndef PILHA_H
#define PILHA_H
#include <stdio.h>
typedef struct Pilha Pilha;
/* Cria vazia; cap=0 usa 4; retorna dono ou NULL. O(1), espaco O(cap). */
Pilha *pilha_criar(size_t cap);
/* Libera p; aceita NULL; sem retorno. O(1). */
void pilha_destruir(Pilha *p);
/* Empilha valor; 1 sucesso/0 memoria ou NULL. O(1) amortizado, O(n) pior. */
int pilha_push(Pilha *p, int valor);
/* Retira topo para *valor; NULL/vazia/saida NULL: 0, sem alterar.
   Sucesso 1. O(1). */
int pilha_pop(Pilha *p, int *valor);
/* Consulta topo sem remover; retorno 1/0 como pop. O(1). */
int pilha_topo(const Pilha *p, int *valor);
/* Retorna 1 se vazia ou NULL; senao 0. O(1). */
int pilha_vazia(const Pilha *p);
/* Numero atual de itens; NULL retorna 0. O(1). */
size_t pilha_tamanho(const Pilha *p);
/* Maior ocupacao desde criar; nao diminui com pop. NULL=0. O(1). */
size_t pilha_tamanho_max(const Pilha *p);
/* Consulta indice (0=base), sem remover; 1/0, O(1).
   Permite mostrar/copiar a pilha preservando o topo. */
int pilha_consultar(const Pilha *p, size_t indice, int *valor);
#endif
