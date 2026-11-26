/* teste_grafo.c - P7/RQ09/Fase 3, secao 15 do EP.
   Cormen 22.1/20.1 lista de adjacencia; conectividade por travessia propria. */
#include <string.h>
#include "grafo.h"
#include "apoio.h"

/* Conta alcancaveis ignorando portas; pilha local fixa sem VLA. O(V+E). */
static int alcancaveis(const Grafo *g)
{
    int pilha[100], vistos[100] = {0}, n = 1, qtd = 0;
    pilha[0] = 0; vistos[0] = 1;
    while (n > 0) {
        int atual = pilha[--n];
        const Vizinho *v;
        qtd++;
        for (v = g->vertices[atual].vizinhos; v != NULL; v = v->prox)
            if (!vistos[v->vertice]) {
                vistos[v->vertice] = 1; pilha[n++] = v->vertice;
            }
    }
    return qtd;
}

/* Compara geracao/ordem das listas; 1/0, O(V+E). */
static int iguais(const Grafo *a, const Grafo *b)
{
    int i;
    if (a->n != b->n || a->arestas != b->arestas) return 0;
    for (i = 0; i < a->n; i++) {
        const Vizinho *x = a->vertices[i].vizinhos, *y = b->vertices[i].vizinhos;
        if (a->vertices[i].pista_que_da != b->vertices[i].pista_que_da ||
            a->vertices[i].pista_exigida != b->vertices[i].pista_exigida) return 0;
        while (x != NULL && y != NULL) {
            if (x->vertice != y->vertice) return 0;
            x = x->prox; y = y->prox;
        }
        if (x != NULL || y != NULL) return 0;
    }
    return 1;
}

/* Testa mapas fixos, limites e geracao conectada; retorna 0/1. O(V^3). */
int main(void)
{
    Grafo *g = grafo_criar(4), *a, *b;
    const Vizinho *v;
    FILE *f;
    verificar(g != NULL, "cria quatro vertices isolados");
    if (g == NULL) return concluir("grafo");
    verificar(g->vertices[3].vizinhos == NULL && alcancaveis(g) == 1,
              "vertice isolado e destino inalcancavel");
    verificar(grafo_ligar(g, 0, 2) && grafo_ligar(g, 0, 1) && grafo_ligar(g, 1, 2),
              "ciclo e caminho alternativo");
    verificar(alcancaveis(g) == 3 && !grafo_adjacente(g, 0, 3), "isolado continua fora do ciclo");
    verificar(!grafo_ligar(g, 2, 0) && !grafo_ligar(g, 0, 0) && g->arestas == 3,
              "recusa aresta repetida inversa e laco");
    verificar(grafo_adjacente(g, 2, 0) && grafo_adjacente(g, 0, 2), "nao dirigido");
    v = g->vertices[0].vizinhos;
    verificar(v != NULL && v->vertice == 1 && v->prox != NULL && v->prox->vertice == 2,
              "insercao fora de ordem produz vizinhos alfabeticos");
    verificar(!grafo_ligar(g, -1, 0) && !grafo_ligar(g, 0, 4) &&
              !grafo_definir_vertice(g, 0, "A", "Renomear", 0, 0),
              "indices invalidos e renomeacao apos arestas recusados");
    grafo_destruir(g);
    a = grafo_cenario(0); b = grafo_cenario(1);
    verificar(a != NULL && b != NULL, "constroi pequeno e grande");
    if (a != NULL && b != NULL) {
        verificar(a->n == 6 && a->arestas == 7 && a->energia_inicial == 6 &&
                  b->n == 8 && b->arestas == 10 && b->energia_inicial == 8,
                  "tamanhos, arestas e energia da especificacao");
        verificar(b->vertices[3].pista_exigida == SEQUENCIA &&
                  b->vertices[3].pista_que_da == AUTENTICACAO &&
                  b->vertices[4].pista_que_da == SEQUENCIA &&
                  b->vertices[5].pista_exigida == AUTENTICACAO &&
                  b->vertices[6].pista_exigida == 0U, "somente D e F tem portas; E e D dao pistas");
    }
    grafo_destruir(a); grafo_destruir(b);
    a = grafo_procedural(20, 35, 2042); b = grafo_procedural(20, 35, 2042);
    verificar(a != NULL && b != NULL, "gera mapas procedurais");
    if (a != NULL && b != NULL) {
        verificar(iguais(a, b), "mesma seed gera mesmos mapas");
        verificar(a->arestas == 35 && alcancaveis(a) == 20 &&
                  a->vertices[19].pista_exigida == 3U, "conectividade, M e porta garantidos");
        f = tmpfile();
        verificar(f != NULL, "prepara impressao de mapa");
        if (f != NULL) { grafo_imprimir(a, f); verificar(ftell(f) > 0, "imprime mapa"); fclose(f); }
    }
    grafo_destruir(a); grafo_destruir(b);
    a = grafo_procedural(100, 99, 0);
    verificar(a != NULL && alcancaveis(a) == 100 && a->energia_inicial == 99, "limite 100 vertices");
    grafo_destruir(a);
    a = grafo_procedural(3, 3, 1);
    verificar(a != NULL && a->arestas == 3, "grafo completo minimo");
    grafo_destruir(a);
    verificar(grafo_criar(0) == NULL && grafo_criar(101) == NULL &&
              grafo_procedural(2, 1, 0) == NULL && grafo_procedural(5, 3, 0) == NULL &&
              grafo_procedural(5, 11, 0) == NULL && grafo_cenario(2) == NULL,
              "parametros invalidos recusados");
    grafo_destruir(NULL);
    return concluir("grafo");
}
