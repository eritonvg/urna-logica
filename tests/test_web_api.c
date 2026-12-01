/* test_web_api.c - Joga as cinco fases pela ponte C e valida JSON sem
   dependencias externas. Parser restrito ao JSON padrao; nao participa
   do jogo. Testa casos normais, vazios, recusas e isolamento do Solver. */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "apoio.h"
#include "web_api.h"
#include "triagem.h"
#include "busca.h"

/* Ignora espacos permitidos pelo JSON; avanca ponteiro, O(bytes). */
static void espacos(const char **p)
{ while (**p == ' ' || **p == '\t' || **p == '\r' || **p == '\n') (*p)++; }

/* Reconhece string JSON e escapes, sem aceitar controles crus; 1/0, O(n). */
static int string_json(const char **p)
{
    if (*(*p)++ != '"') return 0;
    while (**p && **p != '"') {
        unsigned char c = (unsigned char)*(*p)++;
        if (c < 32) return 0;
        if (c == '\\') {
            int i;
            char escape = **p;
            if (!escape) return 0;
            (*p)++;
            if (escape == 'u') {
                for (i = 0; i < 4; i++) {
                    if (!isxdigit((unsigned char)**p)) return 0;
                    (*p)++;
                }
            } else if (!strchr("\"\\/bfnrt",escape)) return 0;
        }
    }
    if (**p != '"') return 0;
    (*p)++; return 1;
}

/* Reconhece um valor JSON, incluindo objetos/arrays vazios. O(bytes).
   Profundidade limitada protege o proprio teste contra entrada invalida. */
static int valor_json(const char **p, int profundidade)
{
    if (profundidade > 100) return 0;
    espacos(p);
    if (**p == '"') return string_json(p);
    if (**p == '{' || **p == '[') {
        int objeto = **p == '{';
        char fim = objeto ? '}' : ']';
        (*p)++; espacos(p);
        if (**p == fim) { (*p)++; return 1; }
        for (;;) {
            if (objeto) {
                if (**p != '"' || !string_json(p)) return 0;
                espacos(p);
                if (**p != ':') return 0;
                (*p)++;
            }
            if (!valor_json(p,profundidade+1)) return 0;
            espacos(p);
            if (**p == fim) { (*p)++; return 1; }
            if (**p != ',') return 0;
            (*p)++; espacos(p);
        }
    }
    if (strncmp(*p,"true",4) == 0) { *p += 4; return 1; }
    if (strncmp(*p,"false",5) == 0) { *p += 5; return 1; }
    if (strncmp(*p,"null",4) == 0) { *p += 4; return 1; }
    if (**p == '-') (*p)++;
    if (**p == '0') (*p)++;
    else {
        if (**p < '1' || **p > '9') return 0;
        do { (*p)++; } while (isdigit((unsigned char)**p));
    }
    if (**p == '.') {
        (*p)++;
        if (!isdigit((unsigned char)**p)) return 0;
        do { (*p)++; } while (isdigit((unsigned char)**p));
    }
    if (**p == 'e' || **p == 'E') {
        (*p)++; if (**p == '+' || **p == '-') (*p)++;
        if (!isdigit((unsigned char)**p)) return 0;
        do { (*p)++; } while (isdigit((unsigned char)**p));
    }
    return 1;
}

/* Confere documento inteiro e copia logica de sucesso esperada. O(bytes). */
static const char *resposta(const char *j, int ok)
{
    const char *p = j;
    int valido = valor_json(&p,0);
    espacos(&p);
    verificar(valido && *p == '\0',"API retorna documento JSON completo e valido");
    verificar(strncmp(j,ok ? "{\"ok\":true" : "{\"ok\":false",ok ? 10 : 11) == 0,
              ok ? "API confirma operacao" : "API recusa operacao sem corromper JSON");
    return j;
}

/* Le selo da partida manual (primeiro jogo), nao do Solver. O(bytes). */
static unsigned int selos(const char *j)
{
    unsigned int s = 999;
    const char *p = strstr(j,"\"jogo\":{\"selos\":");
    if (p) sscanf(p,"\"jogo\":{\"selos\":%u",&s);
    return s;
}

/* Fluxo manual completo, recusas/undo/reset/vazio e os cinco Solvers.
   Solucoes sao obtidas dos algoritmos C, depois reaplicadas pela API. */
int main(void)
{
    const char *j;
    Triagem *t;
    SolucaoTriagem s;
    Grafo *g;
    ResultadoBusca *r;
    int i, fase;
    const int alvo[] = {2,4,1,6};
    j = resposta(web_init(),1);
    verificar(selos(j) == 0 && strstr(j,"\"aberto\":false"),"cofre inicia fechado e sem selos");
    j = resposta(web_f5_run(),0);
    verificar(selos(j) == 0 && strstr(j,"Quatro selos anteriores: nao"),"selo 5 exige explicitamente os quatro anteriores");
    resposta(web_f2_move(1),0);
    resposta(web_f3_move(2),0);
    resposta(web_f4_finish(),0);
    resposta(web_solver_start(0),0);
    resposta(web_solver_next(),0);
    resposta(web_f1_generate(42,-1),0);
    resposta(web_f1_generate(42,10000),0);
    resposta(web_f1_sort(0,4),0);
    resposta(web_f1_sort(1,5),0);
    resposta(web_f1_generate(42,0),1);
    j = resposta(web_f1_sort(4,1),0);
    verificar(selos(j) == 0 && strstr(j,"somente o criterio 4 vale selo"),"lote vazio e ordem parcial nao concedem selo");
    resposta(web_f1_generate(42,12),1);
    resposta(web_f1_shuffle(),1);
    resposta(web_f1_generate(42,12),1);
    j = resposta(web_f1_sort(1,1),0);
    verificar(selos(j) == 0 && strstr(j,"Ordem incompleta"),"auditoria conserva mensagem de recusa da ordem incompleta");
    j = resposta(web_f1_sort(4,4),1);
    verificar(selos(j) == 1 && strstr(j,"\"comparacoes\":66"),"tres sorts reais e criterio completo concedem selo 1");
    resposta(web_f2_move(0),0);
    resposta(web_f2_move(5),0);
    resposta(web_f2_move(3),0);
    resposta(web_f2_move(1),0);
    resposta(web_f2_move(2),1);
    j = resposta(web_f2_move(1),1);
    verificar(strstr(j,"\"areas\":[[3,4,5,6],[1],[2],[]]") != NULL,"snapshot decodifica fila, pilha, lista e lixeira reais");
    resposta(web_f2_move(1),0);
    j = resposta(web_f2_move(5),1);
    verificar(strstr(j,"\"areas\":[[2,3,4,5,6],[1],[],[]]") != NULL,"desfazer restaura estruturas e ordem exatas");
    resposta(web_f2_reset(),1);
    t = triagem_criar(alvo,4);
    verificar(t && triagem_resolver(t,&s) && s.encontrou,"BFS real calcula solucao para jogar pela API");
    if (t && s.encontrou) for (i = 0; i < s.n; i++) resposta(web_f2_move((int)s.acoes[i]),1);
    triagem_destruir(t);
    j = resposta(web_state(),1);
    verificar(selos(j) == 3 && strstr(j,"\"concluida\":true"),"triagem via API concede selo 2");
    resposta(web_f3_move(99),0);
    resposta(web_f3_move(1),1);
    resposta(web_f3_move(3),0);
    resposta(web_f3_reset(),1);
    g = grafo_cenario(1); r = busca_executar(g,BUSCA_BFS);
    verificar(r && r->encontrou,"BFS do mapa calcula caminho para o teste");
    if (r && r->encontrou) for (i = 1; i < r->n_caminho; i++) resposta(web_f3_move(r->caminho[i]),1);
    busca_destruir(r); grafo_destruir(g);
    j = resposta(web_state(),1);
    verificar(selos(j) == 7 && strstr(j,"\"objetivo\":true"),"mapa validado concede selo 3");
    j = resposta(web_f5_run(),0);
    verificar(selos(j) == 7,"trilha valida sem selo 4 ainda nao concede selo 5");
    resposta(web_f4_finish(),0);
    resposta(web_f4_insert(10),0);
    resposta(web_f4_find(10),0);
    resposta(web_f4_answer(9),0);
    resposta(web_f4_answer(1),0);
    resposta(web_f4_answer(2),1);
    resposta(web_f4_reset(),1);
    resposta(web_f4_answer(2),1);
    resposta(web_f4_answer(1),1);
    resposta(web_f4_answer(1),0);
    resposta(web_f4_insert(100000000),0);
    resposta(web_f4_insert(10),1);
    resposta(web_f4_insert(20),1);
    j = resposta(web_f4_insert(30),1);
    verificar(strstr(j,"Rotacao simples a esquerda") && strstr(j,"\"arvore\":{\"chave\":20"),"AVL propria gira e exporta estrutura e frase da rotacao");
    resposta(web_f4_insert(20),1);
    j = resposta(web_f4_find(20),1);
    verificar(strstr(j,"Encontrada.") != NULL,"busca na AVL encontra numero existente");
    j = resposta(web_f4_find(-1),1);
    verificar(strstr(j,"Inexistente.") != NULL,"busca na AVL informa numero ausente");
    j = resposta(web_f4_finish(),1);
    verificar(selos(j) == 15,"duas respostas certas liberam selo 4");
    j = resposta(web_f5_run(),1);
    verificar(selos(j) == 31 && strstr(j,"\"aberto\":true") && strstr(j,"\"comparativo\":true"),"relatorio C aprova cinco fases e abre o cofre");
    for (fase = 1; fase <= 5; fase++) {
        j = resposta(web_solver_start(fase),1);
        verificar(selos(j) == 31 && strstr(j,"\"jogo\":{\"selos\":0"),"cada Solver tem memoria separada e nenhum selo");
        if (fase == 2) for (i = 0; i < s.n; i++) resposta(web_solver_next(),1);
    }
    resposta(web_f2_reset(),1); resposta(web_f3_reset(),1); resposta(web_f4_reset(),1);
    verificar(selos(web_state()) == 31,"reiniciar fases preserva conquistas manuais");
    resposta(web_init(),1);
    resposta(web_solver_start(6),1);
    resposta(web_solver_next(),1);
    for (i = 0; i < s.n; i++) resposta(web_solver_next(),1);
    resposta(web_solver_next(),1); resposta(web_solver_next(),1);
    j = resposta(web_solver_next(),1);
    verificar(selos(j) == 0 && strstr(j,"\"fase\":5") && strstr(j,"\"consistente\":true"),"Solver completo audita sem conceder selos manuais");
    resposta(web_solver_next(),1);
    resposta(web_shutdown(),1);
    j = resposta(web_state(),1);
    verificar(selos(j) == 0,"API reinicializa com seguranca depois de liberar memoria");
    resposta(web_shutdown(),1);
    return concluir("web_api");
}
