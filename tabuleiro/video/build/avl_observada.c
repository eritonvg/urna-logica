#define avl_altura vid_avl_altura
#define avl_buscar vid_avl_buscar
#define avl_criar vid_avl_criar
#define avl_destruir vid_avl_destruir
#define avl_fator vid_avl_fator
#define avl_imprimir vid_avl_imprimir
#define avl_inserir vid_avl_inserir
#define avl_verificar vid_avl_verificar
/* avl.c - P9/RQ11/Fase 4. Cormen 12.2/12.3 BST, 13.2 rotacoes,
   Problema 13-3 AVL. EE/DD/ED/DE descrevem o lado do desbalanceamento.
   Cada evento duplo conta em ED/DE, nao novamente como duas simples. */
#include <stdlib.h>
#include "tela.h"
#include "avl.h"
void video_rotacao(const char *,const NoAvl *);

/* Altura armazenada de um no, NULL=0; O(1). */
static int altura_no(const NoAvl *no) { return no == NULL ? 0 : no->altura; }

/* Recalcula altura a partir dos filhos validos; sem retorno, O(1). */
static void atualizar(NoAvl *no)
{
    int e = altura_no(no->esq), d = altura_no(no->dir);
    no->altura = 1 + (e > d ? e : d);
}

/* Fator do no (esquerda menos direita), NULL=0; O(1). */
int avl_fator(const NoAvl *no)
{
    return no == NULL ? 0 : altura_no(no->esq) - altura_no(no->dir);
}

/* LEFT-ROTATE: devolve nova raiz, preservando ordem BST. x->dir existe.
   O(1); primeiro atualiza raiz antiga, depois a nova. */
static NoAvl *esquerda(NoAvl *x)
{
    NoAvl *y = x->dir;
    video_rotacao("esquerda_antes",x);
    x->dir = y->esq; y->esq = x;
    atualizar(x); atualizar(y);
    video_rotacao("esquerda_depois",y);
    return y;
}

/* Espelho de LEFT-ROTATE; y->esq existe. Retorna nova raiz, O(1). */
static NoAvl *direita(NoAvl *y)
{
    NoAvl *x = y->esq;
    video_rotacao("direita_antes",y);
    y->esq = x->dir; x->dir = y;
    atualizar(y); atualizar(x);
    video_rotacao("direita_depois",x);
    return x;
}

/* Conta rebalanceamento e explica seu motivo no log opcional; O(1).
   Tipo e chave vieram do balanceamento real; nao decide rotacoes aqui. */
static void registrar(Avl *a, TipoRotacao tipo, long chave)
{
    static const char *nomes[] = {"simples a direita", "simples a esquerda",
        "dupla esquerda-direita", "dupla direita-esquerda"};
    static const char *motivos[] = {
        "A arvore ficou torta para a esquerda, entao girou para a direita.",
        "A arvore ficou torta para a direita, entao girou para a esquerda.",
        "O ramo esquerdo fez um cotovelo: girou a esquerda e depois a direita.",
        "O ramo direito fez um cotovelo: girou a direita e depois a esquerda."
    };
    a->rotacoes[tipo]++;
    if (a->log != NULL) {
        TELA_DIZER(a->log, "Rotacao %s perto do numero %ld.", nomes[tipo], chave);
        tela_linha(a->log,motivos[tipo]);
    }
}

/* Reequilibra raiz atualizada; retorna raiz nova, O(1). */
static NoAvl *balancear(Avl *a, NoAvl *no)
{
    int fb = avl_fator(no);
    if (fb > 1) {
        if (avl_fator(no->esq) < 0) {
            registrar(a, AVL_ED, no->chave);
            video_rotacao("ed_antes",no);
            no->esq = esquerda(no->esq);
            video_rotacao("ed_meio",no);
        } else registrar(a, AVL_EE, no->chave);
        return direita(no);
    }
    if (fb < -1) {
        if (avl_fator(no->dir) > 0) {
            registrar(a, AVL_DE, no->chave);
            no->dir = direita(no->dir);
        } else registrar(a, AVL_DD, no->chave);
        return esquerda(no);
    }
    return no;
}

/* TREE-INSERT recursivo mais BALANCE; base NULL aloca folha.
   *ok=0 em erro, *repetido=1 se chave existe. Retorna raiz, O(log n).
   Nao altera ancestrais enquanto a folha nao tiver sido alocada. */
static NoAvl *inserir(Avl *a, NoAvl *no, long chave, int dado, int *ok, int *repetido)
{
    NoAvl *filho;
    if (no == NULL) {
        no = malloc(sizeof *no);
        if (no == NULL) { *ok = 0; return NULL; }
        no->chave = chave; no->dado = dado; no->altura = 1;
        no->esq = no->dir = NULL; a->n++;
        return no;
    }
    if (chave == no->chave) { *repetido = 1; return no; }
    if (chave < no->chave) {
        filho = inserir(a, no->esq, chave, dado, ok, repetido);
        if (!*ok) return no;
        no->esq = filho;
    } else {
        filho = inserir(a, no->dir, chave, dado, ok, repetido);
        if (!*ok) return no;
        no->dir = filho;
    }
    atualizar(no);
    return balancear(a, no);
}

/* Cria AVL vazia com log emprestado opcional; dono/NULL, O(1). */
Avl *avl_criar(FILE *log)
{
    Avl *a = malloc(sizeof *a);
    int i;
    if (a == NULL) return NULL;
    a->raiz = NULL; a->n = 0; a->log = log;
    for (i = 0; i < 4; i++) a->rotacoes[i] = 0;
    return a;
}

/* Interface de insercao; duplicata e sucesso com flag, O(log n). */
int avl_inserir(Avl *a, long chave, int dado, int *ja_existia)
{
    int ok = 1, repetido = 0;
    if (ja_existia != NULL) *ja_existia = 0;
    if (a == NULL) return 0;
    a->raiz = inserir(a, a->raiz, chave, dado, &ok, &repetido);
    if (ja_existia != NULL) *ja_existia = repetido;
    return ok;
}

/* TREE-SEARCH iterativo; retorna no emprestado ou NULL, O(log n). */
const NoAvl *avl_buscar(const Avl *a, long chave)
{
    const NoAvl *no = a == NULL ? NULL : a->raiz;
    while (no != NULL && no->chave != chave)
        no = chave < no->chave ? no->esq : no->dir;
    return no;
}

/* Altura da AVL; NULL/vazia=0, O(1). */
int avl_altura(const Avl *a) { return a == NULL ? 0 : altura_no(a->raiz); }

/* Pos-ordem de liberacao; base NULL encerra, O(n), sem retorno. */
static void liberar(NoAvl *no)
{
    if (no == NULL) return;
    liberar(no->esq); liberar(no->dir); free(no);
}

/* Libera arvore mas nao log emprestado; NULL permitido, O(n). */
void avl_destruir(Avl *a)
{
    if (a == NULL) return;
    liberar(a->raiz); free(a);
}

/* Verificador recursivo de BST/alturas/fatores. Retorna altura ou -1.
   Limites sao nos ancestrais (sem sentinelas LONG_MIN/MAX); O(n). */
static int verificar_no(const NoAvl *no, const NoAvl *min, const NoAvl *max,
                        size_t *contagem)
{
    int e, d, h;
    if (no == NULL) return 0;
    if ((min != NULL && no->chave <= min->chave) ||
        (max != NULL && no->chave >= max->chave)) return -1;
    e = verificar_no(no->esq, min, no, contagem);
    d = verificar_no(no->dir, no, max, contagem);
    if (e < 0 || d < 0 || e-d < -1 || e-d > 1) return -1;
    h = 1 + (e > d ? e : d);
    if (no->altura != h) return -1;
    (*contagem)++;
    return h;
}

/* Confere invariante completo e contagem; 1/0, O(n). */
int avl_verificar(const Avl *a)
{
    size_t n = 0;
    return a != NULL && verificar_no(a->raiz, NULL, NULL, &n) >= 0 && n == a->n;
}

/* Imprime subarvore de lado; NULL base, O(n*h) caracteres, sem retorno. */
static void imprimir_no(const NoAvl *no, int nivel, FILE *saida)
{
    if (no == NULL) return;
    imprimir_no(no->dir, nivel+1, saida);
    TELA_DIZER(saida, "%*s%ld (altura %d, equilibrio %+d)",nivel < 8 ? nivel*4 : 32,"",no->chave,no->altura,avl_fator(no));
    imprimir_no(no->esq, nivel+1, saida);
}

/* Mostra Arvore AVL de lado e ensina a leitura; NULL no-op, O(n*h). */
void avl_imprimir(const Avl *a, FILE *saida)
{
    if (a != NULL && saida != NULL) {
        tela_caixa(saida,"ARVORE AVL - COMO LER O DESENHO",
            "A raiz e o numero mais a esquerda. Imagine virar o papel.\n"
            "Acima ficam numeros maiores; abaixo ficam numeros menores.\n"
            "Altura conta niveis. Equilibrio = altura esquerda menos direita.\n"
            "Como figurinhas em ordem: cada numero tem seu lugar.");
        if (a->raiz == NULL) tela_linha(saida,"Arvore vazia. Experimente colocar 10, depois 20 e 30.");
        imprimir_no(a->raiz, 0, saida);
    }
}
