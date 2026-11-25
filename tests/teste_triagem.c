/* teste_triagem.c - P6/RQ08/Fase 2: solucao da secao 2 do design.
   Cormen 10.1/10.2: estruturas proprias; replay e regra especifica do EP. */
#include <string.h>
#include "triagem.h"
#include "apoio.h"

/* Serializa todo estado para testar igualdade exata sem acesso interno.
   Retorna 1/0; O(6+h), buffer deve ter ao menos 2048 bytes. */
static int capturar(const Triagem *t, char *buf)
{
    FILE *f = tmpfile();
    size_t n;
    if (f == NULL) return 0;
    triagem_imprimir(t, f); rewind(f);
    n = fread(buf, 1, 2047, f); buf[n] = '\0';
    fclose(f);
    return 1;
}

/* Tenta acao recusada e prova que nada mudou; sem retorno, O(h*6). */
static void recusar(Triagem *t, AcaoTriagem acao, int item, const char *descricao)
{
    char antes[2048], depois[2048], motivo[160];
    int a = capturar(t, antes);
    int pode = triagem_pode(t, acao, item, motivo, sizeof motivo);
    int fez = triagem_fazer(t, acao, item, motivo, sizeof motivo);
    int b = capturar(t, depois);
    verificar(a && b && !pode && !fez && motivo[0] != '\0' &&
              strcmp(antes, depois) == 0, descricao);
}

/* Exercita regras, todos os inversos e impasse; retorna 0/1, O(h^2*6). */
int main(void)
{
    const int alvo[] = {2,4,1,6};
    const AcaoTriagem acoes[] = {GUARDAR, ACEITAR, DESCARTAR, ACEITAR,
                                 RECUPERAR, DESCARTAR, ACEITAR};
    const int itens[] = {1,2,3,4,1,5,6};
    char estados[8][2048] = {{0}}, atual[2048], motivo[160];
    Triagem *t = triagem_criar(alvo, 4);
    int i, ok = 1;
    verificar(t != NULL, "cria custodia com alvo como dado");
    if (t == NULL) return concluir("triagem");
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
        if (i == 3) recusar(t, DESCARTAR, 4, "DESCARTAR E4 do alvo recusado");
        if (!triagem_pode(t, acoes[i], itens[i], motivo, sizeof motivo) ||
            !triagem_fazer(t, acoes[i], itens[i], motivo, sizeof motivo) ||
            !capturar(t, estados[i+1])) ok = 0;
    }
    verificar(ok && triagem_concluida(t) && !triagem_impasse(t), "solucao da secao 2 conclui");
    verificar(strstr(estados[7], "LISTA   inicio -> fim : E2 E4 E1 E6") != NULL &&
              strstr(estados[7], "MORTO   fora do alvo  : E3 E5") != NULL, "custodia e arquivo morto corretos");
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
    triagem_destruir(t); triagem_destruir(NULL);
    verificar(!triagem_pode(NULL, VER, 0, motivo, sizeof motivo), "triagem NULL recusada");
    return concluir("triagem");
}
