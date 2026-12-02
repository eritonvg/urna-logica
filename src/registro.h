/* registro.h - P1/RQ03, Fase 1: registros ficticios e vetor dinamico.
   Cormen 5.3 RANDOMIZE-IN-PLACE; busca linear e vetor implementados aqui.
   Console preserva IDs de quatro digitos; web aceita ate sete digitos. */
#ifndef REGISTRO_H
#define REGISTRO_H
#include <stdio.h>
#if defined(URNA_WEB) || defined(__EMSCRIPTEN__)
#define TAM_ID 11
#define MAX_REGISTROS 1000000
#else
#define TAM_ID 8
#define MAX_REGISTROS 9999
#endif

typedef enum { PENDENTE, CONFERIDO, DIVERGENTE } Status;
typedef struct {
    char id[TAM_ID];
    int zona, secao, opcao, timestamp;
    Status status;
} Registro;
typedef struct {
    Registro *itens;
    int n, capacidade;
} Lote;

/* h/m/s validos viram segundos; invalido retorna -1. O(1). */
int hora_para_seg(int h, int m, int s);
/* Escreve HH:MM:SS ou ??:??:?? em destino[9]; O(1). */
void seg_para_texto(int seg, char destino[9]);
/* Retorna nome estatico do status, ou DESCONHECIDO. O(1). */
const char *status_texto(Status s);
/* Converte texto exato para *s; retorna 1/0, sem alterar na falha. O(1). */
int texto_para_status(const char *texto, Status *s);
/* Valida todos os campos de r, inclusive terminador do id; retorna 1/0. O(1). */
int registro_valido(const Registro *r);
/* Cria lote vazio; capacidade 0 vira 1; fora de 0..MAX_REGISTROS retorna NULL.
   Alocacao: O(capacidade) espaco, O(1) operacoes locais. */
Lote *lote_criar(int capacidade);
/* Libera lote e itens; aceita NULL. O(1). */
void lote_destruir(Lote *lote);
/* Busca id linearmente; retorna indice ou -1 (inclusive argumentos NULL). O(n). */
int lote_procurar(const Lote *lote, const char *id);
/* Acrescenta r valido e unico; cresce ate MAX_REGISTROS. 1 sucesso, 0 falha.
   O(n) pela busca/realloc; espaco adicional O(n) no crescimento. */
int lote_adicionar(Lote *lote, Registro r);
/* Acrescenta quantidade de IDs livres em ordem numerica com gerador proprio.
   Retorna adicionados, ou -1 se parametros/capacidade invalidos.
   Lote vazio: O(quantidade); existente: O(MAX_REGISTROS*n + quantidade).
   Falha de alocacao nao modifica o lote. */
int lote_gerar(Lote *lote, int quantidade, unsigned long semente);
/* Fisher-Yates in-place, seed local; aceita lote NULL/vazio. O(n), espaco O(1). */
void lote_embaralhar(Lote *lote, unsigned long semente);
/* Le CSV estrito com cabecalho; imprime rejeicoes. Retorna aceitos,
   -1 erro de abertura/cabecalho/parametro, -2 memoria/leitura (prefixo mantido).
   O(linhas*n); nao aceita aspas nem campos com virgula interna. */
int lote_carregar_csv(Lote *lote, const char *arquivo);
/* Mostra tabela em saida; NULL nao imprime. O(n). */
void lote_mostrar(const Lote *lote, FILE *saida);
/* Copia profunda; retorna novo lote ou NULL em erro. O(n) tempo/espaco. */
Lote *lote_copiar(const Lote *origem);
#endif
