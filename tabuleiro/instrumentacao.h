/* Observacao do codigo original, sem implementar outra ordenacao. */
#ifndef TAB_INSTRUMENTACAO_H
#define TAB_INSTRUMENTACAO_H
#include "ordenacao.h"
void tab_evento(const char *tipo, const void *v, int p, int q, int r,
                const void *pivo, const Metricas *m);
void tab_troca(const void *a, const void *b);
#endif
