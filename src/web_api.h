/* web_api.h - Ponte JSON entre a pagina offline e os modulos didaticos C.
   Cada retorno aponta para o mesmo buffer estatico, valido ate a proxima
   chamada. Copie o texto antes de chamar novamente. Nao e reentrante.
   Custos: serializacao O(N + V + E + A); operacoes usam os custos dos
   respectivos modulos (ordenacao, triagem, estado, AVL e busca). */
#ifndef WEB_API_H
#define WEB_API_H
/* Inicializa/reinicia tudo; libera a partida anterior. Retorna JSON. */
const char *web_init(void);
/* Consulta sem jogar; inicializa na primeira chamada. Retorna JSON. */
const char *web_state(void);
/* Curadoria ASCII imutavel (texto, nao JSON), sem inicializar a partida.
   Valida por toda a execucao, sem alocacao; O(1). */
const char *web_curadoria(void);
/* Corrida por comparacoes, aposta 1..3; bonus unico calculado no C. */
const char *web_race(int aposta);
/* Gera desafio AVL ou responde: 0 nenhuma; 1 EE; 2 DD; 3 ED; 4 DE. */
const char *web_rotation_start(void);
const char *web_rotation_answer(int resposta);
/* Ranking: slots ausentes recebem -1; posicao calculada no C, empate apos. */
void web_rank_slot(int indice, int valor);
int web_rank_position(void);
/* Gera N=0..9999 fichas e embaralha pela semente; retorna JSON. */
const char *web_f1_generate(unsigned int seed, int n);
/* Embaralha o lote atual com a mesma semente; retorna JSON. */
const char *web_f1_shuffle(void);
/* Ordena copias: algoritmo 1..3 ou 4=todos; criterio 1..4. Retorna JSON. */
const char *web_f1_sort(int algoritmo, int criterio);
/* Move pela frente/topo: 1..4 movimentos, 5 desfazer. Retorna JSON. */
const char *web_f2_move(int movimento);
/* Reinicia so a triagem, preservando selos. Retorna JSON. */
const char *web_f2_reset(void);
/* Aplica a regra unica de movimento ao indice do vizinho. Retorna JSON. */
const char *web_f3_move(int destino);
/* Reinicia mapa e trilha, preservando selos. Retorna JSON. */
const char *web_f3_reset(void);
/* Responde 1=iguais ou 2=diferentes; duas perguntas. Retorna JSON. */
const char *web_f4_answer(int resposta);
/* Insere chave de -99999999..99999999 na AVL propria. Retorna JSON. */
const char *web_f4_insert(int chave);
/* Busca chave na AVL propria, sem inserir. Retorna JSON. */
const char *web_f4_find(int chave);
/* Limpa perguntas e AVL, preservando selos. Retorna JSON. */
const char *web_f4_reset(void);
/* Termina laboratorio apos as duas respostas corretas. Retorna JSON. */
const char *web_f4_finish(void);
/* Audita a ultima trilha; compara BFS/DFS nos cenarios existentes.
   Selo 5 exige explicitamente os quatro anteriores. Retorna JSON. */
const char *web_f5_run(void);
/* Demonstra fase 1..5 ou 6=todas em contexto separado, sem selos. JSON. */
const char *web_solver_start(int fase);
/* Reaplica uma acao real da BFS da triagem ou avanca de fase. JSON. */
const char *web_solver_next(void);
/* Libera memoria para teste nativo/encerramento; retorna JSON minimo. */
const char *web_shutdown(void);
#endif
