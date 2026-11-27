/* teste_avl.c - P9/RQ11/Fase 4.
   Cormen 12.2/12.3 BST, 13.2 rotacoes, Problema 13-3 AVL.
   Secao 15: quatro rotacoes, duplicata, busca e altura logaritmica. */
#include <string.h>
#include "avl.h"
#include "apoio.h"

/* Verifica recursivamente alturas e fatores, independente do verificador
   de producao. Retorna altura ou -1 em falha. O(n), base NULL=0. */
static int conferir(const NoAvl *no)
{
    int e, d;
    if (no == NULL) return 0;
    e = conferir(no->esq); d = conferir(no->dir);
    if (e < 0 || d < 0 || e-d < -1 || e-d > 1 ||
        avl_fator(no) != e-d || no->altura != 1+(e>d?e:d)) return -1;
    return 1+(e>d?e:d);
}

/* Testa eventos EE/DD/ED/DE e mil insercoes; retorna 0/1. O(n log n). */
int main(void)
{
    const int sequencias[4][3] = {{30,20,10},{10,20,30},{30,10,20},{10,30,20}};
    FILE *log = tmpfile();
    Avl *a;
    int tipo, i, ja, ok = 1;
    char texto[2048];
    verificar(log != NULL, "cria log de rotacoes");
    for (tipo = 0; tipo < 4; tipo++) {
        a = avl_criar(log);
        verificar(a != NULL && avl_verificar(a) && avl_altura(a) == 0, "AVL vazia valida");
        if (a == NULL) continue;
        for (i = 0; i < 3; i++)
            if (!avl_inserir(a, sequencias[tipo][i], i, &ja) || ja) ok = 0;
        verificar(ok && a->raiz != NULL && a->raiz->chave == 20 &&
                  a->rotacoes[tipo] == 1 && avl_verificar(a) && conferir(a->raiz) == 2,
                  "rotacao esperada gera raiz 20 e fatores validos");
        verificar(avl_buscar(a, 10) != NULL && avl_buscar(a, 999) == NULL,
                  "busca existente/inexistente");
        verificar(avl_inserir(a, 20, 99, &ja) && ja && a->n == 3 &&
                  avl_buscar(a, 20)->dado != 99, "duplicata preserva dado original");
        avl_destruir(a);
    }
    if (log != NULL) {
        size_t n;
        rewind(log); n = fread(texto, 1, sizeof texto-1, log); texto[n] = '\0';
        verificar(strstr(texto, "Rotacao dupla direita-esquerda perto do numero 10") != NULL &&
                  strstr(texto, "Rotacao dupla esquerda-direita perto do numero 30") != NULL,
                  "log informa rotacoes duplas e no");
        fclose(log);
    }
    a = avl_criar(NULL);
    verificar(a != NULL, "cria arvore para mil chaves");
    if (a != NULL) {
        for (i = 0; i < 1000; i++) if (!avl_inserir(a, i, i, &ja) || ja) ok = 0;
        /* 1.44*log2(1002) ~=14.35; altura inteira <=14 satisfaz o limite. */
        verificar(ok && a->n == 1000 && avl_altura(a) <= 14 &&
                  avl_verificar(a) && conferir(a->raiz) == avl_altura(a),
                  "1000 insercoes em ordem: limite AVL e fb -1/0/1 em todos os nos");
        for (i = 0; i < 1000; i++)
            if (avl_buscar(a, i) == NULL || avl_buscar(a, i)->dado != i) ok = 0;
        verificar(ok, "todas as mil chaves e dados preservados");
        log = tmpfile();
        if (log != NULL) {
            avl_imprimir(a, log); verificar(ftell(log) > 0, "imprime arvore de lado");
            fclose(log);
        } else verificar(0, "prepara impressao");
        avl_destruir(a);
    }
    verificar(!avl_inserir(NULL, 1, 0, &ja) && !avl_verificar(NULL) &&
              avl_buscar(NULL, 1) == NULL && avl_altura(NULL) == 0, "NULL tratado");
    avl_destruir(NULL);
    return concluir("avl");
}
