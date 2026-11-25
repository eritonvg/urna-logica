/* teste_integracao.c - P11/RQ09-RQ13: jogador e solver, mesma regra.
   Cormen 10.1 pilha historica, 12/13 AVL visitados, 22.2 BFS.
   A trilha abaixo e fixture de teste, nunca resposta embutida no jogo. */
#include <string.h>
#include "jogo.h"
#include "apoio.h"

/* Executa UI em streams padrao temporarios, captura cauda da saida por busca.
   Retorna 1 se finaliza sem erro e texto esperado aparece. O(entrada+saida). */
static int executar(const char *entrada, const char *esperado)
{
    FILE *in = tmpfile(), *out = tmpfile();
    char linha[1024];
    int achou = 0, retorno;
    if (in == NULL || out == NULL) {
        if (in != NULL) fclose(in);
        if (out != NULL) fclose(out);
        return 0;
    }
    remove("dados/teste_integracao_usuarios_temporario.txt");
    fputs("2\nIntegracao\ndemo2042\ndemo2042\n1\nIntegracao\ndemo2042\n",in);
    fputs(entrada,in); rewind(in);
    retorno = jogo_executar_arquivo(in,out,"dados/teste_integracao_usuarios_temporario.txt"); rewind(out);
    while (fgets(linha,sizeof linha,out) != NULL) if (strstr(linha,esperado) != NULL) achou = 1;
    fclose(in); fclose(out);
    remove("dados/teste_integracao_usuarios_temporario.txt");
    return retorno == 0 && achou;
}

/* Testa rastro REAL e limitado sem mudar ordem/caminho das buscas.
   Na raiz BFS grande insere B=#1, C=#2; proxima fila e #1 #2.
   DFS insere C depois B e retira B, deixando C: mesma proxima linha.
   DFS rec pilha ativa e #0 #1 antes da segunda expansao. */
static void rastros(Grafo *g)
{
    int a;
    for (a = 0; a < 3; a++) {
        FILE *f = tmpfile();
        ResultadoBusca *r, *normal = busca_executar(g,(MetodoBusca)a);
        char s[2048];
        size_t n;
        int ok = f != NULL && normal != NULL;
        r = busca_executar_passos(g,(MetodoBusca)a,2,f);
        if (ok && r != NULL) {
            rewind(f); n = fread(s,1,sizeof s-1,f); s[n] = '\0';
            ok = strstr(s,"Passo 1 expandir #0") != NULL &&
                 strstr(s,"Passo 2 expandir #1") != NULL && strstr(s,"Passo 3") == NULL &&
                 strstr(s,a == 0 ? "Fila frente->fim: #1 #2" :
                          a == 1 ? "Pilha topo->base: #1 #2" : "Chamadas raiz->atual: #0 #1") != NULL &&
                 r->n == normal->n && r->n_caminho == normal->n_caminho &&
                 memcmp(r->caminho,normal->caminho,(size_t)r->n_caminho*sizeof(int)) == 0 &&
                 memcmp(r->ordem,normal->ordem,(size_t)r->metricas.expandidos*sizeof(int)) == 0;
        } else ok = 0;
        verificar(ok,"rastro limitado mostra fronteira real sem alterar a busca");
        if (f != NULL) fclose(f);
        busca_destruir(r); busca_destruir(normal);
    }
}

/* Cobre jogadas normais, recusas atomicas, portas, pistas, desfazer,
   equivalencia com BFS, reinicio, energia e EOF em todos os niveis.
   Tempo O(custo das buscas); nao executa benchmark de novo na UI. */
int main(void)
{
    PartidaMapa *p = partida_criar(8);
    ResultadoBusca *r;
    char motivo[180];
    const int caminho[] = {0,2,4,2,3,5};
    int i, ok = 1, rep = 0, passo;
    Estado antes;
    verificar(p != NULL,"cria partida manual do jogo");
    if (p == NULL) return concluir("integracao");
    verificar(!partida_desfazer(p),"desfazer vazio recusa");
    antes = p->estado;
    verificar(!partida_mover(p,5,NULL,motivo,sizeof motivo) &&
              chave_estado(antes) == chave_estado(p->estado) && p->n_caminho == 1 &&
              pilha_tamanho(p->historico) == 0,"nao vizinho recusa sem mudar partida");
    verificar(partida_mover(p,1,NULL,motivo,sizeof motivo),"A-B e valida");
    antes = p->estado;
    verificar(!partida_mover(p,3,NULL,motivo,sizeof motivo) &&
              strstr(motivo,"SEQUENCIA") != NULL && chave_estado(antes) == chave_estado(p->estado),
              "A-B-D bloqueado pela mesma porta do solver");
    verificar(partida_desfazer(p) && p->estado.posicao == 0 && p->estado.energia == 8,
              "pilha restaura energia e local");
    verificar(partida_mover(p,1,&rep,motivo,sizeof motivo) && rep,"AVL avisa estado completo revisitado apos desfazer");
    verificar(partida_reiniciar(p) && p->n_caminho == 1 && p->visitados->n == 1 &&
              pilha_vazia(p->historico) && p->estado.pistas == 0,"reinicio zera caminho pistas historico e AVL");
    for (i = 1; i < 6; i++) {
        if (!partida_mover(p,caminho[i],NULL,motivo,sizeof motivo)) ok = 0;
        if (i == 2) {
            verificar((p->estado.pistas & SEQUENCIA) != 0,"E coleta SEQUENCIA");
            verificar(!partida_mover(p,5,NULL,motivo,sizeof motivo) &&
                      strstr(motivo,"AUTENTICACAO") != NULL,"A-C-E-F bloqueado pela porta");
            verificar(partida_desfazer(p) && p->estado.pistas == 0 && p->estado.posicao == 2 &&
                      p->estado.energia == 7,"desfazer coleta restaura pistas e energia");
            if (!partida_mover(p,4,NULL,motivo,sizeof motivo)) ok = 0;
        }
    }
    verificar(ok && eh_objetivo(p->grafo,p->estado) && p->estado.energia == 3,
              "manual A C E C D F conclui em cinco movimentos");
    verificar(validar_caminho(p->grafo,p->caminho,p->n_caminho,&passo,motivo,sizeof motivo),
              "validador do solver aceita caminho da partida");
    r = busca_executar(p->grafo,BUSCA_BFS);
    verificar(r != NULL && r->encontrou && r->n_caminho == p->n_caminho &&
              memcmp(r->caminho,p->caminho,(size_t)p->n_caminho*sizeof(int)) == 0,
              "BFS e partida usam mesmas regras e encontram mesma trilha");
    busca_destruir(r);
    rastros(p->grafo);
    verificar(busca_executar_passos(p->grafo,BUSCA_BFS,101,NULL) == NULL,"rastro recusa limite invalido");
    verificar(partida_reiniciar(p) && !eh_objetivo(p->grafo,p->estado),"reinicio apos conclusao reabre partida");
    partida_destruir(p); p = partida_criar(0);
    verificar(p != NULL && !partida_mover(p,1,NULL,motivo,sizeof motivo) &&
              strstr(motivo,"Energia") != NULL && p->n_caminho == 1,"energia insuficiente recusa sem alteracao");
    partida_destruir(p); partida_destruir(NULL);
    verificar(partida_criar(-1) == NULL && partida_criar(100) == NULL &&
              !partida_reiniciar(NULL) && !partida_desfazer(NULL),"argumentos invalidos seguros");
    verificar(jogo_executar(NULL,stdout) == 1,"UI recusa stream NULL");
    verificar(executar("","Fim da entrada"),"EOF no menu encerra limpo");
    verificar(executar("x\n9999999999999999999999999\n1\n5\n0\n","Fase bloqueada"),
              "menu invalido e fase bloqueada nao concedem acesso");
    verificar(executar("6\n4294967296\n2042\n0\n1\n1\n1\nM 4\n0\n","Selos: [1][ ][ ][ ][ ] 1/5"),
              "semente invalida e lote vazio tratados sem falha");
    verificar(executar("1\n1\nAJUDA\nR\n0\n0\n","Ordenar por zona"),"fase1 ajuda reinicio e retorno");
    for (i = 1; i <= 5; i++) {
        char entrada[100];
        snprintf(entrada,sizeof entrada,"6\n2042\n5\n1\n1\n%d\n",i);
        verificar(executar(entrada,"Fim da entrada"),"EOF dentro de cada fase encerra limpo em modo avaliador");
    }
    verificar(executar("2\n","Fim da entrada"),"EOF no solver encerra limpo");
    verificar(executar("4\n","Fim da entrada"),"EOF nos resultados encerra limpo");
    verificar(executar("6\n","Fim da entrada"),"EOF na configuracao encerra limpo");
    return concluir("integracao");
}
