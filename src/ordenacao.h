/* ordenacao.h - P2/RQ04, Fase 1; reutilizavel no relatorio RQ13/Fase 5.
   Cormen Problema 2-2 BUBBLESORT, 2.3 MERGE/MERGE-SORT,
   7.1 PARTITION/QUICKSORT. Sem qsort nem estrutura pronta. */
#ifndef ORDENACAO_H
#define ORDENACAO_H
#include <stdio.h>
#include "registro.h"
typedef struct Metricas {
    long comparacoes, movimentos;
    double tempo_ms;
} Metricas;
/* cmp recebe dois elementos e contexto; devolve sinal negativo/zero/positivo.
   Pode comparar Registro, int ou futura struct Resultado. Deve ser consistente
   e nao modificar elementos. Cada elemento deve ser copiavel por memcpy. */
typedef int (*Comparador)(const void *, const void *, void *);

/* Compara registros pelo criterio 1..4 em *contexto; NULL usa 4. O(1).
   Contexto nao NULL deve apontar para int valido de 1 a 4. */
int comparar_registros(const void *a, const void *b, void *contexto);
/* Bubble generico; v contem n elementos de bytes bytes.
   Todos os sorts: 0<=n<=MAX_REGISTROS, bytes>0, cmp e m obrigatorios;
   v pode ser NULL so se n=0. Retornam 1 sucesso, 0 invalido/memoria.
   Metricas zeradas por chamada; falha de clock retorna tempo_ms=-1.
   Comparacoes contam chamadas de cmp; movimentos contam copias de elementos
   inteiros, troca=3 e copia do pivo=1. Copia inicial/verificacao excluidas.
   Bubble: O(n^2) tempo, O(bytes) auxiliar, estavel. */
int bubble_sort(void *v, int n, size_t bytes, Comparador cmp, void *ctx, Metricas *m);
/* Mesmos parametros/retorno; O(n log n) tempo, O(n*bytes+log n) memoria.
   Aloca auxiliar uma vez antes de alterar v; estavel. */
int merge_sort(void *v, int n, size_t bytes, Comparador cmp, void *ctx, Metricas *m);
/* Mesmos parametros/retorno; Lomuto ultimo pivo. O(n log n) medio,
   O(n^2) pior; pilha O(log n) em todos os casos, auxiliar O(bytes).
   Nao estavel. Recursa apenas no menor lado para limitar a pilha O(log n);
   o outro lado e uma cauda iterativa, sem mudar PARTITION nem as metricas. */
int quick_sort(void *v, int n, size_t bytes, Comparador cmp, void *ctx, Metricas *m);
/* Ordena Registro com algoritmo 1=Bubble/2=Merge/3=Quick e criterio 1..4.
   Retorna 1/0; mesmos custos dos algoritmos acima. */
int ordenar_registros(Registro *v, int n, int algoritmo, int criterio, Metricas *m);
/* Retorna indice esquerdo do primeiro par invertido; -1 ordenado (inclui
   n=0/1), -2 parametros invalidos. O(n), espaco O(1). */
int esta_ordenado(const Registro *v, int n, int criterio);
/* Confere tamanhos, IDs unicos e todos os campos preservados, em qualquer
   ordem. 1 confere; 0 sumiu/duplicou/alterou/invalido. Ate 9999: O(n^2)/O(1);
   acima: indice por ID, O(n+MAX_REGISTROS) tempo e O(MAX_REGISTROS) espaco. */
int conferir_integridade(const Registro *antes, int n, const Registro *depois, int qtd);
#endif
