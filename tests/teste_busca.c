/* teste_busca.c - P10/RQ10/RQ12/RQ13, Fases 3/4 e base da final.
   Cormen 22.2/20.2 BFS/PRINT-PATH, 22.3/20.3 DFS/DFS-VISIT.
   Grafo manual sem portas: A-B, A-C, B-D, C-D, energia3, pista no A.
   BFS feita a mao (estado inclui energia):
   expande A/2/3, B/2/2, C/2/2, A/2/1, D/2/1;
   gera 9 nos (raiz inclusa), poda 2, fila maxima3, caminho A-B-D. */
#include <string.h>
#include "busca.h"
#include "apoio.h"

/* Confere arvore real, indices, podas e expansoes unicas usando a AVL.
   Retorna 1/0, O(T*Delta + S log S), memoria local O(1). */
static int conferir(const Grafo *g, const ResultadoBusca *r)
{
    int i;
    long expandidos = 0, podados = 0;
    if (r == NULL || !avl_verificar(r->visitados) ||
        r->metricas.gerados != r->n ||
        r->metricas.gerados-r->metricas.podados != (long)r->visitados->n) return 0;
    for (i = 0; i < r->n; i++) {
        const NoBusca *no = &r->nos[i];
        const NoAvl *indice = avl_buscar(r->visitados, chave_estado(no->estado));
        if (indice == NULL) return 0;
        if (no->expandido) {
            if (indice->dado != i || no->podado_repetido) return 0;
            expandidos++;
        }
        if (no->podado_repetido) {
            if (indice->dado == i) return 0;
            podados++;
        }
        if (i == 0) {
            if (no->pai != -1 || no->profundidade != 0) return 0;
        } else {
            Estado esperado;
            if (no->pai < 0 || no->pai >= i ||
                no->profundidade != r->nos[no->pai].profundidade+1 ||
                no->destino != no->estado.posicao ||
                !aplicar_movimento(g, r->nos[no->pai].estado, no->destino,
                                  &esperado, NULL, 0) ||
                chave_estado(esperado) != chave_estado(no->estado)) return 0;
        }
    }
    for (i = 0; i < r->metricas.expandidos; i++)
        if (r->ordem[i] < 0 || r->ordem[i] >= r->n ||
            !r->nos[r->ordem[i]].expandido) return 0;
    return expandidos == r->metricas.expandidos && podados == r->metricas.podados;
}

/* Testa tres buscas, validacao e resultados reais; retorna 0/1.
   Custos das buscas descritos no modulo, testes sem estrutura pronta. */
int main(void)
{
    Grafo *g = grafo_criar(4);
    ResultadoBusca *r;
    int i, metodo, passo, ok = 1;
    const int ordem[] = {0,1,2,0,3}, energias[] = {3,2,2,1,1};
    const int abdf[] = {0,1,3,5}, acef[] = {0,2,4,5}, valido[] = {0,2,4,2,3,5};
    char motivo[160];
    FILE *f;
    verificar(g != NULL, "cria grafo manual");
    if (g == NULL) return concluir("busca");
    g->energia_inicial = 3;
    verificar(grafo_definir_vertice(g, 0, "A", "Inicio", AUTENTICACAO, 0) &&
              grafo_definir_vertice(g, 1, "B", "Esquerda", 0, 0) &&
              grafo_definir_vertice(g, 2, "C", "Direita", 0, 0) &&
              grafo_definir_vertice(g, 3, "D", "Destino", 0, 0) &&
              grafo_ligar(g, 0, 1) && grafo_ligar(g, 0, 2) &&
              grafo_ligar(g, 1, 3) && grafo_ligar(g, 2, 3), "monta grafo feito a mao");
    r = busca_executar(g, BUSCA_BFS);
    verificar(r != NULL, "BFS retorna resultado");
    if (r != NULL) {
        if (r->metricas.expandidos != 5) ok = 0;
        for (i = 0; ok && i < 5; i++) {
            Estado e = r->nos[r->ordem[i]].estado;
            if (e.posicao != ordem[i] || e.energia != energias[i] ||
                e.pistas != AUTENTICACAO) ok = 0;
        }
        verificar(ok && r->encontrou && r->metricas.comprimento == 2 &&
                  r->caminho[0] == 0 && r->caminho[1] == 1 && r->caminho[2] == 3,
                  "ordem BFS e menor caminho conferem com calculo manual");
        verificar(r->metricas.gerados == 9 && r->metricas.podados == 2 &&
                  r->metricas.fronteira_max == 3, "metricas BFS conferem com desenho manual");
        verificar(conferir(g, r), "arvore manual e expansoes unicas verificadas");
        f = tmpfile();
        verificar(f != NULL, "prepara impressao da arvore");
        if (f != NULL) {
            char texto[4096];
            size_t n;
            busca_imprimir_arvore(g, r, -1, f); rewind(f);
            n = fread(texto, 1, sizeof texto-1, f); texto[n] = '\0';
            verificar(strstr(texto, "[repetido ignorado]") != NULL &&
                      strstr(texto, "anterior 0") != NULL && strstr(texto, "nivel 1") != NULL, "arvore mostra pais reais e podas");
            fclose(f);
        }
        f = tmpfile();
        if (f != NULL) {
            char texto[512];
            size_t n;
            busca_imprimir_arvore(g, r, 0, f); rewind(f);
            n = fread(texto, 1, sizeof texto-1, f); texto[n] = '\0';
            verificar(strstr(texto, "Ficha 0:") != NULL && strstr(texto, "Ficha 1:") == NULL,
                      "limite zero imprime so raiz e total");
            fclose(f);
        } else verificar(0, "prepara impressao limitada");
        busca_destruir(r);
    }
    grafo_destruir(g);
    g = grafo_cenario(1);
    verificar(g != NULL, "constroi mapa grande");
    if (g == NULL) return concluir("busca");
    verificar(!validar_caminho(g, abdf, 4, &passo, motivo, sizeof motivo) &&
              passo == 2 && strstr(motivo, "SEQUENCIA") != NULL, "caminho A-B-D-F invalido no passo 2");
    verificar(!validar_caminho(g, acef, 4, &passo, motivo, sizeof motivo) &&
              passo == 3 && strstr(motivo, "AUTENTICACAO") != NULL, "caminho A-C-E-F invalido no passo 3");
    verificar(validar_caminho(g, valido, 6, &passo, motivo, sizeof motivo) && passo == -1,
              "caminho completo valido usa mesmas regras do jogador");
    for (metodo = BUSCA_BFS; metodo <= BUSCA_DFS_RECURSIVA; metodo++) {
        r = busca_repetir(g, (MetodoBusca)metodo, 100);
        verificar(r != NULL, "busca repetida R=100");
        if (r == NULL) continue;
        printf("\nMAPA GRANDE - %s\n", metodo == BUSCA_BFS ? "BFS" :
               (metodo == BUSCA_DFS ? "DFS iterativa" : "DFS recursiva"));
        busca_imprimir(g, r, stdout);
        verificar(r->encontrou && validar_caminho(g, r->caminho, r->n_caminho,
                  &passo, motivo, sizeof motivo), "solver encontra caminho valido");
        verificar(conferir(g, r), "nenhum estado expandido duas vezes; arvore coerente");
        verificar(r->metricas.repeticoes == 100 && r->metricas.tempo_ms >= 0 &&
                  r->metricas.energia_gasta == r->metricas.comprimento &&
                  r->metricas.fronteira_max > 0, "metricas, energia, fronteira e tempo medio");
        if (metodo == BUSCA_BFS)
            verificar(r->metricas.comprimento == 5 && r->n_caminho == 6 &&
                      memcmp(r->caminho, valido, sizeof valido) == 0,
                      "BFS encontra A C E C D F com cinco movimentos");
        busca_destruir(r);
    }
    g->energia_inicial = 2;
    for (metodo = BUSCA_BFS; metodo <= BUSCA_DFS_RECURSIVA; metodo++) {
        r = busca_executar(g, (MetodoBusca)metodo);
        verificar(r != NULL && !r->encontrou && r->metricas.comprimento == -1 &&
                  r->caminho == NULL && conferir(g, r), "energia baixa: sem solucao nao e erro de memoria");
        busca_destruir(r);
    }
    grafo_destruir(g);
    g = grafo_cenario(0);
    verificar(g != NULL, "constroi prototipo pequeno");
    if (g != NULL) {
        for (metodo = BUSCA_BFS; metodo <= BUSCA_DFS_RECURSIVA; metodo++) {
            r = busca_executar(g, (MetodoBusca)metodo);
            verificar(r != NULL && r->encontrou && conferir(g, r) &&
                      validar_caminho(g, r->caminho, r->n_caminho, &passo, motivo, sizeof motivo),
                      "prototipo A..F tem solucao nas tres buscas");
            busca_destruir(r);
        }
        grafo_destruir(g);
    }
    for (i = 0; i < 2; i++) {
        g = grafo_procedural(i == 0 ? 12 : 30, i == 0 ? 18 : 45, 2042);
        verificar(g != NULL, "cria procedural para comparar tamanhos");
        if (g == NULL) continue;
        for (metodo = BUSCA_BFS; metodo <= BUSCA_DFS_RECURSIVA; metodo++) {
            r = busca_executar(g, (MetodoBusca)metodo);
            verificar(r != NULL && r->encontrou && conferir(g, r) &&
                      validar_caminho(g, r->caminho, r->n_caminho, &passo, motivo, sizeof motivo),
                      "busca valida em procedural conectado com porta e pista");
            busca_destruir(r);
        }
        grafo_destruir(g);
    }
    g = grafo_criar(3);
    verificar(g != NULL, "cria destino isolado");
    if (g != NULL) {
        r = busca_executar(g, BUSCA_BFS);
        verificar(r != NULL && !r->encontrou && r->metricas.expandidos == 1,
                  "destino isolado inalcancavel");
        busca_destruir(r); grafo_destruir(g);
    }
    verificar(busca_executar(NULL, BUSCA_BFS) == NULL &&
              busca_repetir(NULL, BUSCA_BFS, 0) == NULL &&
              !validar_caminho(NULL, NULL, 0, &passo, motivo, sizeof motivo),
              "entradas invalidas recusadas");
    busca_destruir(NULL);
    return concluir("busca");
}
