/* tela.h - P11/P12, RQ01/RQ02: apresentacao ASCII, sem regras do jogo.
   Cormen nao se aplica. Funcoes inline evitam unidade/link adicionais.
   Largura externa 72, conteudo 68; textos longos quebram sem truncar. */
#ifndef TELA_H
#define TELA_H
#include <stdio.h>
#include <string.h>
/* Formata mensagens limitadas da interface antes de quebrar linhas.
   O buffer comporta os textos/caminhos limitados do projeto. O(bytes). */
#define TELA_DIZER(destino, ...) do { \
    char tela_buffer[4096]; \
    snprintf(tela_buffer,sizeof tela_buffer,__VA_ARGS__); \
    tela_linha((destino),tela_buffer); \
} while (0)

/* Desenha borda de 72 colunas; O(72), sem retorno. */
static inline void tela_borda(FILE *s)
{
    fputs("+======================================================================+\n",s);
}

/* Enquadra texto multilinha em 72 colunas, quebra em espacos quando possivel.
   Nao modifica texto; O(bytes), memoria constante. */
static inline void tela_linha(FILE *s, const char *texto)
{
    do {
        size_t n = 0, corte, i;
        while (texto[n] && texto[n] != '\n' && n < 68) n++;
        corte = n;
        if (n == 68 && texto[n] && texto[n] != '\n' && texto[n] != ' ') {
            while (corte > 0 && texto[corte] != ' ') corte--;
            if (corte == 0) corte = n;
        }
        fputs("| ",s); fwrite(texto,1,corte,s);
        for (i = corte; i < 68; i++) fputc(' ',s);
        fputs(" |\n",s);
        texto += corte;
        if (*texto == '\n') texto++;
        else while (*texto == ' ') texto++;
    } while (*texto);
}

/* Centraliza titulo curto, texto maior usa quebra normal; O(bytes). */
static inline void tela_titulo(FILE *s, const char *titulo)
{
    size_t n = strlen(titulo), i, esq;
    if (n > 68) { tela_linha(s,titulo); return; }
    esq = (68-n)/2;
    fputs("| ",s);
    for (i = 0; i < esq; i++) fputc(' ',s);
    fputs(titulo,s);
    for (i = esq+n; i < 68; i++) fputc(' ',s);
    fputs(" |\n",s);
}

/* Caixa com titulo e texto, O(bytes); FILE emprestado. */
static inline void tela_caixa(FILE *s, const char *titulo, const char *texto)
{
    tela_borda(s); tela_titulo(s,titulo); tela_borda(s);
    tela_linha(s,texto); tela_borda(s);
}

/* Desenha cofre e cinco cadeados segundo os bits de selos; s e emprestado.
   Sem retorno, O(5); [X] fechado e [/] aberto, nao muda o progresso. */
static inline void tela_cofre(FILE *s, unsigned int selos)
{
    char cadeados[100] = "", arcos[100] = "", item[16];
    int i;
    tela_borda(s); tela_titulo(s,"COFRE DE VERIFICACAO"); tela_borda(s);
    tela_linha(s,"      .---------------------------------------------.");
    TELA_DIZER(s,"      | %-43s |","VERIDIA | CADA SELO ABRE UM CADEADO");
    for (i = 0; i < 5; i++) {
        strcat(arcos,selos & (1U<<i) ? "  .-/  " : "  .-.  ");
        snprintf(item,sizeof item," [%c] %d ",selos & (1U<<i) ? '/' : 'X',i+1);
        strcat(cadeados,item);
    }
    TELA_DIZER(s,"      | %-43s |",arcos);
    TELA_DIZER(s,"      | %-43s |",cadeados);
    if ((selos & 31U) == 31U) {
        tela_linha(s,"      |                           |  PORTA ABERTA  /");
        tela_linha(s,"      |   * AUDITORIA CONCLUIDA *  |              /");
        tela_linha(s,"      |___________________________|_____________/");
    } else {
        TELA_DIZER(s,"      | %-43s |","                 .-------.");
        TELA_DIZER(s,"      | %-43s |","                 |  (+)  |");
        tela_linha(s,"      '---------------------------------------------'");
    }
    tela_linha(s,"[X] cadeado fechado   [/] cadeado aberto por um selo");
    tela_borda(s);
}
/* Nomes completos para escolhas numericas; retorno emprestado, O(1). */
static inline const char *tela_nome_sort(int numero)
{
    const char *nomes[] = {"Bubble Sort","Merge Sort","Quick Sort"};
    return numero >= 1 && numero <= 3 ? nomes[numero-1] : "Metodo desconhecido";
}

/* Traduz metodo 0..2 para nome didatico; retorno emprestado, O(1). */
static inline const char *tela_nome_busca(int numero)
{
    const char *nomes[] = {"Busca em Largura (BFS)",
        "Busca em Profundidade (DFS) com pilha",
        "Busca em Profundidade (DFS) com chamadas"};
    return numero >= 0 && numero <= 2 ? nomes[numero] : "Busca desconhecida";
}

/* Nomeia as duas pistas pelos bits do estado, sem mudar regras; O(1). */
static inline const char *tela_nome_pistas(unsigned int pistas)
{
    return pistas == 0 ? "nenhuma" : pistas == 1 ? "SEQUENCIA" :
        pistas == 2 ? "AUTENTICACAO" : "SEQUENCIA e AUTENTICACAO";
}

/* Explica contadores de rotacoes ja medidos; saida emprestada, O(1).
   As posicoes seguem EE/DD/ED/DE da implementacao, nao novos calculos. */
static inline void tela_rotacoes(FILE *saida, const unsigned long *rotacoes)
{
    TELA_DIZER(saida,"Rotacao simples a direita: %lu.",rotacoes[0]);
    TELA_DIZER(saida,"Rotacao simples a esquerda: %lu.",rotacoes[1]);
    TELA_DIZER(saida,"Rotacao dupla esquerda-direita: %lu.",rotacoes[2]);
    TELA_DIZER(saida,"Rotacao dupla direita-esquerda: %lu.",rotacoes[3]);
}
#endif
