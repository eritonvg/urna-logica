/* teste_jogo.c - P11/RQ01/RQ02/RQ08-RQ14: comandos da interface.
   Cormen 2.1: invariantes de progresso; algoritmos nos testes de modulos. */
#include <string.h>
#include "jogo.h"
#include "apoio.h"

/* Executa nova sessao com streams temporarios deste teste. Busca texto
   obrigatorio e rejeita proibido; retorna 1/0, O(saida+entrada). */
static int sessao(const char *roteiro, const char *esperado, const char *proibido)
{
    FILE *in = tmpfile(), *out = tmpfile();
    char linha[1024];
    int achou = 0, indevido = 0, retorno, formato = 1;
    if (in == NULL || out == NULL) {
        if (in != NULL) fclose(in);
        if (out != NULL) fclose(out);
        return 0;
    }
    fputs(roteiro,in); rewind(in);
    retorno = jogo_executar(in,out);
    rewind(out);
    while (fgets(linha,sizeof linha,out) != NULL) {
        size_t k, n = strlen(linha);
        if (n > 79) formato = 0;
        for (k = 0; k < n; k++) if (linha[k] != '\n' && ((unsigned char)linha[k] < 32 || (unsigned char)linha[k] > 126)) formato = 0;
        if (strstr(linha,esperado) != NULL) achou = 1;
        if (proibido != NULL && strstr(linha,proibido) != NULL) indevido = 1;
    }
    fclose(in); fclose(out); return retorno == 0 && achou && !indevido && formato;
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
        "2\n3\n2\n1\n2\n2\n0\n"
        "4\n2\n1\n2\n"
        "1\n5\nA B D\nA C E F\nR\nAJUDA\n0\n5\n0\n";
    const char *esperados[] = {
        "Selos: [1][2][3][4][ ] 4/5", "Porta trancada: falta SEQUENCIA",
        "Movimento desfeito.", "Resposta incorreta", "Chave inserida.",
        "Rotacao simples", "Encontrada.", "Inexistente.",
        "vou explorar este estado.", "podado", "ORDENADA por estados",
        "Passo 2: Porta trancada", "Passo 3: Porta trancada",
        "Auditoria reiniciada; selos preservados.", "MODELO DE IAG"
    };
    int achou[15] = {0}, i, retorno, formato = 1;
    char linha[1024];
    FILE *in = tmpfile(), *out = tmpfile(), *fixture;
    verificar(in != NULL && out != NULL,"streams do jogo");
    if (in == NULL || out == NULL) {
        if (in != NULL) fclose(in);
        if (out != NULL) fclose(out);
        return concluir("jogo");
    }
    fputs(roteiro,in); rewind(in);
    retorno = jogo_executar(in,out);
    verificar(retorno == 0,"interface executa roteiro com invalidas sem falhar");
    rewind(out);
    while (fgets(linha,sizeof linha,out) != NULL) {
        size_t k, n = strlen(linha);
        if (n > 79 || (n > 1 && (linha[0] != '|' && linha[0] != '+'))) formato = 0;
        for (k = 0; k < n; k++) if (linha[k] != '\n' && ((unsigned char)linha[k] < 32 || (unsigned char)linha[k] > 126)) formato = 0;
        for (i = 0; i < 15; i++) if (strstr(linha,esperados[i]) != NULL) achou[i] = 1;
    }
    for (i = 0; i < 15; i++) verificar(achou[i],esperados[i]);
    verificar(formato,"telas ASCII imprimiveis, moldura e ate 78 colunas");
    fclose(in); fclose(out);
    verificar(sessao("\n0\n","URNA DE VERIDIA","CADASTRAR"),"abertura direta com urna sem autenticacao");
    verificar(sessao("", "Fim da entrada",NULL),"EOF na abertura encerra limpo");
    verificar(sessao("1\n1\nM 4\n1\n2\nGUARDAR E1\nACEITAR E2\n0\n0\n",
        "PROXIMA EVIDENCIA QUE FALTA: E4",NULL),"painel apos duas jogadas indica E4");
    verificar(sessao("1\n1\nM 4\n1\n2\nGUARDAR E1\nACEITAR E2\n0\n0\n",
        "E3 nao faz parte do alvo: DESCARTAR E3.",NULL),"dica real apos duas jogadas");
    verificar(sessao("6\n2042\n12\n1\n1\n3\n0\n0\n",
        "ENERGIA [########] 8/8",NULL),"mapa com barra de energia");
    verificar(sessao("1\n1\nM 4\n0\n", "[/] 1",NULL),"selo abre cadeado na execucao");
    verificar(sessao("\n0\n", "[X] 1","[/] 1"),"nova execucao nao persiste selos");
    verificar(sessao("1\n1\nM 1\n0\n0\n",
        "[RECUSADO] Ordem incompleta:","Selo 1 conquistado"),"criterio incompleto explica recusa sem selo");
    verificar(sessao("1\n1\nM 1\n0\n0\n",
        "Campo que causou a quebra: secao.",NULL),"recusa identifica campo secao");
    verificar(sessao("1\n1\nM 1\n0\n0\n",
        "[DICA] O criterio 1 so compara zona.",NULL),"dica explica campos comparados pelo criterio escolhido");
    verificar(sessao("6\n2042\n0\n0\n1\n1\nM 1\nM 4\n0\n",
        "Neste lote a ordem coincidiu",NULL),"vazio ordenado por criterio incompleto ainda pede criterio 4");
    verificar(sessao("2\n3\n2\n1\n15\n-1\n0\n0\n",
        "O QUE E O SOLVER",NULL),"solver abre explicando finalidade");
    verificar(sessao("2\n3\n2\n1\n15\n-1\n0\n0\n",
        "[DESCARTADO] D: Porta trancada: falta SEQUENCIA.",NULL),"narrativa explica porta com mesma validacao");
    verificar(sessao("2\n3\n2\n1\n15\n-1\n0\n0\n",
        "Na trilha, passo 2: em E pegou SEQUENCIA.",NULL),"solver explica pista efetivamente coletada");
    verificar(sessao("2\n3\n2\n1\n0\n-1\n0\n0\n",
        "COMPARACAO NO MESMO MAPA","PASSO A PASSO - RELEITURA"),"sem passo a passo ainda compara tres estrategias");
    verificar(sessao("2\n3\n2\n1\n15\n-1\n0\n0\n",
        "LEGENDA - O QUE OS NUMEROS CONTAM","Evento 16:"),"legenda e previa limitada a quinze eventos");
    verificar(sessao("2\n", "Fim da entrada",NULL),"EOF na pausa de abertura do solver encerra");
    fixture = fopen("dados/teste_recusa_temporario.csv","w");
    verificar(fixture != NULL,"cria registros ficticios para recusa de horario");
    if (fixture != NULL) {
        fputs("id,zona,secao,opcao,horario,status\nVR-0002,1,1,1,09:00:00,PENDENTE\nVR-0001,1,1,1,08:00:00,PENDENTE\n",fixture);
        fclose(fixture);
        verificar(sessao("1\n1\nCSV dados/teste_recusa_temporario.csv\nM 2\n0\n0\n",
            "Ordem incompleta: VR-0002",NULL),"recusa nomeia o registro real antes do par invertido");
        verificar(sessao("1\n1\nCSV dados/teste_recusa_temporario.csv\nM 2\n0\n0\n",
            "Horarios: 09:00:00 > 08:00:00.",NULL),"recusa mostra horarios reais causadores da quebra");
    }
    fixture = fopen("dados/teste_recusa_temporario.csv","w");
    if (fixture != NULL) {
        fputs("id,zona,secao,opcao,horario,status\nVR-0002,1,1,1,08:00:00,PENDENTE\nVR-0001,1,1,1,08:00:00,PENDENTE\n",fixture);
        fclose(fixture);
        verificar(sessao("1\n1\nCSV dados/teste_recusa_temporario.csv\nM 3\n0\n0\n",
            "Campo que causou a quebra: id.",NULL),"recusa identifica desempate pelo ID");
    } else verificar(0,"cria registros para recusa de ID");
    remove("dados/teste_recusa_temporario.csv");
    verificar(sessao("2\n0\n0\n","SOLVER DAS CINCO FASES","Selo 1 conquistado"),"submenu solver explicito sem selo");
    verificar(sessao("2\n6\n\n\n\n\n\n0\n0\n",
        "Resumo: cinco solvers concluidos, nenhum selo concedido.","Selo 1 conquistado"),
        "solver 6 executa todas as fases com ASCII ate 78 colunas sem conceder selos");
    verificar(sessao("2\n2\n\n0\n0\n","menor sequencia: 7 acoes.",NULL),"solver F2 encontra minimo e reaplica");
    verificar(sessao("2\n4\n\n0\n0\n","AVL balanceada; buscas conferidas.",NULL),"solver F4 desenha AVL e valida buscas");
    verificar(sessao("2\n5\n\n0\n0\n","trilha consistente - auditoria automatica aprovada.","Selo 5 conquistado"),"solver F5 integra provas sem selo manual");
    verificar(sessao("6\n2042\n0\n0\n2\n1\n\n0\n0\n","Auditoria Quick: APROVADA",NULL),"solver F1 audita lote vazio");
    verificar(sessao("2\n6\n","Fim da entrada",NULL),"EOF na primeira pausa interrompe resolver todas");
    verificar(sessao("6\n2042\n12\n1\n1\n3\n0\n0\n","G e livre.","[G][X]"),"G sem porta e legenda explicita");
    return concluir("jogo");
}
