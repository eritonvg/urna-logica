/* teste_ordenacao.c - P2/RQ04/Fase 1 e genericidade RQ13.
   Secao 15 EP: vazio, unitario, ordenado, invertido, repetidos, chave composta.
   Cormen 2-2 BUBBLESORT, 2.3 MERGE/MERGE-SORT, 7.1 PARTITION/QUICKSORT. */
#include <string.h>
#include "ordenacao.h"
#include "apoio.h"
typedef struct { int estados; double tempo; char nome[12]; } Resultado;

/* Compara inteiros, contexto ignorado; retorna sinal, O(1). */
static int comparar_inteiros(const void *a, const void *b, void *ctx)
{
    int x = *(const int *)a, y = *(const int *)b;
    (void)ctx;
    return (x > y) - (x < y);
}

/* Compara resultados por estados, depois tempo. Contexto ignorado; O(1). */
static int comparar_resultados(const void *a, const void *b, void *ctx)
{
    const Resultado *x = a, *y = b;
    (void)ctx;
    if (x->estados != y->estados)
        return (x->estados > y->estados) - (x->estados < y->estados);
    return (x->tempo > y->tempo) - (x->tempo < y->tempo);
}

/* Confere igualdade campo a campo em mesma ordem; 1/0, O(n). */
static int mesmos(const Registro *a, const Registro *b, int n)
{
    int i, criterio = 4;
    for (i = 0; i < n; i++)
        if (comparar_registros(a+i, b+i, &criterio) != 0 ||
            a[i].opcao != b[i].opcao || a[i].status != b[i].status) return 0;
    return 1;
}

/* Testa tres sorts e criterios, incluindo vetores de outros tipos.
   Retorna codigo de processo 0/1. O(n^2), n<=100 nos testes aleatorios. */
int main(void)
{
    Registro entrada[] = {
        {"VR-0005", 2, 1, 5, 28800, DIVERGENTE},
        {"VR-0004", 1, 2, 4, 28800, CONFERIDO},
        {"VR-0003", 1, 1, 3, 30000, PENDENTE},
        {"VR-0002", 1, 1, 2, 28800, CONFERIDO},
        {"VR-0001", 1, 1, 1, 28800, DIVERGENTE}
    };
    Registro esperado[5], v[5], saidas[3][5], um = entrada[0];
    int (*sorts[])(void *, int, size_t, Comparador, void *, Metricas *) =
        {bubble_sort, merge_sort, quick_sort};
    int algoritmo, criterio, i, c = 4;
    Metricas m;
    Lote *l;
    for (i = 0; i < 5; i++) esperado[i] = entrada[4-i];
    verificar(esta_ordenado(entrada, 5, 4) == 0, "indice esquerdo primeiro par invertido");
    memcpy(v, esperado, sizeof v); v[4] = esperado[3]; v[3] = esperado[4];
    verificar(esta_ordenado(v, 5, 4) == 3, "detecta par invertido longe do inicio");
    verificar(esta_ordenado(NULL, 0, 4) == -1 && esta_ordenado(&um, 1, 4) == -1,
              "vazio e unitario ordenados");
    verificar(esta_ordenado(NULL, 1, 4) == -2 && esta_ordenado(v, 5, 0) == -2,
              "verificacao recusa parametros invalidos");
    verificar(conferir_integridade(NULL, 0, NULL, 0), "integridade de vazio");
    memcpy(v, esperado, sizeof v); v[4] = v[0];
    verificar(!conferir_integridade(entrada, 5, v, 5), "detecta id sumido/duplicado");
    memcpy(v, esperado, sizeof v); v[0].opcao = 10;
    verificar(!conferir_integridade(entrada, 5, v, 5), "detecta campo adulterado");
    verificar(!conferir_integridade(entrada, 5, esperado, 4), "detecta tamanho diferente");
    for (criterio = 1; criterio <= 4; criterio++) {
        Registro a = esperado[0], b = a;
        b.id[6] = '9';
        verificar((comparar_registros(&a, &b, &criterio) == 0) == (criterio < 4),
                  "id so desempata no criterio completo");
        b = a; b.timestamp++;
        verificar((comparar_registros(&a, &b, &criterio) == 0) == (criterio < 3),
                  "hora a partir do criterio 3");
        b = a; b.secao++;
        verificar((comparar_registros(&a, &b, &criterio) == 0) == (criterio < 2),
                  "secao a partir do criterio 2");
        b = a; b.zona++;
        verificar(comparar_registros(&a, &b, &criterio) < 0 &&
                  comparar_registros(&b, &a, &criterio) > 0,
                  "zona tem prioridade em todos os criterios");
    }
    for (algoritmo = 1; algoritmo <= 3; algoritmo++) {
        int ints[] = {3, 1, 2, 2, -1};
        Resultado resultados[] = {{30, 1.0, "DFS"}, {10, 2.0, "BFS"},
                                  {10, 1.0, "Outro"}};
        printf("\nAlgoritmo %d\n", algoritmo);
        m.comparacoes = m.movimentos = 99;
        verificar(ordenar_registros(NULL, 0, algoritmo, 4, &m) &&
                  m.comparacoes == 0 && m.movimentos == 0, "vazio e contadores zerados");
        verificar(ordenar_registros(&um, 1, algoritmo, 4, &m) &&
                  mesmos(&um, entrada, 1) && m.comparacoes == 0 &&
                  m.movimentos == 0, "unitario inalterado");
        memcpy(v, esperado, sizeof v);
        verificar(ordenar_registros(v, 5, algoritmo, 4, &m) &&
                  mesmos(v, esperado, 5), "ja ordenado");
        memcpy(v, entrada, sizeof v);
        verificar(ordenar_registros(v, 5, algoritmo, 4, &m) &&
                  mesmos(v, esperado, 5) && esta_ordenado(v, 5, 4) == -1,
                  "invertido e chave composta com empates");
        verificar(m.comparacoes > 0 && m.movimentos > 0 && m.tempo_ms >= 0,
                  "metricas positivas e clock disponivel");
        verificar(conferir_integridade(entrada, 5, v, 5), "todos os ids e campos preservados");
        memcpy(saidas[algoritmo-1], v, sizeof v);
        for (criterio = 1; criterio <= 4; criterio++) {
            memcpy(v, entrada, sizeof v);
            verificar(ordenar_registros(v, 5, algoritmo, criterio, &m) &&
                      esta_ordenado(v, 5, criterio) == -1 &&
                      conferir_integridade(entrada, 5, v, 5),
                      "criterio selecionado ordena e preserva");
        }
        memcpy(v, entrada, sizeof v); v[1] = v[0];
        verificar(ordenar_registros(v, 5, algoritmo, 4, &m) &&
                  esta_ordenado(v, 5, 4) == -1 &&
                  comparar_registros(&v[3], &v[4], &c) == 0,
                  "sort aceita chaves totalmente repetidas");
        verificar(sorts[algoritmo-1](ints, 5, sizeof(int), comparar_inteiros, NULL, &m) &&
                  ints[0] == -1 && ints[1] == 1 && ints[2] == 2 &&
                  ints[3] == 2 && ints[4] == 3, "vetor generico de int");
        verificar(sorts[algoritmo-1](resultados, 3, sizeof(Resultado),
                  comparar_resultados, NULL, &m) &&
                  strcmp(resultados[0].nome, "Outro") == 0 &&
                  strcmp(resultados[1].nome, "BFS") == 0 &&
                  strcmp(resultados[2].nome, "DFS") == 0,
                  "vetor Resultado futuro da Fase 5");
        verificar(!sorts[algoritmo-1](v, -1, sizeof *v, comparar_registros, &c, &m) &&
                  !sorts[algoritmo-1](v, 5, 0, comparar_registros, &c, &m) &&
                  !sorts[algoritmo-1](NULL, 5, sizeof *v, comparar_registros, &c, &m) &&
                  !sorts[algoritmo-1](v, 5, sizeof *v, NULL, &c, &m) &&
                  !sorts[algoritmo-1](v, 5, sizeof *v, comparar_registros, &c, NULL),
                  "parametros genericos invalidos");
        verificar(!sorts[algoritmo-1](v, 2, (size_t)-1, comparar_registros, &c, &m),
                  "produto de tamanho impossivel recusado");
    }
    verificar(mesmos(saidas[0], saidas[1], 5) && mesmos(saidas[1], saidas[2], 5),
              "tres algoritmos dao vetor final identico na chave completa");
    verificar(!ordenar_registros(v, 5, 0, 4, &m) &&
              !ordenar_registros(v, 5, 1, 5, &m), "opcoes invalidas");
    {
        int tres[] = {3,2,1};
        verificar(bubble_sort(tres, 3, sizeof(int), comparar_inteiros, NULL, &m) &&
                  m.comparacoes == 3 && m.movimentos == 9,
                  "Bubble: metricas exatas para tres invertidos");
    }
    l = lote_criar(1);
    verificar(l != NULL, "aloca entrada reproduzivel");
    if (l != NULL) {
        Lote *referencia = NULL;
        verificar(lote_gerar(l, 100, 2042) == 100, "gera 100 para comparar sorts");
        lote_embaralhar(l, 73);
        for (algoritmo = 1; algoritmo <= 3; algoritmo++) {
            Lote *copia = lote_copiar(l);
            verificar(copia != NULL, "copia independente para cada sort");
            if (copia != NULL) {
                verificar(ordenar_registros(copia->itens, copia->n, algoritmo, 4, &m) &&
                          esta_ordenado(copia->itens, copia->n, 4) == -1 &&
                          conferir_integridade(l->itens, l->n, copia->itens, copia->n),
                          "100 registros ordenados e preservados");
                if (referencia == NULL) referencia = lote_copiar(copia);
                verificar(referencia != NULL && mesmos(referencia->itens, copia->itens, 100),
                          "mesma resposta real sobre mesma entrada");
                lote_destruir(copia);
            }
        }
        lote_destruir(referencia); lote_destruir(l);
    }
    return concluir("ordenacao");
}
