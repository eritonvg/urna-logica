/* Gabaritos calculados pelos modulos C do EP. A copia instrumentada de
   ordenacao.c recebe somente observadores; a original valida cada resultado. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "instrumentacao.h"
#include "avl.h"
#include "fila.h"
#include "pilha.h"

typedef struct { int valor; char letra; } Peca;
typedef struct {
    char tipo[20]; Peca v[4], pivo; int p,q,r; long comparacoes,trocas,mesmo;
} Evento;
static Evento eventos[32];
static int neventos, falhas, validadas;
static long trocas, mesmo;
static long comparacoes_lotes[15][3];
int tab_bubble_sort(void *,int,size_t,Comparador,void *,Metricas *);
int tab_merge_sort(void *,int,size_t,Comparador,void *,Metricas *);
int tab_quick_sort(void *,int,size_t,Comparador,void *,Metricas *);

/* Registra a chamada real de trocar, inclusive auto-troca de Lomuto. */
void tab_troca(const void *a,const void *b) { trocas++; mesmo += a==b; }

/* Copia um estado produzido pelo algoritmo C, depois do passo indicado. */
void tab_evento(const char *tipo,const void *v,int p,int q,int r,
                const void *pivo,const Metricas *m)
{
    Evento *e;
    if(neventos>=32) { falhas++; return; }
    e=&eventos[neventos++]; memset(e,0,sizeof *e);
    snprintf(e->tipo,sizeof e->tipo,"%s",tipo); memcpy(e->v,v,sizeof e->v);
    e->p=p; e->q=q; e->r=r; if(pivo) e->pivo=*(const Peca *)pivo;
    e->comparacoes=m->comparacoes; e->trocas=trocas; e->mesmo=mesmo;
}

/* Compara so os valores: as letras permitem observar empates e estabilidade. */
static int comparar(const void *a,const void *b,void *ctx)
{
    const Peca *x=a,*y=b; (void)ctx;
    return (x->valor>y->valor)-(x->valor<y->valor);
}
static void pecas(FILE *f,const Peca *v,int n)
{
    int i; fprintf(f,"[");
    for(i=0;i<n;i++) fprintf(f,"%s\"%d%c\"",i?",":"",v[i].valor,v[i].letra);
    fprintf(f,"]");
}
static void inteiros(FILE *f,const int *v,int n)
{
    int i; fprintf(f,"["); for(i=0;i<n;i++) fprintf(f,"%s%d",i?",":"",v[i]); fprintf(f,"]");
}

/* Executa a variante instrumentada e a original no mesmo lote e confere
   inclusive identidade das fichas empatadas, comparacoes e movimentos. */
static void ordenacao(FILE *f,int algoritmo,int numero,const int entrada[4])
{
    Peca a[4],b[4]; Metricas m,n; int i,ok,igual=1;
    const char *tipos[]={"","Bubble","Merge","Quick"};
    for(i=0;i<4;i++) { a[i].valor=entrada[i]; a[i].letra=(char)('A'+i); }
    memcpy(b,a,sizeof a); neventos=0; trocas=mesmo=0;
    ok=algoritmo==1?tab_bubble_sort(a,4,sizeof *a,comparar,NULL,&m):
       algoritmo==2?tab_merge_sort(a,4,sizeof *a,comparar,NULL,&m):
                    tab_quick_sort(a,4,sizeof *a,comparar,NULL,&m);
    ok &= algoritmo==1?bubble_sort(b,4,sizeof *b,comparar,NULL,&n):
          algoritmo==2?merge_sort(b,4,sizeof *b,comparar,NULL,&n):
                       quick_sort(b,4,sizeof *b,comparar,NULL,&n);
    for(i=0;i<4;i++) {
        if(a[i].valor!=b[i].valor || a[i].letra!=b[i].letra ||
           (i>0 && a[i-1].valor>a[i].valor)) igual=0;
    }
    if(!ok || !igual || m.comparacoes!=n.comparacoes || m.movimentos!=n.movimentos) falhas++;
    else validadas++;
    comparacoes_lotes[numero-1][algoritmo-1]=m.comparacoes;
    fprintf(f,"{\"id\":\"%c%02d\",\"tipo\":\"%s\",\"entrada\":",tipos[algoritmo][0],numero,tipos[algoritmo]);
    for(i=0;i<4;i++) { b[i].valor=entrada[i]; b[i].letra=(char)('A'+i); }
    pecas(f,b,4); fprintf(f,",\"final\":"); pecas(f,a,4);
    fprintf(f,",\"comparacoes\":%ld,\"movimentos\":%ld,\"trocas\":%ld,\"auto_trocas\":%ld,\"eventos\":[",m.comparacoes,m.movimentos,trocas,mesmo);
    for(i=0;i<neventos;i++) {
        Evento *e=&eventos[i];
        fprintf(f,"%s{\"tipo\":\"%s\",\"p\":%d,\"q\":%d,\"r\":%d,\"pivo\":",i?",":"",e->tipo,e->p,e->q,e->r);
        if(e->pivo.letra) fprintf(f,"\"%d%c\"",e->pivo.valor,e->pivo.letra); else fprintf(f,"null");
        fprintf(f,",\"vetor\":"); pecas(f,e->v,4);
        fprintf(f,",\"comparacoes\":%ld,\"trocas\":%ld,\"auto_trocas\":%ld}",e->comparacoes,e->trocas,e->mesmo);
    }
    fprintf(f,"]}");
}

/* Exporta a forma exata da arvore, nao apenas sua sequencia ordenada. */
static void arvore(FILE *f,const NoAvl *n)
{
    if(!n) { fprintf(f,"null"); return; }
    fprintf(f,"{\"chave\":%ld,\"esq\":",n->chave); arvore(f,n->esq);
    fprintf(f,",\"dir\":"); arvore(f,n->dir); fprintf(f,"}");
}
static void avl(FILE *f,int numero,const int *chaves,int n)
{
    Avl *a=avl_criar(NULL); int i,j; unsigned long antes[4];
    if(!a) { fprintf(stderr,"Sem memoria AVL\n"); exit(2); }
    fprintf(f,"{\"id\":\"A%02d\",\"tipo\":\"AVL\",\"entrada\":",numero); inteiros(f,chaves,n);
    fprintf(f,",\"insercoes\":[");
    for(i=0;i<n;i++) {
        int repetida=0,rotacao=-1;
        memcpy(antes,a->rotacoes,sizeof antes);
        if(!avl_inserir(a,chaves[i],0,&repetida) || !avl_verificar(a)) falhas++;
        for(j=0;j<4;j++) if(antes[j]!=a->rotacoes[j]) rotacao=j;
        if(!avl_buscar(a,chaves[i])) falhas++;
        fprintf(f,"%s{\"chave\":%d,\"rotacao\":%d,\"repetida\":%d,\"arvore\":",i?",":"",chaves[i],rotacao,repetida);
        arvore(f,a->raiz); fprintf(f,"}");
    }
    fprintf(f,"],\"arvore\":"); arvore(f,a->raiz); fprintf(f,"}"); avl_destruir(a); validadas++;
}

/* As quatro evidencias sao enfileiradas e cada operacao usa fila/pilha do EP.
   Codigo 1: fila->pilha; 2: pilha->saida; 3: fila->saida; 4: pilha->fila. */
static void triagem(FILE *f,int numero,const int *ordem,const int *ops,int n)
{
    Fila *q=fila_criar(1); Pilha *p=pilha_criar(1); int i,x,saida[8],ns=0;
    if(!q || !p) exit(2);
    for(i=0;i<4;i++) if(!fila_enqueue(q,ordem[i])) falhas++;
    fprintf(f,"{\"id\":\"T%02d\",\"tipo\":\"Triagem\",\"entrada\":",numero); inteiros(f,ordem,4);
    fprintf(f,",\"operacoes\":"); inteiros(f,ops,n); fprintf(f,",\"passos\":[");
    for(i=0;i<n;i++) {
        int ok=0,j,estado[8],tam;
        if(ops[i]==1 && fila_dequeue(q,&x)) ok=pilha_push(p,x);
        if(ops[i]==2 && pilha_pop(p,&x)) { saida[ns++]=x; ok=1; }
        if(ops[i]==3 && fila_dequeue(q,&x)) { saida[ns++]=x; ok=1; }
        if(ops[i]==4 && pilha_pop(p,&x)) ok=fila_enqueue(q,x);
        if(!ok) falhas++;
        if(fila_tamanho(q)+pilha_tamanho(p)+(size_t)ns!=4) falhas++;
        fprintf(f,"%s{\"fila\":",i?",":""); tam=(int)fila_tamanho(q);
        for(j=0;j<tam;j++) if(!fila_consultar(q,(size_t)j,&estado[j])) falhas++;
        inteiros(f,estado,tam); fprintf(f,",\"pilha_base_topo\":"); tam=(int)pilha_tamanho(p);
        for(j=0;j<tam;j++) if(!pilha_consultar(p,(size_t)j,&estado[j])) falhas++;
        inteiros(f,estado,tam); fprintf(f,",\"saida\":"); inteiros(f,saida,ns); fprintf(f,"}");
    }
    fprintf(f,"]}"); fila_destruir(q); pilha_destruir(p); validadas++;
}

static void duelos(FILE *f)
{
    int i,a,b,exclusivas[3]={0,0,0},compartilhadas[3]={0,0,0},empates=0;
    fprintf(f,",\"lotes\":[");
    for(i=0;i<15;i++) {
        long minimo=comparacoes_lotes[i][0]; int n=0;
        for(a=1;a<3;a++) if(comparacoes_lotes[i][a]<minimo) minimo=comparacoes_lotes[i][a];
        for(a=0;a<3;a++) if(comparacoes_lotes[i][a]==minimo) n++;
        if(n>1) empates++;
        fprintf(f,"%s{\"id\":\"L%02d\",\"resultados\":[\"B%02d\",\"M%02d\",\"Q%02d\"],\"melhores\":[",i?",":"",i+1,i+1,i+1,i+1);
        b=0;
        for(a=0;a<3;a++) if(comparacoes_lotes[i][a]==minimo) {
            fprintf(f,"%s%d",b++?",":"",a);
            if(n==1) exclusivas[a]++; else compartilhadas[a]++;
        }
        fprintf(f,"],\"confrontos\":[");
        for(a=0;a<3;a++) for(b=0;b<3;b++) {
            long dif=comparacoes_lotes[i][a]-comparacoes_lotes[i][b];
            long dano=dif<0?-dif:dif;
            fprintf(f,"%s{\"a\":%d,\"b\":%d,\"vencedor\":%d,\"dano_a\":%ld,\"dano_b\":%ld,\"dano_por_erro\":%ld}",a||b?",":"",a,b,dif<0?1:dif>0?2:0,dif>0?dano:0,dif<0?dano:0,dano?dano:1);
        }
        fprintf(f,"]}");
    }
    fprintf(f,"],\"vencedores\":{\"exclusivas\":");inteiros(f,exclusivas,3);
    fprintf(f,",\"compartilhadas\":");inteiros(f,compartilhadas,3);
    fprintf(f,",\"lotes_empatados\":%d}",empates);
    printf("VENCEDORES C (15 lotes; todos corretos; menor numero de comparacoes):\n");
    printf("Algoritmo | Vitorias exclusivas | Primeiro lugar compartilhado\n");
    for(a=0;a<3;a++) printf("%s | %d | %d\n",a==0?"Bubble":a==1?"Merge":"Quick",exclusivas[a],compartilhadas[a]);
    printf("Lotes com empate no primeiro lugar: %d. Bubble mantido sem parada antecipada.\n",empates);
    {
        long dano=comparacoes_lotes[0][0]-comparacoes_lotes[0][1];
        if(dano<1) dano=1;
        fprintf(f,",\"exemplo_duelo\":{\"lote\":\"L01\",\"ana_algoritmo\":1,\"beto_algoritmo\":0,\"ana_pv_antes\":20,\"beto_pv_antes\":20,\"ana_pv_ajustado\":16,\"beto_pv_ajustado\":20,\"comparacoes_ana\":%ld,\"comparacoes_beto\":%ld,\"dano_beto\":%ld,\"ana_pv_depois\":16,\"beto_pv_depois\":%ld,\"bonus_beto\":1}",comparacoes_lotes[0][1],comparacoes_lotes[0][0],dano,20-dano);
    }
}

/* Sorte e azar sao cartas editoriais: nao fingem ter gabarito algoritmico. */
int main(int argc,char **argv)
{
    static const int vetores[15][4]={{7,3,9,1},{1,3,7,9},{9,7,3,1},{4,2,4,1},{2,2,1,1},{5,5,5,5},{8,1,6,3},{3,9,2,7},{6,4,1,8},{9,2,5,4},{1,8,3,6},{7,6,5,4},{3,1,3,2},{2,9,9,1},{4,3,2,1}};
    static const int chaves[12][4]={{3,2,1,0},{1,2,3,0},{3,1,2,0},{1,3,2,0},{2,1,3,0},{4,3,2,1},{1,2,3,4},{4,2,3,1},{1,4,2,3},{4,2,6,5},{2,1,3,1},{5,3,4,2}};
    static const int operacoes[3][8]={{1,1,2,3,2,3,0,0},{1,1,1,1,2,2,2,2},{1,4,3,3,1,2,3,0}};
    static const int quantops[3]={6,8,7};
    static const char *sorte[12]={
        "Pista amiga! No seu próximo desafio, você pode pedir uma dica ao adversário.",
        "Vento a favor! Avance 2 casas, sem ativar a casa de chegada.",
        "Lupa emprestada! No próximo desafio, o adversário explica o primeiro passo. Depois você continua.",
        "Troca de ideias! Se errar o próximo desafio, tente mais uma vez antes da conferência final.",
        "Atalho de Verídia! Avance 3 casas, sem ativar a casa de chegada.",
        "Equipe unida! Os dois jogadores podem treinar juntos uma carta, sem ganhar selo.",
        "Papelada misturada! Volte 2 casas, sem ativar a casa de chegada.",
        "Fila do lanche! Perca o próximo turno; use esse tempo para observar o colega.",
        "Chuva em Verídia! Volte 3 casas, sem ativar a casa de chegada.",
        "Mesa em revisão! No próximo desafio, explique também por que fez cada passo.",
        "Pausa para respirar! Perca o próximo turno. Seus selos continuam com você.",
        "Sem pressa! No próximo turno ande apenas 1 casa, sem rolar o dado."};
    FILE *f; int a,i,j,ordem[4];
    if(argc!=2 || !(f=fopen(argv[1],"w"))) { fprintf(stderr,"Uso: cartas saida.json\n"); return 2; }
    fprintf(f,"{\"versao\":1,\"cartas\":[");
    for(a=1;a<=3;a++) for(i=0;i<15;i++) { if(a!=1 || i) fprintf(f,","); ordenacao(f,a,i+1,vetores[i]); }
    for(i=0;i<12;i++) {
        for(j=0;j<4;j++) ordem[j]=1+(j+i)%6;
        fprintf(f,","); triagem(f,i+1,ordem,operacoes[i%3],quantops[i%3]);
    }
    for(i=0;i<12;i++) { fprintf(f,","); avl(f,i+1,chaves[i],i<5?3:4); }
    for(i=0;i<12;i++) fprintf(f,",{\"id\":\"S%02d\",\"tipo\":\"Sorte\",\"texto\":\"%s\"}",i+1,sorte[i]);
    fprintf(f,"]");duelos(f);
    fprintf(f,",\"validadas\":%d,\"falhas\":%d}\n",validadas,falhas);
    if(fclose(f)) return 2;
    printf("DADOS C: 15 lotes x 3 algoritmos, 12 Triagem, 12 AVL e 12 Sorte/Azar; 135 confrontos calculados.\n");
    printf("VALIDACAO C: %d desafios; %d falhas. 45 ordenacoes identicas ao C original (fichas, comparacoes e movimentos).\n",validadas,falhas);
    return falhas?1:0;
}
