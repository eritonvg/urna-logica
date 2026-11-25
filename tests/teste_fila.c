/* teste_fila.c - P4/RQ06, Fase 2. Secao 15 do EP.
   Cormen 10.1 ENQUEUE/DEQUEUE: FIFO, volta circular e crescimento. */
#include "fila.h"
#include "apoio.h"

/* Testa FIFO e limites; retorna 0/1. O(n), n=1000. */
int main(void)
{
    Fila *f = fila_criar(3);
    int v = -99, i, certo = 1;
    verificar(f != NULL, "cria fila");
    if (f == NULL) return concluir("fila");
    verificar(fila_vazia(f) && fila_tamanho(f) == 0 &&
              fila_tamanho_max(f) == 0, "vazia e metricas iniciais");
    verificar(!fila_dequeue(f, &v) && v == -99 && !fila_frente(f, &v),
              "dequeue/frente em vazia");
    verificar(!fila_consultar(f, 0, &v) && v == -99 &&
              !fila_consultar(NULL, 0, &v), "consulta indexada em vazia/NULL");
    verificar(fila_enqueue(f, 42) && fila_frente(f, &v) && v == 42 &&
              fila_tamanho(f) == 1, "um item e frente nao destrutiva");
    verificar(fila_consultar(f, 0, &v) && v == 42 &&
              !fila_consultar(f, 1, &v) && !fila_consultar(f, 0, NULL),
              "consulta indexada valida limites sem remover");
    verificar(!fila_dequeue(f, NULL) && fila_tamanho(f) == 1, "saida NULL nao remove");
    verificar(fila_dequeue(f, &v) && v == 42 && fila_vazia(f), "remove unitario");
    for (i = 1; i <= 3; i++) if (!fila_enqueue(f, i)) certo = 0;
    for (i = 1; i <= 2; i++) if (!fila_dequeue(f, &v) || v != i) certo = 0;
    /* Inicio=2; inserir 4/5 cruza o fim; inserir 6 cresce estando enrolada. */
    for (i = 4; i <= 6; i++) if (!fila_enqueue(f, i)) certo = 0;
    verificar(fila_consultar(f, 0, &v) && v == 3 &&
              fila_consultar(f, 3, &v) && v == 6, "consulta logica apos volta e crescimento");
    for (i = 3; i <= 6; i++) if (!fila_dequeue(f, &v) || v != i) certo = 0;
    verificar(certo && fila_vazia(f), "volta circular e crescimento preservam FIFO");
    for (i = 0; i < 1000; i++) if (!fila_enqueue(f, i)) certo = 0;
    verificar(fila_tamanho(f) == 1000, "cresce ate 1000 itens");
    for (i = 0; i < 1000; i++) if (!fila_dequeue(f, &v) || v != i) certo = 0;
    verificar(certo && fila_vazia(f), "multiplos dequeue em FIFO");
    verificar(fila_tamanho_max(f) == 1000 && !fila_dequeue(f, &v),
              "pico mantido e underflow");
    verificar(!fila_enqueue(NULL, 1) && !fila_frente(NULL, &v) &&
              fila_vazia(NULL), "NULL tratado");
    verificar(fila_criar((size_t)-1) == NULL, "capacidade impossivel");
    fila_destruir(f); fila_destruir(NULL);
    f = fila_criar(0);
    verificar(f != NULL && fila_enqueue(f, -7), "capacidade padrao e negativos");
    fila_destruir(f);
    return concluir("fila");
}
