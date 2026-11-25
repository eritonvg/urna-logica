/* aleatorio.c - RQ03/Fase 1. Gerador proprio e reproduzivel.
   Referencia contextual: Cormen 5.3, RANDOMIZE-IN-PLACE.
   unsigned long tem ao menos 32 bits no C99; a mascara fixa o estado
   em 32 bits tanto em Windows (32) como em Linux (64). */
#include "aleatorio.h"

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

/* Sorteia em [0,limite); g valido. Invalido retorna 0; O(1) esperado.
   Remove o inicio excedente do intervalo para nao favorecer residuos. */
unsigned long aleatorio_limite(Aleatorio *g, unsigned long limite)
{
    unsigned long x, descarte;
    if (limite == 0 || limite > 0xffffffffUL)
        return 0;
    descarte = (0xffffffffUL - limite + 1UL) % limite;
    do { x = aleatorio_proximo(g); } while (x < descarte);
    return x % limite;
}
