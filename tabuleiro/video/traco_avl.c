#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include "avl.h"

Avl *vid_avl_criar(FILE *);
int vid_avl_inserir(Avl *,long,int,int *);
int vid_avl_verificar(const Avl *);
void vid_avl_destruir(Avl *);
static int eventos;

static void arvore(const NoAvl *n)
{
    if(!n) { printf("null"); return; }
    printf("{\"chave\":%ld,\"esq\":",n->chave);arvore(n->esq);
    printf(",\"dir\":");arvore(n->dir);printf("}");
}

void video_rotacao(const char *fase,const NoAvl *n)
{
    printf("%s{\"fase\":\"%s\",\"arvore\":",eventos++?",":"",fase);
    arvore(n);printf("}");
}

static int igual(const NoAvl *a,const NoAvl *b)
{
    if(!a || !b) return a==b;
    return a->chave==b->chave && a->altura==b->altura &&
           igual(a->esq,b->esq) && igual(a->dir,b->dir);
}

int main(int argc,char **argv)
{
    Avl *a,*b;int i,falhas=0;
    if(argc!=4) return 2;
    a=vid_avl_criar(NULL);b=avl_criar(NULL);
    if(!a || !b) { vid_avl_destruir(a);avl_destruir(b);return 2; }
    printf("{\"rotacoes\":[");
    for(i=1;i<argc;i++) {
        char *fim;long chave;
        errno=0;chave=strtol(argv[i],&fim,10);
        if(errno==ERANGE || fim==argv[i] || *fim) {
            vid_avl_destruir(a);avl_destruir(b);return 2;
        }
        if(!vid_avl_inserir(a,chave,0,NULL) || !avl_inserir(b,chave,0,NULL) ||
           !vid_avl_verificar(a) || !avl_verificar(b) || !igual(a->raiz,b->raiz)) falhas++;
    }
    printf("],\"final\":");arvore(a->raiz);printf(",\"falhas\":%d}\n",falhas);
    vid_avl_destruir(a);avl_destruir(b);
    return falhas?1:0;
}
