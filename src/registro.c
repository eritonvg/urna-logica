/* registro.c - P1/RQ03, Fase 1: vetor, validacao e CSV ficticio.
   Cormen 5.3 RANDOMIZE-IN-PLACE (Fisher-Yates).
   CSV usa strtol so apos limitar cada token: entrada enorme nao causa
   overflow de scanf nem contaminacao da proxima linha. */
#include <stdlib.h>
#include "tela.h"
#include <string.h>
#include <ctype.h>
#include "registro.h"
#include "aleatorio.h"

/* Converte horario civil valido; retorna -1 na falha. O(1). */
int hora_para_seg(int h, int m, int s)
{
    if (h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59)
        return -1;
    return h * 3600 + m * 60 + s;
}

/* Formata seg em destino de 9 bytes; aceita destino NULL. O(1). */
void seg_para_texto(int seg, char destino[9])
{
    if (destino == NULL) return;
    if (seg < 0 || seg > 86399) { strcpy(destino, "??:??:??"); return; }
    snprintf(destino, 9, "%02d:%02d:%02d", seg / 3600,
             (seg % 3600) / 60, seg % 60);
}

/* Nome do enum; retorna literal, nunca memoria alocada. O(1). */
const char *status_texto(Status s)
{
    switch (s) {
        case PENDENTE: return "PENDENTE";
        case CONFERIDO: return "CONFERIDO";
        case DIVERGENTE: return "DIVERGENTE";
    }
    return "DESCONHECIDO";
}

/* Converte texto em *s; 1 sucesso, 0 erro sem alteracao. O(1). */
int texto_para_status(const char *texto, Status *s)
{
    if (texto == NULL || s == NULL) return 0;
    if (strcmp(texto, "PENDENTE") == 0) *s = PENDENTE;
    else if (strcmp(texto, "CONFERIDO") == 0) *s = CONFERIDO;
    else if (strcmp(texto, "DIVERGENTE") == 0) *s = DIVERGENTE;
    else return 0;
    return 1;
}

/* Confere ID canonico e dominio, lendo no maximo TAM_ID bytes. O(1). */
int registro_valido(const Registro *r)
{
    int i, numero = 0;
    if (r == NULL || r->id[0] != 'V' || r->id[1] != 'R' ||
        r->id[2] != '-') return 0;
    for (i = 3; i < TAM_ID && r->id[i]; i++) {
        if (!isdigit((unsigned char)r->id[i])) return 0;
        numero = numero * 10 + r->id[i] - '0';
    }
    if (i < 7 || i == TAM_ID || (i > 7 && r->id[3] == '0')) return 0;
    return numero > 0 && numero <= MAX_REGISTROS && r->zona >= 1 && r->zona <= 5 &&
        r->secao >= 1 && r->secao <= 20 && r->opcao >= 1 && r->opcao <= 10 &&
        r->timestamp >= 28800 && r->timestamp <= 61200 &&
        r->status >= PENDENTE && r->status <= DIVERGENTE;
}

/* Cria lote vazio com capacidade limitada; NULL em falha. O(1), espaco O(cap). */
Lote *lote_criar(int capacidade)
{
    Lote *l;
    if (capacidade < 0 || capacidade > MAX_REGISTROS) return NULL;
    if (capacidade == 0) capacidade = 1;
    l = malloc(sizeof *l);
    if (l == NULL) return NULL;
    l->itens = malloc((size_t)capacidade * sizeof *l->itens);
    if (l->itens == NULL) { free(l); return NULL; }
    l->n = 0;
    l->capacidade = capacidade;
    return l;
}

/* Libera recursos; aceita NULL. Sem retorno, O(1). */
void lote_destruir(Lote *lote)
{
    if (lote == NULL) return;
    free(lote->itens);
    free(lote);
}

/* Busca linear por id; -1 se ausente ou parametros NULL. O(n). */
int lote_procurar(const Lote *lote, const char *id)
{
    int i;
    if (lote == NULL || id == NULL) return -1;
    for (i = 0; i < lote->n; i++)
        if (strcmp(lote->itens[i].id, id) == 0) return i;
    return -1;
}

/* Adiciona r valido/unico, sem alterar lote em erro. Retorna 1/0. O(n). */
int lote_adicionar(Lote *lote, Registro r)
{
    if (lote == NULL || !registro_valido(&r) ||
        lote->n >= MAX_REGISTROS || lote_procurar(lote, r.id) != -1) return 0;
    if (lote->n == lote->capacidade) {
        int cap = lote->capacidade * 2;
        Registro *novo;
        if (cap > MAX_REGISTROS) cap = MAX_REGISTROS;
        novo = realloc(lote->itens, (size_t)cap * sizeof *novo);
        if (novo == NULL) return 0; /* Nao perdemos o ponteiro antigo. */
        lote->itens = novo;
        lote->capacidade = cap;
    }
    lote->itens[lote->n++] = r;
    return 1;
}

/* Gera quantidade de novos IDs; -1 invalido, senao total incluido.
   Seed local; IDs gerados sao unicos por construcao. Lote vazio O(quantidade),
   lote existente O(MAX_REGISTROS*n + quantidade), espaco O(n+quantidade). */
int lote_gerar(Lote *lote, int quantidade, unsigned long semente)
{
    Aleatorio g;
    int i, feitos = 0, originais;
    if (lote == NULL || quantidade < 0 ||
        quantidade > MAX_REGISTROS - lote->n) return -1;
    originais = lote->n;
    if (lote->n + quantidade > lote->capacidade) {
        Registro *novos = realloc(lote->itens,(size_t)(lote->n+quantidade)*sizeof *novos);
        if (!novos) return 0;
        lote->itens = novos; lote->capacidade = lote->n + quantidade;
    }
    aleatorio_iniciar(&g, semente);
    for (i = 1; i <= MAX_REGISTROS && feitos < quantidade; i++) {
        Registro r;
        snprintf(r.id, TAM_ID, "VR-%04d", i);
        if (originais && lote_procurar(lote, r.id) != -1) continue;
        r.zona = 1 + (int)aleatorio_limite(&g, 5);
        r.secao = 1 + (int)aleatorio_limite(&g, 20);
        r.opcao = 1 + (int)aleatorio_limite(&g, 10);
        r.timestamp = 28800 + (int)aleatorio_limite(&g, 32401);
        r.status = (Status)aleatorio_limite(&g, 3);
        lote->itens[lote->n++] = r;
        feitos++;
    }
    return feitos;
}

/* Permuta fichas com Fisher-Yates; NULL e vazio nao mudam. O(n)/O(1). */
void lote_embaralhar(Lote *lote, unsigned long semente)
{
    Aleatorio g;
    int i;
    if (lote == NULL) return;
    aleatorio_iniciar(&g, semente);
    for (i = lote->n - 1; i > 0; i--) {
        int j = (int)aleatorio_limite(&g, (unsigned long)i + 1UL);
        Registro aux = lote->itens[i];
        lote->itens[i] = lote->itens[j];
        lote->itens[j] = aux; /* Sufixo i..n-1 fica definitivamente sorteado. */
    }
}

/* Le inteiro decimal limitado de token; rejeita sinais e lixo.
   Saida so muda no sucesso (1); falha 0. O(tamanho), no maximo 5 digitos. */
static int numero(const char *s, int min, int max, int *saida)
{
    size_t n = strlen(s), i;
    char *fim;
    long v;
    if (n == 0 || n > 5) return 0;
    for (i = 0; i < n; i++) if (!isdigit((unsigned char)s[i])) return 0;
    v = strtol(s, &fim, 10); /* Ate 99999 cabe no long de qualquer C99. */
    if (*fim != '\0' || v < min || v > max) return 0;
    *saida = (int)v;
    return 1;
}

/* Separa 6 campos exatos e preenche r; linha mutavel. Retorna 1/0. O(linha). */
static int analisar_linha(char *linha, Registro *r)
{
    char *campos[6], *p = linha;
    char h[3], m[3], s[3];
    int i, hh, mm, ss;
    campos[0] = linha;
    for (i = 1; i < 6; i++) {
        p = strchr(p, ',');
        if (p == NULL) return 0;
        *p++ = '\0';
        campos[i] = p;
    }
    if (strchr(p, ',') != NULL || strlen(campos[0]) < 7 || strlen(campos[0]) >= TAM_ID ||
        strlen(campos[4]) != 8 || campos[4][2] != ':' || campos[4][5] != ':')
        return 0;
    memcpy(r->id, campos[0], strlen(campos[0])+1);
    memcpy(h, campos[4], 2); h[2] = '\0';
    memcpy(m, campos[4] + 3, 2); m[2] = '\0';
    memcpy(s, campos[4] + 6, 2); s[2] = '\0';
    if (!numero(campos[1], 1, 5, &r->zona) ||
        !numero(campos[2], 1, 20, &r->secao) ||
        !numero(campos[3], 1, 10, &r->opcao) ||
        !numero(h, 0, 23, &hh) || !numero(m, 0, 59, &mm) ||
        !numero(s, 0, 59, &ss) || !texto_para_status(campos[5], &r->status))
        return 0;
    r->timestamp = hora_para_seg(hh, mm, ss);
    return registro_valido(r);
}

/* Importa CSV estrito com CRLF/LF. Retornos documentados no .h.
   Linhas muito longas sao drenadas antes da proxima leitura. O(linhas*n). */
int lote_carregar_csv(Lote *lote, const char *arquivo)
{
    FILE *f;
    char linha[256];
    int num_linha = 0, aceitos = 0, resultado;
    if (lote == NULL || arquivo == NULL) return -1;
    f = fopen(arquivo, "r");
    if (f == NULL) return -1;
    while (fgets(linha, sizeof linha, f) != NULL) {
        size_t n = strlen(linha);
        int longa = 0;
        Registro r;
        num_linha++;
        if (strchr(linha, '\n') == NULL && !feof(f)) {
            int c = fgetc(f);
            if (c != EOF) {
                longa = 1;
                while (c != '\n' && c != EOF) c = fgetc(f);
            }
        }
        while (n > 0 && (linha[n-1] == '\n' || linha[n-1] == '\r'))
            linha[--n] = '\0';
        if (num_linha == 1) {
            if (longa || strcmp(linha, "id,zona,secao,opcao,horario,status") != 0) {
                printf("Cabecalho CSV invalido.\n");
                fclose(f);
                return -1;
            }
            continue;
        }
        if (longa || !analisar_linha(linha, &r))
            printf("Linha %d rejeitada: campo invalido.\n", num_linha);
        else if (lote_procurar(lote, r.id) != -1)
            printf("Linha %d rejeitada: id %s repetido.\n", num_linha, r.id);
        else if (!lote_adicionar(lote, r)) {
            printf("Linha %d rejeitada: limite ou memoria insuficiente.\n", num_linha);
            fclose(f);
            return -2;
        } else aceitos++;
    }
    resultado = ferror(f) ? -2 : (num_linha == 0 ? -1 : aceitos);
    fclose(f);
    return resultado;
}

/* Imprime campos em tabela sem acentos; NULL nao imprime. O(n). */
void lote_mostrar(const Lote *lote, FILE *saida)
{
    int i;
    if (lote == NULL || saida == NULL) return;
    tela_borda(saida);
    tela_linha(saida," Pos | Id      | Zona | Secao | Opcao | Horario  | Status");
    tela_borda(saida);
    for (i = 0; i < lote->n; i++) {
        char h[9];
        const Registro *r = &lote->itens[i];
        seg_para_texto(r->timestamp, h);
        TELA_DIZER(saida, "%4d | %s | %4d | %5d | %5d | %s | %-10s",
                i, r->id, r->zona, r->secao, r->opcao, h, status_texto(r->status));
    }
    tela_borda(saida);
    TELA_DIZER(saida, "Total: %d registro(s)", lote->n);
}

/* Copia profunda de origem; retorna dono independente ou NULL. O(n)/O(n). */
Lote *lote_copiar(const Lote *origem)
{
    Lote *copia;
    int i;
    if (origem == NULL) return NULL;
    copia = lote_criar(origem->n);
    if (copia == NULL) return NULL;
    for (i = 0; i < origem->n; i++) copia->itens[i] = origem->itens[i];
    copia->n = origem->n;
    return copia;
}
