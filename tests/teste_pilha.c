/* teste_pilha.c - P3/RQ05, Fase 2. Secao 15 do EP.
   Cormen 10.1 PUSH/POP/STACK-EMPTY: verifica invariante LIFO. */
#include "pilha.h"
#include "apoio.h"

/* Testa vazia, unitario, crescimento e erros; 0/1. O(n), n=1000. */
int main(void)
{
    Pilha *p = pilha_criar(1);
    int v = -99, i, correto = 1;
    verificar(p != NULL, "cria pilha");
    if (p == NULL) return concluir("pilha");
    verificar(pilha_vazia(p) && pilha_tamanho(p) == 0 &&
              pilha_tamanho_max(p) == 0, "vazia e metricas iniciais");
    verificar(!pilha_pop(p, &v) && v == -99 && !pilha_topo(p, &v),
              "pop/topo em vazia sem alterar saida");
    verificar(!pilha_consultar(p, 0, &v) && v == -99 &&
              !pilha_consultar(NULL, 0, &v), "consulta indexada em vazia/NULL");
    verificar(pilha_push(p, 42) && pilha_topo(p, &v) && v == 42 &&
              pilha_tamanho(p) == 1, "um elemento e topo nao destrutivo");
    verificar(pilha_consultar(p, 0, &v) && v == 42 &&
              !pilha_consultar(p, 1, &v) && !pilha_consultar(p, 0, NULL),
              "consulta indexada preserva topo e valida limites");
    verificar(!pilha_pop(p, NULL) && pilha_tamanho(p) == 1, "saida NULL nao remove");
    verificar(pilha_pop(p, &v) && v == 42 && pilha_vazia(p), "pop unitario");
    for (i = 0; i < 1000; i++) if (!pilha_push(p, i)) correto = 0;
    verificar(correto && pilha_tamanho(p) == 1000, "push com multiplos crescimentos");
    for (i = 999; i >= 0; i--) if (!pilha_pop(p, &v) || v != i) correto = 0;
    verificar(correto && pilha_vazia(p), "1000 pops em ordem LIFO");
    verificar(pilha_tamanho_max(p) == 1000 && !pilha_pop(p, &v),
              "pico preservado e underflow recusado");
    verificar(!pilha_push(NULL, 1) && !pilha_topo(NULL, &v) &&
              pilha_vazia(NULL), "NULL tratado");
    verificar(pilha_criar((size_t)-1) == NULL, "capacidade impossivel recusada");
    pilha_destruir(p); pilha_destruir(NULL);
    p = pilha_criar(0);
    verificar(p != NULL && pilha_push(p, -7), "capacidade padrao e valor negativo");
    pilha_destruir(p);
    return concluir("pilha");
}
