/* avl.h - P9/RQ11, Fase 4 e visitados do solver.
   Cormen 12.2/12.3 TREE-SEARCH/TREE-INSERT, 13.2 LEFT-ROTATE e espelho,
   Problema 13-3 AVL (altura logaritmica). Campos publicos so para consulta. */
#ifndef AVL_H
#define AVL_H
#include <stdio.h>
typedef struct NoAvl {
    long chave;
    int dado, altura;
    struct NoAvl *esq, *dir;
} NoAvl;
typedef enum { AVL_EE, AVL_DD, AVL_ED, AVL_DE } TipoRotacao;
typedef struct {
    NoAvl *raiz;
    size_t n;
    unsigned long rotacoes[4]; /* eventos por tipo; dupla conta um evento */
    FILE *log; /* emprestado: caller abre/fecha; NULL desliga mensagens */
} Avl;
/* Cria vazia, log opcional emprestado; dono/NULL, O(1). */
Avl *avl_criar(FILE *log);
/* Libera nos/descritor, nao fecha log; NULL permitido; O(n). */
void avl_destruir(Avl *a);
/* Insere chave e dado int (-1 pode significar ausente). Retorna 1 sucesso,
   incluindo duplicata; 0 NULL/memoria. *ja_existia (opcional)=1 so duplicata.
   Duplicata preserva dado original. O(log n) tempo/pilha. */
int avl_inserir(Avl *a, long chave, int dado, int *ja_existia);
/* Retorna no emprestado ou NULL; O(log n). */
const NoAvl *avl_buscar(const Avl *a, long chave);
/* Altura da arvore, vazia/NULL=0, folha=1. O(1). */
int avl_altura(const Avl *a);
/* Altura(esq)-altura(dir), NULL=0. O(1). */
int avl_fator(const NoAvl *no);
/* Verifica BST estrita, alturas armazenadas, contagem e fatores -1..1.
   Retorna 1 valido (inclusive vazia), 0 invalido/NULL. O(n), pilha O(h). */
int avl_verificar(const Avl *a);
/* Imprime de lado direita-raiz-esquerda com chave(h,fb); NULL no-op.
   O(n*h) caracteres incluindo recuos, pilha O(h). */
void avl_imprimir(const Avl *a, FILE *saida);
#endif
