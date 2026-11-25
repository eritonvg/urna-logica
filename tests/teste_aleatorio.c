/* teste_aleatorio.c - RQ03/Fase 1: seed portavel e limites.
   Cormen 5.3: aleatoriedade reproduzivel para RANDOMIZE-IN-PLACE.
   Vetor conhecido do LCG verifica a formula sem depender do rand da maquina. */
#include "aleatorio.h"
#include "apoio.h"

/* Exercita gerador proprio; retorna 0/1. O(10000), espaco O(1). */
int main(void)
{
    Aleatorio a, b;
    const unsigned long esperado[] = {117896977UL, 2128823612UL,
        4268449643UL, 1096445390UL, 1323604693UL};
    int i, igual = 1, faixa = 1;
    aleatorio_iniciar(&a, SEMENTE_PADRAO);
    for (i = 0; i < 5; i++)
        if (aleatorio_proximo(&a) != esperado[i]) igual = 0;
    verificar(igual, "cinco estados conhecidos seed 2042");
    aleatorio_iniciar(&a, 2042);
    aleatorio_iniciar(&b, 2042);
    for (i = 0; i < 10000; i++)
        if (aleatorio_proximo(&a) != aleatorio_proximo(&b)) igual = 0;
    verificar(igual, "10000 estados iguais com mesma seed");
    aleatorio_iniciar(&a, 0);
    verificar(aleatorio_proximo(&a) == 1013904223UL, "seed zero nao trava");
    for (i = 0; i < 10000; i++)
        if (aleatorio_limite(&a, 32401) >= 32401) faixa = 0;
    verificar(faixa, "limite respeitado");
    verificar(aleatorio_limite(&a, 1) == 0, "intervalo unitario");
    verificar(aleatorio_limite(&a, 0) == 0, "limite zero recusado");
    /* Maior limite exercita rejeicao sem somar 2^32 em unsigned long. */
    verificar(aleatorio_limite(&a, 0xffffffffUL) < 0xffffffffUL, "limite maximo");
    return concluir("aleatorio");
}
