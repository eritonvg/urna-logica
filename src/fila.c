/* fila.c - P4/RQ06, Fase 2; Cormen 10.1 ENQUEUE/DEQUEUE.
   Invariante: frente em inicio, n<=cap; item logico i ocupa
   (inicio+i)%cap. n distingue vazia de cheia sem sacrificar uma vaga. */
#include <stdlib.h>
#include "fila.h"
struct Fila { int *itens; size_t inicio, n, cap, max; };

/* Cria vetor cap (0 vira 4), retorna dono/NULL. O(1), espaco O(cap). */
Fila *fila_criar(size_t cap)
{
    Fila *f;
    if (cap == 0) cap = 4;
    if (cap > (size_t)-1 / sizeof(int)) return NULL;
    f = malloc(sizeof *f);
    if (f == NULL) return NULL;
    f->itens = malloc(cap * sizeof *f->itens);
    if (f->itens == NULL) { free(f); return NULL; }
    f->inicio = f->n = f->max = 0;
    f->cap = cap;
    return f;
}

/* Libera vetor/descritor; NULL permitido. Sem retorno; O(1). */
void fila_destruir(Fila *f)
{
    if (f == NULL) return;
    free(f->itens);
    free(f);
}

/* Amplia fila cheia linearizando a ordem FIFO; 1 sucesso/0 erro.
   O(n) tempo/espaco. Descritor so muda depois de copiar todos os itens. */
static int crescer(Fila *f)
{
    size_t i, limite = (size_t)-1 / sizeof *f->itens, nova;
    int *v;
    if (f->cap == limite) return 0;
    nova = f->cap > limite / 2 ? limite : f->cap * 2;
    v = malloc(nova * sizeof *v);
    if (v == NULL) return 0;
    for (i = 0; i < f->n; i++)
        v[i] = f->itens[(f->inicio + i) % f->cap];
    free(f->itens);
    f->itens = v;
    f->inicio = 0;
    f->cap = nova;
    return 1;
}

/* Insere no fim, expandindo se preciso; 1/0. O(1) amortizado/O(n) pior. */
int fila_enqueue(Fila *f, int valor)
{
    if (f == NULL) return 0;
    if (f->n == f->cap && !crescer(f)) return 0;
    f->itens[(f->inicio + f->n) % f->cap] = valor;
    f->n++;
    if (f->n > f->max) f->max = f->n;
    return 1;
}

/* Retira primeiro para *valor; falha nao altera fila nem saida. O(1). */
int fila_dequeue(Fila *f, int *valor)
{
    if (f == NULL || f->n == 0 || valor == NULL) return 0;
    *valor = f->itens[f->inicio];
    f->inicio = (f->inicio + 1) % f->cap; /* Volta ao zero ao atingir o fim. */
    f->n--;
    if (f->n == 0) f->inicio = 0;
    return 1;
}

/* Consulta primeiro sem remover; 1 sucesso/0 vazio ou NULL. O(1). */
int fila_frente(const Fila *f, int *valor)
{
    if (f == NULL || f->n == 0 || valor == NULL) return 0;
    *valor = f->itens[f->inicio];
    return 1;
}

/* Retorna se vazia; NULL equivale a vazia. O(1). */
int fila_vazia(const Fila *f) { return f == NULL || f->n == 0; }
/* Retorna quantidade atual ou 0 para NULL. O(1). */
size_t fila_tamanho(const Fila *f) { return f == NULL ? 0 : f->n; }
/* Retorna pico historico ou 0 para NULL. O(1). */
size_t fila_tamanho_max(const Fila *f) { return f == NULL ? 0 : f->max; }

/* Consulta indice logico em *valor; 1 sucesso/0 invalido, O(1). */
int fila_consultar(const Fila *f, size_t indice, int *valor)
{
    if (f == NULL || valor == NULL || indice >= f->n) return 0;
    *valor = f->itens[(f->inicio + indice) % f->cap];
    return 1;
}
