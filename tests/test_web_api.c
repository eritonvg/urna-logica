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
#include "ordenacao.h"
#include "relatorio.h"

/* Conta campos para conferir recorte, sem depender do tamanho do buffer. O(JSON). */
static int contar(const char *s, const char *campo)
{
    int n = 0;
    while ((s = strstr(s,campo)) != NULL) { n++; s += strlen(campo); }
    return n;
}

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

/* Exercita IDs, CSV, integridade linear, limites e sorteios grandes reais.
   Merge/Quick O(n log n); nenhum Bubble quadratico acima do limite. */
static void lotes_grandes(void)
{
    Lote *a = lote_criar(1000000), *b;
    const char *j;
    int i, unicos = 1;
    FILE *f;
    verificar(a && lote_gerar(a,1000000,42) == 1000000,"gera um milhao em tempo linear");
    if (!a || a->n != 1000000) { lote_destruir(a); return; }
    for (i = 0; i < a->n; i++) {
        char id[TAM_ID];
        snprintf(id,sizeof id,"VR-%04d",i+1);
        if (strcmp(id,a->itens[i].id) || !registro_valido(&a->itens[i])) unicos = 0;
    }
    verificar(unicos,"um milhao de IDs canonicos unicos, incluindo VR-1000000");
    a->n = 10001;
    b = lote_copiar(a);
    verificar(b && conferir_integridade(a->itens,a->n,b->itens,b->n),"indice linear preserva todos os campos");
    if (b) {
        b->itens[1] = b->itens[0];
        verificar(!conferir_integridade(a->itens,a->n,b->itens,b->n),"indice linear recusa duplicata no depois");
        b->itens[1] = a->itens[1]; b->itens[0].opcao = a->itens[0].opcao == 1 ? 2 : 1;
        verificar(!conferir_integridade(a->itens,a->n,b->itens,b->n),"indice linear recusa campo adulterado");
        b->itens[0] = a->itens[0]; a->itens[1] = a->itens[0];
        verificar(!conferir_integridade(a->itens,a->n,b->itens,b->n),"indice linear recusa duplicata no antes");
    }
    lote_destruir(a); lote_destruir(b);
    f = fopen("tests/temporario_web.csv","w");
    verificar(f != NULL,"prepara CSV com ID de sete digitos");
    if (f) {
        fprintf(f,"id,zona,secao,opcao,horario,status\nVR-1000000,1,1,1,08:00:00,PENDENTE\n");
        fclose(f); a = lote_criar(1);
        verificar(a && lote_carregar_csv(a,"tests/temporario_web.csv") == 1 && strcmp(a->itens[0].id,"VR-1000000") == 0,"CSV web aceita ID ampliado");
        lote_destruir(a); remove("tests/temporario_web.csv");
    }
    j = resposta(web_init(),1);
    verificar(strstr(j,"\"n\":100,") != NULL,"web inicia com 100 fichas");
    resposta(web_f1_generate(42,9),0); resposta(web_f1_generate(42,1000001),0);
    j = resposta(web_state(),0);
    verificar(strstr(j,"\"n\":100,") != NULL,"fora do limite preserva lote anterior");
    j = resposta(web_f1_generate(42,10),1);
    verificar(contar(j,"\"id\":\"VR-") == 10,"minimo mostra dez cartas sem truncar");
    resposta(web_f1_generate(42,1000),1); resposta(web_f1_sort(4,4),1);
    resposta(web_f1_generate(42,20000),1);
    verificar(strstr(web_state(),"\"bubblePermitido\":true") != NULL,"limite 20000 ainda permite Bubble");
    resposta(web_f1_generate(42,20001),1);
    j = resposta(web_f1_sort(1,4),0);
    verificar(strstr(j,"bilhoes") && strstr(j,"\"ultimo\":0,"),"Bubble bloqueado no C sem ordenar acima de 20000");
    resposta(web_f1_generate(42,1000000),1);
    j = resposta(web_f1_sort(4,4),1);
    verificar(strstr(j,"\"n\":1000000,") && strstr(j,"pula Bubble") && contar(j,"\"medido\":true") == 2 && contar(j,"\"auditado\":true") == 2,"comparacao de um milhao executa e audita somente Merge e Quick");
    verificar(contar(j,"\"id\":\"VR-") == 48 && strlen(j) < 50000,"JSON limitado a 24 cartas antes e depois mesmo com um milhao");
    for (i = 1; i <= 3; i++) {
        resposta(web_f1_sort(3,i),0);
        j = resposta(web_f1_sort(4,i),0);
        verificar(strstr(j,"somente Merge Sort") && contar(j,"\"medido\":true") == 1,"criterios parciais grandes executam Merge, recusam Quick e explicam");
    }
    resposta(web_shutdown(),1);
}

/* Fluxo manual completo, recusas/undo/reset/vazio e os cinco Solvers.
   Solucoes sao obtidas dos algoritmos C, depois reaplicadas pela API. */
/* Exercita recompensas sem permitir que Solver, replay ou respostas repetidas
   fabriquem pontos. A solucao continua sendo executada nos modulos C. */
static void diversao(void)
{
    const int movimentos[]={2,1,4,1,3,4,1}, destinos[]={2,4,2,3,5};
    const int respostas[]={3,4,0,1,2};
    const char *j; int i, total;
    resposta(web_init(),1); resposta(web_f1_generate(42,10),1);
    j=resposta(web_f1_sort(2,4),1);
    verificar(strstr(j,"\"comparados\":[[") && strstr(j,"\"n\":10,\"quadros\":[["),"traco e comparacoes reais presentes em lote pequeno");
    verificar(strstr(j,"\"diversao\":{\"total\":400")!=NULL,"primeiro selo perfeito vale 400 pontos");
    j=resposta(web_f1_sort(2,4),1);
    verificar(strstr(j,"\"diversao\":{\"total\":400")!=NULL,"repetir algoritmo nao acumula pontos");
    resposta(web_race(0),0); resposta(web_race(2),1);
    j=resposta(web_race(2),0);
    verificar(strstr(j,"Uma corrida por investigacao")!=NULL,"corrida so aceita uma aposta por sessao");
    for(i=0;i<7;i++) resposta(web_f2_move(movimentos[i]),1);
    for(i=0;i<5;i++) resposta(web_f3_move(destinos[i]),1);
    resposta(web_rotation_answer(0),0);
    for(i=0;i<5;i++) {
        j=resposta(web_rotation_start(),1);
        verificar(strstr(j,"\"resposta\":-2")!=NULL,"previsao nao e revelada antes da escolha");
        resposta(web_rotation_start(),0); resposta(web_rotation_answer(9),0);
        resposta(web_rotation_answer(respostas[i]),1);
        resposta(web_rotation_answer(respostas[i]),0);
    }
    j=resposta(web_rotation_start(),0);
    verificar(strstr(j,"\"rodadas\":5,\"acertos\":5")!=NULL,"cinco rotacoes ou nenhuma verificadas pelo C");
    total=atoi(strstr(j,"\"diversao\":{\"total\":")+strlen("\"diversao\":{\"total\":"));
    resposta(web_solver_start(4),1); j=resposta(web_solver_next(),1);
    verificar(atoi(strstr(j,"\"diversao\":{\"total\":")+strlen("\"diversao\":{\"total\":"))==total,"Solver nao altera pontuacao");
    for(i=0;i<10;i++) web_rank_slot(i,i<2?total:-1);
    verificar(web_rank_position()==2,"C calcula posicao do ranking e desempate");
    resposta(web_shutdown(),1); j=resposta(web_state(),1);
    verificar(strstr(j,"\"diversao\":{\"total\":0,\"medalhas\":0")!=NULL,"shutdown nao vaza pontos para inicializacao preguicosa");
    j=resposta(web_init(),1);
    verificar(strstr(j,"\"diversao\":{\"total\":0,\"medalhas\":0")!=NULL,"nova investigacao zera recompensas");
}

int main(void)
{
    const char *j;
    Triagem *t;
    SolucaoTriagem s;
    Grafo *g;
    ResultadoBusca *r;
    int i, fase;
    const int alvo[] = {2,4,1,6};
    const char *curadoria = web_curadoria();
    verificar(curadoria != NULL && *curadoria,"curadoria disponivel antes de inicializar partida");
    verificar(curadoria == relatorio_curadoria(),"API usa o mesmo texto C do console");
    verificar(strstr(curadoria,"Na etapa 1") && strstr(curadoria,"etapa 2 em diante") &&
        strstr(curadoria,"qsort e bsearch"),"curadoria explica etapas e algoritmos proprios");
    verificar(strstr(curadoria,"QA/tester") && strstr(curadoria,"trabalho") &&
        strstr(curadoria,"em andamento"),"curadoria explica aprendizado e validacao em andamento");
    verificar(strstr(curadoria,"WebAssembly") && strstr(curadoria,"tabuleiro") &&
        strstr(curadoria,"dados sao ficticios") && strstr(curadoria,"narracao"),"curadoria inclui web tabuleiro e transparencia");
    verificar(strstr(curadoria,"docs/relatorio_uso_ia.pdf") &&
        strstr(curadoria,"docs/guia_codigo_c.pdf"),"curadoria indica os dois documentos");
    diversao(); lotes_grandes();
    j = resposta(web_init(),1);
    {
        char *antes = malloc(strlen(j)+1);
        verificar(antes != NULL,"snapshot da partida para consulta de curadoria");
        if (antes != NULL) {
            strcpy(antes,j);
            verificar(web_curadoria() == curadoria,"texto imutavel permanece valido apos inicializacao");
            verificar(strcmp(antes,web_state()) == 0,"curadoria nao altera a partida nem resposta JSON");
            free(antes);
        }
    }
    verificar(selos(j) == 0 && strstr(j,"\"aberto\":false"),"cofre inicia fechado e sem selos");
    j = resposta(web_f5_run(),0);
    verificar(selos(j) == 0 && strstr(j,"Quatro selos anteriores: nao"),"selo 5 exige explicitamente os quatro anteriores");
    resposta(web_f2_move(1),0);
    resposta(web_f3_move(2),0);
    resposta(web_f4_finish(),0);
    resposta(web_solver_start(0),0);
    resposta(web_solver_next(),0);
    resposta(web_f1_generate(42,-1),0);
    resposta(web_f1_generate(42,1000001),0);
    resposta(web_f1_sort(0,4),0);
    resposta(web_f1_sort(1,5),0);
    resposta(web_f1_generate(42,0),0);
    verificar(selos(web_state()) == 0,"lote vazio recusado nao concede selo");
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
