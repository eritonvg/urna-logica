/* busca.c - P10/RQ10/RQ12/Fases 3/4. Cormen BFS/PRINT-PATH
   22.2/20.2, DFS/DFS-VISIT 22.3/20.3.
   Acoes sao destinos; a unica regra e aplicar_movimento/movimento_valido.
   Descoberta marca AVL ANTES de enfileirar/empilhar: nenhum estado se expande
   duas vezes. DFS empilha sucessores em ordem inversa para retirar o menor.
   DFS recursiva descobre sucessores sob demanda e pode ter outra arvore.
   Energia <=99 limita a profundidade recursiva a 100 estados. */
#include <stdlib.h>
#include "tela.h"
#include <string.h>
#include <time.h>
#include "busca.h"
#include "fila.h"
#include "pilha.h"
#define MAX_NOS_BUSCA 4000001
typedef struct { FILE *saida; int limite, mostrados; } Rastro;

/* Mostra fronteira existente, incluindo id ja retirado que sera expandido.
   DFS rec reconstrui a cadeia de chamadas pelos pais. O(S), sem retorno. */
static void rastrear(const ResultadoBusca *r, int id, const Fila *fila,
                     const Pilha *pilha, Rastro *log)
{
    size_t i;
    int valor;
    char linha[128];
    if (log->saida == NULL || log->mostrados >= log->limite) return;
    log->mostrados++;
    TELA_DIZER(log->saida, "Passo %d expandir #%d chave=%ld;", log->mostrados,
            id, chave_estado(r->nos[id].estado));
    if (fila != NULL) {
        snprintf(linha,sizeof linha,"Fila frente->fim: #%d",id);
        for (i = 0; i < fila_tamanho(fila); i++) {
            fila_consultar(fila, i, &valor); {
                char item[20]; snprintf(item,sizeof item," #%d",valor);
                if (strlen(linha)+strlen(item)>68) { tela_linha(log->saida,linha); linha[0]='\0'; }
                strcat(linha,item);
            }
        }
    } else if (pilha != NULL) {
        snprintf(linha,sizeof linha,"Pilha topo->base: #%d",id);
        for (i = pilha_tamanho(pilha); i > 0; i--) {
            pilha_consultar(pilha, i-1, &valor); {
                char item[20]; snprintf(item,sizeof item," #%d",valor);
                if (strlen(linha)+strlen(item)>68) { tela_linha(log->saida,linha); linha[0]='\0'; }
                strcat(linha,item);
            }
        }
    } else {
        int pais[100], n = 0;
        strcpy(linha,"Chamadas raiz->atual:");
        while (id >= 0 && n < 100) { pais[n++] = id; id = r->nos[id].pai; }
        while (n > 0) {
            char item[20]; snprintf(item,sizeof item," #%d",pais[--n]);
            if (strlen(linha)+strlen(item)>68) { tela_linha(log->saida,linha); linha[0]='\0'; }
            strcat(linha,item);
        }
    }
    tela_linha(log->saida,linha);
}

/* Acrescenta no a vetor proprio; retorna indice/-1. O(1) amortizado,
   O(T) no crescimento. Atualiza vetores em conjunto sem perder ownership. */
static int adicionar_no(ResultadoBusca *r, Estado e, int pai)
{
    NoBusca no;
    if (r->n == r->capacidade) {
        int cap = r->capacidade == 0 ? 32 : r->capacidade * 2;
        NoBusca *nos;
        int *ordem;
        if (cap > MAX_NOS_BUSCA) cap = MAX_NOS_BUSCA;
        if (r->n == MAX_NOS_BUSCA) return -1;
        nos = malloc((size_t)cap * sizeof *nos);
        ordem = malloc((size_t)cap * sizeof *ordem);
        if (nos == NULL || ordem == NULL) { free(nos); free(ordem); return -1; }
        if (r->n > 0) {
            memcpy(nos, r->nos, (size_t)r->n * sizeof *nos);
            memcpy(ordem, r->ordem, (size_t)r->metricas.expandidos * sizeof *ordem);
        }
        free(r->nos); free(r->ordem);
        r->nos = nos; r->ordem = ordem; r->capacidade = cap;
    }
    no.estado = e; no.pai = pai; no.destino = e.posicao;
    no.profundidade = pai < 0 ? 0 : r->nos[pai].profundidade + 1;
    no.podado_repetido = no.expandido = 0;
    r->nos[r->n] = no;
    r->metricas.gerados++;
    return r->n++;
}

/* Descobre um estado; retorna indice (ate repetido), ou -1 em erro.
   AVL guarda a primeira descoberta e marca as demais para poda. O(log S). */
static int descobrir(ResultadoBusca *r, Estado e, int pai)
{
    int id = adicionar_no(r, e, pai), repetido;
    if (id < 0) return -1;
    if (!avl_inserir(r->visitados, chave_estado(e), id, &repetido)) return -1;
    if (repetido) {
        r->nos[id].podado_repetido = 1;
        r->metricas.podados++;
    }
    return id;
}

/* Registra expansao unica e testa objetivo; retorna 1 objetivo, 0 nao.
   O(1); objetivo e contado como expandido embora nao gere filhos. */
static int expandir(const Grafo *g, ResultadoBusca *r, int id)
{
    r->nos[id].expandido = 1;
    r->ordem[r->metricas.expandidos++] = id;
    if (eh_objetivo(g, r->nos[id].estado)) {
        r->encontrou = 1; r->objetivo = id; return 1;
    }
    return 0;
}

/* Executa BFS com fila ou DFS com pilha proprias. 1 sucesso/0 memoria.
   Custo O(S*Delta^2+T log S); auxiliares O(S). */
static int iterar(const Grafo *g, ResultadoBusca *r, MetodoBusca metodo, Rastro *log)
{
    Fila *fila = NULL;
    Pilha *pilha = NULL;
    int ok = 1, id;
    if (metodo == BUSCA_BFS) fila = fila_criar(8);
    else pilha = pilha_criar(8);
    if ((metodo == BUSCA_BFS && fila == NULL) ||
        (metodo != BUSCA_BFS && pilha == NULL)) ok = 0;
    if (ok && !(metodo == BUSCA_BFS ? fila_enqueue(fila, 0) : pilha_push(pilha, 0))) ok = 0;
    while (ok && (metodo == BUSCA_BFS ? fila_dequeue(fila, &id) : pilha_pop(pilha, &id))) {
        Estado sucessores[NUM_MAX_VERTICES];
        int novos[NUM_MAX_VERTICES], n, i, qtd = 0;
        rastrear(r, id, fila, pilha, log);
        if (expandir(g, r, id)) break;
        n = gerar_sucessores(g, r->nos[id].estado, sucessores, NUM_MAX_VERTICES);
        if (n < 0) { ok = 0; break; }
        for (i = 0; i < n; i++) {
            int filho = descobrir(r, sucessores[i], id);
            if (filho < 0) { ok = 0; break; }
            if (!r->nos[filho].podado_repetido) novos[qtd++] = filho;
        }
        /* BFS entra alfabeticamente; DFS retira alfabeticamente (LIFO). */
        for (i = 0; ok && i < qtd; i++) {
            int filho = metodo == BUSCA_BFS ? novos[i] : novos[qtd-1-i];
            if (!(metodo == BUSCA_BFS ? fila_enqueue(fila, filho) : pilha_push(pilha, filho)))
                ok = 0;
        }
    }
    r->metricas.fronteira_max = metodo == BUSCA_BFS ?
        fila_tamanho_max(fila) : pilha_tamanho_max(pilha);
    fila_destruir(fila); pilha_destruir(pilha);
    return ok;
}

/* DFS-VISIT recursiva: entrada id ja descoberto. Retorna 1 objetivo,
   0 ramo esgotado, -1 erro. Casos-base: objetivo ou nenhum sucessor novo.
   A volta da chamada retoma o proximo vizinho; dados ficam em indices,
   nunca ponteiros para vetor que pode mudar de endereco com crescimento.
   Custo agregado O(S*Delta^2+T log S); pilha <=100. */
static int visitar(const Grafo *g, ResultadoBusca *r, int id, size_t chamadas, Rastro *log)
{
    Estado sucessores[NUM_MAX_VERTICES];
    int n, i;
    if (chamadas > r->metricas.fronteira_max) r->metricas.fronteira_max = chamadas;
    rastrear(r, id, NULL, NULL, log);
    if (expandir(g, r, id)) return 1;
    n = gerar_sucessores(g, r->nos[id].estado, sucessores, NUM_MAX_VERTICES);
    if (n < 0) return -1;
    for (i = 0; i < n; i++) {
        int filho = descobrir(r, sucessores[i], id), retorno;
        if (filho < 0) return -1;
        if (r->nos[filho].podado_repetido) continue;
        retorno = visitar(g, r, filho, chamadas+1, log);
        if (retorno != 0) return retorno; /* Propaga objetivo ou falha. */
    }
    return 0; /* Todos os ramos validos terminaram: devolve controle ao pai. */
}

/* PRINT-PATH por pais: cria sequencia origem->objetivo. 1/0, O(profundidade).
   Sem solucao deixa caminho NULL e comprimento -1. */
static int reconstruir(ResultadoBusca *r, int energia_inicial)
{
    int id, i;
    if (!r->encontrou) return 1;
    r->n_caminho = r->nos[r->objetivo].profundidade + 1;
    r->caminho = malloc((size_t)r->n_caminho * sizeof *r->caminho);
    if (r->caminho == NULL) return 0;
    id = r->objetivo;
    for (i = r->n_caminho-1; i >= 0; i--) {
        r->caminho[i] = r->nos[id].estado.posicao;
        id = r->nos[id].pai;
    }
    r->metricas.comprimento = r->n_caminho-1;
    r->metricas.energia_gasta = energia_inicial - r->nos[r->objetivo].estado.energia;
    return 1;
}

/* Interface de uma execucao, retorna dono/NULL; custos descritos no .h. */
ResultadoBusca *busca_executar(const Grafo *g, MetodoBusca metodo)
{
    return busca_executar_passos(g, metodo, 0, NULL);
}

/* Interface com rastro opcional limitado; retorna dono/NULL.
   A instrumentacao nao muda a ordem nem os nos da busca. Mesmos custos. */
ResultadoBusca *busca_executar_passos(const Grafo *g, MetodoBusca metodo,
                                     int limite, FILE *saida)
{
    ResultadoBusca *r;
    Estado inicial;
    clock_t inicio = clock(), fim;
    int i, ok;
    Rastro log;
    log.saida = saida; log.limite = limite; log.mostrados = 0;
    if (limite < 0 || limite > 100 || metodo < BUSCA_BFS || metodo > BUSCA_DFS_RECURSIVA ||
        !estado_inicial(g, &inicial)) return NULL;
    r = calloc(1, sizeof *r);
    if (r == NULL) return NULL;
    r->objetivo = -1; r->metricas.comprimento = -1;
    r->metricas.repeticoes = 1;
    r->visitados = avl_criar(NULL);
    if (r->visitados == NULL || descobrir(r, inicial, -1) < 0) {
        busca_destruir(r); return NULL;
    }
    ok = metodo == BUSCA_DFS_RECURSIVA ? visitar(g, r, 0, 1, &log) >= 0 : iterar(g, r, metodo, &log);
    if (!ok || !reconstruir(r, inicial.energia)) { busca_destruir(r); return NULL; }
    r->metricas.altura_avl = avl_altura(r->visitados);
    for (i = 0; i < 4; i++) r->metricas.rotacoes[i] = r->visitados->rotacoes[i];
    fim = clock();
    r->metricas.tempo_ms = inicio == (clock_t)-1 || fim == (clock_t)-1 ? -1.0 :
        1000.0 * (double)(fim-inicio) / CLOCKS_PER_SEC;
    return r;
}

/* Repete buscas, mantem ultima arvore e tempo medio. NULL em erro.
   O(R*custo); liberacao de execucoes anteriores nao entra no tempo medido. */
ResultadoBusca *busca_repetir(const Grafo *g, MetodoBusca metodo, int repeticoes)
{
    ResultadoBusca *ultimo = NULL;
    double total = 0.0;
    int i, disponivel = 1;
    if (repeticoes < 1 || repeticoes > 1000) return NULL;
    for (i = 0; i < repeticoes; i++) {
        ResultadoBusca *novo = busca_executar(g, metodo);
        busca_destruir(ultimo);
        if (novo == NULL) return NULL;
        ultimo = novo;
        if (novo->metricas.tempo_ms < 0) disponivel = 0;
        else total += novo->metricas.tempo_ms;
    }
    ultimo->metricas.tempo_ms = disponivel ? total / repeticoes : -1.0;
    ultimo->metricas.repeticoes = repeticoes;
    return ultimo;
}

/* Libera todos os recursos, NULL permitido. O(T+S), sem retorno. */
void busca_destruir(ResultadoBusca *r)
{
    if (r == NULL) return;
    free(r->nos); free(r->ordem); free(r->caminho);
    avl_destruir(r->visitados); free(r);
}

/* Valida origem, cada transicao e objetivo com regras unicas. 1/0.
   Passos numerados pelos indices da sequencia; O(qtd*Delta). */
int validar_caminho(const Grafo *g, const int *vertices, int qtd,
                    int *passo, char *buf, size_t cap)
{
    Estado e;
    char razao[128] = "Caminho ou origem invalida.";
    int i = 0;
    if (passo != NULL) *passo = 0;
    if (!estado_inicial(g, &e) || vertices == NULL || qtd < 1 || vertices[0] != e.posicao)
        goto falha;
    for (i = 1; i < qtd; i++)
        if (!aplicar_movimento(g, e, vertices[i], &e, razao, sizeof razao)) goto falha;
    if (!eh_objetivo(g, e)) {
        i = qtd-1;
        snprintf(razao, sizeof razao, "Caminho nao termina no objetivo autenticado.");
        goto falha;
    }
    if (passo != NULL) *passo = -1;
    if (buf != NULL && cap > 0) snprintf(buf, cap, "Trilha consistente.");
    return 1;
falha:
    if (passo != NULL) *passo = i;
    if (buf != NULL && cap > 0) snprintf(buf, cap, "Passo %d: %s", i, razao);
    return 0;
}

/* Mostra resultados reais; ordem usa indices guardados durante expansao.
   NULL no-op, O(T+comprimento). */
void busca_imprimir(const Grafo *g, const ResultadoBusca *r, FILE *saida)
{
    int i;
    const MetricasBusca *m;
    if (g == NULL || r == NULL || saida == NULL) return;
    m = &r->metricas;
    char linha[128], item[32];
    strcpy(linha,"Caminho:");
    if (!r->encontrou) strcat(linha," sem solucao");
    for (i = 0; i < r->n_caminho; i++) {
        snprintf(item,sizeof item,"%s%s",i == 0 ? " " : " -> ",g->vertices[r->caminho[i]].letra);
        if (strlen(linha)+strlen(item)>68) { tela_linha(saida,linha); linha[0]='\0'; }
        strcat(linha,item);
    }
    tela_borda(saida); tela_linha(saida,linha);
    TELA_DIZER(saida,"Estados examinados: %ld; criados: %ld; repetidos ignorados: %ld.",
        m->expandidos,m->gerados,m->podados);
    TELA_DIZER(saida,"Maior grupo esperando sua vez: %lu fichas.",(unsigned long)m->fronteira_max);
    TELA_DIZER(saida,"Altura da Arvore AVL: %d niveis.",m->altura_avl);
    tela_rotacoes(saida,m->rotacoes);
    TELA_DIZER(saida,"Movimentos: %d; energia usada: %d.\nTempo medio em milissegundos: %.6f; repeticoes: %d.",
        m->comprimento,m->energia_gasta,m->tempo_ms,m->repeticoes);
    tela_linha(saida,"Fichas examinadas, na ordem da busca (local, chaves e energia):");
    for (i = 0; i < m->expandidos; i++) {
        Estado e = r->nos[r->ordem[i]].estado;
        TELA_DIZER(saida,"Local %s; chaves: %s; energia: %d.",
            g->vertices[e.posicao].letra,tela_nome_pistas(e.pistas),e.energia);
    }
    tela_borda(saida);
}

/* Percorre filhos da arvore real usando encadeamento de indices construido.
   Base folha/limite encerra, O(T*100) caracteres; sem retorno. */
static void imprimir_ramo(const Grafo *g, const ResultadoBusca *r, int id, int limite,
                          const int *primeiro, const int *proximo, FILE *saida)
{
    const NoBusca *no = &r->nos[id];
    int filho;
    if (limite >= 0 && no->profundidade > limite) return;
    TELA_DIZER(saida, "%*sFicha %d: local %s; chaves %s; energia %d; anterior %d; nivel %d; %s.", no->profundidade < 16 ? no->profundidade*2 : 32, "", id,
            g->vertices[no->estado.posicao].letra, tela_nome_pistas(no->estado.pistas), no->estado.energia,
            no->pai, no->profundidade, no->podado_repetido ? "[repetido ignorado]" :
            (no->expandido ? "[ficha examinada]" : "[pendente]"));
    for (filho = primeiro[id]; filho >= 0; filho = proximo[filho])
        imprimir_ramo(g, r, filho, limite, primeiro, proximo, saida);
}

/* Monta filhos em O(T) sem busca quadratica e imprime com limite.
   Falha de memoria so informa, sem alterar resultado. O(T*100). */
void busca_imprimir_arvore(const Grafo *g, const ResultadoBusca *r, int limite, FILE *saida)
{
    int *primeiro, *proximo, i;
    if (g == NULL || r == NULL || saida == NULL || r->n == 0 || limite < -1) return;
    primeiro = malloc((size_t)r->n * sizeof *primeiro);
    proximo = malloc((size_t)r->n * sizeof *proximo);
    if (primeiro == NULL || proximo == NULL) {
        free(primeiro); free(proximo); TELA_DIZER(saida, "[RECUSADO] Sem memoria para imprimir arvore.\n");
        return;
    }
    for (i = 0; i < r->n; i++) primeiro[i] = proximo[i] = -1;
    for (i = r->n-1; i > 0; i--) {
        int pai = r->nos[i].pai;
        proximo[i] = primeiro[pai]; primeiro[pai] = i;
    }
    TELA_DIZER(saida, "Arvore real: %d nos, limite=%d\n", r->n, limite);
    imprimir_ramo(g, r, 0, limite, primeiro, proximo, saida);
    free(primeiro); free(proximo);
}
