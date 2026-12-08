/* relatorio.c - P12/RQ13/RQ14/Fase 5.
   Cormen 2.2/3: medidas nao substituem analise; 2.3 MERGE-SORT
   aplicado a Resultado, 22.2/22.3 BFS/DFS sobre estados completos.
   Comparacoes/movimentos excluem copia e auditoria; clock inclui apenas
   ordenacao (incluindo auxiliar interno). Tempos de buscas incluem alocacao. */
#include <stdlib.h>
#include <string.h>
#include "relatorio.h"
#include "ordenacao.h"
#include "tela.h"

typedef struct {
    char cenario[24], algoritmo[24], caminho[800];
    MetricasBusca m;
} Resultado;

const char *relatorio_curadoria(void)
{
    return
        "Segundo o relato do aluno Eriton Goncalves, ele pediu ajuda ao Devin, "
        "da Cognition AI, para criar o jogo em C. O projeto foi dividido em modulos e requisitos.\n\n"
        "Na etapa 1, a IA passava um modulo e o aluno o codificava. Da etapa 2 em diante, "
        "ele pediu que a IA codificasse tudo em C: Bubble, Merge e Quick Sort, fila, pilha, "
        "lista, grafo, BFS, DFS e AVL, escritos a mao, sem bibliotecas prontas como qsort e bsearch.\n\n"
        "O aluno atuou como QA/tester: testou o jogo e pediu correcoes e melhorias. "
        "Escolheu esse papel para maximizar o aprendizado, pois ja testa aplicacoes no trabalho. "
        "Compromete-se a estudar os codigos e declara que esta validando manualmente o C "
        "com explicacoes e o guia do codigo. A validacao esta em andamento.\n\n"
        "Depois vieram a web, com o mesmo C compilado para WebAssembly e publicado no GitHub Pages, "
        "pontuacao e animacoes; e o jogo manual de tabuleiro, com cartas, PDFs e video. "
        "Os gabaritos do tabuleiro sao calculados pelo proprio C.\n\n"
        "Transparencia: a IA escreveu a maior parte do codigo e dos testes. "
        "Os testes automatizados foram produzidos e executados pela IA. "
        "As imagens e a narracao sintetica foram geradas por IA. Os dados sao ficticios. "
        "A avaliacao pela rubrica feita pela IA e indicativa, nao uma nota oficial.\n\n"
        "Leia mais: docs/relatorio_uso_ia.pdf e docs/guia_codigo_c.pdf. "
        "Esta sintese apresenta o relato do aluno, nao uma certificacao independente.";
}

/* Executa os tres sorts em copias por N e R; 1/0, O(R*N^2).
   Os contadores devem se repetir exatamente para a entrada fixa. */
int relatorio_ordenacao(FILE *saida, unsigned long semente, int repeticoes)
{
    const int tamanhos[] = {100,1000,5000};
    const char *nomes[] = {"Bubble Sort","Merge Sort","Quick Sort"};
    int t, a, r;
    if (saida == NULL || repeticoes < 1 || repeticoes > 20) return 0;
    tela_borda(saida);
    TELA_DIZER(saida, "ORDENACAO\nSemente do embaralhamento: %lu; repeticoes: %d.\nTempo medio em milissegundos; -1 significa tempo indisponivel.",
            semente, repeticoes);
    tela_borda(saida);
    tela_linha(saida,"Fichas | Metodo | Comparacoes | Trocas/movimentos | Tempo medio");
    tela_borda(saida);
    for (t = 0; t < 3; t++) {
        Lote *origem = lote_criar(tamanhos[t]);
        if (origem == NULL) return 0;
        if (lote_gerar(origem, tamanhos[t], semente) != tamanhos[t]) {
            lote_destruir(origem); return 0;
        }
        lote_embaralhar(origem, semente);
        for (a = 1; a <= 3; a++) {
            Metricas primeira = {0,0,0.0};
            double tempo = 0.0;
            int disponivel = 1;
            for (r = 0; r < repeticoes; r++) {
                Metricas m;
                Lote *copia = lote_copiar(origem);
                int ok = copia != NULL;
                if (ok) ok = ordenar_registros(copia->itens, copia->n, a, 4, &m) &&
                    esta_ordenado(copia->itens, copia->n, 4) == -1 &&
                    conferir_integridade(origem->itens, origem->n, copia->itens, copia->n);
                lote_destruir(copia);
                if (!ok) { lote_destruir(origem); return 0; }
                if (r == 0) primeira = m;
                if (m.comparacoes != primeira.comparacoes || m.movimentos != primeira.movimentos) {
                    lote_destruir(origem); return 0;
                }
                if (m.tempo_ms < 0) disponivel = 0; else tempo += m.tempo_ms;
            }
            TELA_DIZER(saida, "%6d | %-11s | %11ld | %16ld | %.6f", tamanhos[t], nomes[a-1],
                    primeira.comparacoes, primeira.movimentos, disponivel ? tempo/repeticoes : -1.0);
        }
        lote_destruir(origem);
    }
    tela_borda(saida);
    return !ferror(saida);
}

/* Compara Resultado por criterio em contexto, desempata pelo nome.
   Tempo indisponivel (-1) fica no fim. Retorna sinal, O(1). */
static int comparar_resultado(const void *a, const void *b, void *contexto)
{
    const Resultado *x = a, *y = b;
    int criterio = *(const int *)contexto, c;
    if (criterio == 1) {
        int xi = x->m.tempo_ms < 0, yi = y->m.tempo_ms < 0;
        if (xi != yi) return xi-yi;
        if (x->m.tempo_ms != y->m.tempo_ms)
            return (x->m.tempo_ms > y->m.tempo_ms) - (x->m.tempo_ms < y->m.tempo_ms);
    }
    if (x->m.expandidos != y->m.expandidos)
        return (x->m.expandidos > y->m.expandidos) - (x->m.expandidos < y->m.expandidos);
    c = strcmp(x->cenario, y->cenario);
    return c != 0 ? c : strcmp(x->algoritmo, y->algoritmo);
}

/* Executa 12 experimentos e ordena structs com MERGE-SORT proprio.
   Retorna 1/0, custo agregado das buscas, auxiliar O(12). */
int relatorio_comparativo(FILE *saida, unsigned long semente, int repeticoes, int criterio)
{
    Resultado resultados[12];
    const char *cenarios[] = {"Pequeno","Grande","Procedural20","Procedural40"};
    const char *algoritmos[] = {"BFS","DFS iterativa","DFS recursiva"};
    int c, a, qtd = 0;
    Metricas ordenacao;
    if (saida == NULL || repeticoes < 1 || repeticoes > 20 ||
        (criterio != 1 && criterio != 2)) return 0;
    for (c = 0; c < 4; c++) {
        Grafo *g = c < 2 ? grafo_cenario(c) :
            grafo_procedural(c == 2 ? 20 : 40, c == 2 ? 30 : 60, semente);
        if (g == NULL) return 0;
        for (a = 0; a < 3; a++) {
            ResultadoBusca *r = busca_repetir(g, (MetodoBusca)a, repeticoes);
            Resultado *item = &resultados[qtd++];
            int i;
            size_t usado = 0;
            if (r == NULL) { grafo_destruir(g); return 0; }
            strcpy(item->cenario, cenarios[c]); strcpy(item->algoritmo, algoritmos[a]);
            item->m = r->metricas; item->caminho[0] = '\0';
            for (i = 0; i < r->n_caminho; i++) {
                int escritos = snprintf(item->caminho+usado, sizeof item->caminho-usado,
                    "%s%s", i == 0 ? "" : "-", g->vertices[r->caminho[i]].letra);
                if (escritos < 0 || (size_t)escritos >= sizeof item->caminho-usado) {
                    busca_destruir(r); grafo_destruir(g); return 0;
                }
                usado += (size_t)escritos;
            }
            if (!r->encontrou) strcpy(item->caminho, "sem solucao");
            busca_destruir(r);
        }
        grafo_destruir(g);
    }
    if (!merge_sort(resultados, qtd, sizeof resultados[0], comparar_resultado, &criterio, &ordenacao))
        return 0;
    TELA_DIZER(saida,"BUSCAS\nSemente do embaralhamento: %lu; repeticoes: %d.\nTabela ORDENADA por %s.",semente,
        repeticoes,criterio == 1 ? "tempo" : "fichas examinadas");
    tela_linha(saida,"Merge Sort colocou os resultados em ordem.\nFichas examinadas: situacoes que a busca conferiu com cuidado.\nCriadas: inclui repetidas. Ignoradas: ja estavam na Arvore AVL.\nMaior grupo esperando: a fila, pilha ou chamadas no momento mais cheio.\nRotacoes sao giros para a arvore nao ficar torta.\nTempo em milissegundos; -1 significa sem medida ou sem caminho.");
    for (c = 0; c < qtd; c++) {
        const Resultado *x = &resultados[c];
        const MetricasBusca *m = &x->m;
        char titulo[80];
        snprintf(titulo,sizeof titulo,"%02d) %s / %s",c+1,x->cenario,tela_nome_busca(strcmp(x->algoritmo,"BFS") == 0 ? 0 : strcmp(x->algoritmo,"DFS iterativa") == 0 ? 1 : 2));
        tela_borda(saida); tela_titulo(saida,titulo); tela_borda(saida);
        TELA_DIZER(saida,"Fichas examinadas: %ld; criadas: %ld; repetidas ignoradas: %ld.",
            m->expandidos,m->gerados,m->podados);
        TELA_DIZER(saida,"Maior grupo esperando: %lu fichas. Altura da Arvore AVL: %d niveis.",
            (unsigned long)m->fronteira_max,m->altura_avl);
        tela_rotacoes(saida,m->rotacoes);
        TELA_DIZER(saida,"Movimentos: %d; energia usada: %d.",m->comprimento,m->energia_gasta);
        TELA_DIZER(saida,"Tempo medio em milissegundos: %.6f.",m->tempo_ms);
        tela_borda(saida);
        TELA_DIZER(saida,"Caminho: %s",x->caminho);
        tela_borda(saida);
    }
    return !ferror(saida);
}

/* Aplica mesmas regras do jogo ao caminho final e confere quatro selos.
   Retorna 1 consistente/0 nao; O(n*grau), sem alterar dados. */
int relatorio_consistencia(FILE *saida, const Grafo *g, const int *caminho,
                           int n, int selos_anteriores)
{
    char motivo[180];
    int passo, valido = validar_caminho(g, caminho, n, &passo, motivo, sizeof motivo);
    if (saida != NULL) {
        TELA_DIZER(saida, "CONSISTENCIA FINAL\nQuatro selos anteriores: %s\n",
                selos_anteriores ? "sim" : "nao");
        TELA_DIZER(saida, "Trilha: %s\n", motivo);
        TELA_DIZER(saida, "Resultado: %s\n", valido && selos_anteriores ?
                "CONSISTENTE - Cofre de Verificacao aberto!" : "INCONSISTENTE - revise os requisitos.");
    }
    return valido && selos_anteriores;
}

/* Salva em pasta previamente criada (C99 nao possui mkdir).
   Semente, repeticoes e criterio controlam benchmarks; g/caminho/n e
   selos_anteriores alimentam consistencia; caminho_arquivo/cap recebem nome.
   Retorna 1/0; trata falha de escrita/fechamento e de calculo.
   Custo dos benchmarks (Bubble O(R*N^2)) mais buscas e escrita do texto. */
int relatorio_salvar(unsigned long semente, int repeticoes, int criterio,
                     const Grafo *g, const int *caminho, int n, int selos_anteriores,
                     char *caminho_arquivo, size_t cap)
{
    char nome[100];
    FILE *f;
    int ok;
    if (repeticoes < 1 || repeticoes > 20 || (criterio != 1 && criterio != 2)) return 0;
    snprintf(nome, sizeof nome, "resultados/relatorio_%lu.txt", semente);
    if (caminho_arquivo != NULL && cap > 0) snprintf(caminho_arquivo, cap, "%s", nome);
    f = fopen(nome, "w");
    if (f == NULL) return 0;
    ok = relatorio_ordenacao(f, semente, repeticoes) &&
         relatorio_comparativo(f, semente, repeticoes, criterio);
    relatorio_consistencia(f, g, caminho, n, selos_anteriores);
    relatorio_iag(f, "dados/iag_log.csv");
    if (ferror(f)) ok = 0;
    if (fclose(f) != 0) ok = 0;
    return ok;
}

/* Le modelo de IAG limitado por linha, imprime seis colunas separadas.
   Linhas longas sao drenadas; 1 sucesso, 0 ausente/erro. O(bytes). */
int relatorio_iag(FILE *saida, const char *arquivo)
{
    FILE *f;
    char linha[1024];
    int numero = 0;
    if (saida == NULL || arquivo == NULL) return 0;
    f = fopen(arquivo, "r");
    if (f == NULL) { TELA_DIZER(saida, "Aviso: registro de inteligencia artificial ausente.\n"); return 0; }
    TELA_DIZER(saida, "MODELO DE INTELIGENCIA ARTIFICIAL\nDatas de exemplo: o aluno precisa revisar e preencher.\n");
    while (fgets(linha, sizeof linha, f) != NULL) {
        size_t i, n = strlen(linha);
        int campos = 1;
        numero++;
        if (strchr(linha, '\n') == NULL && !feof(f)) {
            char resto[1024];
            while (fgets(resto, sizeof resto, f) != NULL && strchr(resto, '\n') == NULL) { }
            TELA_DIZER(saida, "Linha %d ignorada: longa demais.\n", numero); continue;
        }
        while (n > 0 && (linha[n-1] == '\r' || linha[n-1] == '\n')) linha[--n] = '\0';
        for (i = 0; i < n; i++) if (linha[i] == ';') campos++;
        if (campos != 6) { TELA_DIZER(saida, "Linha %d ignorada: esperados 6 campos.\n", numero); continue; }
        {
            const char *rotulos[] = {"Ferramenta","Data","Objetivo","Aproveitado","Alterado","Validacao"};
            char *campo = linha;
            int c;
            tela_borda(saida);
            for (c = 0; c < 6; c++) {
                char *separador = strchr(campo,';');
                if (separador != NULL) *separador = '\0';
                TELA_DIZER(saida,"%-12s: %s",rotulos[c],campo);
                if (separador != NULL) campo = separador+1;
            }
            tela_borda(saida);
        }
    }
    { int ok = !ferror(f) && !ferror(saida); fclose(f); return ok; }
}
