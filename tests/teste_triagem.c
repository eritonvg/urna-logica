/* teste_triagem.c - P6/RQ08/Fase 2: solucao da secao 2 do design.
   Cormen 10.1/10.2: estruturas proprias; replay e regra especifica do EP. */
#include <string.h>
#include "triagem.h"
#include "apoio.h"

/* Serializa todo estado para testar igualdade exata sem acesso interno.
   Retorna 1/0; O(6+h), buffer deve ter ao menos 8192 bytes. */
static int capturar(const Triagem *t, char *buf)
{
    FILE *f = tmpfile();
    size_t n;
    if (f == NULL) return 0;
    triagem_imprimir(t, f); rewind(f);
    n = fread(buf, 1, 8191, f); buf[n] = '\0';
    fclose(f);
    return 1;
}

/* Tenta acao recusada e prova que nada mudou; sem retorno, O(h*6). */
static void recusar(Triagem *t, AcaoTriagem acao, int item, const char *descricao)
{
    char antes[8192], depois[8192], motivo[160];
    int a = capturar(t, antes);
    int pode = triagem_pode(t, acao, item, motivo, sizeof motivo);
    int fez = triagem_fazer(t, acao, item, motivo, sizeof motivo);
    int b = capturar(t, depois);
    verificar(a && b && !pode && !fez && motivo[0] != '\0' &&
              strcmp(antes, depois) == 0, descricao);
}

/* Compara BFS real com limite inferior independente: os seis itens saem
   da fila e E1 exige uma recuperacao extra, portanto pelo menos 7 acoes.
   Reaplica resultado nas APIs manuais, testa copias, chaves, vazio e erro.
   Sem parametros/retorno, O(custo das buscas + h*6). */
static void testar_solver(void)
{
    const int alvo[] = {2,4,1,6}, impossivel[] = {6,5,4,3,2,1}, curto[] = {1};
    Triagem *t = triagem_criar(alvo,4), *c;
    SolucaoTriagem r = {0};
    int i, ok;
    long chave = triagem_chave(t);
    verificar(t != NULL && triagem_resolver(t,&r) && r.encontrou && r.n == 7,
              "BFS minima: 6 saidas obrigatorias da fila + recuperar E1 = 7");
    verificar(triagem_chave(t) == chave,"solver nao modifica configuracao inicial");
    ok = r.encontrou;
    for (i = 0; ok && i < r.n; i++) ok = triagem_pode(t,r.acoes[i],r.itens[i],NULL,0) &&
        triagem_fazer(t,r.acoes[i],r.itens[i],NULL,0);
    verificar(ok && triagem_concluida(t),"replay da solucao usa as mesmas regras manuais");
    c = triagem_copiar(t);
    verificar(c != NULL && triagem_chave(c) == triagem_chave(t) &&
        triagem_fazer(c,DESFAZER,0,NULL,0) && !triagem_concluida(c) && triagem_concluida(t),
        "copia profunda preserva historico e desfaz sem afetar origem");
    verificar(chave != triagem_chave(t) && triagem_chave(c) != triagem_chave(t),
              "configuracoes distintas tem chaves distintas");
    triagem_destruir(c); triagem_destruir(t);
    t = triagem_criar(impossivel,6);
    verificar(triagem_resolver(t,&r) && !r.encontrou && r.expandidos > 0,
              "alvo reverso impossivel esgota BFS e retorna sem solucao");
    triagem_destruir(t); t = triagem_criar(NULL,0);
    verificar(triagem_resolver(t,&r) && r.encontrou && r.n == 0 && r.expandidos == 1,
              "alvo vazio exige zero acoes");
    triagem_destruir(t); t = triagem_criar(curto,1); c = triagem_copiar(t);
    triagem_fazer(t,GUARDAR,1,NULL,0); triagem_fazer(t,DESCARTAR,2,NULL,0);
    triagem_fazer(t,RECUPERAR,1,NULL,0);
    triagem_fazer(c,GUARDAR,1,NULL,0); triagem_fazer(c,RECUPERAR,1,NULL,0);
    triagem_fazer(c,DESCARTAR,2,NULL,0);
    verificar(triagem_chave(t) == triagem_chave(c),
              "mesma configuracao por historicos diferentes tem chave canonica igual");
    triagem_destruir(t); triagem_destruir(c);
    verificar(!triagem_resolver(NULL,&r) && !triagem_resolver(NULL,NULL) &&
              triagem_copiar(NULL) == NULL && triagem_chave(NULL) == -1,"solver/copia/chave recusam NULL");
}

/* Exercita regras, todos os inversos e impasse; retorna 0/1, O(h^2*6). */
int main(void)
{
    const int alvo[] = {2,4,1,6};
    const AcaoTriagem acoes[] = {GUARDAR, ACEITAR, DESCARTAR, ACEITAR,
                                 RECUPERAR, DESCARTAR, ACEITAR};
    const int itens[] = {1,2,3,4,1,5,6};
    char estados[8][8192] = {{0}}, atual[8192], motivo[160];
    Triagem *t = triagem_criar(alvo, 4);
    int i, ok = 1;
    verificar(t != NULL, "cria custodia com alvo como dado");
    if (t == NULL) return concluir("triagem");
    { int frente, topo, proxima;
      long antes = triagem_chave(t);
      triagem_consultar(t,&frente,&topo,&proxima);
      verificar(frente == 1 && topo == 0 && proxima == 2,"consulta inicial para menu automatico");
      triagem_consultar(t,NULL,NULL,NULL);
      verificar(triagem_chave(t) == antes,"consultar ponteiros opcionais nao altera estado"); }
    { AcaoTriagem a; int item;
      capturar(t,estados[0]);
      verificar(triagem_sugerir(t,&a,&item,motivo,sizeof motivo) && a == GUARDAR && item == 1 &&
                triagem_pode(t,a,item,NULL,0),"dica inicial derivada de validacao real");
      capturar(t,atual);
      verificar(strcmp(atual,estados[0]) == 0,"pedir dica nao altera estruturas"); }
    recusar(t, ACEITAR, 1, "ACEITAR E1 primeiro recusa sem alterar");
    recusar(t, RECUPERAR, 1, "RECUPERAR com pilha vazia");
    recusar(t, DESFAZER, 0, "DESFAZER historico vazio");
    recusar(t, GUARDAR, 2, "nao pode escolher item atras da frente");
    recusar(t, (AcaoTriagem)99, 0, "acao desconhecida");
    capturar(t, estados[0]);
    verificar(triagem_fazer(t, VER, 0, motivo, sizeof motivo) &&
              capturar(t, atual) && strcmp(atual, estados[0]) == 0,
              "VER nao modifica nenhuma estrutura nem historico");
    for (i = 0; i < 7; i++) {
        { AcaoTriagem a; int item;
          verificar(triagem_sugerir(t,&a,&item,motivo,sizeof motivo) &&
                    triagem_pode(t,a,item,NULL,0),"dica local sempre e uma acao permitida"); }
        if (i == 3) recusar(t, DESCARTAR, 4, "DESCARTAR E4 do alvo recusado");
        if (!triagem_pode(t, acoes[i], itens[i], motivo, sizeof motivo) ||
            !triagem_fazer(t, acoes[i], itens[i], motivo, sizeof motivo) ||
            !capturar(t, estados[i+1])) ok = 0;
    }
    verificar(ok && triagem_concluida(t) && !triagem_impasse(t), "solucao da secao 2 conclui");
    verificar(strstr(estados[7], "LISTA:    [E2]->[E4]->[E1]->[E6]") != NULL &&
              strstr(estados[7], "LIXEIRA: <E3> <E5>") != NULL, "custodia e arquivo morto corretos");
    { int frente, topo, proxima;
      triagem_consultar(t,&frente,&topo,&proxima);
      verificar(frente == 0 && topo == 0 && proxima == 0,"consulta estruturas vazias e alvo concluido"); }
    verificar(!triagem_sugerir(t,NULL,NULL,motivo,sizeof motivo) && strstr(motivo,"Corrente completa") != NULL,
              "dica em triagem concluida nao recomenda acao");
    for (i = 6; i >= 0; i--) {
        verificar(triagem_fazer(t, DESFAZER, 0, motivo, sizeof motivo) &&
                  capturar(t, atual) && strcmp(atual, estados[i]) == 0,
                  "desfazer restaura exatamente snapshot anterior");
    }
    recusar(t, DESFAZER, 0, "historico esgotado apos sete desfazeres");
    verificar(!triagem_concluida(t), "desfazer conclusao reabre desafio");
    triagem_destruir(t);
    { const int outro[] = {4,1,2,3,5,6};
      t = triagem_criar(outro, 6); }
    verificar(t != NULL, "cria alvo alternativo");
    if (t != NULL) {
        int proxima;
        triagem_consultar(t,NULL,NULL,&proxima);
        verificar(proxima == 4,"consulta usa alvo alternativo sem sequencia fixa");
        for (i = 1; i <= 3; i++) verificar(triagem_fazer(t, GUARDAR, i, motivo, sizeof motivo),
                                          "preenche pilha temporaria");
        recusar(t, GUARDAR, 4, "GUARDAR com limite 3");
        verificar(triagem_fazer(t, ACEITAR, 4, motivo, sizeof motivo), "aceita E4 no alvo alternativo");
        recusar(t, RECUPERAR, 3, "RECUPERAR topo diferente do proximo alvo");
        triagem_destruir(t);
    }
    { const int impasse[] = {1,2}; t = triagem_criar(impasse, 2); }
    if (t != NULL) {
        triagem_fazer(t, GUARDAR, 1, motivo, sizeof motivo);
        triagem_fazer(t, GUARDAR, 2, motivo, sizeof motivo);
        for (i = 3; i <= 6; i++) triagem_fazer(t, DESCARTAR, i, motivo, sizeof motivo);
        { AcaoTriagem a; int item;
          verificar(triagem_sugerir(t,&a,&item,motivo,sizeof motivo) && a == DESFAZER,
                    "impasse sugere desfazer em vez de movimento impossivel"); }
        verificar(triagem_impasse(t), "fila vazia e topo bloqueado detectam impasse");
        verificar(triagem_fazer(t, DESFAZER, 0, motivo, sizeof motivo) &&
                  !triagem_impasse(t), "desfazer permite sair do impasse");
        triagem_destruir(t);
    } else verificar(0, "cria impasse");
    { const int ruim[] = {1,1};
      verificar(triagem_criar(ruim, 2) == NULL && triagem_criar(NULL, 1) == NULL,
                "recusa alvo duplicado ou NULL"); }
    t = triagem_criar(NULL, 0);
    verificar(t != NULL && triagem_concluida(t), "alvo vazio concluido");
    verificar(!triagem_sugerir(t,NULL,NULL,NULL,0),"dica aceita alvo vazio e buffer ausente");
    { int proxima = -1;
      triagem_consultar(t,NULL,NULL,&proxima);
      verificar(proxima == 0,"consulta aceita alvo vazio"); }
    triagem_destruir(t); triagem_destruir(NULL);
    verificar(!triagem_sugerir(NULL,NULL,NULL,motivo,sizeof motivo) && strstr(motivo,"invalida") != NULL,
              "dica NULL devolve motivo sem falhar");
    verificar(!triagem_pode(NULL, VER, 0, motivo, sizeof motivo), "triagem NULL recusada");
    { int frente = -1, topo = -1, proxima = -1;
      triagem_consultar(NULL,&frente,&topo,&proxima);
      verificar(frente == 0 && topo == 0 && proxima == 0,"consulta NULL zera saidas sem falhar"); }
    testar_solver();
    return concluir("triagem");
}
