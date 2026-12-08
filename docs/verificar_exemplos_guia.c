/* Evidencias executaveis dos exemplos do guia; nao integra o jogo. */
#include <stdio.h>
#include <string.h>
#include "ordenacao.h"
#include "busca.h"
#include "triagem.h"
#include "fila.h"
#include "pilha.h"
#include "lista.h"

typedef struct {
    const int (*quadros)[4];
    int *vetor, n, indice, erro;
} TracoExemplo;

static int comparar(const void *a, const void *b, void *ctx)
{
    int x = *(const int *)a, y = *(const int *)b;
    TracoExemplo *t = ctx;
    if (t != NULL) {
        if (t->indice >= t->n || memcmp(t->vetor,t->quadros[t->indice],4*sizeof(int))) t->erro = 1;
        t->indice++;
    }
    return (x > y) - (x < y);
}

static int estruturas(void)
{
    Fila *f = fila_criar(3);
    Pilha *p = pilha_criar(2);
    Lista *l = lista_criar();
    Avl *a = avl_criar(NULL);
    int i, valor = 123, ok = 0, repetido;
    size_t pos;
    if (!f || !p || !l || !a) goto fim;
    if (fila_dequeue(f,&valor) || pilha_pop(p,&valor) || lista_remover_posicao(l,0,&valor) ||
        valor != 123 || fila_enqueue(NULL,10) || pilha_push(NULL,10) || avl_inserir(NULL,10,0,NULL)) goto fim;
    for (i = 10; i <= 30; i += 10)
        if (!fila_enqueue(f,i) || !pilha_push(p,i)) goto fim;
    if (!fila_dequeue(f,&valor) || valor != 10 || !fila_enqueue(f,40)) goto fim;
    for (i = 0; i < 3; i++)
        if (!fila_consultar(f,(size_t)i,&valor) || valor != 20+i*10) goto fim;
    if (!fila_enqueue(f,50) || fila_tamanho(f) != 4 || fila_tamanho_max(f) != 4) goto fim;
    for (i = 20; i <= 50; i += 10)
        if (!fila_dequeue(f,&valor) || valor != i) goto fim;
    if (!fila_vazia(f) || !pilha_topo(p,&valor) || valor != 30 || pilha_tamanho(p) != 3) goto fim;
    for (i = 30; i >= 10; i -= 10)
        if (!pilha_pop(p,&valor) || valor != i) goto fim;
    if (!pilha_vazia(p) || pilha_tamanho_max(p) != 3) goto fim;
    if (!lista_inserir_fim(l,10) || !lista_inserir_fim(l,30) || !lista_inserir_posicao(l,1,20) ||
        lista_tamanho(l) != 3 || !lista_buscar(l,20,&pos) || pos != 1 ||
        !lista_remover_posicao(l,1,&valor) || valor != 20 || lista_tamanho(l) != 2 ||
        !lista_primeiro(l,&valor) || valor != 10 || !lista_ultimo(l,&valor) || valor != 30) goto fim;
    if (!lista_remover_posicao(l,0,&valor) || !lista_remover_posicao(l,0,&valor) || lista_tamanho(l)) goto fim;
    if (!avl_verificar(a)) goto fim;
    for (i = 10; i <= 30; i += 10) if (!avl_inserir(a,i,0,NULL)) goto fim;
    if (!avl_verificar(a) || a->raiz->chave != 20 || a->raiz->esq->chave != 10 ||
        a->raiz->dir->chave != 30 || a->raiz->altura != 2 || a->rotacoes[AVL_DD] != 1 ||
        !avl_inserir(a,20,999,&repetido) || !repetido || a->n != 3 || a->raiz->dado != 0) goto fim;
    avl_destruir(a); a = avl_criar(NULL);
    if (!a || !avl_inserir(a,30,0,NULL) || !avl_inserir(a,10,0,NULL) || !avl_inserir(a,20,0,NULL) ||
        !avl_verificar(a) || a->raiz->chave != 20 || a->raiz->esq->chave != 10 ||
        a->raiz->dir->chave != 30 || a->rotacoes[AVL_ED] != 1 || a->rotacoes[AVL_EE] ||
        a->rotacoes[AVL_DD] || a->rotacoes[AVL_DE]) goto fim;
    ok = 1;
fim:
    fila_destruir(f); pilha_destruir(p); lista_destruir(l); avl_destruir(a);
    return ok;
}

int main(void)
{
    const long cmp[] = {6,5,5}, mov[] = {12,16,11};
    const int alvo[] = {2,4,1,6}, itens[] = {1,2,3,4,1,5,6};
    const AcaoTriagem acoes[] = {GUARDAR,ACEITAR,DESCARTAR,ACEITAR,RECUPERAR,DESCARTAR,ACEITAR};
    const char *nomes[] = {"Bubble","Merge","Quick"};
    Estado e = {2,0,5};
    Grafo *g;
    Triagem *t;
    int a;
    if (!estruturas()) return 1;
    puts("ESTRUTURAS: fila circular e crescimento; pilha; lista; AVL DD/ED; vazio/erros/duplicata; OK.");
    if (chave_estado(e) != 502) return 1;
    e.pistas = 1;
    if (chave_estado(e) != 10502) return 1;
    puts("CHAVES: 502 e 10502; OK.");
    {
        Metricas m;
        if (!bubble_sort(NULL,0,sizeof(int),comparar,NULL,&m) || m.comparacoes || m.movimentos ||
            !merge_sort(NULL,0,sizeof(int),comparar,NULL,&m) ||
            !quick_sort(NULL,0,sizeof(int),comparar,NULL,&m) ||
            bubble_sort(NULL,1,sizeof(int),comparar,NULL,&m) ||
            merge_sort(NULL,-1,sizeof(int),comparar,NULL,&m) ||
            quick_sort(NULL,0,0,comparar,NULL,&m)) return 1;
        puts("SORTS: vazio aceito; argumentos invalidos recusados; OK.");
    }
    for (a = 0; a < 3; a++) {
        static const int quadros[3][6][4] = {
            {{7,3,9,1},{7,3,1,9},{7,1,3,9},{1,7,3,9},{1,7,3,9},{1,3,7,9}},
            {{7,3,9,1},{3,7,9,1},{3,7,1,9},{3,7,1,9},{3,7,1,9}},
            {{7,3,9,1},{7,3,9,1},{7,3,9,1},{1,3,9,7},{1,3,9,7}}
        };
        int v[] = {7,3,9,1}, ordenado[] = {1,3,7,9};
        TracoExemplo traco = {quadros[a],v,(int)cmp[a],0,0};
        Metricas m;
        int ok = a == 0 ? bubble_sort(v,4,sizeof(int),comparar,&traco,&m) :
                 a == 1 ? merge_sort(v,4,sizeof(int),comparar,&traco,&m) :
                          quick_sort(v,4,sizeof(int),comparar,&traco,&m);
        if (!ok || memcmp(v,ordenado,sizeof v) || m.comparacoes != cmp[a] || m.movimentos != mov[a] ||
            traco.erro || traco.indice != traco.n) return 1;
        printf("%s: %ld comparacoes; %ld movimentos; OK.\n",nomes[a],m.comparacoes,m.movimentos);
    }
    puts("ESTADOS: 16 vetores intermediarios conferidos antes das comparacoes do C; OK.");
    t = triagem_criar(alvo,4);
    if (!t) return 1;
    for (a = 0; a < 7; a++) {
        const int frentes[] = {2,3,4,5,5,6,0}, topos[] = {1,1,1,1,0,0,0}, proximas[] = {2,4,4,1,6,6,0};
        int frente, topo, proxima;
        if (!triagem_fazer(t,acoes[a],itens[a],NULL,0)) { triagem_destruir(t); return 1; }
        triagem_consultar(t,&frente,&topo,&proxima);
        if (frente != frentes[a] || topo != topos[a] || proxima != proximas[a]) { triagem_destruir(t); return 1; }
    }
    a = triagem_concluida(t);
    triagem_destruir(t);
    if (!a) return 1;
    puts("TRIAGEM: 2,1,4,1,3,4,1; alvo concluido; OK.");
    g = grafo_cenario(1);
    if (!g) return 1;
    for (a = 0; a < 3; a++) {
        const int caminhos[3][8] = {{0,2,4,2,3,5},{0,1,0,2,4,2,3,5},{0,1,0,2,4,2,3,5}};
        int n = a == 0 ? 6 : 8;
        int i;
        ResultadoBusca *r = busca_executar(g,(MetodoBusca)a);
        if (!r || !r->encontrou || !validar_caminho(g,r->caminho,r->n_caminho,NULL,NULL,0)) {
            busca_destruir(r); grafo_destruir(g); return 1;
        }
        if (r->n_caminho != n || memcmp(r->caminho,caminhos[a],(size_t)n*sizeof(int)) ||
            r->metricas.comprimento != n-1 || r->metricas.energia_gasta != n-1) {
            busca_destruir(r); grafo_destruir(g); return 1;
        }
        printf("MAPA A-H metodo%d: ",a);
        for (i = 0; i < r->n_caminho; i++) printf("%s%s",i ? "-" : "",g->vertices[r->caminho[i]].letra);
        printf("; passos%d; energia%d; OK.\n",r->metricas.comprimento,8-r->metricas.energia_gasta);
        busca_destruir(r);
    }
    grafo_destruir(g);
    puts("EXEMPLOS: 0 divergencias com o C original.");
    return 0;
}
