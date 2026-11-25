/* teste_estado.c - P8/RQ09/RQ11, Fases 3/4.
   Modelagem propria do EP; Cormen 22.1/20.1 contextualiza estados/grafo. */
#include <string.h>
#include "estado.h"
#include "apoio.h"

/* Segue prefixo com mesma regra publica; 1/0 e ultima saida. O(qtd*grau). */
static int seguir(const Grafo *g, const int *caminho, int n, Estado *e)
{
    int i;
    if (!estado_inicial(g, e)) return 0;
    for (i = 1; i < n; i++)
        if (!aplicar_movimento(g, *e, caminho[i], e, NULL, 0)) return 0;
    return 1;
}

/* Confere portas, energia, sucessores e chaves; retorna 0/1. O(10000). */
int main(void)
{
    Grafo *g = grafo_cenario(1);
    Estado e, antes, saida, sucessores[100];
    char motivo[160], pequeno[1];
    int ab[] = {0,1}, ace[] = {0,2,4}, solucao[] = {0,2,4,2,3,5};
    int i, valido = 1;
    verificar(g != NULL, "cria mapa grande");
    if (g == NULL) return concluir("estado");
    verificar(seguir(g, ab, 2, &e) && !movimento_valido(g, e, 3, motivo, sizeof motivo) &&
              strstr(motivo, "SEQUENCIA") != NULL, "A-B-D recusado em D com motivo");
    verificar(seguir(g, ace, 3, &e) && !movimento_valido(g, e, 5, motivo, sizeof motivo) &&
              strstr(motivo, "AUTENTICACAO") != NULL, "A-C-E-F recusado em F");
    verificar(seguir(g, solucao, 6, &e) && eh_objetivo(g, e) && e.energia == 3 &&
              e.pistas == 3U, "A-C-E-C-D-F aceito com cinco movimentos");
    estado_inicial(g, &e); e.energia = 0; antes = e; saida = e;
    verificar(!aplicar_movimento(g, e, 1, &saida, motivo, sizeof motivo) &&
              saida.posicao == antes.posicao && saida.energia == antes.energia &&
              strstr(motivo, "Energia") != NULL, "energia insuficiente preserva saida");
    e.energia = 8;
    verificar(!movimento_valido(g, e, 4, motivo, sizeof motivo) &&
              strstr(motivo, "vizinho") != NULL, "destino nao vizinho");
    verificar(!movimento_valido(g, e, 100, pequeno, sizeof pequeno) && pequeno[0] == '\0',
              "destino invalido e buffer curto seguros");
    verificar(gerar_sucessores(g, e, sucessores, 100) == 2 &&
              sucessores[0].posicao == 1 && sucessores[1].posicao == 2,
              "sucessores em ordem alfabetica");
    verificar(gerar_sucessores(g, e, sucessores, 1) == -1, "capacidade insuficiente recusada");
    e.posicao = 2; e.energia = 5; e.pistas = 0; antes = e; antes.pistas = SEQUENCIA;
    verificar(chave_estado(e) == 502 && chave_estado(antes) == 10502 &&
              chave_estado(e) != chave_estado(antes), "mesmo C com/sem pista tem chaves diferentes");
    /* Decodificacao independente prova ausencia de colisao em todo dominio. */
    for (i = 0; i < 40000; i++) {
        long chave;
        e.pistas = (unsigned int)(i / 10000);
        e.energia = (i / 100) % 100; e.posicao = i % 100;
        chave = chave_estado(e);
        if (chave != i) valido = 0;
    }
    verificar(valido, "formula bijetiva para 40000 configuracoes");
    e.posicao = 100;
    verificar(chave_estado(e) == -1 && !estado_valido(g, e), "faixas invalidas recusadas");
    e.posicao = 0; e.energia = 100;
    verificar(chave_estado(e) == -1, "energia 100 nao cabe na chave");
    grafo_destruir(g);
    g = grafo_criar(1);
    verificar(g != NULL, "cria mapa unitario");
    if (g != NULL) {
        verificar(estado_inicial(g, &e) && gerar_sucessores(g, e, NULL, 0) == 0 &&
                  !eh_objetivo(g, e), "isolado nao e objetivo sem autenticacao");
        grafo_destruir(g);
    }
    return concluir("estado");
}
