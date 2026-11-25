/* teste_jogo.c - P11/RQ01/RQ02/RQ08-RQ14: comandos da interface.
   Cormen 2.1: invariantes de progresso; algoritmos nos testes de modulos. */
#include <string.h>
#include "jogo.h"
#include "apoio.h"

/* Executa nova sessao sobre o arquivo exclusivo deste teste. Busca texto
   obrigatorio e rejeita proibido; retorna 1/0, O(saida+entrada). */
static int sessao(const char *roteiro, const char *esperado, const char *proibido)
{
    FILE *in = tmpfile(), *out = tmpfile();
    char linha[1024];
    int achou = 0, indevido = 0, retorno;
    if (in == NULL || out == NULL) {
        if (in != NULL) fclose(in);
        if (out != NULL) fclose(out);
        return 0;
    }
    fputs(roteiro,in); rewind(in);
    retorno = jogo_executar_arquivo(in,out,"dados/teste_jogo_usuarios_temporario.txt");
    rewind(out);
    while (fgets(linha,sizeof linha,out) != NULL) {
        if (strstr(linha,esperado) != NULL) achou = 1;
        if (proibido != NULL && strstr(linha,proibido) != NULL) indevido = 1;
    }
    fclose(in); fclose(out); return retorno == 0 && achou && !indevido;
}

/* Joga quatro fases, reinicia mantendo selos e explora solver/erros.
   Retorna codigo 0/1, O(saida + buscas); nao repete benchmark de ordenacao. */
int main(void)
{
    const char *roteiro =
        "1\n1\nCSV dados/registros.csv\nCOMPARAR 4\n"
        "1\n2\n2 E1\nAJUDA\n3 E1\n6\nR\n"
        "GUARDAR E1\nACEITAR E2\nDESCARTAR E3\nACEITAR E4\nRECUPERAR E1\nDESCARTAR E5\nACEITAR E6\n"
        "1\n3\n2\n4\nDESFAZER\nR\nAJUDA\nC\nE\nC\nD\nF\n"
        "1\n4\nI\nD\nD\nI\nI 10\nI 20\nI 30\nB 20\nB 99\nFIM\n"
        "1\n1\nR\n0\n"
        "2\n2\n1\n2\n2\n"
        "4\n2\n1\n2\n"
        "1\n5\nA B D\nA C E F\nR\nAJUDA\n0\n5\n0\n";
    const char *esperados[] = {
        "Selos: [1][2][3][4][ ] 4/5", "Porta trancada: falta SEQUENCIA",
        "Movimento desfeito.", "Resposta incorreta", "Chave inserida.",
        "Rotacao simples", "Encontrada.", "Inexistente.",
        "Fila frente->fim: #1 #2", "podado", "ORDENADA por estados",
        "Passo 2: Porta trancada", "Passo 3: Porta trancada",
        "Auditoria reiniciada; selos preservados.", "MODELO DE IAG"
    };
    int achou[15] = {0}, i, retorno, formato = 1;
    char linha[1024];
    FILE *in = tmpfile(), *out = tmpfile();
    verificar(in != NULL && out != NULL,"streams do jogo");
    if (in == NULL || out == NULL) {
        if (in != NULL) fclose(in);
        if (out != NULL) fclose(out);
        return concluir("jogo");
    }
    remove("dados/teste_jogo_usuarios_temporario.txt");
    fputs("2\nTestador\ndemo2042\ndemo2042\n1\ntESTADOR\ndemo2042\n",in);
    fputs(roteiro,in); rewind(in);
    retorno = jogo_executar_arquivo(in,out,"dados/teste_jogo_usuarios_temporario.txt");
    verificar(retorno == 0,"interface executa roteiro com invalidas sem falhar");
    rewind(out);
    while (fgets(linha,sizeof linha,out) != NULL) {
        size_t k, n = strlen(linha);
        if (n > 1 && (n != 73 || (linha[0] != '|' && linha[0] != '+'))) formato = 0;
        for (k = 0; k < n; k++) if ((unsigned char)linha[k] > 127) formato = 0;
        for (i = 0; i < 15; i++) if (strstr(linha,esperados[i]) != NULL) achou[i] = 1;
    }
    for (i = 0; i < 15; i++) verificar(achou[i],esperados[i]);
    verificar(formato,"telas ASCII com moldura de 72 colunas");
    fclose(in); fclose(out);
    verificar(sessao("1\nTESTADOR\ndemo2042\n0\n","Selos: [1][2][3][4][ ] 4/5",NULL),"novo login carrega selos conquistados");
    verificar(sessao("1\nTestador\nerrada\nx\n2\nTestador\n1234\n1234\n1\nTestador\nerrada\n1\nTestador\nerrada\n1\nTestador\ndemo2042\n", "Limite de 3 tentativas atingido", "MENU PRINCIPAL"),"tres erros encerram e cadastro/opcao invalida nao zeram tentativas");
    verificar(sessao("2\nxy\n1234\n1234\n2\nNovo\n1234\n4321\n0\n", "As senhas nao conferem", "MENU PRINCIPAL"),"cadastro invalido nunca libera menu");
    verificar(sessao("2\nNova\n", "Fim da entrada", "MENU PRINCIPAL"),"EOF durante cadastro encerra sem autenticar");
    verificar(sessao("1\nTestador\n", "Fim da entrada", "MENU PRINCIPAL"),"EOF durante login encerra sem autenticar");
    verificar(sessao("", "Fim da entrada", "MENU PRINCIPAL"),"EOF na tela inicial nao libera menu");
    verificar(sessao("2\nVoltar\n a b \n a b \n1\nVOLTAR\n a b \n0\n", "Jogador: Voltar",NULL),"nome Voltar valido e senha preserva espacos externos");
    remove("dados/teste_jogo_usuarios_temporario.txt");
    return concluir("jogo");
}
