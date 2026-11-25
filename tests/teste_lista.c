/* teste_lista.c - P5/RQ07, Fase 2. Secao 15 do EP.
   Cormen 10.2 LIST-INSERT/LIST-DELETE/LIST-SEARCH: elos nas duas pontas. */
#include <string.h>
#include "lista.h"
#include "apoio.h"
typedef struct { int valores[8]; size_t n; } Visita;

/* Guarda sequencia de visita em ctx; sem retorno, O(1). */
static void guardar(int valor, void *ctx)
{
    Visita *v = ctx;
    if (v->n < 8) v->valores[v->n++] = valor;
}

/* Exercita operacoes e lista vazia; retorna codigo 0/1. O(n^2), n pequeno. */
int main(void)
{
    Lista *l = lista_criar();
    int v = -99;
    size_t pos = 99;
    Visita visita = {{0}, 0};
    FILE *f;
    char texto[80];
    verificar(l != NULL, "cria lista");
    if (l == NULL) return concluir("lista");
    verificar(lista_tamanho(l) == 0 && !lista_primeiro(l, &v) &&
              !lista_ultimo(l, &v) && v == -99, "vazia e consultas");
    verificar(!lista_remover_inicio(l, &v) && !lista_remover_fim(l, &v) &&
              !lista_remover_posicao(l, 0, &v) && !lista_remover_valor(l, 3),
              "remocoes em vazia recusadas");
    verificar(!lista_buscar(l, 3, &pos) && pos == 99, "busca ausente preserva saida");
    verificar(!lista_inserir_posicao(l, 1, 99), "posicao fora da lista recusada");
    verificar(lista_inserir_inicio(l, 2) && lista_inserir_inicio(l, 1) &&
              lista_inserir_fim(l, 4) && lista_inserir_posicao(l, 2, 3),
              "insere inicio, fim e meio");
    verificar(lista_tamanho(l) == 4 && lista_primeiro(l, &v) && v == 1 &&
              lista_ultimo(l, &v) && v == 4, "tamanho e pontas");
    verificar(lista_buscar(l, 3, &pos) && pos == 2 &&
              !lista_buscar(l, 99, &pos), "busca existente e inexistente");
    lista_percorrer(l, guardar, &visita);
    verificar(visita.n == 4 && visita.valores[0] == 1 &&
              visita.valores[1] == 2 && visita.valores[2] == 3 &&
              visita.valores[3] == 4, "percurso completo em ordem");
    f = tmpfile();
    verificar(f != NULL, "prepara impressao");
    if (f != NULL) {
        lista_imprimir(l, f); rewind(f);
        verificar(fgets(texto, sizeof texto, f) != NULL &&
                  strcmp(texto, "1 -> 2 -> 3 -> 4\n") == 0, "imprime ordem");
        fclose(f);
    }
    verificar(!lista_remover_inicio(l, NULL) &&
              !lista_remover_posicao(l, 4, &v) && lista_tamanho(l) == 4,
              "erros nao alteram lista");
    verificar(lista_remover_posicao(l, 1, &v) && v == 2, "remove meio");
    verificar(lista_remover_inicio(l, &v) && v == 1, "remove inicio");
    verificar(lista_remover_fim(l, &v) && v == 4 &&
              lista_ultimo(l, &v) && v == 3, "remove fim recompoe elo anterior");
    verificar(lista_remover_valor(l, 3) && lista_tamanho(l) == 0 &&
              !lista_primeiro(l, &v) && !lista_ultimo(l, &v), "remove ultimo no");
    verificar(lista_inserir_fim(l, 7) && lista_inserir_fim(l, 7) &&
              lista_remover_valor(l, 7) && lista_tamanho(l) == 1,
              "remove somente primeira ocorrencia repetida");
    verificar(lista_remover_fim(l, &v) && v == 7 &&
              lista_inserir_inicio(l, -5) && lista_remover_inicio(l, &v) &&
              v == -5 && lista_tamanho(l) == 0, "reutiliza lista apos esvaziar");
    verificar(!lista_inserir_inicio(NULL, 1) && !lista_buscar(NULL, 1, &pos) &&
              !lista_remover_fim(NULL, &v) && lista_tamanho(NULL) == 0, "NULL tratado");
    /* Destroi nao vazia para verificar liberacao de todos os nos no sanitizer. */
    verificar(lista_inserir_fim(l, 1) && lista_inserir_fim(l, 2), "prepara destruicao nao vazia");
    lista_destruir(l); lista_destruir(NULL);
    return concluir("lista");
}
