/* Medicoes independentes do console; URNA_WEB permite ate um milhao. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ordenacao.h"

/* Usa mesmos registros/semente para os tres algoritmos; audita cada resultado. */
int main(void)
{
    const int tamanhos[] = {100, 1000, 10000, 20000, 100000, 1000000};
    size_t t;
    puts("n,algoritmo,comparacoes,movimentos,tempo_ms");
    for (t = 0; t < sizeof tamanhos / sizeof tamanhos[0]; t++) {
        int a, n = tamanhos[t];
        Lote *l = lote_criar(n);
        Registro *v = malloc((size_t)n * sizeof *v);
        if (!l || !v || lote_gerar(l, n, 42) != n) return 1;
        lote_embaralhar(l, 42);
        for (a = 1; a <= 3; a++) {
            Metricas m;
            if (a == 1 && n > 20000) continue;
            memcpy(v, l->itens, (size_t)n * sizeof *v);
            if (!ordenar_registros(v, n, a, 4, &m) || esta_ordenado(v, n, 4) != -1 ||
                !conferir_integridade(l->itens, n, v, n)) return 2;
            printf("%d,%s,%ld,%ld,%.3f\n", n,
                   a == 1 ? "Bubble" : a == 2 ? "Merge" : "Quick",
                   m.comparacoes, m.movimentos, m.tempo_ms);
        }
        free(v); lote_destruir(l);
    }
    return 0;
}
