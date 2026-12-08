/* teste_jogo.c - P11/RQ01/RQ02/RQ08-RQ14: comandos da interface.
   Cormen 2.1: invariantes de progresso; algoritmos nos testes de modulos. */
#include <string.h>
#include "jogo.h"
#include "apoio.h"

/* Rejeita rotulos internos sem explicacao em qualquer tela; O(bytes).
   Texto vazio e permitido; retorno 1 didatico/0 contem token cru. */
static int texto_didatico(const char *s)
{
    const char *proibidos[] = {"Algoritmo=","Tempo_ms","tempo_ms","EE=","DD=",
        "ED=","DE=","fb=","h=","R="};
    size_t i;
    for (i = 0; i < sizeof proibidos/sizeof proibidos[0]; i++)
        if (strstr(s,proibidos[i]) != NULL) return 0;
    return 1;
}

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
        if (n > 79 || !texto_didatico(linha)) formato = 0;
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
    verificar(sessao_fase2("MOVER LISTA FILA\nMOVER FILA LISTA E2\n2 E1\n99\n0\n0\n","[RECUSADO] Escolha um movimento","[OK] FILA"),"comandos invalidos nao executam movimento");
    verificar(sessao_fase2("VOLTAR\n0\n","Ate logo!",NULL),"VOLTAR retorna ao menu");
    verificar(sessao_fase2("","Fim da entrada",NULL),"EOF na Fase 2 encerra limpo");
    verificar(sessao_fase2("2\n","Fim da entrada",NULL),"EOF apos movimento encerra limpo");
    verificar(sessao("2\n2\n\n0\n0\n","Passo 1: FILA -> PILHA (E1)","GUARDAR E1"),"solver F2 mostra replay origem-destino");
    verificar(sessao_fase2("0\n0\n","FILA -> LISTA - se a frente for a que falta","ACEITAR"),"abertura esconde alias antigo");
}

/* Usa o roteiro real da demo, nao uma copia. Confere conclusao e rejeita
   tokens crus, ASCII fora da faixa e linhas longas; O(saida da demo). */
static void testar_demo(void)
{
    FILE *in = fopen("dados/demo_completa.txt","r"), *out = tmpfile();
    char linha[1024];
    int formato = 1, selos = 0, solver = 0, retorno;
    verificar(in != NULL && out != NULL,"abre roteiro real da demo e captura");
    if (in == NULL || out == NULL) {
        if (in != NULL) fclose(in);
        if (out != NULL) fclose(out);
        return;
    }
    retorno = jogo_executar(in,out); rewind(out);
    while (fgets(linha,sizeof linha,out) != NULL) {
        size_t i, n = strlen(linha);
        if (n > 79 || !texto_didatico(linha)) formato = 0;
        for (i = 0; i < n; i++)
            if (linha[i] != '\n' && ((unsigned char)linha[i] < 32 ||
                (unsigned char)linha[i] > 126)) formato = 0;
        if (strstr(linha,"[1][2][3][4][5] 5/5") != NULL) selos = 1;
        if (strstr(linha,"cinco solvers concluidos") != NULL) solver = 1;
    }
    verificar(retorno == 0 && selos && solver,"demo real conclui cinco fases e solver 6");
    verificar(formato,"demo real sem tokens crus, ASCII e ate 78 colunas");
    fclose(in); fclose(out);
}

/* Reabre cada fase em modo avaliador e conta os quatro blocos apos AJUDA.
   Nao concede selos nem altera regras; O(saida das cinco sessoes). */
static void testar_ajuda(void)
{
    const char *blocos[] = {"A HISTORIA","O QUE VOCE VAI APRENDER",
        "O QUE VOCE PRECISA FAZER","COMO JOGAR"};
    int fase;
    for (fase = 1; fase <= 5; fase++) {
        FILE *in = tmpfile(), *out = tmpfile();
        char roteiro[128], linha[1024], nome[80];
        int contagens[4] = {0}, i, ok;
        if (in == NULL || out == NULL) {
            if (in != NULL) fclose(in);
            if (out != NULL) fclose(out);
            verificar(0,"recursos para testar AJUDA"); continue;
        }
        snprintf(roteiro,sizeof roteiro,"6\n2042\n12\n1\n1\n%d\nAJUDA\n0\n0\n",fase);
        fputs(roteiro,in); rewind(in); ok = jogo_executar(in,out) == 0; rewind(out);
        while (fgets(linha,sizeof linha,out) != NULL)
            for (i = 0; i < 4; i++) if (strstr(linha,blocos[i]) != NULL) contagens[i]++;
        for (i = 0; i < 4; i++) if (contagens[i] != 2) ok = 0;
        snprintf(nome,sizeof nome,"AJUDA da fase %d repete os quatro blocos",fase);
        verificar(ok,nome); fclose(in); fclose(out);
    }
}

/* Cobre menus novos, vazio, erros e os atalhos antigos ja testados acima.
   Cada sessao confere ASCII e tokens; O(saida e algoritmos solicitados). */
static void testar_didatica(void)
{
    const char *laboratorio = "6\n2042\n12\n1\n1\n4\n2\n1\n1\n10\n1\n20\n1\n30\n2\n20\n2\n99\n3\n0\n";
    verificar(texto_didatico("") && texto_didatico("Bubble Sort: comparacoes"),
        "texto didatico aceita vazio e frase normal");
    verificar(!texto_didatico("Algoritmo=1") && !texto_didatico("Tempo_ms=1") &&
        !texto_didatico("EE=1") && !texto_didatico("fb=0"),"detector rejeita tokens crus");
    verificar(sessao("1\n1\n1\n4\n0\n","O Bubble Sort fez",NULL),"Bubble Sort com menu e criterio separados");
    verificar(sessao("1\n1\n1\n4\n0\n","VOCE APRENDEU:",NULL),"selo resume o que voce aprendeu");
    verificar(sessao("1\n1\n2\n4\n0\n","O Merge Sort fez",NULL),"Merge Sort por menu");
    verificar(sessao("1\n1\n3\n4\n0\n","O Quick Sort fez",NULL),"Quick Sort por menu");
    verificar(sessao("1\n1\n4\n4\n0\n","O Quick Sort fez",NULL),"comparar os tres por menu");
    verificar(sessao("1\n1\n5\ndados/registros.csv\n1\n4\n0\n","Tabela CSV carregada",NULL),"carregar tabela por menu");
    verificar(sessao("1\n1\n5\ndados/inexistente.csv\n0\n0\n","[RECUSADO]",NULL),"arquivo ausente explica erro");
    verificar(sessao("6\n2042\n0\n0\n1\n1\n1\n4\n0\n","O Bubble Sort fez 0 comparacoes",NULL),"lote vazio continua valido");
    verificar(sessao("1\n1\n1\n\n99\n4\n0\n","Entrada invalida",NULL),"criterio vazio e fora da faixa recusados");
    verificar(sessao("1\n1\n1\n","Fim da entrada",NULL),"EOF na escolha do criterio");
    verificar(sessao("6\n2042\n12\n1\n1\n3\n2\n0\n0\n","2) D - Unidade Leste (Porta trancada",NULL),"destinos numerados mostram nome e porta");
    verificar(sessao("6\n2042\n12\n1\n1\n3\n2\n3\n1\n2\n3\n0\n","Selo 3 conquistado",NULL),"mapa inteiro pelos numeros locais do menu");
    verificar(sessao("6\n2042\n12\n1\n1\n3\n5\n0\n0\n","Estado ou destino invalido.",NULL),"destino numerico inexistente nao move");
    verificar(sessao(laboratorio,"FICHA DA ESQUERDA",NULL),"fichas lado a lado");
    verificar(sessao(laboratorio,"20 (altura 2, equilibrio +0)",NULL),"arvore apos 10 20 30 tem raiz 20");
    verificar(sessao(laboratorio,"A arvore ficou torta para a direita",NULL),"rotacao explica o motivo real");
    verificar(sessao(laboratorio,"Inexistente.",NULL),"procura ausente no menu novo");
    verificar(sessao("6\n2042\n12\n1\n1\n4\n2\n1\n2\n5\n1\nabc\n10\n3\n0\n","Entrada invalida",NULL),"numero invalido no laboratorio pede de novo");
    verificar(sessao("6\n2042\n12\n1\n1\n4\n2\n1\n1\n","Fim da entrada",NULL),"EOF ao digitar figurinha");
    verificar(sessao("6\n2042\n12\n1\n1\n5\n2\nA B D\n0\n0\n","Passo 2: Porta trancada",NULL),"nova trilha por menu usa mesma validacao");
    verificar(sessao("6\n2042\n12\n1\n1\n5\n1\n0\n0\n","Caminho ou origem invalida",NULL),"trilha anterior vazia continua recusada");
    testar_ajuda(); testar_demo();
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
        "vou explorar este estado.", "repetido", "ORDENADA por fichas",
        "Passo 2: Porta trancada", "Passo 3: Porta trancada",
        "Auditoria reiniciada; selos preservados.", "MODELO DE INTELIGENCIA ARTIFICIAL"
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
        fputs("id,zona,secao,opcao,horario,status\nVR-0001,1,1,1,08:00:00,PENDENTE\nVR-0002,1,1,1,09:00:00,PENDENTE\n",fixture);
        fclose(fixture);
        verificar(sessao("1\n1\nCSV dados/teste_recusa_temporario.csv\nM 2\n0\n0\n",
            "Ordem incompleta: VR-0002",NULL),"recusa nomeia o registro real antes do par invertido");
        verificar(sessao("1\n1\nCSV dados/teste_recusa_temporario.csv\nM 2\n0\n0\n",
            "Horarios: 09:00:00 > 08:00:00.",NULL),"recusa mostra horarios reais causadores da quebra");
    }
    fixture = fopen("dados/teste_recusa_temporario.csv","w");
    if (fixture != NULL) {
        fputs("id,zona,secao,opcao,horario,status\nVR-0001,1,1,1,08:00:00,PENDENTE\nVR-0002,1,1,1,08:00:00,PENDENTE\n",fixture);
        fclose(fixture);
        verificar(sessao("1\n1\nCSV dados/teste_recusa_temporario.csv\nM 3\n0\n0\n",
            "Campo que causou a quebra: id.",NULL),"recusa identifica desempate pelo ID");
    } else verificar(0,"cria registros para recusa de ID");
    remove("dados/teste_recusa_temporario.csv");
    verificar(sessao("2\n0\n0\n","SOLVER DAS CINCO FASES","Selo 1 conquistado"),"submenu solver explicito sem selo");
    verificar(sessao("2\n6\n\n\n\n\n\n0\n0\n",
        "Resumo: cinco solvers concluidos, nenhum selo concedido.","Selo 1 conquistado"),
        "solver 6 executa todas as fases com ASCII ate 78 colunas sem conceder selos");
    verificar(sessao("2\n2\n\n0\n0\n","menor sequencia: 7",NULL),"solver F2 encontra minimo e reaplica");
    verificar(sessao("2\n4\n\n0\n0\n","Arvore AVL equilibrada;",NULL),"solver F4 desenha AVL e valida buscas");
    verificar(sessao("2\n5\n\n0\n0\n","trilha consistente - auditoria automatica aprovada.","Selo 5 conquistado"),"solver F5 integra provas sem selo manual");
    verificar(sessao("6\n2042\n0\n0\n2\n1\n\n0\n0\n","Auditoria Quick Sort: APROVADA",NULL),"solver F1 audita lote vazio");
    verificar(sessao("2\n6\n","Fim da entrada",NULL),"EOF na primeira pausa interrompe resolver todas");
    verificar(sessao("6\n2042\n12\n1\n1\n3\n0\n0\n","G e livre.","[G][X]"),"G sem porta e legenda explicita");
    testar_movimentos();
    testar_didatica();
    verificar(sessao("5\n\n0\n","Segundo o relato do aluno Eriton Goncalves",NULL),"opcao 5 apresenta relato atribuido ao aluno");
    verificar(sessao("5\n\n0\n","Cognition AI",NULL),"curadoria identifica a IA");
    verificar(sessao("5\n\n0\n","Na etapa 1",NULL),"curadoria explica etapa inicial");
    verificar(sessao("5\n\n0\n","em diante",NULL),"curadoria explica mudanca de autoria");
    verificar(sessao("5\n\n0\n","QA/tester",NULL),"curadoria explica papel de testador");
    verificar(sessao("5\n\n0\n","A validacao esta em andamento.",NULL),"curadoria nao declara validacao concluida");
    verificar(sessao("5\n\n0\n","docs/guia_codigo_c.pdf",NULL),"curadoria indica material de estudo");
    verificar(sessao("5\n\n0\n","MODELO DE INTELIGENCIA ARTIFICIAL",NULL),"Enter na curadoria preserva registro CSV");
    verificar(sessao("5\n0\n","Ate logo!","Fim da entrada"),"comando na pausa da curadoria e preservado");
    verificar(sessao("5\n","Fim da entrada","MODELO DE INTELIGENCIA ARTIFICIAL"),"EOF na curadoria encerra sem ler CSV");
    return concluir("jogo");
}
