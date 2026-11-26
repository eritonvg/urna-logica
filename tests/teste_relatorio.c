/* teste_relatorio.c - P12/RQ13/RQ14: entradas, benchmarks e arquivos.
   Cormen 2.2/3: resultados reais e invariantes; biblioteca padrao apenas. */
#include <string.h>
#include <stdlib.h>
#include "relatorio.h"
#include "apoio.h"

/* Le conteudo capturado em buffer, retorna quantidade; O(bytes). */
static size_t capturar(FILE *f, char *s, size_t cap)
{
    size_t n;
    rewind(f); n = fread(s,1,cap-1,f); s[n] = '\0'; return n;
}

/* Confere ordem numerica de 12 linhas da tabela capturada.
   Retorna 1/0; usa campos pequenos gerados pelo proprio relatorio. O(bytes). */
static int ordenado(char *s, int criterio)
{
    char *linha = s;
    double anterior = -1.0;
    int n = 0;
    while (*linha) {
        char *fim = strchr(linha,'\n'), copia[1024], *campo;
        size_t tam = fim == NULL ? strlen(linha) : (size_t)(fim-linha);
        if (tam < sizeof copia) {
            memcpy(copia,linha,tam); copia[tam] = '\0';
            if (strstr(copia,"| Tempo medio (ms)") != NULL &&
                strstr(copia,"Rotacoes") != NULL && criterio == 1) {
                /* A proxima linha tem contadores e tempo na quarta coluna. */
                campo = fim == NULL ? NULL : fim+1;
                if (campo == NULL) return 0;
                for (int i = 0; i < 4; i++) {
                    campo = strchr(campo,'|');
                    if (campo == NULL) return 0;
                    campo++;
                }
                { double valor = strtod(campo,NULL);
                  if (valor < anterior) return 0;
                  anterior = valor; n++; }
            }
            if (strstr(copia," Expandidos | Gerados") != NULL && criterio == 2) {
                double valor;
                campo = fim == NULL ? NULL : strchr(fim+1,'|');
                if (campo == NULL) return 0;
                valor = strtod(campo+1,NULL);
                if (valor < anterior) return 0;
                anterior = valor; n++;
            }
        }
        if (fim == NULL) break;
        linha = fim+1;
    }
    return n == 12;
}

/* Cobre normal, vazio, erro de argumentos/arquivo e duas ordenacoes.
   Benchmark R=1 evita repetir experimento caro sem necessidade.
   Sem parametros; retorna 0/1, custo dos benchmarks e buscas testados. */
int main(void)
{
    FILE *f = tmpfile(), *dados;
    Grafo *g = grafo_cenario(1);
    const int trilha[] = {0,2,4,2,3,5};
    char s[16000], nome[100];
    int criterio;
    verificar(f != NULL && g != NULL,"recursos de teste");
    if (f == NULL || g == NULL) {
        if (f != NULL) fclose(f);
        grafo_destruir(g); return concluir("relatorio");
    }
    verificar(!relatorio_ordenacao(NULL,2042,1) && !relatorio_ordenacao(f,2042,0) &&
              !relatorio_ordenacao(f,2042,21),"benchmark recusa saida/R invalidos");
    verificar(relatorio_ordenacao(f,2042,1),"benchmark 100/1000/5000 audita os nove sorts");
    capturar(f,s,sizeof s);
    verificar(strstr(s,"100 | Bubble |") != NULL && strstr(s,"1000 | Merge  |") != NULL &&
              strstr(s,"5000 | Quick  |") != NULL,"tabela contem tamanhos e algoritmos");
    fclose(f);
    for (criterio = 1; criterio <= 2; criterio++) {
        f = tmpfile();
        if (f == NULL) { verificar(0,"tmpfile comparativo"); continue; }
        verificar(relatorio_comparativo(f,2042,1,criterio),"quatro cenarios e tres metodos");
        capturar(f,s,sizeof s);
        verificar(ordenado(s,criterio),"MERGE-SORT ordena 12 resultados pelo criterio solicitado");
        verificar(strstr(s,"A-C-E-C-D-F") != NULL && strstr(s,"V00") != NULL,
                  "caminhos fixos e procedurais registrados");
        fclose(f);
    }
    f = tmpfile();
    if (f == NULL) { grafo_destruir(g); verificar(0,"tmpfile consistencia"); return concluir("relatorio"); }
    verificar(!relatorio_comparativo(f,2042,1,0) && !relatorio_comparativo(f,2042,21,1),
              "criterio/R invalidos recusados");
    verificar(relatorio_consistencia(f,g,trilha,6,1),"consistencia aceita trilha e quatro selos");
    verificar(!relatorio_consistencia(f,g,NULL,0,1),"trilha vazia nao e consistente");
    verificar(!relatorio_consistencia(f,g,trilha,6,0),"faltam selos nao e consistente");
    verificar(relatorio_iag(f,"dados/iag_log.csv"),"le modelo honesto de IAG");
    verificar(!relatorio_iag(f,"dados/arquivo_inexistente_iag.csv"),"aviso de IAG ausente");
    dados = fopen("dados/teste_iag_temporario.csv","w");
    verificar(dados != NULL,"cria fixture IAG invalido");
    if (dados != NULL) {
        int i;
        fputs("campo_unico\n",dados);
        for (i = 0; i < 1200; i++) fputc('a',dados);
        fputs("\nferramenta;data;objetivo;aproveitado;alterado;validacao\n",dados);
        fclose(dados);
        verificar(relatorio_iag(f,"dados/teste_iag_temporario.csv"),"IAG ignora longa/invalida e continua");
        remove("dados/teste_iag_temporario.csv");
    }
    capturar(f,s,sizeof s);
    verificar(strstr(s,"ausente") != NULL && strstr(s,"6 campos") != NULL &&
              strstr(s,"longa demais") != NULL,"avisos claros de arquivos/linhas invalidas");
    fclose(f);
    verificar(relatorio_salvar(0,0,1,g,NULL,0,0,nome,sizeof nome) == 0,
              "salvar sinaliza erro de calculo (R invalido)");
    remove("resultados/relatorio_0.txt");
    grafo_destruir(g);
    return concluir("relatorio");
}
