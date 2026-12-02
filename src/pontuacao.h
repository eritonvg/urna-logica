/* Recompensas opcionais da web; nao alteram regras nem selos do console. */
#ifndef PONTUACAO_H
#define PONTUACAO_H
#include "avl.h"
#include "ordenacao.h"
typedef struct {
    int tentativas[5], erros[5], passos[5], estrelas[5], pontos[5];
    int total, corrida, aposta, vencedor, quiz, acertos, respondido;
    unsigned medalhas;
} Pontuacao;
typedef struct {
    int n, quantidade, criterio;
    Registro *v;
    int quadros[802][40];
    int comparados[802][2];
} Traco;
void pontuacao_iniciar(Pontuacao *p);
void pontuacao_jogada(Pontuacao *p, int fase, int ok, int concluiu, int energia);
void pontuacao_corrida(Pontuacao *p, int aposta, const long comparacoes[3], const int medidos[3]);
void pontuacao_rotacao(Pontuacao *p, int correto);
int prever_rotacao(const Avl *a, long chave);
int ordenar_com_traco(Registro *v, int n, int algoritmo, int criterio, Metricas *m, Traco *t);
#endif
