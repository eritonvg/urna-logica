/* Propriedades reproduziveis; oraculos nao usam os validadores testados. */
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ordenacao.h"
#include "pilha.h"
#include "fila.h"
#include "lista.h"
#include "avl.h"
#include "busca.h"
#include "triagem.h"

static unsigned long verificacoes;
static uint32_t rng = UINT32_C(0xc0ffee);
#define EXIGIR(x) do { verificacoes++; if (!(x)) { \
    fprintf(stderr, "FALHA %s:%d: %s (rng=%lu)\n", __FILE__, __LINE__, #x, (unsigned long)rng); exit(1); } } while (0)

/* PRNG de teste independente do LCG do jogo. */
static unsigned sorteio(unsigned n)
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return n == 0 ? 0 : (unsigned)(rng % n);
}

/* Oraculo lexicografico independente, incluindo somente o criterio pedido. */
static int comparar(const Registro *a, const Registro *b, int c)
{
    if (a->zona != b->zona) return a->zona < b->zona ? -1 : 1;
    if (c == 1) return 0;
    if (a->secao != b->secao) return a->secao < b->secao ? -1 : 1;
    if (c == 2) return 0;
    if (a->timestamp != b->timestamp) return a->timestamp < b->timestamp ? -1 : 1;
    return c == 3 ? 0 : strcmp(a->id, b->id);
}

typedef struct { int criterio; long chamadas; } Contagem;
/* Instrumenta as chamadas reais; nao deriva o contador da metrica produzida. */
static int contar(const void *a, const void *b, void *ctx)
{
    Contagem *c = ctx;
    c->chamadas++;
    return comparar_registros(a, b, &c->criterio);
}

/* Confere ordenacao e multiconjunto por ID, campo a campo, sem padding. */
static void conferir(const Registro *a, const Registro *b, int n, int c)
{
    unsigned char *vistos = calloc((size_t)n + 1, 1);
    int i;
    EXIGIR(vistos != NULL);
    for (i = 0; i < n; i++) {
        int id = atoi(b[i].id + 3) - 1;
        const Registro *r;
        EXIGIR(id >= 0 && id < n && !vistos[id]);
        vistos[id] = 1; r = &a[id];
        EXIGIR(strcmp(r->id, b[i].id) == 0 && r->zona == b[i].zona &&
               r->secao == b[i].secao && r->timestamp == b[i].timestamp &&
               r->opcao == b[i].opcao && r->status == b[i].status);
        if (i) EXIGIR(comparar(&b[i-1], &b[i], c) <= 0);
    }
    free(vistos);
}

/* Milhares de vetores: empates, monotonia, bordas e 10000 registros. */
static void ordenacoes(void)
{
    int caso, a, c, vetores = 0;
    for (caso = 0; caso < 2404; caso++) {
        int n = caso < 4 ? caso : (caso == 2403 ? 10000 : (int)sorteio(49));
        Registro *origem = calloc((size_t)n + 1, sizeof *origem);
        Registro *v = calloc((size_t)n + 1, sizeof *v);
        int i;
        EXIGIR(origem && v);
        for (i = 0; i < n; i++) {
            snprintf(origem[i].id, sizeof origem[i].id, "VR-%04d", i + 1);
            origem[i].zona = caso % 4 == 0 ? 1 : (caso % 4 == 1 ? i + 1 :
                              (caso % 4 == 2 ? n - i : (int)sorteio(5) + 1));
            origem[i].secao = (int)sorteio(3) + 1;
            origem[i].timestamp = (int)sorteio(4);
            origem[i].opcao = i; origem[i].status = (Status)(i % 3);
        }
        for (a = 1; a <= 3; a++) for (c = 1; c <= 4; c++) {
            Metricas m;
            Contagem contagem = {c, 0};
            int (*algoritmo)(void *, int, size_t, Comparador, void *, Metricas *) =
                a == 1 ? bubble_sort : a == 2 ? merge_sort : quick_sort;
            memcpy(v, origem, (size_t)n * sizeof *v);
            EXIGIR(algoritmo(v, n, sizeof *v, contar, &contagem, &m));
            EXIGIR(m.comparacoes == contagem.chamadas);
            conferir(origem, v, n, c);
            EXIGIR(m.comparacoes >= 0 && m.movimentos >= 0 &&
                   (m.tempo_ms >= 0 || m.tempo_ms == -1));
            if (a == 1) EXIGIR(m.comparacoes == (long)n * (n - 1) / 2 && m.movimentos % 3 == 0);
            if (n < 2) EXIGIR(m.comparacoes == 0 && m.movimentos == 0);
            vetores++;
        }
        free(origem); free(v);
    }
    printf("ROBUSTEZ ordenacao: %d vetores, 4 criterios, 3 algoritmos, n=0..10000.\n", vetores);
}

/* Conta as 24 permutacoes de quatro itens; limiar folgado para 23 graus. */
static void embaralhamento(void)
{
    int frequencia[24] = {0}, t, i, j;
    double qui = 0;
    Lote *l = lote_criar(4);
    EXIGIR(l != NULL && lote_gerar(l, 4, 42) == 4);
    for (t = 0; t < 48000; t++) {
        int posto = 0, vistos[4] = {0};
        for (i = 0; i < 4; i++) snprintf(l->itens[i].id, TAM_ID, "VR-%04d", i + 1);
        lote_embaralhar(l, (unsigned long)sorteio(UINT_MAX));
        for (i = 0; i < 4; i++) {
            int v = atoi(l->itens[i].id + 3) - 1, menores = 0;
            EXIGIR(v >= 0 && v < 4 && !vistos[v]);
            for (j = 0; j < v; j++) if (!vistos[j]) menores++;
            posto = posto * (4 - i) + menores; vistos[v] = 1;
        }
        frequencia[posto]++;
    }
    for (i = 0; i < 24; i++) { double d = frequencia[i] - 2000.0; qui += d*d/2000.0; }
    printf("ROBUSTEZ Fisher-Yates: 48000 permutacoes, qui-quadrado=%.3f (limite 70, gl=23).\n", qui);
    lote_destruir(l);
    EXIGIR(qui < 70);
}

typedef struct { int *v; size_t n; } Coleta;
/* Captura todos os nos para comparar a lista com um vetor simples. */
static void coletar(int v, void *ctx)
{
    Coleta *c = ctx; c->v[c->n++] = v;
}

/* Modelos vetoriais independentes exercitam crescimento, wraparound e vazio. */
static void estruturas(void)
{
    int pmodelo[20000], fmodelo[20000], lmodelo[20000], obtidos[20000];
    size_t pn = 0, fn = 0, ln = 0, pico_p = 0, pico_f = 0, i;
    int t, valor;
    Pilha *p = pilha_criar(1); Fila *f = fila_criar(1); Lista *l = lista_criar();
    EXIGIR(p && f && l);
    EXIGIR(pilha_criar((size_t)-1) == NULL && fila_criar((size_t)-1) == NULL);
    EXIGIR(!pilha_pop(p, &valor) && !fila_dequeue(f, &valor) && !lista_remover_fim(l, &valor));
    for (t = 0; t < 20000; t++) {
        int v = (int)sorteio(1000), op = (int)sorteio(7);
        size_t pos = ln ? sorteio((unsigned)ln) : 0;
        if (t % 2) v = -v;
        if (sorteio(3)) { EXIGIR(pilha_push(p, v)); pmodelo[pn++] = v; }
        else { EXIGIR(pilha_pop(p, &valor) == (pn != 0)); if (pn) EXIGIR(valor == pmodelo[--pn]); }
        if (sorteio(3)) { EXIGIR(fila_enqueue(f, v)); fmodelo[fn++] = v; }
        else { EXIGIR(fila_dequeue(f, &valor) == (fn != 0)); if (fn) { EXIGIR(valor == fmodelo[0]); fn--; memmove(fmodelo, fmodelo+1, fn*sizeof(int)); } }
        if (op <= 2) {
            if (op == 0) pos = 0;
            if (op == 1) pos = ln;
            EXIGIR(op == 0 ? lista_inserir_inicio(l, v) : op == 1 ?
                   lista_inserir_fim(l, v) : lista_inserir_posicao(l, pos, v));
            memmove(lmodelo+pos+1, lmodelo+pos, (ln-pos)*sizeof(int)); lmodelo[pos] = v; ln++;
        } else if (op <= 5) {
            if (op == 3) pos = 0;
            if (op == 4 && ln) pos = ln-1;
            EXIGIR((op == 3 ? lista_remover_inicio(l, &valor) : op == 4 ?
                    lista_remover_fim(l, &valor) : lista_remover_posicao(l, pos, &valor)) == (ln != 0));
            if (ln) { EXIGIR(valor == lmodelo[pos]); ln--; memmove(lmodelo+pos, lmodelo+pos+1, (ln-pos)*sizeof(int)); }
        } else {
            size_t achado = 0;
            for (i = 0; i < ln && lmodelo[i] != v; i++) { }
            EXIGIR(lista_buscar(l, v, &achado) == (i < ln));
            if (i < ln) EXIGIR(achado == i);
            EXIGIR(!lista_inserir_posicao(l, ln+1, v) && !lista_remover_posicao(l, ln, &valor));
        }
        if (pn > pico_p) pico_p = pn;
        if (fn > pico_f) pico_f = fn;
        EXIGIR(pilha_tamanho(p) == pn && fila_tamanho(f) == fn && lista_tamanho(l) == ln);
        EXIGIR(pilha_tamanho_max(p) == pico_p && fila_tamanho_max(f) == pico_f);
        EXIGIR(pilha_topo(p, &valor) == (pn != 0)); if (pn) EXIGIR(valor == pmodelo[pn-1]);
        EXIGIR(fila_frente(f, &valor) == (fn != 0)); if (fn) EXIGIR(valor == fmodelo[0]);
        if (t % 31 == 0) {
            Coleta c = {obtidos, 0}; lista_percorrer(l, coletar, &c);
            EXIGIR(c.n == ln && memcmp(obtidos, lmodelo, ln*sizeof(int)) == 0);
            for (i = 0; i < pn; i++) { EXIGIR(pilha_consultar(p, i, &valor)); EXIGIR(valor == pmodelo[i]); }
            for (i = 0; i < fn; i++) { EXIGIR(fila_consultar(f, i, &valor)); EXIGIR(valor == fmodelo[i]); }
        }
    }
    while (pn) { EXIGIR(pilha_pop(p, &valor)); EXIGIR(valor == pmodelo[--pn]); }
    while (fn) { EXIGIR(fila_dequeue(f, &valor)); EXIGIR(valor == fmodelo[0]); fn--; memmove(fmodelo, fmodelo+1, fn*sizeof(int)); }
    {
        Coleta c = {obtidos, 0}; lista_percorrer(l, coletar, &c);
        EXIGIR(c.n == ln && memcmp(obtidos, lmodelo, ln*sizeof(int)) == 0);
    }
    while (ln) { EXIGIR(lista_remover_valor(l, lmodelo[0])); ln--; memmove(lmodelo, lmodelo+1, ln*sizeof(int)); }
    EXIGIR(!lista_remover_valor(l, INT_MAX));
    EXIGIR(!pilha_pop(p, &valor) && !fila_dequeue(f, &valor));
    pilha_destruir(p); fila_destruir(f); lista_destruir(l);
    puts("ROBUSTEZ estruturas: 20000 operacoes/modelo; crescimento, circularidade, vazio, capacidade impossivel.");
}

/* Recalcula alturas e limites estritos sem chamar avl_verificar/avl_fator. */
static int altura(const NoAvl *no, long min, long max, size_t *n)
{
    int e, d;
    if (!no) return 0;
    EXIGIR(no->chave > min && no->chave < max); (*n)++;
    e = altura(no->esq, min, no->chave, n); d = altura(no->dir, no->chave, max, n);
    EXIGIR(abs(e-d) <= 1 && no->altura == 1+(e > d ? e : d));
    return 1+(e > d ? e : d);
}

/* Duplicatas devem preservar o primeiro dado e nao acrescentar nos. */
static void arvores(void)
{
    Avl *a = avl_criar(NULL);
    int dados[1001], vistos[1001] = {0}, t, dup;
    EXIGIR(a != NULL);
    for (t = 0; t < 10000; t++) {
        int k = (int)sorteio(1001); size_t n = 0;
        EXIGIR(avl_inserir(a, k, t, &dup) && dup == vistos[k]);
        if (!vistos[k]) dados[k] = t;
        vistos[k] = 1;
        EXIGIR(avl_buscar(a, k) && avl_buscar(a, k)->dado == dados[k]);
        (void)altura(a->raiz, LONG_MIN, LONG_MAX, &n); EXIGIR(n == a->n);
        k = (int)sorteio(1001);
        EXIGIR((avl_buscar(a, k) != NULL) == vistos[k]);
        EXIGIR(avl_buscar(a, -1) == NULL);
        n = 0;
        (void)altura(a->raiz, LONG_MIN, LONG_MAX, &n); EXIGIR(n == a->n);
    }
    avl_destruir(a);
    puts("ROBUSTEZ AVL: 10000 insercoes/buscas; BST, alturas, equilibrio e duplicatas apos cada insercao.");
}

/* Enumera todos os passeios ate acabar a energia, sem AVL/fila/regra C. */
static int exaustiva(const Grafo *g, int pos, unsigned pistas, int energia)
{
    const Vizinho *v; int melhor = 1000;
    if (pos == g->destino && (pistas & AUTENTICACAO)) return 0;
    if (energia == 0) return melhor;
    for (v = g->vertices[pos].vizinhos; v; v = v->prox) {
        const Vertice *d = &g->vertices[v->vertice];
        if (!(d->pista_exigida & ~pistas)) {
            int n = exaustiva(g, v->vertice, pistas | d->pista_que_da, energia-1);
            if (n+1 < melhor) melhor = n+1;
        }
    }
    return melhor;
}

/* Valida caminhos sem chamar aplicar_movimento/validar_caminho. */
static void caminho(const Grafo *g, const ResultadoBusca *r)
{
    int i, energia = g->energia_inicial, pos = g->inicio;
    unsigned pistas = g->vertices[pos].pista_que_da;
    EXIGIR(r->n_caminho > 0 && r->caminho[0] == pos);
    for (i = 1; i < r->n_caminho; i++) {
        const Vizinho *v; int d = r->caminho[i], ligado = 0;
        EXIGIR(d >= 0 && d < g->n);
        for (v = g->vertices[pos].vizinhos; v; v = v->prox) if (v->vertice == d) ligado = 1;
        EXIGIR(ligado && energia > 0 && !(g->vertices[d].pista_exigida & ~pistas));
        energia--; pos = d; pistas |= g->vertices[d].pista_que_da;
    }
    EXIGIR(pos == g->destino && (pistas & AUTENTICACAO));
}

/* Grafos pequenos desconectados tambem; portas podem exigir ambas as pistas. */
static void buscas(void)
{
    int t, com = 0, sem = 0;
    for (t = 0; t < 500; t++) {
        int n = 2+(int)sorteio(5), i, j, minimo, metodo;
        Grafo *g = grafo_criar(n); EXIGIR(g != NULL);
        g->energia_inicial = (int)sorteio(7);
        for (i = 0; i < n; i++) {
            unsigned exigida = i ? sorteio(4) : 0, pista = sorteio(4);
            char rotulo[8]; snprintf(rotulo, sizeof rotulo, "N%d", i);
            EXIGIR(grafo_definir_vertice(g, i, rotulo, "teste", pista, exigida));
        }
        for (i = 0; i < n; i++) for (j = i+1; j < n; j++) if (sorteio(2)) EXIGIR(grafo_ligar(g, i, j));
        minimo = exaustiva(g, 0, g->vertices[0].pista_que_da, g->energia_inicial);
        if (minimo < 1000) com++; else sem++;
        for (metodo = 0; metodo < 3; metodo++) {
            ResultadoBusca *r = busca_executar(g, (MetodoBusca)metodo);
            EXIGIR(r != NULL && r->encontrou == (minimo < 1000));
            if (r->encontrou) { caminho(g, r); if (metodo == 0) EXIGIR(r->n_caminho-1 == minimo); }
            busca_destruir(r);
        }
        grafo_destruir(g);
    }
    EXIGIR(com > 0 && sem > 0);
    printf("ROBUSTEZ buscas: 500 grafos, BFS minima vs enumeracao; DFS validas; %d com/%d sem solucao.\n", com, sem);
}

/* Enumera sequencias validas sem poda/visitados/BFS, ate profundidade sete. */
static int forca_triagem(Triagem *t, int limite)
{
    int acao, id, melhor = 100;
    if (triagem_concluida(t)) return 0;
    if (!limite) return melhor;
    for (acao = ACEITAR; acao <= DESCARTAR; acao++) for (id = 1; id <= 6; id++) {
        long antes = triagem_chave(t);
        if (triagem_fazer(t, (AcaoTriagem)acao, id, NULL, 0)) {
            int n = forca_triagem(t, limite-1);
            if (n+1 < melhor) melhor = n+1;
            EXIGIR(triagem_fazer(t, DESFAZER, 0, NULL, 0));
        }
        EXIGIR(triagem_chave(t) == antes);
    }
    return melhor;
}

/* Compara alvos vazios, completos, parciais e impossiveis; testa replay/undo. */
static void triagens(void)
{
    int alvo[6] = {2,4,1,6,3,5}, t;
    for (t = 0; t < 20; t++) {
        int i, n = t == 0 ? 4 : (int)sorteio(7), minimo;
        Triagem *tr; SolucaoTriagem s;
        if (t) for (i = 5; i > 0; i--) { int j = (int)sorteio((unsigned)i+1), v = alvo[i]; alvo[i] = alvo[j]; alvo[j] = v; }
        tr = triagem_criar(alvo, n); EXIGIR(tr != NULL);
        minimo = forca_triagem(tr, 7);
        EXIGIR(triagem_resolver(tr, &s));
        EXIGIR((s.encontrou && s.n <= 7) == (minimo < 100));
        if (minimo < 100) EXIGIR(s.n == minimo);
        if (t == 0) EXIGIR(s.n == 7);
        if (s.encontrou) {
            for (i = 0; i < s.n; i++) EXIGIR(triagem_fazer(tr, s.acoes[i], s.itens[i], NULL, 0));
            EXIGIR(triagem_concluida(tr));
            for (i = 0; i < s.n; i++) EXIGIR(triagem_fazer(tr, DESFAZER, 0, NULL, 0));
        }
        triagem_destruir(tr);
    }
    puts("ROBUSTEZ triagem: 20 alvos, forca bruta ate 7; replay e fazer+desfazer restauram estado.");
}

/* Executa sempre a mesma campanha, sem depender do relogio ou de libc rand. */
int main(void)
{
    ordenacoes(); estruturas(); arvores(); buscas(); triagens(); embaralhamento();
    printf("Resultado robustez: %lu verificacoes OK, 0 FALHA; seed=0xc0ffee.\n", verificacoes);
    return 0;
}
