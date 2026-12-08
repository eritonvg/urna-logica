/* web_api.c - Adaptador de interface, sem algoritmos de jogo novos.
   HTML desenha; esta camada guarda a partida, chama os modulos existentes
   e serializa suas respostas com snprintf. Solver tem memoria separada:
   uma demonstracao nunca altera a partida nem concede selos manuais.
   Textos C permanecem ASCII para tambem compilar com GCC/Dev-C++. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "web_api.h"
#include "ordenacao.h"
#include "triagem.h"
#include "relatorio.h"
#include "tela.h"
#include "pontuacao.h"
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define WEB EMSCRIPTEN_KEEPALIVE
#else
#define WEB
#endif

typedef struct {
    Lote *origem, *ordenado;
    unsigned int seed, selos;
    int criterio, ultimo, medido[3], auditado[3], pergunta;
    Metricas metricas[3];
    Triagem *triagem;
    Grafo *grafo;
    Estado estado;
    int caminho[100], n_caminho;
    Avl *avl;
    char rotacao[256], relatorio[32768];
    ResultadoBusca *buscas[2][3];
    int consistente, comparativo;
} PartidaWeb;

static PartidaWeb manual, demonstracao;
static int inicializado, sucesso = 1, fase_solver, todas, passo_solver;
static SolucaoTriagem solucao;
static char aviso[1024];
static const int alvo[] = {2,4,1,6};
static const AcaoTriagem movimentos[] = {VER,ACEITAR,GUARDAR,RECUPERAR,DESCARTAR,DESFAZER};
static const char *nomes_movimentos[] = {"", "FILA -> LISTA", "FILA -> PILHA", "PILHA -> LISTA", "FILA -> LIXEIRA", "DESFAZER"};
static char json[8*1024*1024];
static size_t usado;
static int excedeu;
static Pontuacao pontos;
static Traco traco;
static int fase_evento, quiz_chave, quiz_prevista = -2;
static Avl *quiz_arvore;

/* Formata mensagem da interface; recebe formato/argumentos; O(bytes). */
static void informar(int ok, const char *formato, ...)
{
    va_list args;
    sucesso = ok;
    va_start(args,formato);
    vsnprintf(aviso,sizeof aviso,formato,args);
    va_end(args);
}

/* Anexa JSON limitado; detecta truncamento sem escrever fora. O(bytes). */
static void anexar(const char *formato, ...)
{
    int n;
    va_list args;
    if (excedeu) return;
    va_start(args,formato);
    n = vsnprintf(json+usado,sizeof json-usado,formato,args);
    va_end(args);
    if (n < 0 || (size_t)n >= sizeof json-usado) excedeu = 1;
    else usado += (size_t)n;
}

/* Escapa texto como string JSON, incluindo aspas e controles; O(bytes). */
static void texto(const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    anexar("\"");
    while (*p) {
        if (*p == '"' || *p == '\\') anexar("\\%c",*p);
        else if (*p < 32) anexar("\\u%04x",(unsigned int)*p);
        else anexar("%c",*p);
        p++;
    }
    anexar("\"");
}

/* Libera todos os donos de uma partida, inclusive criacao parcial. O(S+N). */
static void liberar(PartidaWeb *p)
{
    int c, m;
    lote_destruir(p->origem); lote_destruir(p->ordenado);
    triagem_destruir(p->triagem); grafo_destruir(p->grafo); avl_destruir(p->avl);
    for (c = 0; c < 2; c++) for (m = 0; m < 3; m++) busca_destruir(p->buscas[c][m]);
    memset(p,0,sizeof *p);
}

/* Constroi partida completa ou libera a parcial; 1/0. O(N+V+E). */
static int criar(PartidaWeb *p, unsigned int seed, int n)
{
    memset(p,0,sizeof *p);
    p->seed = seed; p->criterio = 4;
    p->origem = lote_criar(n);
    p->triagem = triagem_criar(alvo,4);
    p->grafo = grafo_cenario(1);
    p->avl = avl_criar(NULL);
    if (!p->origem || !p->triagem || !p->grafo || !p->avl ||
        lote_gerar(p->origem,n,seed) != n || !estado_inicial(p->grafo,&p->estado)) {
        liberar(p); return 0;
    }
    lote_embaralhar(p->origem,seed);
    p->caminho[0] = p->estado.posicao; p->n_caminho = 1;
    return 1;
}

/* Inicializacao preguicosa, inclusive apos shutdown; retorna 1/0. O(N). */
static int preparar(void)
{
    if (inicializado) return 1;
    inicializado = criar(&manual,42,100);
    if (!inicializado) informar(0,"Nao consegui iniciar: falta memoria.");
    return inicializado;
}

/* Chama sorts/auditorias existentes em copias da mesma origem. O(N^2).
   Premiacao e apenas orquestracao da interface, igual ao modo console. */
static int ordenar(PartidaWeb *p, int algoritmo, int criterio, int premiar)
{
    int a, tudo = 1;
    int grande = p->origem->n > 20000;
    char nota[512] = "";
    if (algoritmo < 1 || algoritmo > 4 || criterio < 1 || criterio > 4) {
        informar(0,"Escolha Bubble Sort, Merge Sort ou Quick Sort e criterio de 1 a 4."); return 0;
    }
    if (grande) {
        double comparacoes = (double)p->origem->n * (p->origem->n-1) / 2.0;
        snprintf(nota,sizeof nota,"Com %d fichas o Bubble Sort faria ~N^2/2 comparacoes (%.3f bilhoes) e travaria o navegador; use Merge ou Quick. Comparar os tres pula Bubble Sort.",p->origem->n,comparacoes/1000000000.0);
        if (algoritmo == 1) { informar(0,"%s",nota); return 0; }
        if (criterio < 4) {
            snprintf(nota,sizeof nota,"Acima de 20000 fichas, Quick Sort nos criterios 1-3 pode repetir muitos pivos e fazer trabalho quadratico. Use Merge Sort ou Quick Sort no criterio 4. Comparar os tres executa somente Merge Sort; Bubble Sort tambem foi pulado.");
            if (algoritmo == 3) { informar(0,"%s",nota); return 0; }
        }
    }
    if (p->criterio != criterio) memset(p->medido,0,sizeof p->medido);
    p->criterio = criterio;
    for (a = algoritmo == 4 ? 1 : algoritmo; a <= (algoritmo == 4 ? 3 : algoritmo); a++) {
        if (grande && (a == 1 || (a == 3 && criterio < 4))) continue;
        Lote *c = lote_copiar(p->origem);
        int pos, integridade;
        if (!c || !(premiar ? ordenar_com_traco(c->itens,c->n,a,criterio,&p->metricas[a-1],&traco) : ordenar_registros(c->itens,c->n,a,criterio,&p->metricas[a-1]))) {
            lote_destruir(c); informar(0,"Falha de ordenacao/memoria."); return 0;
        }
        pos = esta_ordenado(c->itens,c->n,4);
        integridade = conferir_integridade(p->origem->itens,p->origem->n,c->itens,c->n);
        p->medido[a-1] = 1; p->auditado[a-1] = integridade && pos == -1;
        p->ultimo = a;
        lote_destruir(p->ordenado); p->ordenado = c;
        if (!integridade) { tudo = 0; informar(0,"Integridade dos registros falhou; nenhum selo concedido."); }
        else if (pos >= 0) {
            const Registro *x = &c->itens[pos], *y = &c->itens[pos+1];
            const char *campos[] = {"", "zona", "zona e secao", "zona, secao e horario", "zona, secao, horario e id"};
            const char *campo = x->zona != y->zona ? "zona" : x->secao != y->secao ? "secao" : x->timestamp != y->timestamp ? "horario" : "id";
            char horarios[96] = "";
            if (strcmp(campo,"horario") == 0)
                snprintf(horarios,sizeof horarios,"Horarios: %02d:%02d:%02d > %02d:%02d:%02d. ",x->timestamp/3600,x->timestamp/60%60,x->timestamp%60,y->timestamp/3600,y->timestamp/60%60,y->timestamp%60);
            tudo = 0;
            informar(0,"[RECUSADO] Ordem incompleta: %s (zona %d, secao %d) aparece antes de %s (zona %d, secao %d). Campo que causou a quebra: %s. %s[DICA] O criterio %d so compara %s. [DICA] Para ganhar o selo use o criterio 4 (zona -> secao -> horario -> id). Escolha Merge Sort (2), depois criterio 4.",x->id,x->zona,x->secao,y->id,y->zona,y->secao,campo,horarios,criterio,campos[criterio]);
        } else if (criterio != 4) {
            tudo = 0; informar(0,"Neste lote a ordem coincidiu, mas somente o criterio 4 vale selo. Escolha Merge Sort (2), depois ordem completa (4), para ganhar o selo.");
        }
    }
    if (tudo) {
        if (premiar) p->selos |= 1U;
        informar(1,"Auditoria aprovada: ordem completa e integridade conferidas. Nenhuma ficha sumiu. %s",premiar ? "Voce ganhou o selo 1!" : "Demonstracao: nenhum selo concedido.");
    }
    if (grande && algoritmo == 4) {
        char resultado[2048];
        snprintf(resultado,sizeof resultado,"%s",aviso);
        informar(sucesso,"%s %s",nota,resultado);
    }
    return tudo;
}

/* Seleciona frente/topo e delega movimento/desfazer; 1/0. O(h*6). */
static int mover_triagem(PartidaWeb *p, int movimento, int premiar)
{
    int frente, topo, proxima, item, ok;
    char motivo[256];
    if (movimento < 1 || movimento > 5) { informar(0,"Escolha um movimento de 1 a 5."); return 0; }
    triagem_consultar(p->triagem,&frente,&topo,&proxima);
    item = movimento == 3 ? topo : frente;
    ok = triagem_fazer(p->triagem,movimentos[movimento],item,motivo,sizeof motivo);
    if (ok) {
        if (premiar && triagem_concluida(p->triagem)) p->selos |= 2U;
        informar(1,"%s%s. %s",nomes_movimentos[movimento],movimento == 5 ? " realizado" : " realizado com a evidencia da frente/topo",triagem_concluida(p->triagem) ? "Lista completa!" : "Veja a dica para escolher o proximo movimento.");
    } else if (proxima && ((movimento == 1 && frente && frente != proxima) || (movimento == 3 && topo && topo != proxima))) {
        informar(0,"[RECUSADO] E%d nao pode ir para a LISTA agora: a proxima que falta e E%d. Veja a dica para escolher o proximo movimento.",item,proxima);
    } else informar(0,"[RECUSADO] %s",motivo);
    return ok;
}

/* Serializa vetor de inteiros emprestado; nao modifica. O(n). */
static void inteiros(const int *v, int n)
{
    int i;
    anexar("[");
    for (i = 0; i < n; i++) anexar("%s%d",i ? "," : "",v[i]);
    anexar("]");
}

/* Serializa recorte real de ate 24 fichas; a ordenacao usa o lote todo. O(1). */
static void fichas(const Lote *l)
{
    int i;
    anexar("[");
    for (i = 0; l && i < l->n && i < 24; i++) {
        const Registro *r = &l->itens[i];
        char hora[9];
        seg_para_texto(r->timestamp,hora);
        anexar("%s{\"id\":",i ? "," : ""); texto(r->id);
        anexar(",\"zona\":%d,\"secao\":%d,\"opcao\":%d,\"hora\":",r->zona,r->secao,r->opcao); texto(hora);
        anexar(",\"status\":"); texto(status_texto(r->status)); anexar("}");
    }
    anexar("]");
}

/* Usa a codificacao publica de triagem_chave, documentada em triagem.h,
   apenas para visualizar suas quatro areas; nao gera movimentos. O(6).
   Zeros separam fila, pilha base->topo, lista e lixeira em base 7. */
static void painel_triagem(const Triagem *t)
{
    int digitos[12], n = 0, i, area = 0, itens[4][6], contagens[4] = {0,0,0,0};
    int frente, topo, proxima;
    char dica[512];
    long chave = triagem_chave(t);
    while (chave > 1 && n < 12) { digitos[n++] = (int)(chave%7); chave /= 7; }
    for (i = n-1; i >= 0; i--) {
        if (digitos[i] == 0) area++;
        else if (area < 4 && contagens[area] < 6) itens[area][contagens[area]++] = digitos[i];
    }
    triagem_consultar(t,&frente,&topo,&proxima);
    triagem_sugerir(t,NULL,NULL,dica,sizeof dica);
    anexar("{\"areas\":[");
    for (i = 0; i < 4; i++) { if (i) anexar(","); inteiros(itens[i],contagens[i]); }
    anexar("],\"alvo\":"); inteiros(alvo,4);
    anexar(",\"frente\":%d,\"topo\":%d,\"proxima\":%d,\"concluida\":%s,\"dica\":",frente,topo,proxima,triagem_concluida(t) ? "true" : "false"); texto(dica);
    anexar("}");
}

/* Serializa estado e calculo didatico da chave, sem recalcular regras. O(1). */
static void ficha_estado(Estado e)
{
    char calculo[192];
    snprintf(calculo,sizeof calculo,"(%u x 100 + %d) x 100 + %d = %ld",e.pistas,e.energia,e.posicao,chave_estado(e));
    anexar("{\"local\":%d,\"energia\":%d,\"pistas\":%u,\"chave\":%ld,\"nomesPistas\":",e.posicao,e.energia,e.pistas,chave_estado(e));
    texto(tela_nome_pistas(e.pistas)); anexar(",\"calculo\":"); texto(calculo); anexar("}");
}

/* Percorre AVL somente para desenho JSON; nao insere nem balanceia. O(A). */
static void arvore(const NoAvl *no)
{
    if (!no) { anexar("null"); return; }
    anexar("{\"chave\":%ld,\"altura\":%d,\"equilibrio\":%d,\"esq\":",no->chave,no->altura,avl_fator(no));
    arvore(no->esq); anexar(",\"dir\":"); arvore(no->dir); anexar("}");
}

/* Exporta metricas originais da busca; tempo -1 significa indisponivel. O(1). */
static void metricas_busca(const ResultadoBusca *r)
{
    const MetricasBusca *m;
    if (!r) { anexar("null"); return; }
    m = &r->metricas;
    anexar("{\"encontrou\":%s,\"expandidos\":%ld,\"gerados\":%ld,\"podados\":%ld,\"fronteira\":%lu,\"altura\":%d,\"movimentos\":%d,\"energia\":%d,\"tempo\":%.6f,\"caminho\":",r->encontrou ? "true" : "false",m->expandidos,m->gerados,m->podados,(unsigned long)m->fronteira_max,m->altura_avl,m->comprimento,m->energia_gasta,m->tempo_ms);
    inteiros(r->caminho,r->n_caminho); anexar("}");
}

/* Snapshot completo de uma partida; apenas leitura. O(N+V+E+A). */
static void partida_json(const PartidaWeb *p)
{
    int i, c, m, primeira = 1;
    const Grafo *g = p->grafo;
    const Vizinho *v;
    Estado x = {2,0,5}, y = {2,SEQUENCIA,5};
    anexar("{\"selos\":%u,\"fase1\":{\"seed\":%u,\"n\":%d,\"criterio\":%d,\"ultimo\":%d,\"bubblePermitido\":%s,\"quickPermitido\":%s,\"antes\":",p->selos,p->seed,p->origem->n,p->criterio,p->ultimo,p->origem->n <= 20000 ? "true" : "false",p->origem->n <= 20000 || p->criterio == 4 ? "true" : "false");
    fichas(p->origem); anexar(",\"depois\":"); fichas(p->ordenado); anexar(",\"metricas\":[");
    for (i = 0; i < 3; i++) {
        const Metricas *met = &p->metricas[i];
        anexar("%s{\"nome\":",i ? "," : ""); texto(tela_nome_sort(i+1));
        anexar(",\"medido\":%s,\"auditado\":%s,\"comparacoes\":%ld,\"movimentos\":%ld,\"tempo\":%.6f}",p->medido[i] ? "true" : "false",p->auditado[i] ? "true" : "false",met->comparacoes,met->movimentos,met->tempo_ms);
    }
    anexar("]},\"fase2\":"); painel_triagem(p->triagem);
    anexar(",\"fase3\":{\"estado\":"); ficha_estado(p->estado);
    anexar(",\"objetivo\":%s,\"caminho\":",eh_objetivo(g,p->estado) ? "true" : "false"); inteiros(p->caminho,p->n_caminho);
    anexar(",\"vertices\":[");
    for (i = 0; i < g->n; i++) {
        anexar("%s{\"id\":%d,\"letra\":",i ? "," : "",i); texto(g->vertices[i].letra);
        anexar(",\"nome\":"); texto(g->vertices[i].nome);
        anexar(",\"oferece\":%u,\"exige\":%u,\"trancado\":%s}",g->vertices[i].pista_que_da,g->vertices[i].pista_exigida,(g->vertices[i].pista_exigida & p->estado.pistas) == g->vertices[i].pista_exigida ? "false" : "true");
    }
    anexar("],\"arestas\":[");
    for (i = 0; i < g->n; i++) for (v = g->vertices[i].vizinhos; v; v = v->prox) if (i < v->vertice) {
        anexar("%s[%d,%d]",primeira ? "" : ",",i,v->vertice); primeira = 0;
    }
    anexar("],\"destinos\":["); primeira = 1;
    for (v = g->vertices[p->estado.posicao].vizinhos; v; v = v->prox) {
        char motivo[256];
        int ok = movimento_valido(g,p->estado,v->vertice,motivo,sizeof motivo);
        anexar("%s{\"id\":%d,\"permitido\":%s,\"situacao\":",primeira ? "" : ",",v->vertice,ok ? "true" : "false"); texto(ok ? "livre" : motivo); anexar("}"); primeira = 0;
    }
    anexar("]},\"fase4\":{\"pergunta\":%d,\"esquerda\":",p->pergunta);
    ficha_estado(p->pergunta == 1 ? y : x); anexar(",\"direita\":"); ficha_estado(y);
    anexar(",\"arvore\":"); arvore(p->avl->raiz);
    anexar(",\"valida\":%s,\"altura\":%d,\"rotacoes\":[",avl_verificar(p->avl) ? "true" : "false",avl_altura(p->avl));
    for (i = 0; i < 4; i++) anexar("%s%lu",i ? "," : "",p->avl->rotacoes[i]);
    anexar("],\"rotacao\":"); texto(p->rotacao);
    anexar("},\"fase5\":{\"consistente\":%s,\"comparativo\":%s,\"relatorio\":",p->consistente ? "true" : "false",p->comparativo ? "true" : "false"); texto(p->relatorio);
    anexar(",\"buscas\":[");
    for (c = 0; c < 2; c++) { anexar("%s[",c ? "," : ""); for (m = 0; m < 3; m++) { if (m) anexar(","); metricas_busca(p->buscas[c][m]); } anexar("]"); }
    anexar("]}}");
}

/* Constroi JSON valido ou erro completo (nunca um JSON cortado). O(snapshot). */
static const char *responder(void)
{
    int i, j;
    usado = 0; excedeu = 0;
    if (!inicializado) return "{\"ok\":false,\"message\":\"Partida encerrada ou sem memoria.\"}";
    if (fase_evento) {
        pontuacao_jogada(&pontos,fase_evento,sucesso,!!(manual.selos & (1U<<(fase_evento-1))),manual.estado.energia);
        fase_evento = 0;
    }
    anexar("{\"ok\":%s,\"message\":",sucesso ? "true" : "false"); texto(aviso);
    anexar(",\"aberto\":%s,\"podeJogar\":[true",manual.selos == 31U ? "true" : "false");
    for (i = 1; i < 5; i++) anexar(",%s",manual.selos & (1U<<(i-1)) ? "true" : "false");
    anexar("],\"jogo\":"); partida_json(&manual);
    anexar(",\"solver\":{\"fase\":%d,\"todas\":%s,\"passo\":%d,\"total\":%d,\"encontrou\":%s,\"expandidos\":%ld,\"gerados\":%ld,\"podados\":%ld,\"tempo\":%.6f,\"acoes\":[",fase_solver,todas ? "true" : "false",passo_solver,solucao.n,solucao.encontrou ? "true" : "false",solucao.expandidos,solucao.gerados,solucao.podados,solucao.tempo_ms);
    for (i = 0; i < solucao.n; i++) { anexar("%s{\"movimento\":%d,\"item\":%d,\"nome\":",i ? "," : "",(int)solucao.acoes[i],solucao.itens[i]); texto(nomes_movimentos[(int)solucao.acoes[i]]); anexar("}"); }
    anexar("],\"jogo\":"); if (fase_solver) partida_json(&demonstracao); else anexar("null");
    anexar("},\"diversao\":{\"total\":%d,\"medalhas\":%u,\"corrida\":%d,\"aposta\":%d,\"vencedor\":%d,\"fases\":[",pontos.total,pontos.medalhas,pontos.corrida,pontos.aposta,pontos.vencedor);
    for (i = 0; i < 5; i++) anexar("%s{\"estrelas\":%d,\"pontos\":%d,\"erros\":%d,\"tentativas\":%d}",i ? "," : "",pontos.estrelas[i],pontos.pontos[i],pontos.erros[i],pontos.tentativas[i]);
    anexar("],\"quiz\":{\"chave\":%d,\"respondido\":%d,\"rodadas\":%d,\"acertos\":%d,\"resposta\":%d,\"arvore\":",quiz_chave,pontos.respondido,pontos.quiz,pontos.acertos,pontos.respondido ? quiz_prevista : -2);
    arvore(quiz_arvore ? quiz_arvore->raiz : NULL);
    anexar("},\"traco\":{\"n\":%d,\"quadros\":[",traco.n);
    for (i = 0; i < traco.quantidade; i++) {
        anexar("%s[",i ? "," : "");
        for (j = 0; j < traco.n; j++) anexar("%s%d",j ? "," : "",traco.quadros[i][j]);
        anexar("]");
    }
    anexar("],\"comparados\":[");
    for (i = 0; i < traco.quantidade; i++) anexar("%s[%d,%d]",i ? "," : "",traco.comparados[i][0],traco.comparados[i][1]);
    anexar("]}");
    anexar("}}");
    if (excedeu) return "{\"ok\":false,\"message\":\"A visualizacao excedeu o buffer JSON. Reinicie a partida.\"}";
    return json;
}

/* Confere acesso gradual para chamadas manuais; nao concede selo. O(1). */
static int acesso(int fase)
{
    if (!preparar()) return 0;
    if (fase > 1 && !(manual.selos & (1U<<(fase-2)))) {
        informar(0,"Conquiste o selo da fase anterior primeiro. O Solver pode demonstrar qualquer fase, mas nao concede selos."); return 0;
    }
    return 1;
}

/* Reinicia ambas as memorias e o cofre; JSON. O(memoria anterior+N^2). */
WEB const char *web_init(void)
{
    avl_destruir(quiz_arvore); quiz_arvore = NULL; quiz_chave = 0; quiz_prevista = -2;
    pontuacao_iniciar(&pontos); memset(&traco,0,sizeof traco); fase_evento = 0;
    liberar(&manual); liberar(&demonstracao);
    inicializado = 0; fase_solver = todas = passo_solver = 0;
    memset(&solucao,0,sizeof solucao);
    preparar(); if (inicializado) informar(1,"Bem-vindo a Veridia! Comece pela fase 1. Os cinco selos ficam so nesta sessao.");
    return responder();
}

/* Consulta completa sem efeitos na partida; JSON. O(snapshot). */
WEB const char *web_state(void) { preparar(); return responder(); }
WEB const char *web_curadoria(void) { return relatorio_curadoria(); }

/* Gera lote novo atomicamente, entre 10 e um milhao; tempo/espaco O(N). */
WEB const char *web_f1_generate(unsigned int seed, int n)
{
    Lote *novo;
    if (!preparar()) return responder();
    if (n < 10 || n > MAX_REGISTROS) { informar(0,"Escolha de 10 a 1000000 fichas. Voce pode usar os botoes rapidos para comecar."); return responder(); }
    novo = lote_criar(n);
    if (!novo || lote_gerar(novo,n,seed) != n) { lote_destruir(novo); informar(0,"Nao consegui gerar as fichas."); return responder(); }
    lote_embaralhar(novo,seed);
    lote_destruir(manual.origem); lote_destruir(manual.ordenado);
    manual.origem = novo; manual.ordenado = NULL; manual.seed = seed; manual.ultimo = 0;
    memset(&traco,0,sizeof traco);
    memset(manual.medido,0,sizeof manual.medido); memset(manual.auditado,0,sizeof manual.auditado);
    informar(1,"Lote gerado e embaralhado. Escolha como arrumar as fichas."); return responder();
}

/* Embaralha de novo o lote atual; nao apaga conquistas. O(N). */
WEB const char *web_f1_shuffle(void)
{
    if (!preparar()) return responder();
    lote_embaralhar(manual.origem,manual.seed); lote_destruir(manual.ordenado); manual.ordenado = NULL;
    memset(manual.medido,0,sizeof manual.medido);
    memset(manual.auditado,0,sizeof manual.auditado); manual.ultimo = 0;
    memset(&traco,0,sizeof traco);
    informar(1,"Fichas embaralhadas com a mesma semente."); return responder();
}

/* Ordena pelo modulo C; selos apenas na memoria manual; O(N^2). */
WEB const char *web_f1_sort(int algoritmo, int criterio)
{ if (preparar()) { fase_evento = 1; ordenar(&manual,algoritmo,criterio,1); } return responder(); }

/* Movimento automatico, incluindo desfazer, pela regra publica. O(h*6). */
WEB const char *web_f2_move(int movimento)
{ if (acesso(2)) { fase_evento = 2; mover_triagem(&manual,movimento,1); } return responder(); }

/* Troca a triagem somente se a alocacao der certo; O(6+h). */
WEB const char *web_f2_reset(void)
{
    Triagem *nova;
    if (!acesso(2)) return responder();
    nova = triagem_criar(alvo,4);
    if (nova) { triagem_destruir(manual.triagem); manual.triagem = nova; informar(1,"Triagem reiniciada. Selos preservados."); }
    else informar(0,"Nao consegui reiniciar a triagem.");
    return responder();
}

/* Movimento do mapa sem duplicar portas, pistas ou energia. O(grau). */
WEB const char *web_f3_move(int destino)
{
    Estado novo;
    char motivo[256];
    if (!acesso(3)) return responder();
    fase_evento = 3;
    if (manual.n_caminho >= 100) informar(0,"Trilha cheia: reinicie o mapa.");
    else if (aplicar_movimento(manual.grafo,manual.estado,destino,&novo,motivo,sizeof motivo)) {
        manual.estado = novo; manual.caminho[manual.n_caminho++] = destino;
        if (eh_objetivo(manual.grafo,novo)) { manual.selos |= 4U; informar(1,"Voce chegou com a pista AUTENTICACAO! Selo 3 conquistado."); }
        else informar(1,"Movimento realizado. Voce esta em %s. Chaves: %s. Energia: %d.",manual.grafo->vertices[destino].letra,tela_nome_pistas(novo.pistas),novo.energia);
    } else informar(0,"[RECUSADO] %s",motivo);
    return responder();
}

/* Volta ao estado inicial do grafo, mantendo conquistas; O(1). */
WEB const char *web_f3_reset(void)
{
    if (acesso(3)) {
        estado_inicial(manual.grafo,&manual.estado); manual.caminho[0] = manual.estado.posicao; manual.n_caminho = 1;
        informar(1,"Mapa reiniciado. Chaves e energia voltaram ao inicio; selos preservados.");
    }
    return responder();
}

/* Compara chaves completas das mesmas duas perguntas do console; O(1). */
WEB const char *web_f4_answer(int resposta)
{
    Estado x = {2,0,5}, y = {2,SEQUENCIA,5};
    int iguais;
    if (!acesso(4)) return responder();
    fase_evento = 4;
    if (manual.pergunta >= 2) { informar(0,"As duas perguntas ja foram respondidas. Experimente a Arvore AVL."); return responder(); }
    if (manual.pergunta == 1) x = y;
    iguais = chave_estado(x) == chave_estado(y);
    if (resposta != (iguais ? 1 : 2)) informar(0,"Resposta incorreta; compare lugar, chaves e energia.");
    else { manual.pergunta++; informar(1,iguais ? "Correto: mesmos valores = mesma chave; nao expandir novamente." : "Correto: a chave muda as portas, mesmo no mesmo lugar C."); }
    return responder();
}

/* Guarda numero na AVL e explica rotacoes a partir dos contadores. O(log A). */
WEB const char *web_f4_insert(int chave)
{
    unsigned long antes[4];
    int i, repetido;
    static const char *frases[] = {
        "Rotacao simples a direita: a arvore ficou torta para a esquerda, entao girou para a direita.",
        "Rotacao simples a esquerda: a arvore ficou torta para a direita, entao girou para a esquerda.",
        "Rotacao dupla esquerda-direita: o ramo fez uma curva; dois giros arrumaram o equilibrio.",
        "Rotacao dupla direita-esquerda: o ramo fez uma curva; dois giros arrumaram o equilibrio."
    };
    if (!acesso(4)) return responder();
    if (manual.pergunta < 2) { informar(0,"Responda as duas perguntas antes de entrar no laboratorio."); return responder(); }
    if (chave < -99999999 || chave > 99999999) { informar(0,"Digite um numero entre -99999999 e 99999999."); return responder(); }
    memcpy(antes,manual.avl->rotacoes,sizeof antes);
    if (!avl_inserir(manual.avl,chave,0,&repetido)) informar(0,"Nao consegui guardar: falta memoria.");
    else {
        manual.rotacao[0] = '\0';
        for (i = 0; i < 4; i++) if (antes[i] != manual.avl->rotacoes[i]) snprintf(manual.rotacao,sizeof manual.rotacao,"%s",frases[i]);
        informar(1,"%s %s",repetido ? "Chave ja existia. A figurinha nao foi repetida." : "Chave inserida. Sua figurinha entrou na arvore.",manual.rotacao);
    }
    return responder();
}

/* Busca nao altera a arvore nem as rotacoes; O(log A). */
WEB const char *web_f4_find(int chave)
{
    if (acesso(4)) {
        if (manual.pergunta < 2) informar(0,"Responda as duas perguntas primeiro.");
        else informar(1,avl_buscar(manual.avl,chave) ? "Encontrada. A figurinha esta na arvore." : "Inexistente. Essa figurinha ainda nao esta na arvore.");
    }
    return responder();
}

/* Reinicia perguntas e laboratorio de modo atomico; O(A). */
WEB const char *web_f4_reset(void)
{
    Avl *nova;
    if (!acesso(4)) return responder();
    nova = avl_criar(NULL);
    if (nova) { avl_destruir(manual.avl); manual.avl = nova; manual.pergunta = 0; manual.rotacao[0] = '\0'; informar(1,"Fichas e Arvore AVL reiniciadas; selos preservados."); }
    else informar(0,"Nao consegui reiniciar a arvore.");
    return responder();
}

/* Mantem o criterio do console: duas respostas permitem terminar; O(1). */
WEB const char *web_f4_finish(void)
{
    if (acesso(4)) {
        fase_evento = 4;
        if (manual.pergunta < 2) informar(0,"Responda as duas perguntas antes de terminar.");
        else { manual.selos |= 8U; informar(1,"Selo 4 conquistado! Voce aprendeu: lugar, chaves e energia formam um estado; a Arvore AVL guarda estados sem repetir e gira para manter o equilibrio."); }
    }
    return responder();
}

/* Executa tres buscas existentes nos dois mapas; substitui resultados so
   apos obter todos, sem deixar tabela parcial. O(soma das buscas). */
static int comparar(PartidaWeb *p)
{
    ResultadoBusca *novos[2][3] = {{NULL,NULL,NULL},{NULL,NULL,NULL}};
    int c, m, ok = 1;
    for (c = 0; c < 2 && ok; c++) {
        Grafo *g = grafo_cenario(c);
        if (!g) { ok = 0; break; }
        for (m = 0; m < 3; m++) {
            novos[c][m] = busca_executar(g,(MetodoBusca)m);
            if (!novos[c][m]) { ok = 0; break; }
        }
        grafo_destruir(g);
    }
    for (c = 0; c < 2; c++) for (m = 0; m < 3; m++) {
        if (ok) { busca_destruir(p->buscas[c][m]); p->buscas[c][m] = novos[c][m]; }
        else busca_destruir(novos[c][m]);
    }
    return ok;
}

/* Delega consistencia e comparativo ao relatorio original. tmpfile usa
   memoria virtual no navegador (MEMFS), sem acesso a disco do usuario.
   Retorna 1 se aprovado; custo das buscas e da escrita de caracteres. */
static int auditar(PartidaWeb *p, int anteriores, int premiar)
{
    FILE *f = tmpfile();
    size_t n;
    if (!f) { informar(0,"Nao consegui criar o relatorio em memoria."); return 0; }
    p->consistente = 0; p->comparativo = 0;
    if (!comparar(p)) { fclose(f); informar(0,"Nao consegui calcular as buscas."); return 0; }
    p->consistente = relatorio_consistencia(f,p->grafo,p->caminho,p->n_caminho,anteriores);
    p->comparativo = relatorio_comparativo(f,p->seed,1,2);
    if (ferror(f) || fflush(f) != 0 || fseek(f,0,SEEK_SET) != 0) {
        fclose(f); p->consistente = 0; informar(0,"Falha ao ler o relatorio."); return 0;
    }
    n = fread(p->relatorio,1,sizeof p->relatorio-1,f); p->relatorio[n] = '\0';
    if (ferror(f) || !feof(f)) p->consistente = 0;
    fclose(f);
    if (p->consistente && p->comparativo) {
        if (premiar) p->selos |= 16U;
        informar(1,premiar ? "Trilha consistente. Cinco selos reunidos: Cofre de Verificacao aberto!" : "Trilha consistente. Cofre ilustrativo aberto; seus selos manuais nao mudaram.");
        return 1;
    }
    informar(0,"Auditoria recusada: confira a trilha e os quatro selos anteriores. Leia o relatorio."); return 0;
}

/* A quinta conquista depende explicitamente dos quatro bits anteriores.
   Mesmo uma trilha correta sem esses selos nao concede selo 5. */
WEB const char *web_f5_run(void)
{
    if (preparar()) { fase_evento = 5; auditar(&manual,(manual.selos & 15U) == 15U,1); }
    return responder();
}

/* Usa a BFS real e reaplica o caminho com a regra unica. O(buscas+trilha). */
static int demonstrar_mapa(PartidaWeb *p)
{
    int i;
    ResultadoBusca *r;
    if (!comparar(p)) return 0;
    r = p->buscas[1][0];
    if (!r->encontrou || r->n_caminho > 100) return 0;
    estado_inicial(p->grafo,&p->estado);
    p->n_caminho = 1; p->caminho[0] = p->estado.posicao;
    for (i = 1; i < r->n_caminho; i++) {
        Estado novo;
        if (!aplicar_movimento(p->grafo,p->estado,r->caminho[i],&novo,NULL,0)) return 0;
        p->estado = novo; p->caminho[p->n_caminho++] = novo.posicao;
    }
    return 1;
}

/* Prepara uma demonstracao C. BFS da triagem retorna o replay real;
   F4 insere estados realmente descobertos na busca do mapa. Sem selos. */
static int iniciar_solver(int fase)
{
    int i, repetido;
    fase_solver = fase; passo_solver = 0;
    if (fase == 1) return ordenar(&demonstracao,4,4,0);
    if (fase == 2) {
        if (!triagem_resolver(demonstracao.triagem,&solucao)) return 0;
        informar(solucao.encontrou,solucao.encontrou ? "Busca em Largura (BFS) encontrou a menor sequencia. Clique em Proximo passo para reaplicar cada movimento permitido." : "A busca terminou sem solucao.");
        return solucao.encontrou;
    }
    if (fase == 3) {
        if (!demonstrar_mapa(&demonstracao)) return 0;
        informar(1,"Busca em Largura (BFS), Busca em Profundidade (DFS) iterativa e recursiva executadas em C. Veja o caminho realcado e a tabela de trabalho."); return 1;
    }
    if (fase == 4) {
        ResultadoBusca *r;
        if (!demonstrar_mapa(&demonstracao)) return 0;
        r = demonstracao.buscas[1][0];
        for (i = 0; i < r->n; i++) if (!r->nos[i].podado_repetido &&
            !avl_inserir(demonstracao.avl,chave_estado(r->nos[i].estado),i,&repetido)) return 0;
        informar(1,"Mesmo local C, pistas diferentes: chaves diferentes. A Arvore AVL abaixo guarda os estados reais da busca. Busca da chave %ld: %s; busca da chave -1: %s.",chave_estado(r->nos[0].estado),avl_buscar(demonstracao.avl,chave_estado(r->nos[0].estado)) ? "encontrada" : "ausente",avl_buscar(demonstracao.avl,-1) ? "encontrada" : "ausente"); return 1;
    }
    if (fase == 5) {
        SolucaoTriagem s;
        Triagem *nova = triagem_criar(alvo,4);
        if (!nova) return 0;
        triagem_destruir(demonstracao.triagem); demonstracao.triagem = nova;
        if (!ordenar(&demonstracao,4,4,0) || !triagem_resolver(nova,&s) || !s.encontrou) return 0;
        for (i = 0; i < s.n; i++) if (!triagem_fazer(nova,s.acoes[i],s.itens[i],NULL,0)) return 0;
        if (!triagem_concluida(nova) || !demonstrar_mapa(&demonstracao)) return 0;
        return auditar(&demonstracao,1,0);
    }
    return 0;
}

/* Inicia Solver em contexto proprio, preservando inclusive trilha manual.
   Custos dos algoritmos demonstrados, nenhuma conquista manual. */
WEB const char *web_solver_start(int fase)
{
    PartidaWeb nova;
    if (!preparar()) return responder();
    if (fase < 1 || fase > 6) { informar(0,"Escolha uma fase de 1 a 5 ou todas (6)."); return responder(); }
    if (!criar(&nova,manual.seed,manual.origem->n)) { informar(0,"Nao consegui criar a demonstracao."); return responder(); }
    liberar(&demonstracao); demonstracao = nova;
    memset(&solucao,0,sizeof solucao); todas = fase == 6;
    if (!iniciar_solver(todas ? 1 : fase)) informar(0,"A demonstracao nao encontrou solucao ou faltou memoria.");
    return responder();
}

/* Replay usa as acoes/itens retornados pela BFS, jamais uma lista fixa.
   Ao concluir pode avancar de fase no Solver de todas. O(acao ou busca). */
WEB const char *web_solver_next(void)
{
    if (!preparar()) return responder();
    if (!fase_solver) informar(0,"Escolha uma demonstracao primeiro.");
    else if (fase_solver == 2 && passo_solver < solucao.n) {
        char motivo[256];
        static const char *porque[] = {"", "A evidencia da frente e a proxima do alvo.", "Ha vaga; guardar libera a frente sem perder a evidencia.", "O topo e a proxima evidencia do alvo.", "A evidencia nao pertence ao alvo; pode ir para a lixeira."};
        int i = passo_solver;
        if (triagem_fazer(demonstracao.triagem,solucao.acoes[i],solucao.itens[i],motivo,sizeof motivo)) {
            passo_solver++;
            informar(1,"Passo %d: %s (E%d). %s %s",passo_solver,nomes_movimentos[(int)solucao.acoes[i]],solucao.itens[i],porque[(int)solucao.acoes[i]],triagem_concluida(demonstracao.triagem) ? "Lista completa; nenhum selo concedido." : "A regra C conferiu o movimento.");
        } else informar(0,"Replay recusado: %s",motivo);
    } else if (todas && fase_solver < 5) {
        if (!iniciar_solver(fase_solver+1)) informar(0,"Nao consegui calcular a proxima fase.");
    } else informar(1,"Demonstracao concluida. Seus selos e sua trilha nao mudaram.");
    return responder();
}

/* Roda os sorts existentes no mesmo lote e premia uma unica aposta. */
WEB const char *web_race(int aposta)
{
    long c[3]; int i;
    if (!preparar()) return responder();
    if (pontos.corrida || aposta < 1 || aposta > 3 || (aposta == 1 && manual.origem->n > 20000)) {
        informar(0,"Uma corrida por investigacao. Escolha um algoritmo permitido."); return responder();
    }
    memset(manual.medido,0,sizeof manual.medido);
    fase_evento = 1; ordenar(&manual,4,4,1);
    if (sucesso) {
        for (i = 0; i < 3; i++) c[i] = manual.metricas[i].comparacoes;
        pontuacao_corrida(&pontos,aposta,c,manual.medido);
        informar(1,pontos.corrida == 1 ? "Aposta certa! Bonus de 150 pontos. Vence quem faz menos comparacoes; empates valem." : "Boa tentativa! Compare as barras reais: vence quem faz menos comparacoes. Bonus apenas na primeira corrida.");
    }
    return responder();
}

/* Sequencias didaticas em C; previsao usa copia exata e a insercao AVL real. */
WEB const char *web_rotation_start(void)
{
    static const int chaves[5][3] = {{30,20,10},{10,20,30},{30,10,20},{10,30,20},{20,10,30}};
    Avl *a; int i, prevista;
    if (!acesso(4)) return responder();
    if (pontos.quiz >= 5 || (quiz_arvore && !pontos.respondido)) {
        informar(0,"Responda a pergunta atual; sao cinco desafios por investigacao."); return responder();
    }
    i = (int)((manual.seed%5U + (unsigned)pontos.quiz)%5U);
    a = avl_criar(NULL);
    if (!a || !avl_inserir(a,chaves[i][0],0,NULL) || !avl_inserir(a,chaves[i][1],0,NULL)) {
        avl_destruir(a); informar(0,"Sem memoria para o desafio."); return responder();
    }
    prevista = prever_rotacao(a,chaves[i][2]);
    if (prevista == -2) { avl_destruir(a); informar(0,"Sem memoria para prever o giro. Tente novamente."); return responder(); }
    avl_destruir(quiz_arvore); quiz_arvore = a;
    quiz_chave = chaves[i][2]; quiz_prevista = prevista;
    pontos.respondido = 0;
    informar(quiz_prevista != -2,"Qual giro acontece ao inserir %d? Escolha antes de ver o resultado.",quiz_chave);
    return responder();
}

/* So aceita uma resposta por desafio e mostra o giro feito no C. */
WEB const char *web_rotation_answer(int resposta)
{
    if (!acesso(4)) return responder();
    if (!quiz_arvore || pontos.respondido || quiz_prevista == -2 || resposta < 0 || resposta > 4 || pontos.quiz >= 5) {
        informar(0,"Comece um desafio e escolha uma resposta valida uma unica vez."); return responder();
    }
    if (!avl_inserir(quiz_arvore,quiz_chave,0,NULL)) { informar(0,"Sem memoria para inserir."); return responder(); }
    pontuacao_rotacao(&pontos,resposta == quiz_prevista+1);
    informar(1,resposta == quiz_prevista+1 ? "Acertou o giro! Mais 50 pontos. Veja a arvore depois da insercao real." : "Ainda nao! Veja o giro e a arvore calculados pelo C. Tente a proxima pergunta.");
    return responder();
}

/* Libera memorias para encerramento e testes de vazamento; O(S+N+A). */
WEB const char *web_shutdown(void)
{
    avl_destruir(quiz_arvore); quiz_arvore = NULL;
    liberar(&manual); liberar(&demonstracao); inicializado = 0;
    pontuacao_iniciar(&pontos); memset(&traco,0,sizeof traco);
    quiz_chave = 0; quiz_prevista = -2; fase_evento = 0;
    fase_solver = todas = passo_solver = 0; memset(&solucao,0,sizeof solucao);
    return "{\"ok\":true,\"message\":\"Partidas liberadas.\"}";
}

/* Ranking local: JS fornece apenas os registros guardados; C decide a posicao. */
static int ranking_local[10];
WEB void web_rank_slot(int indice, int valor)
{ if (indice >= 0 && indice < 10) ranking_local[indice] = valor; }
WEB int web_rank_position(void)
{
    int i, posicao = 0;
    for (i = 0; i < 10; i++) if (ranking_local[i] >= pontos.total) posicao++;
    return posicao;
}
