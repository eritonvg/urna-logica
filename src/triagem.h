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
/* Calcula dica local consultando triagem_pode, nao uma solucao fixa.
   Grava acao/item opcionais e texto em buf/cap; 1 sugestao valida,
   0 concluida/NULL/sem acao. Nao muda t; O(6), memoria constante. */
int triagem_sugerir(const Triagem *t, AcaoTriagem *acao, int *item, char *buf, size_t cap);
#endif
