/* lista.h - P5/RQ07, Fase 2: lista DUPLAMENTE ligada de int.
   Justificativa: remover do fim em O(1) facilita desfazer a custodia (RQ08).
   Cormen 10.2 LIST-SEARCH/LIST-INSERT/LIST-DELETE; sem sentinela.
   Posicoes comecam em zero; valores repetidos sao permitidos. */
#ifndef LISTA_H
#define LISTA_H
#include <stdio.h>
typedef struct Lista Lista;
typedef void (*VisitarInteiro)(int valor, void *contexto);
/* Cria vazia; retorna dono/NULL. O(1). */
Lista *lista_criar(void);
/* Libera todos os nos e descritor; NULL permitido. Sem retorno; O(n). */
void lista_destruir(Lista *l);
/* Insere valor no inicio; 1 sucesso/0 NULL ou memoria. O(1). */
int lista_inserir_inicio(Lista *l, int valor);
/* Insere valor no fim; 1 sucesso/0 NULL ou memoria. O(1). */
int lista_inserir_fim(Lista *l, int valor);
/* Insere antes de pos; 0<=pos<=n (n significa fim). Retorna 1/0. O(n). */
int lista_inserir_posicao(Lista *l, size_t pos, int valor);
/* Remove inicio para *valor; 1 sucesso/0 vazio ou NULL; nao altera em erro. O(1). */
int lista_remover_inicio(Lista *l, int *valor);
/* Remove fim para *valor; mesmos retornos de remover_inicio. O(1). */
int lista_remover_fim(Lista *l, int *valor);
/* Remove indice pos<n para *valor; retorna 1/0. O(n). */
int lista_remover_posicao(Lista *l, size_t pos, int *valor);
/* Remove primeira ocorrencia de valor; 1 removeu/0 ausente ou NULL. O(n). */
int lista_remover_valor(Lista *l, int valor);
/* Busca primeira ocorrencia; 1 escreve *pos, 0 ausente/NULL sem alterar. O(n). */
int lista_buscar(const Lista *l, int valor, size_t *pos);
/* Consulta primeiro sem remover; 1 sucesso/0 vazio ou NULL. O(1). */
int lista_primeiro(const Lista *l, int *valor);
/* Consulta ultimo sem remover; 1 sucesso/0 vazio ou NULL. O(1). */
int lista_ultimo(const Lista *l, int *valor);
/* Quantidade atual, ou 0 para NULL. O(1). */
size_t lista_tamanho(const Lista *l);
/* Visita em ordem do inicio ao fim, sem permitir mutacao da lista pelo callback.
   NULL nao faz nada; O(n * custo de visitar). Sem retorno. */
void lista_percorrer(const Lista *l, VisitarInteiro visitar, void *contexto);
/* Imprime valores na ordem e newline em saida; NULL nao imprime. O(n). */
void lista_imprimir(const Lista *l, FILE *saida);
#endif
