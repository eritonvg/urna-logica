/* estado.c - P8/RQ09/RQ11, Fases 3/4.
   Cormen 22.1/20.1 grafo; chave e portas sao modelagem propria do EP.
   Pistas sao bits monotonicamente coletados; energia diminui a cada passo. */
#include "estado.h"

/* Checa faixas codificaveis e vertice existente; 1/0, O(1). */
int estado_valido(const Grafo *g, Estado e)
{
    return g != NULL && e.posicao >= 0 && e.posicao < g->n &&
        e.pistas <= 3U && e.energia >= 0 && e.energia <= 99;
}

/* Monta inicio, checando porta inicial; 1/0, O(1), saida intacta em erro. */
int estado_inicial(const Grafo *g, Estado *saida)
{
    Estado e;
    if (g == NULL || saida == NULL) return 0;
    e.posicao = g->inicio; e.pistas = 0; e.energia = g->energia_inicial;
    if (!estado_valido(g, e) || g->destino < 0 || g->destino >= g->n ||
        g->vertices[e.posicao].pista_exigida != 0U) return 0;
    e.pistas |= g->vertices[e.posicao].pista_que_da;
    *saida = e;
    return 1;
}

/* Codifica campos em bases fixas; -1 invalido, O(1). */
long chave_estado(Estado e)
{
    if (e.posicao < 0 || e.posicao >= 100 || e.energia < 0 ||
        e.energia > 99 || e.pistas > 3U) return -1;
    return ((long)e.pistas * 100L + e.energia) * 100L + e.posicao;
}

/* Escreve motivo limitado, aceita NULL/0. O(tamanho texto), sem retorno. */
static void motivo(char *buf, size_t cap, const char *texto)
{
    if (buf != NULL && cap > 0) snprintf(buf, cap, "%s", texto);
}

/* Regra compartilhada por interface e buscas; 1/0, O(grau(origem)). */
int movimento_valido(const Grafo *g, Estado e, int destino, char *buf, size_t cap)
{
    unsigned int falta;
    if (!estado_valido(g, e) || destino < 0 || destino >= g->n) {
        motivo(buf, cap, "Estado ou destino invalido."); return 0;
    }
    if (!grafo_adjacente(g, e.posicao, destino)) {
        motivo(buf, cap, "Destino nao e vizinho."); return 0;
    }
    falta = g->vertices[destino].pista_exigida & ~e.pistas;
    if (falta != 0U) {
        motivo(buf, cap, falta == 3U ? "Porta trancada: faltam SEQUENCIA e AUTENTICACAO." :
               (falta & SEQUENCIA ? "Porta trancada: falta SEQUENCIA." :
                                    "Porta trancada: falta AUTENTICACAO."));
        return 0;
    }
    if (e.energia == 0) { motivo(buf, cap, "Energia insuficiente."); return 0; }
    motivo(buf, cap, "Movimento valido.");
    return 1;
}

/* Revalida pela mesma regra, depois altera copia local; 1/0, O(grau). */
int aplicar_movimento(const Grafo *g, Estado e, int destino, Estado *saida,
                      char *buf, size_t cap)
{
    if (saida == NULL) { motivo(buf, cap, "Saida invalida."); return 0; }
    if (!movimento_valido(g, e, destino, buf, cap)) return 0;
    e.posicao = destino;
    e.energia--;
    e.pistas |= g->vertices[destino].pista_que_da;
    *saida = e;
    return 1;
}

/* Objetivo exige AUTENTICACAO mesmo se grafo nao tiver porta. 1/0, O(1). */
int eh_objetivo(const Grafo *g, Estado e)
{
    return estado_valido(g, e) && e.posicao == g->destino &&
           (e.pistas & AUTENTICACAO) != 0U;
}

/* Enumera adjacencias alfabeticas e aplica a unica regra. O(grau^2).
   Temporario fixo de 100 (nao VLA) preserva saida em capacidade invalida. */
int gerar_sucessores(const Grafo *g, Estado e, Estado *saida, int cap)
{
    Estado temp[NUM_MAX_VERTICES];
    const Vizinho *v;
    int n = 0, i;
    if (!estado_valido(g, e) || cap < 0) return -1;
    for (v = g->vertices[e.posicao].vizinhos; v != NULL; v = v->prox)
        if (aplicar_movimento(g, e, v->vertice, &temp[n], NULL, 0)) n++;
    if (n > cap || (n > 0 && saida == NULL)) return -1;
    for (i = 0; i < n; i++) saida[i] = temp[i];
    return n;
}
