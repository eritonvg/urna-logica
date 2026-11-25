/* grafo.h - P7/RQ09, Fase 3. Cormen 22.1 (3a)/20.1 (4a):
   listas de adjacencia para mapa esparso, nao dirigido. Sem estrutura pronta.
   Rotulo letra e string: A..H nos mapas fixos, V00..V99 no procedural. */
#ifndef GRAFO_H
#define GRAFO_H
#include <stdio.h>
#define NUM_MAX_VERTICES 100
#define SEQUENCIA 1U
#define AUTENTICACAO 2U
typedef struct Vizinho { int vertice; struct Vizinho *prox; } Vizinho;
typedef struct {
    char nome[64], letra[8];
    unsigned int pista_que_da, pista_exigida;
    Vizinho *vizinhos;
} Vertice;
/* Campos sao publicos para consulta, mas so as funcoes podem altera-los. */
typedef struct {
    int n, arestas, inicio, destino, energia_inicial;
    Vertice vertices[NUM_MAX_VERTICES];
} Grafo;
/* Cria n vertices 1..100, rotulados V00..; inicio 0, destino n-1, energia 8.
   Retorna dono/NULL; O(n) tempo, O(100) espaco. */
Grafo *grafo_criar(int n);
/* Define vertice antes de inserir qualquer aresta; rotulo unico nao vazio,
   nomes limitados aos buffers, bits apenas 1/2. 1/0, O(n). */
int grafo_definir_vertice(Grafo *g, int v, const char *letra, const char *nome,
                         unsigned int da, unsigned int exige);
/* Insere ambos os sentidos em ordem de rotulo; recusa laco/repeticao.
   1 sucesso/0 erro sem mudar g. O(grau(a)+grau(b)), dois nos novos. */
int grafo_ligar(Grafo *g, int a, int b);
/* Retorna 1 se ha aresta valida, senao 0. O(grau(a)). */
int grafo_adjacente(const Grafo *g, int a, int b);
/* Libera todos os vizinhos e descritor; NULL permitido. O(V+E). */
void grafo_destruir(Grafo *g);
/* Constroi mapas da especificacao: grande=0 pequeno A..F energia6;
   grande=1 A..H energia8; outro valor NULL. O(V+E). */
Grafo *grafo_cenario(int grande);
/* Conectado por cadeia 0..n-1, mais arestas sorteadas sem repeticao.
   3<=n<=100; n-1<=m<=n(n-1)/2. Pista dupla em vertice interno sorteado,
   porta no destino exige ambas: cadeia sempre da solucao com energia n-1.
   Retorna dono/NULL. O(n^3) limite conservador, auxiliar O(n^2). */
Grafo *grafo_procedural(int n, int m, unsigned long semente);
/* Imprime vertices, portas/pistas e vizinhos ordenados. NULL no-op; O(V+E). */
void grafo_imprimir(const Grafo *g, FILE *saida);
#endif
