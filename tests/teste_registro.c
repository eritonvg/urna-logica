/* teste_registro.c - P1/RQ03/Fase 1, secao 15 do enunciado.
   Cormen 5.3 RANDOMIZE-IN-PLACE: reproducao e preservacao.
   Fixtures em dados/ sao inteiramente ficticias. */
#include <string.h>
#include "registro.h"
#include "apoio.h"

/* Compara campos de lotes sem usar padding da struct. Retorna 1/0, O(n). */
static int mesmos(const Lote *a, const Lote *b)
{
    int i;
    if (a == NULL || b == NULL || a->n != b->n) return 0;
    for (i = 0; i < a->n; i++) {
        const Registro *x = &a->itens[i], *y = &b->itens[i];
        if (strcmp(x->id, y->id) != 0 || x->zona != y->zona ||
            x->secao != y->secao || x->opcao != y->opcao ||
            x->timestamp != y->timestamp || x->status != y->status) return 0;
    }
    return 1;
}

/* Testa vetor, CSV e geracao; retorna codigo 0/1. O(n^2) nos lotes de teste. */
int main(void)
{
    Lote *a = lote_criar(0), *b, *c;
    Registro r = {"VR-0001", 1, 1, 1, 28800, PENDENTE}, ruim;
    Status status = PENDENTE;
    char hora[9];
    int i, completos = 1;
    FILE *f;
    verificar(a != NULL, "cria vetor vazio");
    if (a == NULL) return concluir("registro");
    verificar(a->n == 0 && lote_procurar(a, "VR-0001") == -1, "busca no vazio");
    lote_embaralhar(a, 2042);
    c = lote_copiar(a);
    verificar(c != NULL && c->n == 0, "copia vazio");
    lote_destruir(c);
    verificar(lote_adicionar(a, r) && a->n == 1, "adiciona um registro");
    lote_embaralhar(a, 1);
    verificar(strcmp(a->itens[0].id, r.id) == 0, "embaralha unitario");
    verificar(!lote_adicionar(a, r) && a->n == 1, "recusa id repetido");
    ruim = r; ruim.id[7] = 'X';
    verificar(!lote_adicionar(a, ruim), "recusa id sem terminador");
    ruim = r; ruim.timestamp = 61201;
    verificar(!registro_valido(&ruim), "recusa horario fora de 08:00..17:00");
    verificar(lote_gerar(a, -1, 2042) == -1 &&
              lote_gerar(a, 10000, 2042) == -1 && a->n == 1,
              "quantidade invalida nao altera lote");
    lote_destruir(a);
    a = lote_criar(1); b = lote_criar(1);
    verificar(a != NULL && b != NULL, "aloca lotes reprodutiveis");
    if (a == NULL || b == NULL) {
        lote_destruir(a); lote_destruir(b); return concluir("registro");
    }
    verificar(lote_gerar(a, 100, 2042) == 100 &&
              lote_gerar(b, 100, 2042) == 100 && mesmos(a, b),
              "seed reproduz todos os campos e cresce vetor");
    lote_embaralhar(a, 73); lote_embaralhar(b, 73);
    verificar(mesmos(a, b), "Fisher-Yates reproduzivel");
    for (i = 1; i <= 100; i++) {
        char id[8];
        snprintf(id, sizeof id, "VR-%04d", i);
        if (lote_procurar(a, id) < 0 || !registro_valido(&a->itens[i-1])) completos = 0;
    }
    verificar(completos, "embaralhar preserva 100 ids validos");
    c = lote_copiar(a);
    verificar(c != NULL && mesmos(a, c) && c->itens != a->itens, "copia profunda");
    if (c != NULL) {
        c->itens[0].opcao = a->itens[0].opcao == 1 ? 2 : 1;
        verificar(!mesmos(a, c), "alterar copia nao altera original");
    }
    lote_destruir(c); lote_destruir(a); lote_destruir(b);
    a = lote_criar(1);
    verificar(a != NULL, "aloca lote CSV");
    if (a == NULL) return concluir("registro");
    verificar(lote_carregar_csv(a, "dados/arquivo_ausente.csv") == -1, "arquivo ausente");
    verificar(lote_carregar_csv(a, "dados/registros.csv") == 3 && a->n == 3,
              "carga valida com limites de dominio");
    verificar(lote_carregar_csv(a, "dados/registros.csv") == 0 && a->n == 3,
              "CSV repetido nao duplica");
    lote_destruir(a);
    a = lote_criar(1);
    if (a == NULL) { verificar(0, "aloca CSV invalido"); return concluir("registro"); }
    verificar(lote_carregar_csv(a, "dados/registros_invalidos.csv") == 2 && a->n == 2,
              "rejeita linhas invalidas e continua nas validas");
    f = fopen("tests/temporario_registro.csv", "w");
    verificar(f != NULL, "prepara casos de CSV longo/CRLF/EOF");
    if (f != NULL) {
        fputs("id,zona,secao,opcao,horario,status\r\n", f);
        for (i = 0; i < 1000; i++) fputc('9', f);
        fputs("\nVR-0099,1,1,1,09:00:00,PENDENTE\r\n", f);
        fputs("VR-0100,1,1,1,10:00:00,DIVERGENTE", f);
        fclose(f);
        verificar(lote_carregar_csv(a, "tests/temporario_registro.csv") == 2,
                  "linha longa drenada; aceita CRLF e EOF sem newline");
        verificar(remove("tests/temporario_registro.csv") == 0, "remove CSV temporario");
    }
    f = tmpfile();
    verificar(f != NULL, "prepara saida de tabela");
    if (f != NULL) {
        lote_mostrar(a, f);
        verificar(ftell(f) > 0, "mostra tabela");
        fclose(f);
    }
    f = fopen("tests/temporario_registro.csv", "w");
    if (f != NULL) {
        fputs("cabecalho errado\n", f); fclose(f);
        verificar(lote_carregar_csv(a, "tests/temporario_registro.csv") == -1,
                  "recusa cabecalho invalido");
        remove("tests/temporario_registro.csv");
    } else verificar(0, "prepara cabecalho invalido");
    verificar(hora_para_seg(17,0,0) == 61200 && hora_para_seg(8,60,0) == -1,
              "conversao de hora valida e invalida");
    seg_para_texto(28800, hora);
    verificar(strcmp(hora, "08:00:00") == 0, "formata hora");
    verificar(texto_para_status("CONFERIDO", &status) && status == CONFERIDO &&
              !texto_para_status("X", &status) && status == CONFERIDO,
              "status valido e erro preserva saida");
    verificar(lote_criar(-1) == NULL && lote_criar(10000) == NULL &&
              lote_copiar(NULL) == NULL, "parametros invalidos");
    lote_destruir(a); lote_destruir(NULL);
    return concluir("registro");
}
