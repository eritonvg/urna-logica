/* main.c - P11/RQ01: entrada do jogo Urna Logica.
   Cormen nao se aplica ao menu; algoritmos nos modulos referenciados.
   Dados inteiramente ficticios, sem dependencia externa. */
#include <stdio.h>
#include <string.h>
#include "jogo.h"

/* Inicia menu e devolve codigo do jogo; recursos pertencem a jogo_executar.
   Tempo/espaco dependem das fases e algoritmos escolhidos pelo usuario. */
int main(int argc, char **argv)
{
    if (argc == 1) return jogo_executar(stdin, stdout);
    if (argc == 3 && strcmp(argv[1],"--usuarios") == 0)
        return jogo_executar_arquivo(stdin,stdout,argv[2]);
    fputs("Uso: urna [--usuarios caminho_do_arquivo]\n",stderr);
    return 1;
}
