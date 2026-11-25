/* jogo.h - P11/RQ01/RQ02/RQ09, interface e partida manual testavel.
   Cormen 10.1 POP/PUSH para desfazer; 22.1/20.1 mapa e regras do EP.
   Interface usa somente fgets e biblioteca padrao; EOF encerra normalmente. */
#ifndef JOGO_H
#define JOGO_H
#include "busca.h"
#include "pilha.h"
typedef struct {
    Grafo *grafo;
    Estado estado;
    Pilha *historico;
    Avl *visitados;
    int caminho[100], n_caminho;
} PartidaMapa;
/* Cria partida do mapa grande com energia 0..99, dono/NULL. O(V+E). */
PartidaMapa *partida_criar(int energia);
/* Libera partida, NULL permitido, O(S+V+E). */
void partida_destruir(PartidaMapa *p);
/* Reinicia somente a partida, mantendo configuracao de energia.
   1 sucesso/0 erro atomico; O(S+V+E) pela liberacao de visitados. */
int partida_reiniciar(PartidaMapa *p);
/* Usa aplicar_movimento, guarda estado anterior em pilha e consulta AVL.
   Retorna 1/0 e aviso em buf; repetido opcional recebe flag. O(log S+grau).
   Falhas/acoes invalidas nao mudam estado, caminho ou historico. */
int partida_mover(PartidaMapa *p, int destino, int *repetido, char *buf, size_t cap);
/* Restaura ultimo estado da pilha; 1/0, O(1). Visitados historicos permanecem
   para avisar retornos (nao bloqueiam movimentos). */
int partida_desfazer(PartidaMapa *p);
/* Menu completo em streams emprestados. Retorna 0 inclusive EOF;
   1 se streams NULL. Custos das operacoes escolhidas. */
int jogo_executar(FILE *entrada, FILE *saida);
/* Menu com login e arquivo escolhido para demo/testes isolados.
   Retorna 0 inclusive EOF/saida ou 1 para streams/arquivo invalidos.
   Custo das fases e da persistencia; arquivo emprestado, nao removido. */
int jogo_executar_arquivo(FILE *entrada, FILE *saida, const char *arquivo_usuarios);
#endif
