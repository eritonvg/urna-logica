/* aleatorio.h - RQ03/Fase 1: estado privado de cada sequencia.
   LCG de 32 bits proprio; Cormen 5.3 contextualiza a aleatoriedade,
   mas nao especifica este gerador. Nao e adequado para criptografia. */
#ifndef ALEATORIO_H
#define ALEATORIO_H
#define SEMENTE_PADRAO 2042UL
typedef struct { unsigned long estado; } Aleatorio;
/* Inicializa g com os 32 bits baixos da semente. Retorno: nenhum. O(1). */
void aleatorio_iniciar(Aleatorio *g, unsigned long semente);
/* Avanca g; retorna inteiro entre 0 e 2^32-1, inclusive. O(1). */
unsigned long aleatorio_proximo(Aleatorio *g);
/* Retorna valor em [0, limite), ou 0 se limite invalido (>2^32-1 ou 0).
   Rejeicao evita vies de modulo; O(1) esperado. g deve ser valido. */
unsigned long aleatorio_limite(Aleatorio *g, unsigned long limite);
#endif
