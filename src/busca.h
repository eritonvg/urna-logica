/* busca.h - P10/RQ10/RQ12 (Fases 3/4), validacao final RQ13.
   Cormen 22.2/22.3 (3a), 20.2/20.3 (4a): BFS, PRINT-PATH,
   DFS/DFS-VISIT. AVL propria guarda estados completos, nao so locais. */
#ifndef BUSCA_H
#define BUSCA_H
#include "estado.h"
#include "avl.h"
typedef enum { BUSCA_BFS, BUSCA_DFS, BUSCA_DFS_RECURSIVA } MetodoBusca;
typedef struct {
    Estado estado;
    int pai, destino, profundidade, podado_repetido, expandido;
} NoBusca;
typedef struct {
    long expandidos, gerados, podados;
    size_t fronteira_max;
    int altura_avl, comprimento, energia_gasta, repeticoes;
    unsigned long rotacoes[4];
    double tempo_ms;
} MetricasBusca;
typedef struct {
    NoBusca *nos;             /* vetor da arvore real, incluindo podados */
    int *ordem;              /* indices dos nos em ordem de expansao */
    int n, capacidade, encontrou, objetivo;
    int *caminho, n_caminho;  /* sequencia de vertices incluindo origem */
    Avl *visitados;           /* dado = indice da primeira descoberta */
    MetricasBusca metricas;
} ResultadoBusca;
/* Executa metodo desde estado_inicial. Retorna dono/NULL por erro.
   Sem solucao e resultado valido com encontrou=0, comprimento=-1.
   Gerados inclui raiz e repetidos; podados sao duplicatas na descoberta;
   expandidos inclui objetivo retirado da fronteira. Visitados na AVL
   incluem descobertos ainda nao expandidos quando a busca termina.
   O(S*Delta^2 + T log S), espaco O(S+T), T<=1+S*Delta, S<=40000.
   S: estados completos; Delta: maior grau. A validacao publica custa
   busca linear de adjacencia, logo nao alegamos O(V+E) do mapa original. */
ResultadoBusca *busca_executar(const Grafo *g, MetodoBusca metodo);
/* Mesma busca, com rastro da fronteira REAL antes de cada expansao.
   limite=0 silencia; 1..100 limita linhas. DFS rec mostra chamadas ativas.
   FILE emprestado; NULL silencia. Busca continua apos limite. Mesmos custos. */
ResultadoBusca *busca_executar_passos(const Grafo *g, MetodoBusca metodo,
                                     int limite, FILE *saida);
/* Repete 1..1000 vezes; devolve arvore/caminho da ultima e tempo_ms MEDIO,
   incluindo alocacoes internas; retorna NULL em erro. O(R*custo da busca).
   clock indisponivel: tempo_ms=-1. Demais metricas deterministicas. */
ResultadoBusca *busca_repetir(const Grafo *g, MetodoBusca metodo, int repeticoes);
/* Libera vetores, caminho, AVL e descritor; NULL permitido. O(T+S). */
void busca_destruir(ResultadoBusca *r);
/* Imprime caminho, ordem de expansao e metricas. NULL no-op, O(T+S). */
void busca_imprimir(const Grafo *g, const ResultadoBusca *r, FILE *saida);
/* Imprime arvore gerada com recuo, pai, profundidade e repetidos.
   limite>=0 limita niveis; -1 mostra todos. O(T*100) caracteres/tempo
   usando listas de filhos temporarias, pilha <=100. NULL/erro no-op. */
void busca_imprimir_arvore(const Grafo *g, const ResultadoBusca *r, int limite, FILE *saida);
/* Valida caminho COMPLETO com mesmas regras. passo recebe indice base zero
   do destino que viola regra (0 origem invalida); -1 sucesso. Retorna 1/0
   e motivo em buf/cap (opcionais). O(comprimento*Delta). */
int validar_caminho(const Grafo *g, const int *vertices, int qtd,
                    int *passo, char *buf, size_t cap);
#endif
