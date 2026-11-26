/* main.c - P11/RQ01: entrada do jogo Urna Logica.
   Cormen nao se aplica ao menu; algoritmos nos modulos referenciados.
   Dados inteiramente ficticios, sem dependencia externa. */
#include <stdio.h>
#include "jogo.h"

/* Inicia menu e devolve codigo do jogo; recursos pertencem a jogo_executar.
   Tempo/espaco dependem das fases e algoritmos escolhidos pelo usuario. */
int main(void)
{
    return jogo_executar(stdin,stdout);
}
