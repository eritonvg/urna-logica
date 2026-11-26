/* triagem.h - P6/RQ08, Fase 2: custodia, validacao e desfazer.
   Cormen 10.1 PUSH/POP/ENQUEUE/DEQUEUE e 10.2 LIST-INSERT/DELETE.
   Desfazer por replay transacional e regra do jogo, nao do Cormen. */
#ifndef TRIAGEM_H
#define TRIAGEM_H
#include <stdio.h>
typedef enum { VER, ACEITAR, GUARDAR, RECUPERAR, DESCARTAR, DESFAZER } AcaoTriagem;
typedef struct Triagem Triagem;
/* Cria entrada E1..E6 e copia alvo unico de IDs 1..6 (0<=n<=6).
   Retorna dono/NULL. O(6+n) tempo/espaco. */
Triagem *triagem_criar(const int *alvo, int n);
/* Libera toda a memoria; NULL permitido. O(6+h). */
void triagem_destruir(Triagem *t);
/* Valida sem alterar. item deve ser frente/topo para acoes de movimento;
   VER/DESFAZER ignoram item. Retorna 1/0 e motivo em buf de cap bytes,
   podendo buf ser NULL/cap=0. O(6). */
int triagem_pode(const Triagem *t, AcaoTriagem acao, int item, char *buf, size_t cap);
/* Valida e executa atomicamente (inclusive falta de memoria).
   Retorna 1 sucesso/0 recusa com motivo. O(h*6), h<=12. VER nao entra
   no historico. DESFAZER reconstroi o prefixo anterior de acoes validas. */
int triagem_fazer(Triagem *t, AcaoTriagem acao, int item, char *buf, size_t cap);
/* Retorna 1 se custodia coincide integralmente com alvo, 0 senao/NULL. O(1). */
int triagem_concluida(const Triagem *t);
/* Retorna 1 se incompleta e nenhuma acao de progresso e possivel.
   Desfazer continua disponivel para recuperar tentativa; NULL=0. O(6). */
int triagem_impasse(const Triagem *t);
/* Imprime fila, pilha, custodia, morto, historico e proximo alvo. O(6+h). */
void triagem_imprimir(const Triagem *t, FILE *saida);
/* Consulta frente/topo/proxima para a interface, sem mover estruturas.
   Saidas opcionais: frente/topo=0 se vazios; proxima=0 se concluido.
   Triagem NULL zera todas as saidas fornecidas.
   Sem retorno; O(1), memoria constante. */
void triagem_consultar(const Triagem *t, int *frente, int *topo, int *proxima);
/* Calcula dica local consultando triagem_pode, nao uma solucao fixa.
   Grava acao/item opcionais e texto em buf/cap; 1 sugestao valida,
   0 concluida/NULL/sem acao. Nao muda t; O(6), memoria constante. */
int triagem_sugerir(const Triagem *t, AcaoTriagem *acao, int *item, char *buf, size_t cap);
/* Copia profunda por replay do historico de t; dono/NULL, O(h*6).
   A copia preserva alvo, configuracao e possibilidade de desfazer. */
Triagem *triagem_copiar(const Triagem *t);
/* Codifica fila, pilha base->topo, custodia e morto em base 7, separados
   por zero, com sentinela inicial 1. Retorna chave positiva ou -1 (NULL).
   Alvo e constante do problema, historico nao afeta sucessores sem undo.
   Seis IDs e tres separadores: menos de 7^10, cabe em long de 32 bits.
   Tempo O(6), memoria O(1); ordens e limites das quatro partes preservados. */
long triagem_chave(const Triagem *t);
typedef struct {
    int encontrou, n;
    AcaoTriagem acoes[12];
    int itens[12];
    long expandidos, gerados, podados;
    double tempo_ms;
} SolucaoTriagem;
/* BFS real desde configuracao inicial emprestada, fila e AVL proprias.
   Saida recebe caminho minimo e metricas, sem alterar inicio; 1 calculou
   (encontrou=0 significa sem solucao), 0 argumento/memoria. Ignora undo/VER.
   O(S*24*(h*6+log S)), memoria O(S*(h+6)), h<=12; clock=-1 indisponivel. */
int triagem_resolver(const Triagem *inicio, SolucaoTriagem *saida);
#endif
