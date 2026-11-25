/* lista.c - P5/RQ07, Fase 2. Cormen 10.2 LIST-SEARCH/INSERT/DELETE.
   Lista dupla permite remover fim em O(1) no futuro desfazer (RQ08).
   Invariantes: inicio->ant e fim->prox NULL; elos reciprocos;
   lista vazia tem inicio=fim=NULL e n=0. */
#include <stdlib.h>
#include "lista.h"
typedef struct No { int valor; struct No *ant, *prox; } No;
struct Lista { No *inicio, *fim; size_t n; };

/* Cria descritor vazio; retorna lista/NULL, O(1). */
Lista *lista_criar(void)
{
    Lista *l = malloc(sizeof *l);
    if (l != NULL) { l->inicio = l->fim = NULL; l->n = 0; }
    return l;
}

/* Libera cada no antes do descritor; NULL permitido. O(n), sem retorno. */
void lista_destruir(Lista *l)
{
    No *atual, *proximo;
    if (l == NULL) return;
    atual = l->inicio;
    while (atual != NULL) {
        proximo = atual->prox; /* Guarda elo antes de liberar a memoria. */
        free(atual);
        atual = proximo;
    }
    free(l);
}

/* Obtem no de indice valido pos; l e pos sao internos e validos. O(n).
   Escolhe a ponta mais proxima; retorno e ponteiro emprestado. */
static No *no_posicao(const Lista *l, size_t pos)
{
    No *no;
    size_t i;
    if (pos < l->n / 2) {
        no = l->inicio;
        for (i = 0; i < pos; i++) no = no->prox;
    } else {
        no = l->fim;
        for (i = l->n - 1; i > pos; i--) no = no->ant;
    }
    return no;
}

/* Insere antes de pos (n significa fim); 1/0, erro deixa lista intacta.
   O(n) no meio, O(1) nas pontas; um no de memoria adicional. */
int lista_inserir_posicao(Lista *l, size_t pos, int valor)
{
    No *direita, *esquerda, *novo;
    if (l == NULL || pos > l->n || l->n == (size_t)-1) return 0;
    direita = pos == l->n ? NULL : no_posicao(l, pos);
    esquerda = direita == NULL ? l->fim : direita->ant;
    novo = malloc(sizeof *novo);
    if (novo == NULL) return 0;
    novo->valor = valor;
    novo->ant = esquerda;
    novo->prox = direita;
    if (esquerda != NULL) esquerda->prox = novo; else l->inicio = novo;
    if (direita != NULL) direita->ant = novo; else l->fim = novo;
    l->n++;
    return 1;
}

/* Insere no inicio; 1 sucesso/0 falha. O(1). */
int lista_inserir_inicio(Lista *l, int valor)
{
    return lista_inserir_posicao(l, 0, valor);
}

/* Insere no fim; 1 sucesso/0 falha. O(1), nao percorre a lista. */
int lista_inserir_fim(Lista *l, int valor)
{
    return l == NULL ? 0 : lista_inserir_posicao(l, l->n, valor);
}

/* Desliga no existente de l, grava valor e libera; 1 sucesso. O(1).
   Parametros sao internos ja validados; recompomos ambos os sentidos. */
static int retirar(Lista *l, No *no, int *valor)
{
    *valor = no->valor;
    if (no->ant != NULL) no->ant->prox = no->prox; else l->inicio = no->prox;
    if (no->prox != NULL) no->prox->ant = no->ant; else l->fim = no->ant;
    free(no);
    l->n--;
    return 1;
}

/* Remove pos para *valor; 0 invalido sem alterar, 1 sucesso. O(n). */
int lista_remover_posicao(Lista *l, size_t pos, int *valor)
{
    if (l == NULL || valor == NULL || pos >= l->n) return 0;
    return retirar(l, no_posicao(l, pos), valor);
}

/* Remove primeira ficha para *valor; 1/0, O(1). */
int lista_remover_inicio(Lista *l, int *valor)
{
    if (l == NULL || valor == NULL || l->n == 0) return 0;
    return retirar(l, l->inicio, valor);
}

/* Remove ultima ficha para *valor; 1/0, O(1). */
int lista_remover_fim(Lista *l, int *valor)
{
    if (l == NULL || valor == NULL || l->n == 0) return 0;
    return retirar(l, l->fim, valor);
}

/* Remove primeira ocorrencia de valor; 1 removeu/0 ausente. O(n). */
int lista_remover_valor(Lista *l, int valor)
{
    No *no;
    int removido;
    if (l == NULL) return 0;
    for (no = l->inicio; no != NULL; no = no->prox)
        if (no->valor == valor) return retirar(l, no, &removido);
    return 0;
}

/* Busca primeira ocorrencia e grava indice; 1 sucesso/0 ausente. O(n). */
int lista_buscar(const Lista *l, int valor, size_t *pos)
{
    No *no;
    size_t i = 0;
    if (l == NULL || pos == NULL) return 0;
    for (no = l->inicio; no != NULL; no = no->prox, i++)
        if (no->valor == valor) { *pos = i; return 1; }
    return 0;
}

/* Consulta inicio sem remover; retorna 1/0. O(1). */
int lista_primeiro(const Lista *l, int *valor)
{
    if (l == NULL || l->n == 0 || valor == NULL) return 0;
    *valor = l->inicio->valor;
    return 1;
}

/* Consulta fim sem remover; retorna 1/0. O(1). */
int lista_ultimo(const Lista *l, int *valor)
{
    if (l == NULL || l->n == 0 || valor == NULL) return 0;
    *valor = l->fim->valor;
    return 1;
}

/* Retorna ocupacao atual, NULL equivale a zero. O(1). */
size_t lista_tamanho(const Lista *l) { return l == NULL ? 0 : l->n; }

/* Chama visitar(valor,contexto) para cada no; nao modifica l.
   NULL e no-op; O(n*custo do callback), sem retorno. */
void lista_percorrer(const Lista *l, VisitarInteiro visitar, void *contexto)
{
    No *no;
    if (l == NULL || visitar == NULL) return;
    for (no = l->inicio; no != NULL; no = no->prox) visitar(no->valor, contexto);
}

/* Imprime a ordem em saida; NULL nao imprime. Sem retorno; O(n). */
void lista_imprimir(const Lista *l, FILE *saida)
{
    No *no;
    if (l == NULL || saida == NULL) return;
    for (no = l->inicio; no != NULL; no = no->prox)
        fprintf(saida, "%d%s", no->valor, no->prox == NULL ? "" : " -> ");
    fprintf(saida, "\n");
}
