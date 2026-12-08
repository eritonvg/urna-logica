/* relatorio.h - P12/RQ13/RQ14, Fase 5.
   Cormen 2.2/3 analise, 2.3 MERGE-SORT e 22.2/22.3 (3a) buscas.
   Usa exclusivamente sorts e buscas proprios; tempos medidos com clock. */
#ifndef RELATORIO_H
#define RELATORIO_H
#include "busca.h"
/* Benchmarks 100/1000/5000, R=1..20, criterio completo, mesma entrada por N.
   Retorna 1/0. O(R*N^2) incluindo verificacao de integridade fora do tempo. */
int relatorio_ordenacao(FILE *saida, unsigned long semente, int repeticoes);
/* Compara 3 buscas em pequeno/grande/procedural20/procedural40.
   criterio=1 tempo/2 expandidos; MERGE-SORT proprio ordena resultados.
   Retorna 1/0; O(R*custo das buscas + 12 log12) e memoria das buscas. */
int relatorio_comparativo(FILE *saida, unsigned long semente, int repeticoes, int criterio);
/* Imprime validacao da trilha e pre-requisitos. selos_anteriores deve ser
   1 se os quatro selos anteriores existem. Retorna consistencia 1/0.
   O(comprimento*grau); aceita caminho NULL para relatar ausencia. */
int relatorio_consistencia(FILE *saida, const Grafo *g, const int *caminho,
                           int n, int selos_anteriores);
/* Salva benchmarks, comparativo e consistencia no diretorio resultados/
   ja existente. Retorna 1 sucesso/0 falha de abertura/escrita/calculo.
   caminho_arquivo recebe nome se buffer presente. Custos dos relat. acima. */
int relatorio_salvar(unsigned long semente, int repeticoes, int criterio,
                     const Grafo *g, const int *caminho, int n, int selos_anteriores,
                     char *caminho_arquivo, size_t cap);
/* Mostra CSV separado por ;, cabecalho mais 6 campos por linha, modelo
   explicitamente identificado. Ausente avisa e retorna 0; sucesso 1.
   O(bytes do arquivo), memoria O(1024). */
int relatorio_iag(FILE *saida, const char *arquivo);
/* Texto ASCII compartilhado, imutavel e valido por toda a execucao.
   Nao aloca nem altera a partida; consulta O(1). */
const char *relatorio_curadoria(void);
#endif
