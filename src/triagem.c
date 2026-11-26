/* triagem.c - P6/RQ08, Fase 2. Cormen 10.1/10.2 estruturas lineares.
   Historico guarda acao*10+item em pilha propria. Cada item avanca da fila
   para destino, ou passa pela temporaria; no maximo 12 acoes sem desfazer.
   Replay de um prefixo reverte exatamente TODOS os tipos, inclusive FIFO,
   sem exigir insercao na frente da fila. So publicamos a nova estrutura
   quando todas as alocacoes terminam: recusa nunca corrompe o estado. */
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#include "avl.h"
#include "tela.h"
#include "triagem.h"
#include "fila.h"
#include "pilha.h"
#include "lista.h"
struct Triagem {
    Fila *entrada;
    Pilha *temporaria, *historico;
    Lista *custodia, *morto;
    int alvo[6], n;
};

/* Escreve motivo se ha buffer; sem retorno, O(tamanho da mensagem). */
static void mensagem(char *buf, size_t cap, const char *texto)
{
    if (buf != NULL && cap > 0) snprintf(buf, cap, "%s", texto);
}

/* Cria estruturas e copia alvo validado; retorna dono/NULL, O(6+n). */
Triagem *triagem_criar(const int *alvo, int n)
{
    Triagem *t;
    int i, j;
    if (n < 0 || n > 6 || (n > 0 && alvo == NULL)) return NULL;
    for (i = 0; i < n; i++) {
        if (alvo[i] < 1 || alvo[i] > 6) return NULL;
        for (j = 0; j < i; j++) if (alvo[i] == alvo[j]) return NULL;
    }
    t = malloc(sizeof *t);
    if (t == NULL) return NULL;
    t->entrada = fila_criar(6);
    t->temporaria = pilha_criar(3);
    t->historico = pilha_criar(12);
    t->custodia = lista_criar();
    t->morto = lista_criar();
    t->n = n;
    if (t->entrada == NULL || t->temporaria == NULL || t->historico == NULL ||
        t->custodia == NULL || t->morto == NULL) { triagem_destruir(t); return NULL; }
    for (i = 0; i < n; i++) t->alvo[i] = alvo[i];
    for (i = 1; i <= 6; i++)
        if (!fila_enqueue(t->entrada, i)) { triagem_destruir(t); return NULL; }
    return t;
}

/* Libera componentes inclusive em criacao parcial; aceita NULL, O(6+h). */
void triagem_destruir(Triagem *t)
{
    if (t == NULL) return;
    fila_destruir(t->entrada);
    pilha_destruir(t->temporaria);
    pilha_destruir(t->historico);
    lista_destruir(t->custodia);
    lista_destruir(t->morto);
    free(t);
}

/* Compara comprimento com alvo; prefixo e garantido pela validacao. O(1). */
int triagem_concluida(const Triagem *t)
{
    return t != NULL && lista_tamanho(t->custodia) == (size_t)t->n;
}

/* Checa acao e item sem efeitos colaterais; 1/0 com motivo. O(6). */
int triagem_pode(const Triagem *t, AcaoTriagem acao, int item, char *buf, size_t cap)
{
    int atual, i;
    size_t aceitos;
    mensagem(buf, cap, "Acao valida.");
    if (t == NULL) { mensagem(buf, cap, "Triagem invalida."); return 0; }
    if (acao == DESFAZER) {
        if (!pilha_vazia(t->historico)) return 1;
        mensagem(buf, cap, "Historico vazio: nada para desfazer."); return 0;
    }
    if (acao < VER || acao > DESCARTAR) {
        mensagem(buf, cap, "Acao desconhecida."); return 0;
    }
    if (acao == RECUPERAR) {
        if (!pilha_topo(t->temporaria, &atual)) {
            mensagem(buf, cap, "Pilha temporaria vazia."); return 0;
        }
    } else if (!fila_frente(t->entrada, &atual)) {
        mensagem(buf, cap, "Fila de entrada vazia."); return 0;
    }
    if (acao == VER) return 1;
    if (item != atual) {
        mensagem(buf, cap, "Item nao corresponde a frente/topo."); return 0;
    }
    aceitos = lista_tamanho(t->custodia);
    if ((acao == ACEITAR || acao == RECUPERAR) &&
        (aceitos >= (size_t)t->n || item != t->alvo[aceitos])) {
        if (buf != NULL && cap > 0) {
            if (aceitos < (size_t)t->n)
                snprintf(buf, cap, "Recusado: E%d nao e a proxima evidencia (esperada: E%d).",
                         item, t->alvo[aceitos]);
            else snprintf(buf, cap, "Custodia ja completa.");
        }
        return 0;
    }
    if (acao == GUARDAR && pilha_tamanho(t->temporaria) >= 3) {
        mensagem(buf, cap, "Pilha temporaria cheia (limite 3)."); return 0;
    }
    if (acao == DESCARTAR)
        for (i = 0; i < t->n; i++) if (t->alvo[i] == item) {
            mensagem(buf, cap, "Item do alvo nao pode ser descartado."); return 0;
        }
    return 1;
}

/* Aplica acao validada em copia descartavel; 1/0 por alocacao, O(1).
   Codigo no historico permite replay sem guardar uma resposta do enigma. */
static int aplicar(Triagem *t, AcaoTriagem acao, int item)
{
    int retirado;
    if (!pilha_push(t->historico, (int)acao * 10 + item)) return 0;
    if (acao == GUARDAR) {
        if (!pilha_push(t->temporaria, item)) return 0;
    } else if (acao == DESCARTAR) {
        if (!lista_inserir_fim(t->morto, item)) return 0;
    } else if (!lista_inserir_fim(t->custodia, item)) return 0;
    if (acao == RECUPERAR) return pilha_pop(t->temporaria, &retirado);
    return fila_dequeue(t->entrada, &retirado);
}

/* Executa sobre copia reconstruida; so troca descritores ao concluir.
   Retorna 1/0 com motivo. O(h*6) tempo, O(h+6) auxiliar. */
int triagem_fazer(Triagem *t, AcaoTriagem acao, int item, char *buf, size_t cap)
{
    Triagem *nova;
    size_t i, manter;
    if (!triagem_pode(t, acao, item, buf, cap)) return 0;
    if (acao == VER) return 1;
    nova = triagem_criar(t->alvo, t->n);
    if (nova == NULL) { mensagem(buf, cap, "Sem memoria; estado preservado."); return 0; }
    manter = pilha_tamanho(t->historico) - (acao == DESFAZER ? 1U : 0U);
    for (i = 0; i < manter; i++) {
        int codigo;
        pilha_consultar(t->historico, i, &codigo);
        if (!aplicar(nova, (AcaoTriagem)(codigo / 10), codigo % 10)) break;
    }
    if (i != manter || (acao != DESFAZER && !aplicar(nova, acao, item))) {
        triagem_destruir(nova);
        mensagem(buf, cap, "Sem memoria; estado preservado."); return 0;
    }
    { Triagem antiga = *t; *t = *nova; *nova = antiga; }
    triagem_destruir(nova);
    mensagem(buf, cap, acao == DESFAZER ? "Acao desfeita." : "Acao executada.");
    return 1;
}

/* Reconstroi t em memoria independente; dono/NULL, O(h*6).
   Historico ja validado e reaplicado pela mesma operacao interna do jogo. */
Triagem *triagem_copiar(const Triagem *t)
{
    Triagem *nova;
    size_t i;
    if (t == NULL) return NULL;
    nova = triagem_criar(t->alvo,t->n);
    if (nova == NULL) return NULL;
    for (i = 0; i < pilha_tamanho(t->historico); i++) {
        int codigo;
        pilha_consultar(t->historico,i,&codigo);
        if (!aplicar(nova,(AcaoTriagem)(codigo/10),codigo%10)) {
            triagem_destruir(nova); return NULL;
        }
    }
    return nova;
}

/* Callback de lista: anexa valor a chave long em contexto; sem retorno,
   O(1). Digitos 1..6 distinguem evidencias do separador zero. */
static void codificar_item(int valor, void *contexto)
{
    long *chave = contexto;
    *chave = *chave * 7L + valor;
}

/* Codifica quatro sequencias ordenadas de t; -1 se NULL, O(6).
   A sentinela impede que separadores iniciais sejam perdidos. */
long triagem_chave(const Triagem *t)
{
    long chave = 1;
    size_t i;
    int valor;
    if (t == NULL) return -1;
    for (i = 0; i < fila_tamanho(t->entrada); i++) {
        fila_consultar(t->entrada,i,&valor); codificar_item(valor,&chave);
    }
    chave *= 7L;
    for (i = 0; i < pilha_tamanho(t->temporaria); i++) {
        pilha_consultar(t->temporaria,i,&valor); codificar_item(valor,&chave);
    }
    chave *= 7L; lista_percorrer(t->custodia,codificar_item,&chave);
    chave *= 7L; lista_percorrer(t->morto,codificar_item,&chave);
    return chave;
}

typedef struct {
    Triagem *estado;
    int pai, item;
    AcaoTriagem acao;
} NoTriagem;

/* Acrescenta estado possuido ao vetor *nos; transfere posse so no sucesso.
   n/capacidade sao atualizados; retorna 1/0, O(1) amortizado, O(S) no realloc. */
static int anexar_no(NoTriagem **nos, int *n, int *capacidade,
                     Triagem *estado, int pai, AcaoTriagem acao, int item)
{
    if (*n == *capacidade) {
        int nova;
        NoTriagem *p;
        if (*capacidade > INT_MAX/2) return 0;
        nova = *capacidade ? *capacidade*2 : 32;
        if ((size_t)nova > (size_t)-1/sizeof **nos) return 0;
        p = realloc(*nos,(size_t)nova*sizeof *p);
        if (p == NULL) return 0;
        *nos = p; *capacidade = nova;
    }
    (*nos)[*n].estado = estado; (*nos)[*n].pai = pai;
    (*nos)[*n].acao = acao; (*nos)[*n].item = item; (*n)++;
    return 1;
}

/* Explora por camadas com validacao publica unica; retorna 1 calculado,
   0 erro, com caminho/metricas em saida. inicio e emprestado e imutavel.
   Cada estado descoberto entra uma vez na fila; O(S*24*(h*6+log S)). */
int triagem_resolver(const Triagem *inicio, SolucaoTriagem *saida)
{
    NoTriagem *nos = NULL;
    int n = 0, capacidade = 0, indice, i, ok = 0;
    Fila *fila = NULL;
    Avl *vistos = NULL;
    Triagem *raiz = NULL;
    clock_t comeco = clock(), fim;
    if (inicio == NULL || saida == NULL) return 0;
    memset(saida,0,sizeof *saida);
    fila = fila_criar(32); vistos = avl_criar(NULL); raiz = triagem_copiar(inicio);
    if (fila == NULL || vistos == NULL || raiz == NULL) goto liberar;
    if (!anexar_no(&nos,&n,&capacidade,raiz,-1,VER,0)) goto liberar;
    raiz = NULL;
    if (!fila_enqueue(fila,0) || !avl_inserir(vistos,triagem_chave(inicio),0,NULL)) goto liberar;
    saida->gerados = 1;
    while (fila_dequeue(fila,&indice)) {
        AcaoTriagem acao;
        int item;
        saida->expandidos++;
        if (triagem_concluida(nos[indice].estado)) {
            int atual = indice, reversa[12], qtd = 0;
            while (nos[atual].pai >= 0) {
                if (qtd == 12) goto liberar;
                reversa[qtd++] = atual; atual = nos[atual].pai;
            }
            saida->encontrou = 1; saida->n = qtd;
            for (i = 0; i < qtd; i++) {
                NoTriagem no = nos[reversa[qtd-1-i]];
                saida->acoes[i] = no.acao; saida->itens[i] = no.item;
            }
            break;
        }
        /* Enumera candidatos, nunca decide regras aqui: so a API autoriza.
           Copias independentes deixam recusas/erros sem efeito no pai. */
        for (acao = ACEITAR; acao <= DESCARTAR; acao++) {
            for (item = 1; item <= 6; item++) {
                Triagem *filho;
                long chave;
                if (!triagem_pode(nos[indice].estado,acao,item,NULL,0)) continue;
                filho = triagem_copiar(nos[indice].estado);
                if (filho == NULL) goto liberar;
                if (!triagem_fazer(filho,acao,item,NULL,0)) { triagem_destruir(filho); goto liberar; }
                saida->gerados++; chave = triagem_chave(filho);
                if (avl_buscar(vistos,chave) != NULL) {
                    saida->podados++; triagem_destruir(filho); continue;
                }
                if (!anexar_no(&nos,&n,&capacidade,filho,indice,acao,item)) {
                    triagem_destruir(filho); goto liberar;
                }
                if (!avl_inserir(vistos,chave,n-1,NULL) || !fila_enqueue(fila,n-1)) goto liberar;
            }
        }
    }
    ok = 1;
liberar:
    for (i = 0; i < n; i++) triagem_destruir(nos[i].estado);
    triagem_destruir(raiz); free(nos); fila_destruir(fila); avl_destruir(vistos);
    fim = clock();
    saida->tempo_ms = comeco == (clock_t)-1 || fim == (clock_t)-1 ? -1.0 :
        (double)(fim-comeco)*1000.0/CLOCKS_PER_SEC;
    return ok;
}

/* Detecta ausencia de progresso sem considerar DESFAZER. O(6), retorna 1/0. */
int triagem_impasse(const Triagem *t)
{
    int frente, topo;
    if (t == NULL || triagem_concluida(t)) return 0;
    if (fila_frente(t->entrada, &frente) &&
        (triagem_pode(t, ACEITAR, frente, NULL, 0) ||
         triagem_pode(t, GUARDAR, frente, NULL, 0) ||
         triagem_pode(t, DESCARTAR, frente, NULL, 0))) return 0;
    if (pilha_topo(t->temporaria, &topo) &&
        triagem_pode(t, RECUPERAR, topo, NULL, 0)) return 0;
    return 1;
}

/* Consulta regras e prioriza recuperar, aceitar, descartar e guardar.
   Parametros de saida sao opcionais; 1 dica valida/0 fim ou erro, O(6).
   Dica e local, nao promete resolver todo alvo: impasse permite desfazer. */
int triagem_sugerir(const Triagem *t, AcaoTriagem *acao, int *item, char *buf, size_t cap)
{
    const AcaoTriagem candidatas[] = {RECUPERAR,ACEITAR,DESCARTAR,GUARDAR,DESFAZER};
    const char *textos[] = {
        "Opcao 3: PILHA -> LISTA (E%d e a que falta).",
        "Opcao 1: FILA -> LISTA (E%d e a que falta).",
        "Opcao 4: FILA -> LIXEIRA (E%d nao pertence ao alvo).",
        "Opcao 2: FILA -> PILHA (guarde E%d para depois).",
        "Opcao 5: DESFAZER a ultima jogada; nenhum movimento avanca."
    };
    int i, frente = 0, topo = 0;
    if (t == NULL) { mensagem(buf,cap,"Triagem invalida."); return 0; }
    if (triagem_concluida(t)) { mensagem(buf,cap,"[OK] Corrente completa! Objetivo atingido."); return 0; }
    fila_frente(t->entrada,&frente); pilha_topo(t->temporaria,&topo);
    for (i = 0; i < 5; i++) {
        int valor = candidatas[i] == RECUPERAR ? topo : candidatas[i] == DESFAZER ? 0 : frente;
        if (triagem_pode(t,candidatas[i],valor,NULL,0)) {
            if (acao != NULL) *acao = candidatas[i];
            if (item != NULL) *item = valor;
            if (buf != NULL && cap > 0) snprintf(buf,cap,textos[i],valor);
            return 1;
        }
    }
    mensagem(buf,cap,"Sem acao disponivel: R reinicia a tentativa."); return 0;
}

/* Le as pontas e o proximo alvo de t; saidas opcionais recebem 0 se ausentes.
   Sem retorno nem alteracao de t; O(1), usado pelo menu automatico. */
void triagem_consultar(const Triagem *t, int *frente, int *topo, int *proxima)
{
    int f = 0, p = 0, a = 0;
    if (t != NULL) {
        size_t aceitos = lista_tamanho(t->custodia);
        fila_frente(t->entrada,&f); pilha_topo(t->temporaria,&p);
        if (aceitos < (size_t)t->n) a = t->alvo[aceitos];
    }
    if (frente != NULL) *frente = f;
    if (topo != NULL) *topo = p;
    if (proxima != NULL) *proxima = a;
}

/* Acrescenta item a buffer de 128 bytes (listas tem ate 6 itens).
   Callback sem alterar lista; O(1) pois tamanho limitado. */
static void imprimir_item(int valor, void *contexto)
{
    char item[16];
    snprintf(item,sizeof item," <E%d>",valor);
    strcat((char *)contexto,item);
}

/* Mostra estruturas alinhadas sem altera-las; O(6+h), memoria constante. */
void triagem_imprimir(const Triagem *t, FILE *saida)
{
    size_t i;
    int valor, frente = 0, topo = 0;
    char b[256], item[32], proxima[16], f[16], p[16], dica[256];
    if (t == NULL || saida == NULL) return;
    tela_borda(saida); tela_titulo(saida,"MESA DE TRIAGEM"); tela_borda(saida);
    tela_linha(saida,"[FILA] --1--> [LISTA] <--3-- [PILHA]");
    tela_linha(saida,"   |--2------------------> [PILHA]");
    tela_linha(saida,"   |--4--> [LIXEIRA]         5 = DESFAZER");
    strcpy(b,"FILA / ENTRADA >> ");
    for (i = 0; i < fila_tamanho(t->entrada); i++) {
        fila_consultar(t->entrada,i,&valor);
        snprintf(item,sizeof item,"[E%d]",valor); strcat(b,item);
    }
    if (fila_vazia(t->entrada)) strcat(b," (vazia)");
    strcat(b," >> (so sai pela frente)"); tela_linha(saida,b);
    tela_linha(saida,"PILHA TEMPORARIA (topo em cima; limite 3)");
    tela_linha(saida,"       +------+");
    for (i = pilha_tamanho(t->temporaria); i > 0; i--) {
        pilha_consultar(t->temporaria,i-1,&valor);
        snprintf(item,sizeof item,"       |  E%d  |%s",valor,i == pilha_tamanho(t->temporaria) ? " <- TOPO" : "");
        tela_linha(saida,item);
    }
    if (pilha_vazia(t->temporaria)) tela_linha(saida,"       |  -   | <- VAZIA");
    tela_linha(saida,"       +------+");
    strcpy(b,"LISTA:    ");
    for (i = 0; i < (size_t)t->n; i++) {
        if (i > 0) strcat(b,"->");
        if (i < lista_tamanho(t->custodia)) snprintf(item,sizeof item,"[E%d]",t->alvo[i]);
        else strcpy(item,"[ ? ]");
        strcat(b,item);
    }
    tela_linha(saida,b);
    strcpy(b,"ALVO:     ");
    for (i = 0; i < (size_t)t->n; i++) {
        snprintf(item,sizeof item,"%s[E%d]",i ? "->" : "",t->alvo[i]); strcat(b,item);
    }
    tela_linha(saida,b);
    tela_linha(saida,"LIXEIRA:                +--------------------------+");
    strcpy(b,"LIXEIRA:");
    lista_percorrer(t->morto,imprimir_item,b); tela_linha(saida,b);
    tela_linha(saida,"                        +--------------------------+");
    snprintf(b,sizeof b,"ACOES   para desfazer : %lu",(unsigned long)pilha_tamanho(t->historico));
    tela_linha(saida,b);
    i = lista_tamanho(t->custodia);
    if (i < (size_t)t->n) snprintf(proxima,sizeof proxima,"E%d",t->alvo[i]);
    else strcpy(proxima,"nenhuma");
    if (fila_frente(t->entrada,&frente)) snprintf(f,sizeof f,"E%d",frente); else strcpy(f,"-");
    if (pilha_topo(t->temporaria,&topo)) snprintf(p,sizeof p,"E%d",topo); else strcpy(p,"-");
    TELA_DIZER(saida,"PROXIMA EVIDENCIA QUE FALTA: %s",proxima);
    TELA_DIZER(saida,"NA FRENTE DA FILA:          %s",f);
    TELA_DIZER(saida,"TOPO DA PILHA:              %s",p);
    triagem_sugerir(t,NULL,NULL,dica,sizeof dica);
    TELA_DIZER(saida,"[DICA] %s",dica);
    snprintf(b,sizeof b,"IMPASSE               : %s",triagem_impasse(t) ? "sim - DESFAZER ou R" : "nao");
    tela_linha(saida,b); tela_borda(saida);
}
