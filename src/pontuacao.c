/* Pontos sao concedidos uma vez por fase/corrida/pergunta; Solver nao participa. */
#include <stdlib.h>
#include <string.h>
#include "pontuacao.h"

/* Inicia recompensas sem dependencias de relogio ou navegador. */
void pontuacao_iniciar(Pontuacao *p) { memset(p,0,sizeof *p); }

/* Atualiza medalhas a partir de resultados C, nunca de valores enviados pelo JS. */
static void medalhas(Pontuacao *p)
{
    int i, erros = 0, completas = 0;
    for (i = 0; i < 5; i++) { erros += p->erros[i]; completas += p->estrelas[i] != 0; }
    if (completas == 5) { p->medalhas |= 8U; if (!erros) p->medalhas |= 1U; }
    if (p->acertos >= 4) p->medalhas |= 2U;
    if (p->corrida == 1) p->medalhas |= 4U;
}

/* Primeiro selo fixa a nota; reiniciar uma fase nao permite acumular pontos. */
void pontuacao_jogada(Pontuacao *p, int fase, int ok, int concluiu, int energia)
{
    int i = fase-1, estrelas;
    if (!p || i < 0 || i >= 5 || p->estrelas[i]) return;
    p->tentativas[i]++;
    if (!ok) p->erros[i]++; else p->passos[i]++;
    if (!concluiu) return;
    estrelas = p->erros[i] == 0 ? 3 : p->erros[i] <= 2 ? 2 : 1;
    if (fase == 2 && p->passos[i] > 7 && estrelas == 3) estrelas = 2;
    if (fase == 3 && energia < 3 && estrelas == 3) estrelas = 2;
    p->estrelas[i] = estrelas;
    p->pontos[i] = 100 + estrelas*100 + (fase == 5 ? 100 : 0);
    p->total += p->pontos[i]; medalhas(p);
}

/* Corrida usa menor numero de comparacoes; empate aceita qualquer vencedor. */
void pontuacao_corrida(Pontuacao *p, int aposta, const long c[3], const int medidos[3])
{
    int i, vencedor = -1;
    if (!p || p->corrida || aposta < 1 || aposta > 3 || !medidos[aposta-1]) return;
    for (i = 0; i < 3; i++) if (medidos[i] && (vencedor < 0 || c[i] < c[vencedor])) vencedor = i;
    if (vencedor < 0) return;
    p->aposta = aposta; p->vencedor = vencedor+1;
    p->corrida = c[aposta-1] == c[vencedor] ? 1 : -1;
    if (p->corrida == 1) p->total += 150;
    medalhas(p);
}

/* Uma resposta por pergunta, no maximo cinco; pontuacao limitada a 250. */
void pontuacao_rotacao(Pontuacao *p, int correto)
{
    if (!p || p->respondido || p->quiz >= 5) return;
    p->respondido = 1; p->quiz++;
    if (correto) { p->acertos++; p->total += 50; }
    medalhas(p);
}

/* Copia estrutural exata: reinserir as chaves mudaria a forma da arvore. */
static NoAvl *copiar_no(const NoAvl *n, int *ok)
{
    NoAvl *c;
    if (!n || !*ok) return NULL;
    c = malloc(sizeof *c);
    if (!c) { *ok = 0; return NULL; }
    *c = *n; c->esq = copiar_no(n->esq,ok); c->dir = copiar_no(n->dir,ok);
    return c;
}

/* Simula no C com avl_inserir real; -1 nenhuma, -2 falha, 0..3 EE/DD/ED/DE. */
int prever_rotacao(const Avl *a, long chave)
{
    Avl *c;
    int i, resultado = -1, ok = 1;
    if (!a) return -2;
    c = avl_criar(NULL); if (!c) return -2;
    c->raiz = copiar_no(a->raiz,&ok); c->n = a->n;
    if (!ok || !avl_inserir(c,chave,0,NULL)) resultado = -2;
    else for (i = 0; i < 4; i++) if (c->rotacoes[i]) resultado = i;
    avl_destruir(c); return resultado;
}

/* Fotografias reais antes das comparacoes e ao final, sem trocar elementos. */
static void fotografar(Traco *t)
{
    int i;
    if (t->quantidade >= 802) return;
    for (i = 0; i < t->n; i++) t->quadros[t->quantidade][i] = atoi(t->v[i].id+3);
    t->quantidade++;
}

/* O comparador instrumentado delega exatamente ao comparador original. */
static int comparar_traco(const void *a, const void *b, void *ctx)
{
    const Registro *x = a, *y = b;
    Traco *t = ctx;
    int indice = t->quantidade;
    fotografar(t);
    if (indice < t->quantidade) {
        t->comparados[indice][0] = atoi(x->id+3);
        t->comparados[indice][1] = atoi(y->id+3);
    }
    return comparar_registros(a,b,&t->criterio);
}

/* N>40 usa o caminho original sem capturar nem aumentar memoria por ficha. */
int ordenar_com_traco(Registro *v, int n, int algoritmo, int criterio, Metricas *m, Traco *t)
{
    int ok;
    if (!t) return 0;
    memset(t,0,sizeof *t);
    if (n < 0 || algoritmo < 1 || algoritmo > 3 || criterio < 1 || criterio > 4) return 0;
    if (n > 40) return ordenar_registros(v,n,algoritmo,criterio,m);
    t->n = n; t->v = v; t->criterio = criterio;
    ok = algoritmo == 1 ? bubble_sort(v,n,sizeof *v,comparar_traco,t,m) :
         algoritmo == 2 ? merge_sort(v,n,sizeof *v,comparar_traco,t,m) :
         quick_sort(v,n,sizeof *v,comparar_traco,t,m);
    if (ok) fotografar(t);
    t->v = NULL;
    return ok;
}
