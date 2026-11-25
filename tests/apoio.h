/* apoio.h - Infraestrutura dos testes da etapa 1, RQ03..RQ07.
   Cormen 2.1: verificar invariantes e casos-limite; sem framework externo.
   Cada executavel tem seus proprios contadores estaticos. */
#ifndef APOIO_H
#define APOIO_H
#include <stdio.h>
static int testes_ok = 0, testes_falha = 0;
/* Registra condicao e descricao; sem retorno, O(tamanho da mensagem). */
static void verificar(int condicao, const char *descricao)
{
    if (condicao) { testes_ok++; printf("[OK] %s\n", descricao); }
    else { testes_falha++; printf("[FALHA] %s\n", descricao); }
}
/* Imprime resumo de modulo; retorna codigo de processo 0/1. O(1). */
static int concluir(const char *modulo)
{
    printf("Resultado %s: %d OK, %d FALHA\n", modulo, testes_ok, testes_falha);
    return testes_falha == 0 ? 0 : 1;
}
#endif
