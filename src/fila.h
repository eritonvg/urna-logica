/* fila.h - P4/RQ06, Fase 2 e futura BFS RQ10.
   Cormen 10.1 ENQUEUE/DEQUEUE: fila circular dinamica propria de int. */
#ifndef FILA_H
#define FILA_H
#include <stdio.h>
typedef struct Fila Fila;
/* Cria vazia, cap=0 usa 4; retorna dono/NULL. O(1), espaco O(cap). */
Fila *fila_criar(size_t cap);
/* Libera f; aceita NULL. Sem retorno; O(1). */
void fila_destruir(Fila *f);
/* Poe valor no fim; 1 sucesso/0 erro sem alterar. O(1) amortizado/O(n) pior. */
int fila_enqueue(Fila *f, int valor);
/* Retira frente para *valor; 1 sucesso, 0 vazia/NULL (nao altera). O(1). */
int fila_dequeue(Fila *f, int *valor);
/* Consulta frente sem retirar; mesmos retornos de dequeue. O(1). */
int fila_frente(const Fila *f, int *valor);
/* Predicado de vazio; NULL retorna 1. O(1). */
int fila_vazia(const Fila *f);
/* Ocupacao atual; NULL retorna 0. O(1). */
size_t fila_tamanho(const Fila *f);
/* Maior ocupacao historica desde criar; NULL retorna 0. O(1). */
size_t fila_tamanho_max(const Fila *f);
/* Consulta indice logico (0=frente), sem remover; 1/0, O(1).
   Util para visualizar e copiar uma fila sem mudar a ordem. */
int fila_consultar(const Fila *f, size_t indice, int *valor);
#endif
