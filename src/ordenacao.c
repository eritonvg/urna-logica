/* ordenacao.c - P2/RQ04 e reutilizacao RQ13.
   Cormen 2-2 BUBBLESORT, 2.3 MERGE/MERGE-SORT, 7.1 PARTITION/QUICKSORT.
   Vetor generico usa bytes unsigned char, sem aritmetica void* nem VLA.
   Copias preservam representacao; comparador recebe elementos alinhados
   (o chamador fornece sizeof do tipo e vetor com alinhamento correto). */
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "ordenacao.h"

/* Decide sinal sem subtrair, evitando overflow. O(1), parametros inteiros. */
static int comparar_int(int a, int b)
{
    return (a > b) - (a < b);
}

/* Compara dois Registro validos; contexto int 1..4 ou NULL=4. O(1). */
int comparar_registros(const void *a, const void *b, void *contexto)
{
    const Registro *x = a, *y = b;
    int criterio = contexto == NULL ? 4 : *(const int *)contexto;
    int c = comparar_int(x->zona, y->zona);
    if (c != 0 || criterio == 1) return c;
    c = comparar_int(x->secao, y->secao);
    if (c != 0 || criterio == 2) return c;
    c = comparar_int(x->timestamp, y->timestamp);
    if (c != 0 || criterio == 3) return c;
    return strcmp(x->id, y->id);
}

/* Zera metricas e valida extensoes antes de multiplicar. Retorna 1/0; O(1).
   A interface web limita algoritmos quadraticos para proteger tempo/contadores. */
static int preparar(void *v, int n, size_t bytes, Comparador cmp, Metricas *m)
{
    if (m == NULL) return 0;
    m->comparacoes = m->movimentos = 0;
    m->tempo_ms = 0.0;
    return n >= 0 && n <= MAX_REGISTROS && bytes > 0 &&
        (size_t)n <= (size_t)-1 / bytes && cmp != NULL && (n == 0 || v != NULL);
}

/* Finaliza cronometro de CPU; -1 indica indisponivel. Sem retorno; O(1). */
static void terminar(Metricas *m, clock_t inicio)
{
    clock_t fim = clock();
    if (inicio == (clock_t)-1 || fim == (clock_t)-1) m->tempo_ms = -1.0;
    else m->tempo_ms = 1000.0 * (double)(fim - inicio) / CLOCKS_PER_SEC;
}

/* Troca elementos de bytes bytes usando tmp nao sobreposto; O(bytes).
   Conta inclusive troca de uma posicao consigo mesma: 3 movimentos. */
static void trocar(unsigned char *a, unsigned char *b, unsigned char *tmp,
                   size_t bytes, Metricas *m)
{
    memcpy(tmp, a, bytes);
    if (a != b) { memcpy(a, b, bytes); memcpy(b, tmp, bytes); }
    m->movimentos += 3;
}

/* Bubble generico: parametros/retorno no .h. O(n^2), auxiliar O(bytes). */
int bubble_sort(void *v, int n, size_t bytes, Comparador cmp, void *ctx, Metricas *m)
{
    unsigned char *base = v, *tmp;
    int i, j;
    clock_t inicio;
    if (!preparar(v, n, bytes, cmp, m)) return 0;
    inicio = clock();
    if (n < 2) { terminar(m, inicio); return 1; }
    tmp = malloc(bytes);
    if (tmp == NULL) return 0;
    for (i = 0; i < n - 1; i++)
        for (j = n - 1; j > i; j--) {
            /* Prefixo anterior a i pronto; minimo do sufixo caminha ate i. */
            unsigned char *a = base + (size_t)j * bytes, *b = a - bytes;
            m->comparacoes++;
            if (cmp(a, b, ctx) < 0) trocar(a, b, tmp, bytes, m);
        }
    free(tmp);
    terminar(m, inicio);
    return 1;
}

/* MERGE: intervalos [p,q] e [q+1,r] ordenados. Sem retorno.
   O((r-p+1)*bytes), auxiliar recebido do chamador. */
static void intercalar(unsigned char *v, unsigned char *aux, int p, int q, int r,
                       size_t bytes, Comparador cmp, void *ctx, Metricas *m)
{
    int i = p, j = q + 1, k, origem;
    for (k = p; k <= r; k++) {
        /* aux[p..k-1] contem os menores ja retirados das duas metades. */
        if (i > q) origem = j++;
        else if (j > r) origem = i++;
        else {
            m->comparacoes++;
            if (cmp(v + (size_t)i * bytes, v + (size_t)j * bytes, ctx) <= 0)
                origem = i++; /* Empate da esquerda garante estabilidade. */
            else origem = j++;
        }
        memcpy(aux + (size_t)k * bytes, v + (size_t)origem * bytes, bytes);
        m->movimentos++;
    }
    for (k = p; k <= r; k++) {
        memcpy(v + (size_t)k * bytes, aux + (size_t)k * bytes, bytes);
        m->movimentos++;
    }
}

/* MERGE-SORT recursivo em [p,r]; base p>=r. Sem retorno.
   O(n log n * bytes) tempo e O(log n) pilha, fora auxiliar compartilhado. */
static void dividir(unsigned char *v, unsigned char *aux, int p, int r,
                    size_t bytes, Comparador cmp, void *ctx, Metricas *m)
{
    if (p < r) {
        int q = p + (r - p) / 2;
        dividir(v, aux, p, q, bytes, cmp, ctx, m);
        dividir(v, aux, q + 1, r, bytes, cmp, ctx, m);
        intercalar(v, aux, p, q, r, bytes, cmp, ctx, m);
    }
}

/* Interface MERGE-SORT; parametros/retorno no .h. O(n log n), O(n*bytes). */
int merge_sort(void *v, int n, size_t bytes, Comparador cmp, void *ctx, Metricas *m)
{
    unsigned char *aux;
    clock_t inicio;
    if (!preparar(v, n, bytes, cmp, m)) return 0;
    inicio = clock();
    if (n < 2) { terminar(m, inicio); return 1; }
    aux = malloc((size_t)n * bytes);
    if (aux == NULL) return 0; /* Entrada ainda intacta. */
    dividir(v, aux, 0, n - 1, bytes, cmp, ctx, m);
    free(aux);
    terminar(m, inicio);
    return 1;
}

/* PARTITION de Lomuto em [p,r]; retorna indice definitivo do ultimo pivo.
   pivo/tmp sao buffers de um elemento. O((r-p)*bytes), espaco local O(1). */
static int partition(unsigned char *v, int p, int r, size_t bytes,
                     Comparador cmp, void *ctx, Metricas *m,
                     unsigned char *pivo, unsigned char *tmp)
{
    int i = p - 1, j;
    memcpy(pivo, v + (size_t)r * bytes, bytes);
    m->movimentos++;
    for (j = p; j < r; j++) {
        /* [p,i] <= pivo; [i+1,j-1] > pivo; [j,r-1] ainda nao examinado. */
        m->comparacoes++;
        if (cmp(v + (size_t)j * bytes, pivo, ctx) <= 0) {
            i++;
            trocar(v + (size_t)i * bytes, v + (size_t)j * bytes, tmp, bytes, m);
        }
    }
    trocar(v + (size_t)(i + 1) * bytes, v + (size_t)r * bytes, tmp, bytes, m);
    return i + 1;
}

/* QUICKSORT recursivo no menor lado, cauda iterativa no maior.
   Base p>=r; sem retorno. O(n log n) medio/O(n^2) pior; O(log n) pilha.
   Pivo e tmp compartilhados: cada particao termina antes de outra comecar. */
static void quick_rec(unsigned char *v, int p, int r, size_t bytes,
                      Comparador cmp, void *ctx, Metricas *m,
                      unsigned char *pivo, unsigned char *tmp)
{
    while (p < r) {
        int q = partition(v, p, r, bytes, cmp, ctx, m, pivo, tmp);
        if (q - p < r - q) {
            quick_rec(v, p, q - 1, bytes, cmp, ctx, m, pivo, tmp);
            p = q + 1;
        } else {
            quick_rec(v, q + 1, r, bytes, cmp, ctx, m, pivo, tmp);
            r = q - 1;
        }
    }
}

/* Interface QUICKSORT; parametros/retorno no .h. Custos descritos acima. */
int quick_sort(void *v, int n, size_t bytes, Comparador cmp, void *ctx, Metricas *m)
{
    unsigned char *pivo, *tmp;
    clock_t inicio;
    if (!preparar(v, n, bytes, cmp, m)) return 0;
    inicio = clock();
    if (n < 2) { terminar(m, inicio); return 1; }
    pivo = malloc(bytes);
    tmp = malloc(bytes);
    if (pivo == NULL || tmp == NULL) { free(pivo); free(tmp); return 0; }
    quick_rec(v, 0, n - 1, bytes, cmp, ctx, m, pivo, tmp);
    free(pivo);
    free(tmp);
    terminar(m, inicio);
    return 1;
}

/* Adaptador de registros: algoritmo 1..3, criterio 1..4; retorna 1/0.
   Custos da rotina selecionada; original deve ser copiado pelo chamador. */
int ordenar_registros(Registro *v, int n, int algoritmo, int criterio, Metricas *m)
{
    if (m != NULL) { m->comparacoes = m->movimentos = 0; m->tempo_ms = 0.0; }
    if (criterio < 1 || criterio > 4) return 0;
    switch (algoritmo) {
        case 1: return bubble_sort(v, n, sizeof *v, comparar_registros, &criterio, m);
        case 2: return merge_sort(v, n, sizeof *v, comparar_registros, &criterio, m);
        case 3: return quick_sort(v, n, sizeof *v, comparar_registros, &criterio, m);
    }
    return 0;
}

/* Primeiro indice esquerdo de par invertido; -1 ordenado, -2 invalido. O(n). */
int esta_ordenado(const Registro *v, int n, int criterio)
{
    int i;
    if (n < 0 || n > MAX_REGISTROS || criterio < 1 || criterio > 4 ||
        (n > 0 && v == NULL)) return -2;
    for (i = 1; i < n; i++)
        if (comparar_registros(&v[i-1], &v[i], &criterio) > 0) return i - 1;
    return -1;
}

/* Audita lotes grandes por indice numerico do ID canonico. O(n+MAX_REGISTROS)
   tempo/espaco auxiliar O(MAX_REGISTROS); campos e IDs continuam exatos. */
static int integridade_grande(const Registro *antes, const Registro *depois, int n)
{
    int i, ok = 1;
    int *indices = calloc((size_t)MAX_REGISTROS+1,sizeof *indices);
    if (!indices) return 0;
    for (i = 0; i < n; i++) {
        int id = (int)strtol(antes[i].id+3,NULL,10);
        if (indices[id]) { ok = 0; break; }
        indices[id] = i+1;
    }
    for (i = 0; i < n && ok; i++) {
        const Registro *y = &depois[i], *x;
        int id = (int)strtol(y->id+3,NULL,10), indice = indices[id];
        if (!indice) { ok = 0; break; }
        x = &antes[indice-1]; indices[id] = 0;
        if (strcmp(x->id,y->id) || x->zona != y->zona || x->secao != y->secao ||
            x->timestamp != y->timestamp || x->opcao != y->opcao || x->status != y->status) ok = 0;
    }
    free(indices); return ok;
}

/* Valida permutacao completa: O(n^2)/O(1) ate 9999; acima usa indice linear.
   Duplicatas no antes tambem sao erro, nao um lote valido a preservar. */
int conferir_integridade(const Registro *antes, int n, const Registro *depois, int qtd)
{
    int i, j, encontrados;
    if (n < 0 || n > MAX_REGISTROS || n != qtd ||
        (n > 0 && (antes == NULL || depois == NULL))) return 0;
    /* Valida todos os terminadores antes de qualquer strcmp entre fichas. */
    for (i = 0; i < n; i++)
        if (!registro_valido(&antes[i]) || !registro_valido(&depois[i])) return 0;
    if (n > 9999) return integridade_grande(antes,depois,n);
    for (i = 0; i < n; i++) {
        encontrados = 0;
        for (j = 0; j < n; j++) {
            if (j != i && strcmp(antes[i].id, antes[j].id) == 0) return 0;
            if (strcmp(antes[i].id, depois[j].id) == 0) {
                if (antes[i].zona != depois[j].zona ||
                    antes[i].secao != depois[j].secao ||
                    antes[i].timestamp != depois[j].timestamp ||
                    antes[i].opcao != depois[j].opcao ||
                    antes[i].status != depois[j].status) return 0;
                encontrados++;
            }
        }
        if (encontrados != 1) return 0;
    }
    return 1;
}
