/* aleatorio.c - RQ03/Fase 1. Gerador proprio e reproduzivel.
   Referencia contextual: Cormen 5.3, RANDOMIZE-IN-PLACE.
   unsigned long tem ao menos 32 bits no C99; a mascara fixa o estado
   em 32 bits tanto em Windows (32) como em Linux (64). */
#include "aleatorio.h"
#include <stdint.h>

/* Inicializa g (obrigatorio); nenhuma saida. Tempo e espaco O(1). */
void aleatorio_iniciar(Aleatorio *g, unsigned long semente)
{
    g->estado = semente & 0xffffffffUL;
}

/* Avanca g e retorna o estado. O(1). Overflow unsigned e definido em C. */
unsigned long aleatorio_proximo(Aleatorio *g)
{
    g->estado = (1664525UL * g->estado + 1013904223UL) & 0xffffffffUL;
    return g->estado;
}

/* Usa faixas contiguas, nao bits baixos correlacionados do LCG.
   Rejeita a sobra superior; cada resultado tem a mesma quantidade de estados.
   uint64_t representa 2^32 inclusive em Windows/compilacao de 32 bits. */
unsigned long aleatorio_limite(Aleatorio *g, unsigned long limite)
{
    unsigned long x;
    uint64_t faixa, teto;
    if (limite == 0 || limite > 0xffffffffUL)
        return 0;
    faixa = UINT64_C(0x100000000) / limite;
    teto = faixa * limite;
    do { x = aleatorio_proximo(g); } while ((uint64_t)x >= teto);
    return (unsigned long)((uint64_t)x / faixa);
}
