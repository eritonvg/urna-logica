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

/* Abre a Fase 2 apos o selo 1 e envia comandos, incluindo EOF opcional.
   Busca esperado/proibido com a mesma auditoria ASCII; 1/0, O(saida). */
static int sessao_fase2(const char *comandos, const char *esperado, const char *proibido)
{
    char roteiro[2048];
    snprintf(roteiro,sizeof roteiro,"1\n1\nM 4\n1\n2\n%s",comandos);
    return sessao(roteiro,esperado,proibido);
}

/* Confere comandos numericos, textos, aliases, vazios e recusas reais.
   Sem parametros/retorno; cada sessao tambem verifica ASCII e largura.
   Custo O(saida das sessoes), sem acrescentar regras ao teste. */
static void testar_movimentos(void)
{
    verificar(sessao_fase2("2\n0\n0\n","[OK] FILA -> PILHA (E1).",NULL),"opcao 2 escolhe frente E1 sem ID");
    verificar(sessao_fase2("2\n1\n0\n0\n","[OK] FILA -> LISTA (E2).",NULL),"opcao 1 escolhe nova frente E2");
    verificar(sessao_fase2("2\n1\n4\n0\n0\n","[OK] FILA -> LIXEIRA (E3).",NULL),"opcao 4 move frente E3");
    verificar(sessao_fase2("2\n1\n4\n1\n3\n0\n0\n","[OK] PILHA -> LISTA (E1).",NULL),"opcao 3 escolhe topo E1");
    verificar(sessao_fase2("2\n5\n1\n0\n0\n","[RECUSADO] E1 nao pode ir para a LISTA agora:",NULL),"opcao 5 restaura frente E1");
    verificar(sessao_fase2("2\n1\n4\n1\n3\n4\n1\n0\n","Selo 2 conquistado",NULL),"sete movimentos numericos concluem fase");
    verificar(sessao_fase2("mOvEr fIlA pIlHa\n0\n0\n","[OK] FILA -> PILHA (E1).",NULL),"texto FILA PILHA ignora caixa");
    verificar(sessao_fase2("MOVER FILA PILHA\nmover fila lista\n0\n0\n","[OK] FILA -> LISTA (E2).",NULL),"texto FILA LISTA escolhe frente");
    verificar(sessao_fase2("MOVER FILA PILHA\nMOVER FILA LISTA\nMOVER FILA LIXEIRA\n0\n0\n","[OK] FILA -> LIXEIRA (E3).",NULL),"texto FILA LIXEIRA escolhe frente");
    verificar(sessao_fase2("2\n1\n4\n1\nmover pilha lista\n0\n0\n","[OK] PILHA -> LISTA (E1).",NULL),"texto PILHA LISTA escolhe topo");
    verificar(sessao_fase2("2\ndesfazer\n0\n0\n","[OK] Ultima jogada desfeita.",NULL),"texto DESFAZER ignora caixa");
    verificar(sessao_fase2("guardar\naceitar\ndescartar\naceitar\nrecuperar\ndescartar\naceitar\n0\n","Selo 2 conquistado",NULL),"aliases antigos sem ID ainda concluem");
    verificar(sessao_fase2("GUARDAR E2\n2\n0\n0\n","[OK] FILA -> PILHA (E1).","[OK] FILA -> PILHA (E2)."),"alias com ID errado nao move item escondido");
    verificar(sessao_fase2("1\n0\n0\n","[RECUSADO] E1 nao pode ir para a LISTA agora:",NULL),"recusa cita evidencia e destino LISTA");
    verificar(sessao_fase2("1\n0\n0\n","[DICA] Opcao 2: FILA -> PILHA (guarde E1 para depois).",NULL),"recusa sugere movimento permitido real");
    verificar(sessao_fase2("3\n0\n0\n","PILHA -> LISTA: pilha vazia; nenhum item para mover.","(E0)"),"pilha vazia recusa sem fabricar item");
    verificar(sessao_fase2("4\n0\n0\n","FILA -> LIXEIRA: E1 pertence ao alvo",NULL),"item do alvo recusa destino LIXEIRA");
    verificar(sessao_fase2("2\n2\n2\n2\n0\n0\n","FILA -> PILHA: a PILHA esta cheia",NULL),"pilha cheia conserva limite das regras");
    verificar(sessao_fase2("5\n0\n0\n","Historico vazio: nada para desfazer.",NULL),"desfazer sem historico continua recusado");
    verificar(sessao_fase2("2\n1\n4\n1\n3\n2\n2\n1\n3\n0\n","FILA vazia; nenhum item para mover.", "(E0)"),"fila vazia recusa sem fabricar evidencia");
    verificar(sessao_fase2("2\n0\n0\n","3) PILHA -> LISTA   (move E1)",NULL),"menu atualiza topo apos movimento");
    verificar(sessao_fase2("3\n0\n0\n","3) PILHA -> LISTA   (pilha vazia)",NULL),"menu rotula pilha vazia");
    verificar(sessao_fase2("2\n1\n0\n0\n","Opcao 4: FILA -> LIXEIRA (E3 nao pertence ao alvo).",NULL),"dica dinamica apos dois movimentos");
    verificar(sessao_fase2("2\n1\n4\n1\n0\n0\n","Opcao 3: PILHA -> LISTA (E1 e a que falta).",NULL),"dica prioriza topo correto");
    verificar(sessao_fase2("2\n0\n0\n","Opcao 1: FILA -> LISTA (E2 e a que falta).",NULL),"dica identifica frente correta");
    verificar(sessao_fase2("6\n0\n0\n","REGRA DE BOLSO - LEIA NESTA ORDEM",NULL),"opcao 6 abre ajuda");
    verificar(sessao_fase2("ajuda\n0\n0\n","REGRA DE BOLSO - LEIA NESTA ORDEM",NULL),"AJUDA continua funcionando");
    verificar(sessao_fase2("2\nr\n1\n0\n0\n","[RECUSADO] E1 nao pode ir para a LISTA agora:",NULL),"R reinicia estruturas");
    verificar(sessao_fase2("MOVER LISTA FILA\nMOVER FILA LISTA E2\n2 E1\n99\n0\n0\n","[RECUSADO] Comando invalido.","[OK] FILA"),"comandos invalidos nao executam movimento");
    verificar(sessao_fase2("VOLTAR\n0\n","Ate logo!",NULL),"VOLTAR retorna ao menu");
    verificar(sessao_fase2("","Fim da entrada",NULL),"EOF na Fase 2 encerra limpo");
    verificar(sessao_fase2("2\n","Fim da entrada",NULL),"EOF apos movimento encerra limpo");
    verificar(sessao("2\n2\n\n0\n0\n","Passo 1: FILA -> PILHA (E1)","GUARDAR E1"),"solver F2 mostra replay origem-destino");
    verificar(sessao_fase2("0\n0\n","FILA -> LISTA: so se for a proxima evidencia do alvo.","ACEITAR"),"abertura esconde alias antigo");
}

/* Joga quatro fases, reinicia mantendo selos e explora solver/erros.
   Retorna codigo 0/1, O(saida + buscas); nao repete benchmark de ordenacao. */
int main(void)
{
    const char *roteiro =
        "1\n1\nCSV dados/registros.csv\nCOMPARAR 4\n"
        "1\n2\n1\nAJUDA\n2\n5\nR\n"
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
        "Opcao 4: FILA -> LIXEIRA (E3 nao pertence ao alvo).",NULL),"dica real apos duas jogadas");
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
    testar_movimentos();
    return concluir("jogo");
}
