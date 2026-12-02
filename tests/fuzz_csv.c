/* Harness libFuzzer: arquivo restrito ao diretorio de build, sem dados reais. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "registro.h"

/* Descarta diagnosticos esperados do parser, preservando stderr do fuzzer. */
int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    (void)argc; (void)argv;
    if (freopen("/dev/null", "w", stdout) == NULL) abort();
    return 0;
}

/* Confere limites, registros e unicidade mesmo depois de importacao parcial. */
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    const char *arquivo = "build/fuzz/entrada.csv";
    FILE *f = fopen(arquivo, "wb");
    Lote *l;
    int i, j;
    if (f == NULL) abort();
    if (fwrite(data, 1, size, f) != size || fclose(f) != 0) abort();
    l = lote_criar(0); if (l == NULL) abort();
    (void)lote_carregar_csv(l, arquivo);
    assert(l->n >= 0 && l->n <= l->capacidade && l->capacidade <= MAX_REGISTROS);
    for (i = 0; i < l->n; i++) {
        assert(registro_valido(&l->itens[i]));
        for (j = 0; j < i; j++) assert(strcmp(l->itens[i].id, l->itens[j].id) != 0);
    }
    lote_destruir(l);
    return 0;
}
