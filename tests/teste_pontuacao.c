/* Recompensas, previsao e observacao devem usar os algoritmos C originais. */
#include <string.h>
#include <stdlib.h>
#include "pontuacao.h"
#include "apoio.h"

/* Confere notas fixas, recusas, limites e ausencia de acumulacao por replay. */
static void recompensas(void)
{
    Pontuacao p; int i, total;
    const long c[3] = {100,20,20}; const int medidos[3] = {1,1,1};
    pontuacao_iniciar(&p);
    verificar(p.total == 0 && p.medalhas == 0,"partida vazia sem pontos nem medalhas");
    pontuacao_jogada(&p,0,1,1,8); pontuacao_jogada(&p,6,1,1,8);
    verificar(p.total == 0,"fase invalida nao pontua");
    for (i = 1; i <= 5; i++) pontuacao_jogada(&p,i,1,1,8);
    verificar(p.total == 2100 && p.medalhas == 9U,"cinco fases perfeitas dao bonus final e duas medalhas");
    total = p.total; pontuacao_jogada(&p,5,1,1,8);
    verificar(p.total == total,"repetir selo nao acumula pontos");
    pontuacao_corrida(&p,0,c,medidos);
    verificar(p.corrida == 0,"aposta invalida nao consome corrida");
    pontuacao_corrida(&p,3,c,medidos);
    verificar(p.total == total+150 && (p.medalhas&4U),"empate aceita qualquer vencedor e premia Corredor");
    pontuacao_corrida(&p,2,c,medidos);
    verificar(p.total == total+150,"corrida nao pode repetir bonus");
    for (i = 0; i < 5; i++) { p.respondido = 0; pontuacao_rotacao(&p,i != 4); }
    verificar(p.acertos == 4 && (p.medalhas&2U),"quatro previsoes certas dao Mestre da AVL");
    total=p.total; p.respondido=0; pontuacao_rotacao(&p,1);
    verificar(p.total==total && p.quiz==5,"limite de cinco perguntas");
    pontuacao_iniciar(&p);
    for(i=0;i<8;i++) pontuacao_jogada(&p,2,1,i==7,8);
    verificar(p.estrelas[1]==2,"triagem acima de sete movimentos perde uma estrela");
    pontuacao_jogada(&p,3,1,1,2);
    verificar(p.estrelas[2]==2,"pouca energia vale duas estrelas");
    for(i=0;i<3;i++) pontuacao_jogada(&p,1,0,0,8);
    pontuacao_jogada(&p,1,1,1,8);
    verificar(p.estrelas[0]==1,"tres recusas valem uma estrela");
    pontuacao_corrida(&p,1,c,medidos);
    verificar(p.corrida==-1 && !(p.medalhas&4U),"aposta errada nao concede bonus");
}

/* Previsao nao altera arvore original e coincide com insercao real. */
static void rotacoes(void)
{
    const int casos[5][3]={{30,20,10},{10,20,30},{30,10,20},{10,30,20},{20,10,30}};
    int i;
    verificar(prever_rotacao(NULL,10)==-2,"previsao recusa arvore ausente");
    for(i=0;i<5;i++) {
        Avl *a=avl_criar(NULL); int previsto, j, real=-1;
        verificar(a!=NULL,"cria arvore do desafio"); if(!a) return;
        verificar(prever_rotacao(a,10)==-1,"primeira chave nao gira");
        avl_inserir(a,casos[i][0],0,NULL); avl_inserir(a,casos[i][1],0,NULL);
        previsto=prever_rotacao(a,casos[i][2]);
        verificar(a->n==2 && avl_verificar(a),"previsao preserva forma e quantidade");
        verificar(prever_rotacao(a,casos[i][0])==-1,"duplicata nao gira");
        avl_inserir(a,casos[i][2],0,NULL);
        for(j=0;j<4;j++) if(a->rotacoes[j]) real=j;
        verificar(previsto==real && previsto==(i==4?-1:i),"previsao coincide com cada uma das quatro rotacoes ou nenhuma");
        avl_destruir(a);
    }
}

/* Mesmos dados, contadores e resultado; inclui vazio e corte de tamanho. */
static void tracos(void)
{
    static Traco t;
    Lote *l=lote_criar(41); int a, criterio;
    verificar(l && lote_gerar(l,41,42)==41,"gera lote para observar"); if(!l) return;
    lote_embaralhar(l,42);
    for(a=1;a<=3;a++) for(criterio=1;criterio<=4;criterio++) {
        Registro x[41],y[41]; Metricas m,n; int i;
        memcpy(x,l->itens,sizeof x); memcpy(y,x,sizeof y);
        verificar(ordenar_com_traco(x,40,a,criterio,&m,&t) && ordenar_registros(y,40,a,criterio,&n),"ordena pelos algoritmos reais");
        verificar(memcmp(x,y,40*sizeof *x)==0 && m.comparacoes==n.comparacoes && m.movimentos==n.movimentos,"traco preserva resultado e contadores");
        verificar(t.quantidade==m.comparacoes+1 && t.n==40,"uma fotografia por comparacao e uma final");
        for(i=0;i<40;i++) if(t.quadros[t.quantidade-1][i] != atoi(x[i].id+3)) break;
        verificar(i==40,"ultimo quadro coincide com resultado real");
    }
    { Metricas m; verificar(ordenar_com_traco(NULL,0,1,4,&m,&t) && t.quantidade==1,"traco vazio seguro");
      verificar(!ordenar_com_traco(l->itens,1,9,4,&m,&t),"algoritmo invalido recusado");
      verificar(ordenar_com_traco(l->itens,41,2,4,&m,&t) && t.quantidade==0,"lote grande sem traco"); }
    lote_destruir(l);
}

/* Executa contratos de recompensa e reutilizacao de algoritmos. */
int main(void) { recompensas(); rotacoes(); tracos(); return concluir("pontuacao"); }
