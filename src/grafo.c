/* grafo.c - P7/RQ09/Fase 3. Cormen 22.1/20.1 lista de adjacencia.
   Insercao alfabetica torna BFS/DFS repetiveis independentemente da ordem
   de cadastro das arestas. Geracao propria usa LCG do modulo aleatorio. */
#include <stdlib.h>
#include "tela.h"
#include <string.h>
#include "grafo.h"
#include "aleatorio.h"

/* Cria n vertices com dados padrao; retorna dono/NULL. O(n), espaco O(100). */
Grafo *grafo_criar(int n)
{
    Grafo *g;
    int i;
    if (n < 1 || n > NUM_MAX_VERTICES) return NULL;
    g = malloc(sizeof *g);
    if (g == NULL) return NULL;
    g->n = n; g->arestas = 0; g->inicio = 0; g->destino = n-1;
    g->energia_inicial = 8;
    for (i = 0; i < n; i++) {
        snprintf(g->vertices[i].letra, sizeof g->vertices[i].letra, "V%02d", i);
        snprintf(g->vertices[i].nome, sizeof g->vertices[i].nome, "Local ficticio %d", i);
        g->vertices[i].pista_que_da = g->vertices[i].pista_exigida = 0;
        g->vertices[i].vizinhos = NULL;
    }
    return g;
}

/* Define metadados antes das arestas, mantendo rotulos unicos. 1/0, O(V). */
int grafo_definir_vertice(Grafo *g, int v, const char *letra, const char *nome,
                         unsigned int da, unsigned int exige)
{
    int i;
    if (g == NULL || v < 0 || v >= g->n || g->arestas != 0 || letra == NULL ||
        nome == NULL || letra[0] == '\0' || strlen(letra) >= 8 || strlen(nome) >= 64 ||
        da > 3U || exige > 3U) return 0;
    for (i = 0; i < g->n; i++)
        if (i != v && strcmp(letra, g->vertices[i].letra) == 0) return 0;
    strcpy(g->vertices[v].letra, letra);
    strcpy(g->vertices[v].nome, nome);
    g->vertices[v].pista_que_da = da;
    g->vertices[v].pista_exigida = exige;
    return 1;
}

/* Testa aresta a-b; invalido retorna 0, O(grau(a)). */
int grafo_adjacente(const Grafo *g, int a, int b)
{
    const Vizinho *v;
    if (g == NULL || a < 0 || b < 0 || a >= g->n || b >= g->n) return 0;
    for (v = g->vertices[a].vizinhos; v != NULL; v = v->prox)
        if (v->vertice == b) return 1;
    return 0;
}

/* Encaixa no ja alocado na lista de origem; O(grau(origem)), sem retorno. */
static void encaixar(Grafo *g, int origem, Vizinho *no)
{
    Vizinho **elo = &g->vertices[origem].vizinhos;
    while (*elo != NULL && strcmp(g->vertices[(*elo)->vertice].letra,
                                 g->vertices[no->vertice].letra) < 0)
        elo = &(*elo)->prox;
    no->prox = *elo;
    *elo = no; /* Prefixo alfabeticamente menor permanece intacto. */
}

/* Liga dois vertices atomicamente; 1/0, O(grau(a)+grau(b)). */
int grafo_ligar(Grafo *g, int a, int b)
{
    Vizinho *ab, *ba;
    if (g == NULL || a < 0 || b < 0 || a >= g->n || b >= g->n ||
        a == b || grafo_adjacente(g, a, b)) return 0;
    ab = malloc(sizeof *ab); ba = malloc(sizeof *ba);
    if (ab == NULL || ba == NULL) { free(ab); free(ba); return 0; }
    ab->vertice = b; ba->vertice = a;
    encaixar(g, a, ab); encaixar(g, b, ba);
    g->arestas++;
    return 1;
}

/* Libera listas e grafo, NULL permitido; O(V+E). */
void grafo_destruir(Grafo *g)
{
    int i;
    if (g == NULL) return;
    for (i = 0; i < g->n; i++) {
        Vizinho *no = g->vertices[i].vizinhos;
        while (no != NULL) {
            Vizinho *prox = no->prox;
            free(no); no = prox;
        }
    }
    free(g);
}

/* Monta cenario fixo pequeno/grande; retorna dono/NULL. O(V+E). */
Grafo *grafo_cenario(int grande)
{
    const char *nomes[] = {"Central de Auditoria", "Arquivo Norte", "Arquivo Sul",
        "Unidade Leste", "Unidade Oeste", "Centro de Validacao", "Arquivo Oeste",
        "Torre de Sincronizacao"};
    const int pares[10][2] = {{0,1},{0,2},{1,3},{2,3},{2,4},{3,5},{4,5},{4,6},{6,7},{7,5}};
    Grafo *g;
    int i, n = grande ? 8 : 6;
    if (grande != 0 && grande != 1) return NULL;
    g = grafo_criar(n);
    if (g == NULL) return NULL;
    g->destino = 5; g->energia_inicial = grande ? 8 : 6;
    for (i = 0; i < n; i++) {
        char letra[2];
        unsigned int da = i == 3 ? AUTENTICACAO : (i == 4 ? SEQUENCIA : 0U);
        unsigned int exige = i == 3 || i == 6 ? SEQUENCIA :
                              (i == 5 ? AUTENTICACAO : 0U);
        letra[0] = (char)('A' + i); letra[1] = '\0';
        if (!grafo_definir_vertice(g, i, letra, nomes[i], da, exige)) {
            grafo_destruir(g); return NULL;
        }
    }
    for (i = 0; i < (grande ? 10 : 7); i++)
        if (!grafo_ligar(g, pares[i][0], pares[i][1])) {
            grafo_destruir(g); return NULL;
        }
    return g;
}

/* Gera cadeia conectada e sorteia arestas extras por Fisher-Yates.
   Retorno dono/NULL; O(n^3) conservador por buscas nas listas. */
Grafo *grafo_procedural(int n, int m, unsigned long semente)
{
    typedef struct { int a, b; } Par;
    Grafo *g;
    Par *pares;
    Aleatorio rng;
    int i, j, qtd = 0, pista;
    if (n < 3 || n > 100 || m < n-1 || m > n*(n-1)/2) return NULL;
    g = grafo_criar(n);
    pares = malloc((size_t)(n*(n-1)/2) * sizeof *pares);
    if (g == NULL || pares == NULL) { grafo_destruir(g); free(pares); return NULL; }
    aleatorio_iniciar(&rng, semente);
    pista = 1 + (int)aleatorio_limite(&rng, (unsigned long)(n-2));
    g->vertices[pista].pista_que_da = SEQUENCIA | AUTENTICACAO;
    g->vertices[n-1].pista_exigida = SEQUENCIA | AUTENTICACAO;
    g->energia_inicial = n-1;
    for (i = 0; i < n-1; i++) if (!grafo_ligar(g, i, i+1)) goto erro;
    for (i = 0; i < n; i++)
        for (j = i+2; j < n; j++) { pares[qtd].a = i; pares[qtd++].b = j; }
    for (i = qtd-1; i > 0; i--) {
        Par tmp = pares[i];
        j = (int)aleatorio_limite(&rng, (unsigned long)i+1UL);
        pares[i] = pares[j]; pares[j] = tmp;
    }
    for (i = 0; g->arestas < m; i++)
        if (!grafo_ligar(g, pares[i].a, pares[i].b)) goto erro;
    free(pares);
    return g;
erro:
    free(pares); grafo_destruir(g); return NULL;
}

/* Imprime adjacencias em ordem lexical; NULL no-op. O(V+E). */
void grafo_imprimir(const Grafo *g, FILE *saida)
{
    int i;
    if (g == NULL || saida == NULL) return;
    for (i = 0; i < g->n; i++) {
        const Vizinho *v;
        char linha[1000];
        snprintf(linha,sizeof linha,"%s %s (da=%u exige=%u):", g->vertices[i].letra,
                g->vertices[i].nome, g->vertices[i].pista_que_da,
                g->vertices[i].pista_exigida);
        tela_borda(saida); tela_linha(saida,linha);
        strcpy(linha,"Vizinhos:");
        for (v = g->vertices[i].vizinhos; v != NULL; v = v->prox) {
            strcat(linha," "); strcat(linha,g->vertices[v->vertice].letra);
        }
        tela_linha(saida,linha); tela_borda(saida);
    }
}
