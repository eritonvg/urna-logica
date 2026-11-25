/* pilha.c - P3/RQ05, Fase 2; Cormen 10.1 PUSH/POP/STACK-EMPTY.
   Invariante: itens[0..n-1] validos; n<=cap; max>=n.
   Falha de alocacao nunca perde os dados existentes. */
#include <stdlib.h>
#include "pilha.h"
struct Pilha { int *itens; size_t n, cap, max; };

/* Aloca vetor de cap inteiros (0 vira 4). Retorna pilha/NULL; O(1), O(cap). */
Pilha *pilha_criar(size_t cap)
{
    Pilha *p;
    if (cap == 0) cap = 4;
    if (cap > (size_t)-1 / sizeof(int)) return NULL;
    p = malloc(sizeof *p);
    if (p == NULL) return NULL;
    p->itens = malloc(cap * sizeof *p->itens);
    if (p->itens == NULL) { free(p); return NULL; }
    p->n = p->max = 0;
    p->cap = cap;
    return p;
}

/* Libera vetor e descritor; NULL permitido. Sem retorno; O(1). */
void pilha_destruir(Pilha *p)
{
    if (p == NULL) return;
    free(p->itens);
    free(p);
}

/* Empilha valor; retorna 1 ou 0 sem modificar em falha.
   O(1) amortizado/O(n) pior; duplicacao geometrica de capacidade. */
int pilha_push(Pilha *p, int valor)
{
    if (p == NULL) return 0;
    if (p->n == p->cap) {
        size_t limite = (size_t)-1 / sizeof *p->itens;
        size_t nova;
        int *v;
        if (p->cap == limite) return 0;
        nova = p->cap > limite / 2 ? limite : p->cap * 2;
        v = realloc(p->itens, nova * sizeof *v);
        if (v == NULL) return 0;
        p->itens = v;
        p->cap = nova;
    }
    p->itens[p->n++] = valor;
    if (p->n > p->max) p->max = p->n;
    return 1;
}

/* Remove ultimo para *valor; 0 em underflow/NULL, 1 sucesso. O(1). */
int pilha_pop(Pilha *p, int *valor)
{
    if (p == NULL || p->n == 0 || valor == NULL) return 0;
    *valor = p->itens[--p->n];
    return 1;
}

/* Consulta sem alterar p; 1 sucesso/0 vazio ou NULL. O(1). */
int pilha_topo(const Pilha *p, int *valor)
{
    if (p == NULL || p->n == 0 || valor == NULL) return 0;
    *valor = p->itens[p->n - 1];
    return 1;
}

/* Retorna predicado de vazio; NULL equivale a vazio. O(1). */
int pilha_vazia(const Pilha *p) { return p == NULL || p->n == 0; }
/* Retorna ocupacao atual, ou 0 para NULL. O(1). */
size_t pilha_tamanho(const Pilha *p) { return p == NULL ? 0 : p->n; }
/* Retorna pico historico, ou 0 para NULL. O(1). */
size_t pilha_tamanho_max(const Pilha *p) { return p == NULL ? 0 : p->max; }

/* Consulta indice a partir da base; 1 sucesso/0 invalido, O(1). */
int pilha_consultar(const Pilha *p, size_t indice, int *valor)
{
    if (p == NULL || valor == NULL || indice >= p->n) return 0;
    *valor = p->itens[indice];
    return 1;
}
