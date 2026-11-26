/* jogo.c - P11/RQ01-RQ14: interface textual das cinco fases.
   Cormen 10.1 pilha/fila, 10.2 lista, 22.2/22.3 BFS/DFS (3a),
   12/13 AVL; detalhes dos algoritmos nos modulos proprios.
   Menus usam fgets, limites explicitos e EOF propagado ao menu principal.
   Selos existem apenas nesta execucao: reiniciar fase nao apaga conquistas. */
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "jogo.h"
#include "ordenacao.h"
#include "triagem.h"
#include "relatorio.h"
#include "tela.h"

typedef struct {
    FILE *entrada, *saida;
    unsigned long semente;
    unsigned int selos;
    int quantidade, avaliador, fim, criterio;
    int trilha[100], n_trilha;
    char pendente[512];
    int tem_pendente;
} Jogo;

/* Libera partida e estruturas possuidas, aceita NULL; O(S+V+E). */
void partida_destruir(PartidaMapa *p)
{
    if (p == NULL) return;
    grafo_destruir(p->grafo); pilha_destruir(p->historico);
    avl_destruir(p->visitados); free(p);
}

/* Reinicia transacionalmente, preserva a energia inicial; 1/0, O(S). */
int partida_reiniciar(PartidaMapa *p)
{
    Pilha *h;
    Avl *v;
    Estado inicial;
    if (p == NULL || !estado_inicial(p->grafo, &inicial)) return 0;
    h = pilha_criar(8); v = avl_criar(NULL);
    if (h == NULL || v == NULL || !avl_inserir(v, chave_estado(inicial), 0, NULL)) {
        pilha_destruir(h); avl_destruir(v); return 0;
    }
    pilha_destruir(p->historico); avl_destruir(p->visitados);
    p->historico = h; p->visitados = v; p->estado = inicial;
    p->caminho[0] = inicial.posicao; p->n_caminho = 1;
    return 1;
}

/* Constroi mapa grande e estruturas da partida; dono/NULL, O(V+E). */
PartidaMapa *partida_criar(int energia)
{
    PartidaMapa *p;
    if (energia < 0 || energia > 99) return NULL;
    p = malloc(sizeof *p);
    if (p == NULL) return NULL;
    p->grafo = grafo_cenario(1); p->historico = NULL; p->visitados = NULL;
    if (p->grafo == NULL) { free(p); return NULL; }
    p->grafo->energia_inicial = energia;
    if (!partida_reiniciar(p)) { partida_destruir(p); return NULL; }
    return p;
}

/* Valida com a MESMA regra do solver e so entao registra historico/AVL.
   1 sucesso/0 erro, O(log S+grau); pop desfaz push se AVL nao alocar. */
int partida_mover(PartidaMapa *p, int destino, int *repetido, char *buf, size_t cap)
{
    Estado proximo;
    int anterior, rep;
    if (repetido != NULL) *repetido = 0;
    if (p == NULL || !aplicar_movimento(p->grafo, p->estado, destino, &proximo, buf, cap))
        return 0;
    rep = avl_buscar(p->visitados, chave_estado(proximo)) != NULL;
    if (p->n_caminho >= 100 || !pilha_push(p->historico, (int)chave_estado(p->estado))) {
        if (buf != NULL && cap > 0) snprintf(buf, cap, "Sem memoria para historico.");
        return 0;
    }
    if (!avl_inserir(p->visitados, chave_estado(proximo), p->n_caminho, NULL)) {
        pilha_pop(p->historico, &anterior);
        if (buf != NULL && cap > 0) snprintf(buf, cap, "Sem memoria para visitados.");
        return 0;
    }
    p->estado = proximo; p->caminho[p->n_caminho++] = destino;
    if (repetido != NULL) *repetido = rep;
    if (buf != NULL && cap > 0) snprintf(buf, cap, "%s",
        rep ? "Movimento valido. Aviso: estado completo ja visitado." : "Movimento valido.");
    return 1;
}

/* Decodifica chave guardada na pilha, restaura energia/pistas/local.
   Visitados e memoria historica da partida, nao bloqueio. Retorna 1/0, O(1). */
int partida_desfazer(PartidaMapa *p)
{
    int chave;
    if (p == NULL || !pilha_pop(p->historico, &chave)) return 0;
    p->estado.posicao = chave % 100; chave /= 100;
    p->estado.energia = chave % 100; p->estado.pistas = (unsigned int)(chave/100);
    p->n_caminho--;
    return 1;
}

/* Le linha inteira limitada e normaliza espacos externos. Linha excessiva
   e drenada por fgets e recusada; EOF marca fim global. 1/0, O(bytes). */
static int ler(Jogo *j, char *s, size_t cap)
{
    size_t n, inicio;
    if (j->tem_pendente) {
        snprintf(s,cap,"%s",j->pendente); j->tem_pendente = 0; return 1;
    }
    for (;;) {
        fflush(j->saida);
        if (fgets(s, (int)cap, j->entrada) == NULL) {
            j->fim = 1; return 0;
        }
        n = strlen(s);
        if (strchr(s, '\n') == NULL && !feof(j->entrada)) {
            char resto[512];
            while (fgets(resto, sizeof resto, j->entrada) != NULL && strchr(resto, '\n') == NULL) { }
            TELA_DIZER(j->saida, "Entrada longa demais; tente novamente.\n"); continue;
        }
        while (n > 0 && isspace((unsigned char)s[n-1])) s[--n] = '\0';
        inicio = 0;
        while (isspace((unsigned char)s[inicio])) inicio++;
        if (inicio > 0) memmove(s, s+inicio, n-inicio+1);
        return 1;
    }
}

/* Compara comando ignorando caixa (sem alterar caminhos CSV); 1/0, O(n). */
static int igual(const char *a, const char *b)
{
    while (*a && *b) {
        if (toupper((unsigned char)*a++) != toupper((unsigned char)*b++)) return 0;
    }
    return *a == *b;
}

/* Decimal com ate 9 caracteres evita overflow de long em TDM32.
   Retorna 1/0, grava somente na faixa aceita; O(n). */
static int inteiro(const char *s, int min, int max, int *valor)
{
    char *fim;
    long v;
    if (*s == '\0' || strlen(s) > 9) return 0;
    v = strtol(s, &fim, 10);
    if (*fim != '\0' || v < min || v > max) return 0;
    *valor = (int)v; return 1;
}

/* Semente decimal explicita de 32 bits, sem overflow em unsigned long32.
   Retorna 1/0, O(n), nao usa errno/limites dependentes da plataforma. */
static int semente_ler(const char *s, unsigned long *saida)
{
    unsigned long valor = 0;
    if (*s == '\0') return 0;
    while (*s) {
        unsigned int d;
        if (*s < '0' || *s > '9') return 0;
        d = (unsigned int)(*s++-'0');
        if (valor > (0xffffffffUL-d)/10UL) return 0;
        valor = valor*10UL+d;
    }
    *saida = valor; return 1;
}

/* Pergunta inteiro, repete invalida e propaga EOF. Retorna 1/0, O(entrada). */
static int perguntar(Jogo *j, const char *texto, int min, int max, int *v)
{
    char s[512];
    for (;;) {
        TELA_DIZER(j->saida, "%s\n> ", texto);
        if (!ler(j, s, sizeof s)) return 0;
        if (igual(s,"VOLTAR")) return 0;
        if (inteiro(s, min, max, v)) return 1;
        TELA_DIZER(j->saida, "Entrada invalida: use %d..%d.\n", min, max);
    }
}

/* Separa comando de argumento no proprio buffer, retorna argumento.
   Primeiro espaco termina comando; nao divide nomes de arquivo. O(n). */
static char *argumento(char *s)
{
    while (*s && !isspace((unsigned char)*s)) s++;
    if (*s) *s++ = '\0';
    while (isspace((unsigned char)*s)) s++;
    return s;
}

/* Mostra selos permanentemente no inicio de cada tela/interacao. O(5). */
static void topo(const Jogo *j, const char *titulo)
{
    int i, n = 0;
    char barra[100], marcas[16];
    for (i = 0; i < 5; i++) {
        marcas[i*3] = '[';
        marcas[i*3+1] = j->selos & (1U<<i) ? (char)('1'+i) : ' ';
        marcas[i*3+2] = ']';
        if (j->selos & (1U<<i)) n++;
    }
    marcas[15] = '\0';
    snprintf(barra,sizeof barra,"Selos: %s %d/5",marcas,n);
    fputc('\n',j->saida);
    tela_borda(j->saida); tela_titulo(j->saida,"URNA LOGICA");
    tela_linha(j->saida,barra);
    tela_borda(j->saida);
    tela_titulo(j->saida,titulo); tela_borda(j->saida);
    tela_linha(j->saida,"0 / VOLTAR -> voltar ao menu (no principal: sair)");
}

/* Pausa em transicoes importantes, EOF encerra. Uma proxima ordem digitada
   em vez de ENTER e preservada, nunca consumida silenciosamente. O(linha). */
static void pausar(Jogo *j)
{
    char s[512];
    tela_linha(j->saida,"Pressione ENTER para continuar");
    if (ler(j,s,sizeof s) && *s) {
        snprintf(j->pendente,sizeof j->pendente,"%s",s);
        j->tem_pendente = 1;
    }
}

/* Apresenta narrativa e urna ASCII em saida emprestada; espera ENTER em j.
   Nao concede selos; sem retorno, O(1) mais leitura limitada da pausa. */
static void apresentacao(Jogo *j)
{
    tela_borda(j->saida);
    tela_linha(j->saida,"U   U RRRR  N   N  AAA     L     OOO   GGG  III  CCC   AAA");
    tela_linha(j->saida,"U   U R   R NN  N A   A    L    O   O G      I  C     A   A");
    tela_linha(j->saida,"U   U RRRR  N N N AAAAA    L    O   O G  GG  I  C     AAAAA");
    tela_linha(j->saida,"U   U R  R  N  NN A   A    L    O   O G   G  I  C     A   A");
    tela_linha(j->saida," UUU  R   R N   N A   A    LLLL  OOO   GGG  III  CCC  A   A");
    tela_borda(j->saida);
    tela_linha(j->saida,"          .----------------------------------.");
    tela_linha(j->saida,"          |  URNA DE VERIDIA     [7] [8] [9]  |");
    tela_linha(j->saida,"          |  .---------------.  [4] [5] [6]  |");
    tela_linha(j->saida,"          |  | VOTO FICTICIO  |  [1] [2] [3]  |");
    tela_linha(j->saida,"          |  '---------------'      [0]      |");
    tela_linha(j->saida,"          |  [CORRIGE]  [BRANCO]  [CONFIRMA]  |");
    tela_linha(j->saida,"          '----------------------------------'");
    tela_caixa(j->saida,"O ENIGMA DA ELEICAO DE VERIDIA",
        "Uma eleicao inteiramente ficticia precisa de sua auditoria.\n"
        "Registros e evidencias chegaram fora de ordem.\n"
        "Organize, investigue e encontre pistas sem quebrar as regras.\n"
        "Conquiste cinco selos para abrir o Cofre de Verificacao.");
    tela_linha(j->saida,"Sem cadastro. Selos duram somente ate encerrar esta execucao.");
    pausar(j);
}

/* Destaca resultado sem mudar regra/estado; custo O(bytes). */
static void feedback(Jogo *j, int ok, const char *texto)
{
    char linha[512];
    snprintf(linha,sizeof linha,"%s %s",ok ? "[OK]" : "[RECUSADO]",texto);
    tela_caixa(j->saida,"RESULTADO DA ACAO",linha);
}

/* Apresenta contexto, objetivo, passos e comandos da fase; O(texto).
   As dicas explicam as operacoes, nao executam jogadas pelo usuario. */
static void abertura(Jogo *j, int fase)
{
    static const char *titulos[] = {
        "FASE 1 - O ARQUIVO EMBARALHADO","FASE 2 - A CENTRAL DE TRIAGEM",
        "FASE 3 - O MAPA DAS CONEXOES","FASE 4 - O COFRE DOS ESTADOS",
        "FASE 5 - A AUDITORIA FINAL"
    };
    static const char *historias[] = {
        "Os registros de Veridia perderam a ordem.\nVamos organizar uma copia, sem perder os originais.",
        "As evidencias chegaram fora da ordem de verificacao.\nEscolha de onde tirar e para onde mover cada uma.",
        "Uma trilha liga os arquivos da cidade.\nAlgumas portas so abrem depois de encontrar uma pista.",
        "O cofre precisa reconhecer uma situacao ja examinada.\nO lugar sozinho nao conta toda a historia.",
        "Chegou a hora de reunir suas descobertas.\nConfira a trilha antes de abrir o Cofre de Verificacao."
    };
    static const char *objetivos[] = {
        "Ordenar por zona, secao, horario e id para ganhar o selo 1.",
        "Montar a LISTA na ordem E2 -> E4 -> E1 -> E6.",
        "Chegar a F com AUTENTICACAO, sem gastar toda a energia antes.",
        "Acertar duas comparacoes de estados e conhecer a arvore AVL.",
        "Validar uma trilha e reunir os quatro selos anteriores."
    };
    static const char *passos[] = {
        "1) Veja os registros na tabela.\n2) Escolha um metodo e o criterio. Para comecar, digite M 4.\n3) Leia a auditoria: se estiver tudo certo, voce ganha um selo.",
        "1) Veja qual evidencia falta na LISTA e a frente da FILA.\n2) Digite so o numero do movimento. Nao precisa digitar E1.\n3) O item e escolhido sozinho: frente da FILA ou topo da PILHA.",
        "1) Procure seu local marcado com *. Veja os vizinhos abaixo.\n2) Digite uma letra, por exemplo C (ou 3 para C).\n3) Reuna pistas para abrir portas. Cada movimento custa 1.",
        "1) Compare local, pistas e energia dos dois estados.\n2) Digite D para diferentes ou I para iguais.\n3) Experimente inserir/buscar chaves. Digite FIM para concluir.",
        "1) Use ANTERIOR ou digite sua trilha, incluindo A e F.\n2) Confira a validacao e a comparacao com as buscas.\n3) O relatorio sera salvo e o quinto selo abrira o cofre."
    };
    static const char *comandos[] = {
        "1 / B criterio -> Bubble. Exemplo: B 4 ou 1 4.\n2 / M criterio -> Merge. Exemplo: M 4 ou 2 4.\n3 / Q criterio -> Quick. Exemplo: Q 4 ou 3 4.\n4 / COMPARAR criterio -> testar os tres. Ex.: COMPARAR 4.\nCSV caminho -> carregar arquivo. Ex.: CSV dados/registros.csv.\nCriterios: 1 zona; 2 +secao; 3 +horario; 4 +id.",
        "1 = FILA -> LISTA; 2 = FILA -> PILHA; 3 = PILHA -> LISTA.\n4 = FILA -> LIXEIRA; 5 = DESFAZER; 6 = AJUDA.\nPor texto: MOVER FILA LISTA, MOVER FILA PILHA,\nMOVER PILHA LISTA, MOVER FILA LIXEIRA ou DESFAZER.\nExemplo: digite 2 ou MOVER FILA PILHA, sem informar a evidencia.",
        "A..H / 1..8 -> ir ao local: 1=A, 2=B, 3=C, ate 8=H.\nDESFAZER -> recupera local, pistas e energia anteriores.\nUma porta [S] exige SEQUENCIA; [A] exige AUTENTICACAO.",
        "D / 1 -> diferentes; I / 2 -> iguais (nas perguntas).\nNo laboratorio: I chave / 1 chave -> inserir. Ex.: I 10.\nB chave / 2 chave -> buscar. Ex.: B 20.\nFIM / 3 -> concluir depois de acertar as perguntas.",
        "ANTERIOR / 1 -> usar a ultima trilha concluida da fase 3.\nLetras separadas -> validar a sua trilha completa.\nORDEM 1 -> ordenar comparativo por tempo.\nORDEM 2 -> ordenar por estados explorados."
    };
    topo(j,titulos[fase-1]);
    tela_linha(j->saida,historias[fase-1]);
    if (fase == 1) tela_caixa(j->saida,"CRITERIOS DE ORDENACAO",
        "1 | zona\n2 | zona -> secao\n3 | zona -> secao -> horario\n"
        "4 | zona -> secao -> horario -> id\n"
        "Somente o criterio 4 vale selo. Experimente: M 4.");
    if (fase == 1) tela_caixa(j->saida,"ANTES -> DEPOIS",
        "[zona 3][zona 1][zona 2] -> [zona 1][zona 2][zona 3]\n"
        "Depois compare secao, horario e id dentro de cada grupo.");
    if (fase == 2) {
        tela_caixa(j->saida,"ALVO - A CORRENTE QUE VOCE VAI MONTAR",
            "[E2] -> [E4] -> [E1] -> [E6]\n"
            "Preencha da esquerda para a direita. E3 e E5 ficam fora.");
        tela_caixa(j->saida,"REGRAS DA MESA - UMA ACAO POR VEZ",
            "FILA -> LISTA: so se for a proxima evidencia do alvo.\n"
            "FILA -> PILHA: precisa de vaga; cabem no maximo 3 itens.\n"
            "PILHA -> LISTA: so se o topo for a proxima evidencia do alvo.\n"
            "FILA -> LIXEIRA: somente evidencia que nao pertence ao alvo.\n"
            "DESFAZER: volta a ultima jogada; precisa haver uma jogada.\n"
            "6 = AJUDA; R reinicia; 0 volta. So frente da FILA/topo da PILHA.");
        tela_caixa(j->saida,"EXEMPLO RESOLVIDO - SO O COMECO",
            "Digite 2: FILA -> PILHA (E1); precisamos de E2 primeiro.\n"
            "Digite 1: FILA -> LISTA (E2); e a evidencia que falta.\n"
            "Digite 4: FILA -> LIXEIRA (E3); nao pertence ao alvo.\n"
            "Agora e com voce: leia a proxima evidencia e a dica da mesa.");
    }
    if (fase >= 4) tela_caixa(j->saida,"PAINEL DE INVESTIGACAO",
        "   [LOCAL] + [PISTAS] + [ENERGIA] -> [ESTADO]\n"
        "             [ESTADOS] -> [AVL] -> [AUDITORIA]");
    tela_caixa(j->saida,"SEU OBJETIVO",objetivos[fase-1]);
    tela_caixa(j->saida,"COMO JOGAR",passos[fase-1]);
    tela_caixa(j->saida,"COMANDOS E EXEMPLOS",comandos[fase-1]);
    tela_linha(j->saida,"R -> reiniciar; AJUDA -> uma dica; 0 / VOLTAR -> menu.");
}

/* Registra conquista em memoria; j recebe o bit da fase. Sem retorno,
   O(1), fora a entrada da pausa; reiniciar fase preserva estes selos. */
static void selo(Jogo *j, int fase)
{
    char msg[256];
    j->selos |= 1U << (fase-1);
    snprintf(msg,sizeof msg,"Selo %d conquistado!",fase);
    feedback(j,1,msg);
    topo(j,fase == 5 ? "Cofre de Verificacao aberto!" : "Proxima fase liberada.");
    tela_caixa(j->saida,"CELEBRACAO - MAIS UMA CONQUISTA",
        "             .-----------.\n"
        "             |  * SELO * |\n"
        "             '-----+-----'\n"
        "                 /   /\n"
        "                /___/\n"
        "Muito bem! Voce validou mais uma parte da investigacao.");
    tela_cofre(j->saida,j->selos);
    pausar(j);
}

/* Gera lote reproduzivel embaralhado; dono/NULL, O(N^2) pela unicidade. */
static Lote *gerar_lote(const Jogo *j)
{
    Lote *l = lote_criar(j->quantidade);
    if (l == NULL) return NULL;
    if (lote_gerar(l, j->quantidade, j->semente) != j->quantidade) {
        lote_destruir(l); return NULL;
    }
    lote_embaralhar(l, j->semente); return l;
}

/* Explica primeira inversao com os registros reais; O(1), sem retorno.
   A comparacao segue a mesma prioridade da chave completa da auditoria. */
static void explicar_recusa(Jogo *j, const Registro *a, const Registro *b, int criterio)
{
    const char *campos[] = {"", "zona", "zona e secao", "zona, secao e horario", "zona, secao, horario e id"};
    const char *campo = a->zona != b->zona ? "zona" :
        a->secao != b->secao ? "secao" : a->timestamp != b->timestamp ? "horario" : "id";
    TELA_DIZER(j->saida,"[RECUSADO] Ordem incompleta: %s (zona %d, secao %d) aparece antes de %s (zona %d, secao %d).",
        a->id,a->zona,a->secao,b->id,b->zona,b->secao);
    TELA_DIZER(j->saida,"Campo que causou a quebra: %s.",campo);
    if (strcmp(campo,"horario") == 0)
        TELA_DIZER(j->saida,"Horarios: %02d:%02d:%02d > %02d:%02d:%02d.",
            a->timestamp/3600,a->timestamp/60%60,a->timestamp%60,
            b->timestamp/3600,b->timestamp/60%60,b->timestamp%60);
    TELA_DIZER(j->saida,"[DICA] O criterio %d so compara %s.",criterio,campos[criterio]);
    tela_linha(j->saida,"[DICA] Para ganhar o selo use o criterio 4 (zona -> secao -> horario -> id). Ex.: M 4.");
}

/* Fase1: sorts em copias da mesma entrada e auditoria pela chave completa.
   R regenera sem apagar selos; 0/EOF retorna. Custo dos sorts O(N^2). */
static void fase1(Jogo *j)
{
    Lote *l = gerar_lote(j);
    char s[512];
    if (l == NULL) { TELA_DIZER(j->saida, "[RECUSADO] Falha ao gerar lote.\n"); return; }
    abertura(j,1);
    lote_mostrar(l, j->saida);
    while (!j->fim) {
        char *arg;
        int criterio, algoritmo, a, auditoria = 1;
        topo(j, "FASE 1 - Ordenar por zona -> secao -> horario -> id.");
        TELA_DIZER(j->saida, "B/M/Q criterio(1..4); COMPARAR criterio; CSV caminho; R; AJUDA; 0\n> ");
        if (!ler(j, s, sizeof s) || (igual(s,"0") || igual(s,"VOLTAR"))) break;
        if (igual(s,"AJUDA")) {
            TELA_DIZER(j->saida, "[DICA] Criterios: 1 zona; 2 +secao; 3 +horario; 4 +id. Ex.: M 4.\n"
                    "A auditoria confere a chave COMPLETA, nao apenas a escolhida.\n"); continue;
        }
        if (igual(s,"R")) {
            Lote *novo = gerar_lote(j);
            if (novo != NULL) { lote_destruir(l); l = novo; lote_mostrar(l,j->saida); }
            else TELA_DIZER(j->saida, "[RECUSADO] Falha ao reiniciar; lote anterior preservado.\n");
            continue;
        }
        arg = argumento(s);
        if (igual(s,"CSV")) {
            Lote *novo = lote_criar(1);
            int n = novo != NULL ? lote_carregar_csv(novo,arg) : -1;
            if (n >= 0) {
                lote_destruir(l); l = novo;
                lote_embaralhar(l, j->semente); lote_mostrar(l,j->saida);
            } else { lote_destruir(novo); TELA_DIZER(j->saida,"CSV nao carregado; lote preservado.\n"); }
            continue;
        }
        algoritmo = (igual(s,"B") || igual(s,"1")) ? 1 : (igual(s,"M") || igual(s,"2")) ? 2 :
            (igual(s,"Q") || igual(s,"3")) ? 3 : (igual(s,"COMPARAR") || igual(s,"4")) ? 4 : 0;
        if (!algoritmo || !inteiro(arg,1,4,&criterio)) {
            TELA_DIZER(j->saida,"[RECUSADO] Comando invalido. Use por exemplo M 4.\n"); continue;
        }
        for (a = algoritmo == 4 ? 1 : algoritmo; a <= (algoritmo == 4 ? 3 : algoritmo); a++) {
            Lote *c = lote_copiar(l);
            Metricas m;
            int pos;
            if (c == NULL || !ordenar_registros(c->itens,c->n,a,criterio,&m)) {
                lote_destruir(c); auditoria = 0; TELA_DIZER(j->saida,"[RECUSADO] Falha de ordenacao/memoria.\n"); break;
            }
            lote_mostrar(c,j->saida);
            TELA_DIZER(j->saida,"Algoritmo=%d Comparacoes=%ld Movimentos=%ld Tempo_ms=%.6f\n",
                    a,m.comparacoes,m.movimentos,m.tempo_ms);
            pos = esta_ordenado(c->itens,c->n,4);
            if (!conferir_integridade(l->itens,l->n,c->itens,c->n)) {
                auditoria = 0;
                feedback(j,0,"Integridade dos registros falhou; nenhum selo concedido.");
            } else if (pos != -1) {
                auditoria = 0; explicar_recusa(j,&c->itens[pos],&c->itens[pos+1],criterio);
            } else if (criterio != 4) {
                auditoria = 0;
                feedback(j,0,"Neste lote a ordem coincidiu, mas somente o criterio 4 vale selo.");
                tela_linha(j->saida,"[DICA] Use M 4 para conferir todos os campos e ganhar o selo.");
            }
            lote_destruir(c);
        }
        if (auditoria) { selo(j,1); break; }
    }
    lote_destruir(l);
}

/* Nome visivel da origem/destino para acao; retorno estatico, O(1).
   VER so permanece como alias antigo, nao aparece no menu. */
static const char *nome_movimento(AcaoTriagem acao)
{
    const char *nomes[] = {"CONSULTAR PAINEL","FILA -> LISTA","FILA -> PILHA",
        "PILHA -> LISTA","FILA -> LIXEIRA","DESFAZER"};
    return acao >= VER && acao <= DESFAZER ? nomes[acao] : "MOVIMENTO";
}

/* Converte comando mutavel s em acao/item, consultando t sem alterar estado.
   Numeros e MOVER preenchem item automaticamente; aliases aceitam ID opcional.
   Retorna 1 comando reconhecido/0 sintaxe invalida; O(tamanho de s). */
static int ler_movimento(char *s, const Triagem *t, AcaoTriagem *acao, int *item)
{
    const AcaoTriagem numeros[] = {ACEITAR,GUARDAR,RECUPERAR,DESCARTAR,DESFAZER};
    const char *aliases[] = {"VER","ACEITAR","GUARDAR","RECUPERAR","DESCARTAR","DESFAZER"};
    char *arg = argumento(s);
    int i, frente, topo;
    triagem_consultar(t,&frente,&topo,NULL);
    if (s[0] >= '1' && s[0] <= '5' && s[1] == '\0') {
        if (*arg) return 0;
        *acao = numeros[s[0]-'1'];
    } else if (igual(s,"MOVER")) {
        char *destino = argumento(arg), *resto = argumento(destino);
        if (*resto) return 0;
        if (igual(arg,"FILA") && igual(destino,"LISTA")) *acao = ACEITAR;
        else if (igual(arg,"FILA") && igual(destino,"PILHA")) *acao = GUARDAR;
        else if (igual(arg,"PILHA") && igual(destino,"LISTA")) *acao = RECUPERAR;
        else if (igual(arg,"FILA") && igual(destino,"LIXEIRA")) *acao = DESCARTAR;
        else return 0;
        arg = resto;
    } else {
        for (i = 0; i < 6 && !igual(s,aliases[i]); i++) { }
        if (i == 6) return 0;
        *acao = (AcaoTriagem)i;
    }
    *item = *acao == RECUPERAR ? topo : frente;
    if (*acao == VER || *acao == DESFAZER) { *item = 0; return *arg == '\0'; }
    if (*arg) {
        if (*arg == 'e' || *arg == 'E') arg++;
        return inteiro(arg,1,6,item);
    }
    return 1;
}

/* Mostra menu em j com itens atuais de t; nenhum efeito nas estruturas.
   Sem retorno, O(1); destinos vazios sao rotulados sem fabricar um E0. */
static void menu_movimentos(Jogo *j, const Triagem *t)
{
    int frente, topo;
    char f[32], p[32];
    triagem_consultar(t,&frente,&topo,NULL);
    if (frente) snprintf(f,sizeof f,"move E%d",frente); else strcpy(f,"fila vazia");
    if (topo) snprintf(p,sizeof p,"move E%d",topo); else strcpy(p,"pilha vazia");
    tela_borda(j->saida); tela_titulo(j->saida,"ESCOLHA UM MOVIMENTO - SO O NUMERO"); tela_borda(j->saida);
    TELA_DIZER(j->saida,"1) FILA  -> LISTA   (%s)",f);
    TELA_DIZER(j->saida,"2) FILA  -> PILHA   (%s)",f);
    TELA_DIZER(j->saida,"3) PILHA -> LISTA   (%s)",p);
    TELA_DIZER(j->saida,"4) FILA  -> LIXEIRA (%s)",f);
    tela_linha(j->saida,"5) DESFAZER ultima jogada");
    tela_linha(j->saida,"6) AJUDA / R reinicia / 0 volta");
    tela_linha(j->saida,"> ");
}

/* Traduz resultado ja produzido pelas regras, sem autorizar movimentos.
   j recebe mensagem; t e somente consultado. Sem retorno, O(texto+6). */
static void resultado_movimento(Jogo *j, const Triagem *t, AcaoTriagem acao,
                               int item, int ok, const char *motivo)
{
    char texto[256], dica[256];
    int frente, topo, proxima;
    triagem_consultar(t,&frente,&topo,&proxima);
    if (ok) {
        if (acao == DESFAZER) strcpy(texto,"Ultima jogada desfeita.");
        else if (acao == VER) strcpy(texto,"Painel consultado; nada foi movido.");
        else snprintf(texto,sizeof texto,"%s (E%d).",nome_movimento(acao),item);
    } else if (acao == RECUPERAR && !topo) strcpy(texto,"PILHA -> LISTA: pilha vazia; nenhum item para mover.");
    else if (acao >= ACEITAR && acao <= DESCARTAR && acao != RECUPERAR && !frente)
        strcpy(texto,"FILA vazia; nenhum item para mover. Leia a dica abaixo.");
    else if (strstr(motivo,"nao e a proxima evidencia") != NULL)
        snprintf(texto,sizeof texto,"E%d nao pode ir para a LISTA agora: a proxima que falta e E%d.",item,proxima);
    else if (strstr(motivo,"Item do alvo") != NULL)
        snprintf(texto,sizeof texto,"FILA -> LIXEIRA: E%d pertence ao alvo e nao pode ir para a LIXEIRA.",item);
    else if (strstr(motivo,"cheia") != NULL)
        strcpy(texto,"FILA -> PILHA: a PILHA esta cheia (limite 3). Leia a dica abaixo.");
    else if (strstr(motivo,"frente/topo") != NULL)
        snprintf(texto,sizeof texto,"%s: E%d nao esta na frente/topo. Use so o numero para escolher automaticamente.",nome_movimento(acao),item);
    else snprintf(texto,sizeof texto,"%s",motivo);
    feedback(j,ok,texto);
    if (!ok) {
        triagem_sugerir(t,NULL,NULL,dica,sizeof dica);
        TELA_DIZER(j->saida,"[DICA] %s",dica);
    }
}

/* Fase2: delega validacao/execucao a triagem, sem hard-code de jogadas.
   Alvo e dado. Custo por comando O(h*6), memoria O(h). */
static void fase2(Jogo *j)
{
    const int alvo[] = {2,4,1,6};
    Triagem *t = triagem_criar(alvo,4);
    char s[512], motivo[180];
    if (t == NULL) { TELA_DIZER(j->saida,"[RECUSADO] Falha ao criar triagem.\n"); return; }
    abertura(j,2);
    while (!j->fim) {
        int item = 0, ok;
        AcaoTriagem acao;
        topo(j,"FASE 2 - Mover entre FILA, PILHA, LISTA e LIXEIRA.");
        triagem_imprimir(t,j->saida);
        menu_movimentos(j,t);
        if (!ler(j,s,sizeof s) || (igual(s,"0") || igual(s,"VOLTAR"))) break;
        if (igual(s,"AJUDA") || igual(s,"6")) {
            triagem_sugerir(t,NULL,NULL,motivo,sizeof motivo);
            TELA_DIZER(j->saida,"[DICA] %s",motivo);
            tela_caixa(j->saida,"REGRA DE BOLSO - LEIA NESTA ORDEM",
                "1. PILHA -> LISTA (opcao 3) se o topo for a que falta.\n"
                "2. FILA -> LISTA (opcao 1) se a frente for a que falta.\n"
                "3. FILA -> LIXEIRA (opcao 4) se nao pertencer ao alvo.\n"
                "4. Senao FILA -> PILHA (opcao 2), se houver vaga.\n"
                "Sem movimento permitido? DESFAZER (5) ou R para reiniciar."); continue;
        }
        if (igual(s,"R")) {
            Triagem *novo = triagem_criar(alvo,4);
            if (novo != NULL) { triagem_destruir(t); t = novo; feedback(j,1,"Mesa reiniciada; movimentos voltaram ao inicio."); }
            else TELA_DIZER(j->saida,"[RECUSADO] Falha ao reiniciar.\n");
            continue;
        }
        if (!ler_movimento(s,t,&acao,&item)) {
            feedback(j,0,"Comando invalido. Digite so 1..6 ou MOVER FILA PILHA. R reinicia; 0 volta."); continue;
        }
        ok = triagem_fazer(t,acao,item,motivo,sizeof motivo);
        resultado_movimento(j,t,acao,item,ok,motivo);
        if (triagem_concluida(t)) { triagem_imprimir(t,j->saida); selo(j,2); break; }
        if (triagem_impasse(t)) TELA_DIZER(j->saida,"Impasse: use DESFAZER ou R.\n");
    }
    triagem_destruir(t);
}

/* Desenha dez arestas do mapa grande e portas/pistas de e em s.
   Nao altera estado; sem retorno, O(8), memoria constante. */
static void mapa(FILE *s, Estado e)
{
    char nos[8][16], barra[9];
    int i;
    for (i = 0; i < 8; i++) {
        const char *icone = "   ";
        if ((i == 3 && !(e.pistas & SEQUENCIA)) ||
            (i == 5 && !(e.pistas & AUTENTICACAO))) icone = "[X]";
        if (i == e.posicao) icone = "<@>";
        snprintf(nos[i],sizeof nos[i],"[%c]%s",'A'+i,icone);
    }
    tela_borda(s); tela_titulo(s,"MAPA - <@> VOCE ESTA AQUI"); tela_borda(s);
    TELA_DIZER(s,"%s------%s",nos[0],nos[1]);
    tela_linha(s," |           |");
    TELA_DIZER(s,"%s------%s------%s--+",nos[2],nos[3],nos[5]);
    tela_linha(s," |                       |      |");
    TELA_DIZER(s,"%s-------------------+      |",nos[4]);
    tela_linha(s," |                              |");
    TELA_DIZER(s,"%s------%s--------------+",nos[6],nos[7]);
    tela_linha(s,"LEGENDA: <@> voce aqui; [X] porta trancada; [?] pista.");
    tela_linha(s,"Linhas sao caminhos nos dois sentidos; + e apenas uma curva.");
    tela_linha(s,"Somente D e F tem portas. G e livre. # energia; . ja gasta.");
    TELA_DIZER(s,"D [?]: %s | F: %s",
        e.pistas & SEQUENCIA ? "porta aberta" : "[X] falta SEQUENCIA",
        e.pistas & AUTENTICACAO ? "porta aberta" : "[X] falta AUTENTICACAO");
    for (i = 0; i < 8; i++) barra[i] = i < e.energia ? '#' : '.';
    barra[8] = '\0';
    TELA_DIZER(s,"E [?] da SEQUENCIA. ENERGIA [%s] %d/8 (1 por movimento)",barra,e.energia);
    tela_borda(s);
}

/* Localiza rotulo de vertice sem distinguir caixa; indice/-1, O(V). */
static int localizar(const Grafo *g, const char *s)
{
    int i;
    for (i = 0; i < g->n; i++) if (igual(g->vertices[i].letra,s)) return i;
    return -1;
}

/* Imprime estado e vizinhos, destacando portas antes de outros impedimentos.
   Custo O(grau^2 + caminho), sem alterar partida. */
static void mostrar_partida(const PartidaMapa *p, FILE *s)
{
    const Vizinho *v;
    int i;
    char b[900], item[20];
    mapa(s,p->estado);
    snprintf(b,sizeof b,"Local %s: %s\nSEQUENCIA=%s | AUTENTICACAO=%s | Energia=%d",
        p->grafo->vertices[p->estado.posicao].letra,
        p->grafo->vertices[p->estado.posicao].nome,
        p->estado.pistas & SEQUENCIA ? "sim" : "nao",
        p->estado.pistas & AUTENTICACAO ? "sim" : "nao",p->estado.energia);
    tela_caixa(s,"SUA SITUACAO",b);
    tela_borda(s); tela_titulo(s,"PARA ONDE POSSO IR?"); tela_borda(s);
    for (v = p->grafo->vertices[p->estado.posicao].vizinhos; v != NULL; v = v->prox) {
        char motivo[180];
        int ok = movimento_valido(p->grafo,p->estado,v->vertice,motivo,sizeof motivo);
        snprintf(b,sizeof b,"%s / %d -> %s%s%s",p->grafo->vertices[v->vertice].letra,
            v->vertice+1,ok ? "LIVRE" : "[TRANCADA/IMPEDIDA: ",
            ok ? "" : motivo,ok ? "" : "]");
        tela_linha(s,b);
    }
    tela_borda(s);
    strcpy(b,"Caminho:");
    for (i = 0; i < p->n_caminho; i++) {
        snprintf(item,sizeof item," %s",p->grafo->vertices[p->caminho[i]].letra);
        strcat(b,item);
    }
    tela_caixa(s,"TRILHA ATE AGORA",b);
}

/* Fase3 usa exclusivamente API publica PartidaMapa, tambem usada pelo teste.
   Desfazer por pilha, visitados AVL informativos; O(S log S + movimentos*grau). */
static void fase3(Jogo *j)
{
    PartidaMapa *p = partida_criar(8);
    char s[512], motivo[180];
    if (p == NULL) { TELA_DIZER(j->saida,"[RECUSADO] Falha ao criar partida.\n"); return; }
    abertura(j,3);
    while (!j->fim) {
        int destino;
        topo(j,"FASE 3 - Chegar a F com AUTENTICACAO.");
        mostrar_partida(p,j->saida);
        if (p->estado.energia == 0) TELA_DIZER(j->saida,"Energia esgotada: use DESFAZER ou R.\n");
        TELA_DIZER(j->saida,"Letra do vizinho; DESFAZER; R; AJUDA; 0\n> ");
        if (!ler(j,s,sizeof s) || (igual(s,"0") || igual(s,"VOLTAR"))) break;
        if (igual(s,"AJUDA")) {
            TELA_DIZER(j->saida,"[DICA] Procure primeiro SEQUENCIA, depois AUTENTICACAO. Voltar a um local\n"
                    "com novas pistas muda o estado. Cada aresta custa uma energia.\n"); continue;
        }
        if (igual(s,"R")) {
            if (!partida_reiniciar(p)) TELA_DIZER(j->saida,"[RECUSADO] Falha ao reiniciar.\n");
            continue;
        }
        if (igual(s,"DESFAZER")) {
            TELA_DIZER(j->saida,"%s\n",partida_desfazer(p) ? "[OK] Movimento desfeito." : "[RECUSADO] Historico vazio."); continue;
        }
        destino = localizar(p->grafo,s);
        if (s[0] >= '1' && s[0] <= '8' && s[1] == '\0') destino = s[0]-'1';
        feedback(j,partida_mover(p,destino,NULL,motivo,sizeof motivo),motivo);
        if (eh_objetivo(p->grafo,p->estado)) {
            j->n_trilha = p->n_caminho;
            memcpy(j->trilha,p->caminho,(size_t)p->n_caminho*sizeof(int));
            mostrar_partida(p,j->saida); selo(j,3); break;
        }
    }
    partida_destruir(p);
}

/* Fase4 verifica equivalencia de estados e permite laboratorio AVL.
   R limpa perguntas/arvore mas nao selos. Custo O(log n) por chave. */
static void fase4(Jogo *j)
{
    Avl *a = avl_criar(j->saida);
    int etapa = 0;
    char s[512];
    Estado x = {2,0,5}, y = {2,SEQUENCIA,5};
    if (a == NULL) { TELA_DIZER(j->saida,"[RECUSADO] Falha ao criar AVL.\n"); return; }
    abertura(j,4);
    while (!j->fim) {
        topo(j,"FASE 4 - Entender equivalencia e a arvore de visitados.");
        if (etapa == 0)
            TELA_DIZER(j->saida,"C sem pista (energia 5): %ld; C com SEQUENCIA (energia 5): %ld.\n"
                    "Sao iguais (I) ou diferentes (D)? R; AJUDA; 0\n> ",chave_estado(x),chave_estado(y));
        else if (etapa == 1)
            TELA_DIZER(j->saida,"A-C-E-C e A-C-E-G-E-C: considere os dois estados finais C,\n"
                    "SEQUENCIA, energia 5, obtidos com energias iniciais 8 e 10.\n"
                    "Mesmos valores; devem ser iguais (I) ou diferentes (D)? R; AJUDA; 0\n> ");
        else {
            avl_imprimir(a,j->saida);
            TELA_DIZER(j->saida,"Rotacoes EE=%lu DD=%lu ED=%lu DE=%lu\n",
                    a->rotacoes[0],a->rotacoes[1],a->rotacoes[2],a->rotacoes[3]);
            TELA_DIZER(j->saida,"Laboratorio AVL altura=%d valida=%s.\n"
                    "I chave (inserir); B chave (buscar); FIM (receber selo); R; AJUDA; 0\n> ",
                    avl_altura(a),avl_verificar(a) ? "sim" : "nao");
        }
        if (!ler(j,s,sizeof s) || (igual(s,"0") || igual(s,"VOLTAR"))) break;
        if (igual(s,"AJUDA")) {
            TELA_DIZER(j->saida,"Chave = (pistas*100+energia)*100+posicao. Igualdade considera os 3 valores.\n"
                    "Uma duplicata nao deve ser expandida de novo. AVL: experimente I 10, I 20, I 30, B 20, B 99.\n"); continue;
        }
        if (igual(s,"R")) {
            Avl *nova = avl_criar(j->saida);
            if (nova != NULL) { avl_destruir(a); a = nova; etapa = 0; }
            continue;
        }
        if (etapa < 2) {
            if (igual(s,"1")) strcpy(s,"D");
            else if (igual(s,"2")) strcpy(s,"I");
            if ((etapa == 0 && igual(s,"D")) || (etapa == 1 && igual(s,"I"))) {
                TELA_DIZER(j->saida,"%s\n",etapa == 0 ?
                        "[OK] Correto: a pista muda as portas e a chave, mesmo no mesmo C." :
                        "[OK] Correto: mesmos valores = mesma chave; nao expandir novamente.");
                etapa++;
            } else TELA_DIZER(j->saida,"[RECUSADO] Resposta incorreta; compare posicao, pistas e energia.\n");
        } else {
            char *arg;
            int chave, rep;
            if (igual(s,"FIM") || igual(s,"3")) { selo(j,4); break; }
            arg = argumento(s);
            if (igual(s,"1")) strcpy(s,"I");
            else if (igual(s,"2")) strcpy(s,"B");
            if ((!igual(s,"I") && !igual(s,"B")) || !inteiro(arg,-99999999,99999999,&chave)) {
                TELA_DIZER(j->saida,"[RECUSADO] Comando invalido.\n"); continue;
            }
            if (igual(s,"I")) {
                if (!avl_inserir(a,chave,0,&rep)) TELA_DIZER(j->saida,"[RECUSADO] Falha de memoria.\n");
                else TELA_DIZER(j->saida,"%s\n",rep ? "Chave ja existia." : "Chave inserida.");
            } else TELA_DIZER(j->saida,"%s\n",avl_buscar(a,chave) ? "Encontrada." : "Inexistente.");
        }
    }
    avl_destruir(a);
}

/* Converte trilha textual de rotulos em indices, ate 100. 1/0, O(n*V).
   Nao interpreta tokens parcialmente (AX nao vira A). */
static int ler_trilha(char *s, const Grafo *g, int *v, int *n)
{
    *n = 0;
    while (*s) {
        char *proximo = argumento(s);
        int id = localizar(g,s);
        if (id < 0 || *n == 100) return 0;
        v[(*n)++] = id; s = proximo;
    }
    return *n > 0;
}

/* Executa e imprime as tres buscas com mesma regra; confirma caminhos.
   Retorna 1/0 por erro/inconsistencia, custo agregado das buscas. */
static int tres_buscas(Jogo *j, const Grafo *g)
{
    int a;
    const char *nomes[] = {"BFS","DFS iterativa","DFS recursiva"};
    for (a = 0; a < 3; a++) {
        ResultadoBusca *r = busca_repetir(g,(MetodoBusca)a,3);
        int passo, ok = r != NULL;
        char motivo[180];
        TELA_DIZER(j->saida,"%s\n",nomes[a]);
        if (ok) {
            busca_imprimir(g,r,j->saida);
            ok = r->encontrou && validar_caminho(g,r->caminho,r->n_caminho,&passo,motivo,sizeof motivo);
        }
        busca_destruir(r);
        if (!ok) return 0;
    }
    return 1;
}

/* Fase5: valida trilha manual/reaproveitada, verifica algoritmos, ordena
   comparativo e grava relatorio. Selo exige as quatro conquistas anteriores.
   R descarta apenas trilha local. Custo de benchmarks e buscas. */
static void fase5(Jogo *j)
{
    Grafo *g = grafo_cenario(1);
    char s[512], motivo[180], nome[100];
    int caminho[100], n = 0;
    if (g == NULL) { TELA_DIZER(j->saida,"[RECUSADO] Falha ao criar mapa.\n"); return; }
    abertura(j,5);
    while (!j->fim) {
        int i, passo, anteriores = (j->selos & 15U) == 15U;
        topo(j,"FASE 5 - Validar uma trilha autenticada e abrir o Cofre de Verificacao.");
        for (i = 0; i < 4; i++) TELA_DIZER(j->saida,"Fase %d: %s\n",i+1,j->selos & (1U<<i) ? "concluida" : "pendente");
        TELA_DIZER(j->saida,"Digite trilha (letras separadas), ANTERIOR (fase3), ORDEM 1/2 (tempo/estados), R, AJUDA, 0\n> ");
        if (!ler(j,s,sizeof s) || (igual(s,"0") || igual(s,"VOLTAR"))) break;
        if (igual(s,"AJUDA")) {
            TELA_DIZER(j->saida,"A trilha inclui origem e destino. Cada passo passa pela regra unica.\n"
                    "O selo 5 exige os quatro anteriores, inclusive no modo avaliador.\n"); continue;
        }
        if (igual(s,"R")) { n = 0; TELA_DIZER(j->saida,"Auditoria reiniciada; selos preservados.\n"); continue; }
        if (igual(s,"ANTERIOR") || igual(s,"1")) {
            n = j->n_trilha;
            memcpy(caminho,j->trilha,(size_t)n*sizeof(int));
        } else {
            char copia[512], *arg;
            strcpy(copia,s); arg = argumento(copia);
            if (igual(copia,"ORDEM")) {
                if (!inteiro(arg,1,2,&j->criterio)) TELA_DIZER(j->saida,"Criterio invalido.\n");
                else TELA_DIZER(j->saida,"Criterio atualizado.\n");
                continue;
            }
            if (!ler_trilha(s,g,caminho,&n)) { TELA_DIZER(j->saida,"Trilha invalida: rotulo desconhecido/vazio.\n"); continue; }
        }
        if (!validar_caminho(g,caminho,n,&passo,motivo,sizeof motivo)) {
            TELA_DIZER(j->saida,"%s\n",motivo); continue;
        }
        TELA_DIZER(j->saida,"%s\n",motivo);
        if (!tres_buscas(j,g) || !relatorio_comparativo(j->saida,j->semente,3,j->criterio)) {
            TELA_DIZER(j->saida,"Erro ao comparar buscas.\n"); continue;
        }
        if (!relatorio_consistencia(j->saida,g,caminho,n,anteriores)) continue;
        if (!relatorio_salvar(j->semente,3,j->criterio,g,caminho,n,anteriores,nome,sizeof nome)) {
            TELA_DIZER(j->saida,"[RECUSADO] Falha ao salvar relatorio; verifique pasta resultados/ e permissoes.\n"); continue;
        }
        TELA_DIZER(j->saida,"Relatorio salvo: %s\n",nome);
        j->n_trilha = n; memcpy(j->trilha,caminho,(size_t)n*sizeof(int));
        selo(j,5); break;
    }
    grafo_destruir(g);
}

/* Nome curto das pistas do estado, sem alocacao; O(1). */
static const char *pistas_solver(unsigned int pistas)
{
    return pistas == 0 ? "nenhuma" : pistas == 1 ? "SEQUENCIA" :
        pistas == 2 ? "AUTENTICACAO" : "SEQUENCIA + AUTENTICACAO";
}

/* Rele a ordem de expansao e os filhos reais da arvore ja produzida.
   Bloqueios consultam movimento_valido, nunca reimplementam portas/energia.
   Limita a 15 eventos; O(limite*T*Delta), sem alterar a busca ou sua AVL. */
static void narrar_solver(Jogo *j, const Grafo *g, const ResultadoBusca *r, int limite)
{
    int i, eventos = 0;
    if (limite > 15) limite = 15;
    tela_caixa(j->saida,"PASSO A PASSO - RELEITURA DA BUSCA",
        "Vamos reler a ordem de expansao e os filhos da arvore real.\n"
        "Cada evento explica um estado ou tentativa, nao um passo da trilha.\n"
        "Na DFS, os filhos sao reunidos aqui por pai para facilitar a leitura.");
    for (i = 0; i < r->metricas.expandidos && eventos < limite; i++) {
        int id = r->ordem[i];
        Estado e = r->nos[id].estado;
        const Vizinho *v;
        TELA_DIZER(j->saida,"Evento %d: estou em %s | pistas: %s | energia %d.",
            ++eventos,g->vertices[e.posicao].letra,pistas_solver(e.pistas),e.energia);
        if (eh_objetivo(g,e)) { tela_linha(j->saida,"[OK] Destino com AUTENTICACAO: caminho encontrado!"); continue; }
        for (v = g->vertices[e.posicao].vizinhos; v != NULL && eventos < limite; v = v->prox) {
            char motivo[180];
            int filho;
            if (!movimento_valido(g,e,v->vertice,motivo,sizeof motivo)) {
                TELA_DIZER(j->saida,"Evento %d: [DESCARTADO] %s: %s",++eventos,
                    g->vertices[v->vertice].letra,motivo);
                continue;
            }
            for (filho = 1; filho < r->n; filho++)
                if (r->nos[filho].pai == id && r->nos[filho].destino == v->vertice) break;
            if (filho == r->n) continue;
            TELA_DIZER(j->saida,"Evento %d: %s -> %s: %s",++eventos,
                g->vertices[e.posicao].letra,g->vertices[v->vertice].letra,
                r->nos[filho].podado_repetido ? "[DESCARTADO] estado ja visto (AVL)." : "vou explorar este estado.");
        }
    }
    TELA_DIZER(j->saida,"Fim da previa (%d eventos). A busca completa ja terminou: %ld estados expandidos, %ld gerados, %ld repetidos podados.",
        eventos,r->metricas.expandidos,r->metricas.gerados,r->metricas.podados);
}

/* Explica as pistas efetivamente coletadas na trilha; O(caminho). */
static void pistas_caminho(Jogo *j, const Grafo *g, const ResultadoBusca *r)
{
    unsigned int coletadas = 0;
    int i;
    if (!r->encontrou) { tela_linha(j->saida,"[DICA] Sem solucao neste mapa/energia. Nao existe trilha para explicar."); return; }
    for (i = 0; i < r->n_caminho; i++) {
        int v = r->caminho[i];
        unsigned int novas = g->vertices[v].pista_que_da & ~coletadas;
        if (novas) TELA_DIZER(j->saida,"Na trilha, passo %d: em %s pegou %s.",i,g->vertices[v].letra,pistas_solver(novas));
        coletadas |= novas;
    }
}

/* Menu solver: previa opcional da arvore real e comparacao dos metodos.
   EOF retorna; custo das tres buscas e da releitura limitada. */
static void solver_mapa(Jogo *j)
{
    int c, a, passos, profundidade;
    Grafo *g;
    ResultadoBusca *resultados[3] = {NULL,NULL,NULL};
    const char *nomes[] = {"BFS", "DFS iterativa", "DFS recursiva"};
    const char *explicacoes[] = {
        "Olha tudo a 1 passo, depois a 2 passos, e assim por diante.\nCom custo 1 por movimento, acha o menor caminho valido.",
        "Segue um caminho ate o fim; se nao der, volta e tenta outro.\nUsa uma pilha. Pode achar um caminho valido mais longo.",
        "Mesma ideia da DFS, escrita com recursao.\nCada chamada segue um ramo; o retorno volta para tentar outro."
    };
    int metodo;
    topo(j,"O QUE E O SOLVER");
    tela_caixa(j->saida,"O COMPUTADOR INVESTIGA SOZINHO",
        "Procura um caminho ate F com as mesmas regras do jogador.\n"
        "No mapa grande: energia 8; cada passo gasta 1.\n"
        "D exige SEQUENCIA, obtida em E. F exige AUTENTICACAO, de D.\n"
        "Estado = local + pistas + energia (nao apenas a letra).\n"
        "Estados vistos ficam numa AVL para nao repetir o mesmo trabalho.\n"
        "O Solver demonstra as estrategias, mas NAO da selo.\n"
        "Mapa pequeno usa energia 6; procedural tem regras proprias.");
    pausar(j);
    if (j->fim) return;
    if (!perguntar(j,"1) Pequeno - 6 locais\n2) Grande - mapa das fases\n3) Procedural - 20 locais\n4) Procedural - 40 locais\n0) VOLTAR - menu principal",0,4,&c) || c == 0) return;
    if (!perguntar(j,"1) BFS - procura por camadas\n2) DFS iterativa - segue ramos com pilha\n3) DFS recursiva - segue ramos com chamadas\n0) VOLTAR - menu principal",0,3,&a) || a == 0) return;
    if (!perguntar(j,"Passo a passo opcional: 0 desliga; 15 mostra os primeiros eventos.\nAceita 1..100, mas a previa para em no maximo 15 eventos.",0,100,&passos) ||
        !perguntar(j,"Arvore: -1 nao imprimir, 0..99 profundidade maxima",-1,99,&profundidade)) return;
    g = c <= 2 ? grafo_cenario(c-1) : grafo_procedural(c == 3 ? 20 : 40,c == 3 ? 30 : 60,j->semente);
    if (g == NULL) { TELA_DIZER(j->saida,"[RECUSADO] Falha de mapa.\n"); return; }
    for (metodo = 0; metodo < 3; metodo++) {
        ResultadoBusca *r;
        tela_caixa(j->saida,nomes[metodo],explicacoes[metodo]);
        resultados[metodo] = r = busca_executar(g,(MetodoBusca)metodo);
        if (r == NULL) { feedback(j,0,"Falha da busca; comparativo incompleto."); break; }
        if (metodo == a-1 && passos > 0) narrar_solver(j,g,r,passos);
        busca_imprimir(g,r,j->saida);
        pistas_caminho(j,g,r);
        if (metodo == a-1 && profundidade >= 0) busca_imprimir_arvore(g,r,profundidade,j->saida);
    }
    tela_caixa(j->saida,"LEGENDA - O QUE OS NUMEROS CONTAM",
        "Expandidos: estados retirados para examinar, incluindo o objetivo.\n"
        "Gerados: estados criados, contando inicio e repetidos.\n"
        "Podados: repetidos que a AVL impediu de explorar novamente.\n"
        "Fronteira max.: maior fila/pilha; na recursiva, chamadas ativas.\n"
        "Altura AVL: numero de niveis da arvore de estados vistos.\n"
        "Rotacoes: ajustes EE/DD/ED/DE para manter a AVL equilibrada.");
    if (metodo == 3) {
        tela_caixa(j->saida,"COMPARACAO NO MESMO MAPA","Passos = movimentos; -1 = sem solucao. Tempo em ms (clock).");
        tela_linha(j->saida,"Metodo        | Passos | Expandidos | Tempo (ms)");
        for (metodo = 0; metodo < 3; metodo++) {
            MetricasBusca *m = &resultados[metodo]->metricas;
            TELA_DIZER(j->saida,"%-13s | %6d | %10ld | %.6f",nomes[metodo],m->comprimento,m->expandidos,m->tempo_ms);
        }
        if (!resultados[0]->encontrou) tela_linha(j->saida,"Nenhuma estrategia achou solucao com estas regras e energia.");
        else {
            tela_linha(j->saida,"BFS achou o menor caminho valido (cada movimento custa 1).");
            tela_linha(j->saida,resultados[1]->metricas.comprimento > resultados[0]->metricas.comprimento ?
                "DFS achou um caminho valido mais longo; nao garante o menor." :
                "DFS tambem achou caminho valido; aqui nao foi mais longo.");
        }
        tela_borda(j->saida);
    }
    for (metodo = 0; metodo < 3; metodo++) busca_destruir(resultados[metodo]);
    grafo_destruir(g); pausar(j);
}

/* Mostra ate oito registros do lote l sem transferir posse; j recebe tela.
   Sem retorno, O(8); somente a vista local tem seu tamanho reduzido. */
static void amostra_solver(Jogo *j, const Lote *l)
{
    Lote vista = *l;
    if (vista.n > 8) vista.n = 8;
    lote_mostrar(&vista,j->saida);
    TELA_DIZER(j->saida,"Amostra: %d de %d registros.",vista.n,l->n);
}

/* Resolve F1 com a mesma geracao/auditoria manual. j e emprestado,
   detalhar controla amostras; 1 aprovado/0 erro. O(N^2), memoria O(N). */
static int solver_f1(Jogo *j, int detalhar)
{
    Lote *l = gerar_lote(j);
    Metricas metricas[3];
    const char *nomes[] = {"Bubble","Merge","Quick"};
    int a, ok = l != NULL;
    tela_caixa(j->saida,"SOLVER F1 - ORDENACAO",
        "Vou copiar o mesmo lote embaralhado para os tres algoritmos.\n"
        "Criterio 4 compara zona, secao, horario e id. A auditoria confere\n"
        "ordem completa e integridade: nao pode perder ou alterar registro.");
    if (l == NULL) { feedback(j,0,"Falha ao gerar lote do solver."); return 0; }
    if (detalhar) { tela_linha(j->saida,"ANTES -> lote embaralhado"); amostra_solver(j,l); }
    for (a = 0; a < 3; a++) {
        Lote *c = lote_copiar(l);
        int aprovado = c != NULL && ordenar_registros(c->itens,c->n,a+1,4,&metricas[a]) &&
            esta_ordenado(c->itens,c->n,4) == -1 && conferir_integridade(l->itens,l->n,c->itens,c->n);
        ok = ok && aprovado;
        TELA_DIZER(j->saida,"Auditoria %s: %s (ordem + integridade).",nomes[a],aprovado ? "APROVADA" : "RECUSADA");
        if (aprovado && detalhar) { tela_linha(j->saida,"DEPOIS -> chave completa"); amostra_solver(j,c); }
        lote_destruir(c);
        if (!aprovado) break;
    }
    if (ok) {
        tela_caixa(j->saida,"METRICAS REAIS - MESMA ENTRADA","Algoritmo | Comparacoes | Movimentos | Tempo ms");
        for (a = 0; a < 3; a++) TELA_DIZER(j->saida,"%-9s | %11ld | %10ld | %.6f",
            nomes[a],metricas[a].comparacoes,metricas[a].movimentos,metricas[a].tempo_ms);
        tela_borda(j->saida);
    }
    lote_destruir(l); return ok;
}

/* Busca e reaplica F2 usando somente triagem_pode/fazer. j e emprestado,
   detalhar desenha cada estado; 1 resolveu e validou/0 erro ou sem solucao.
   Custo da BFS mais O(h^2*6) do replay, sem mudar os selos de j. */
static int solver_f2(Jogo *j, int detalhar)
{
    const int alvo[] = {2,4,1,6};
    const char *porques[] = {"", "a frente e o proximo alvo da LISTA",
        "ha vaga: FILA -> PILHA libera a frente sem perder a evidencia",
        "o topo e o proximo alvo da LISTA", "a frente nao pertence ao alvo"};
    Triagem *t = triagem_criar(alvo,4);
    SolucaoTriagem r;
    int i, ok;
    tela_caixa(j->saida,"SOLVER F2 - BFS REAL DA TRIAGEM",
        "Vou testar movimentos permitidos, por camadas de numero de acoes.\n"
        "A fila propria organiza a busca; a AVL evita configuracoes repetidas.\n"
        "Nao ha receita fixa: cada transicao consulta a regra do modo manual.\n"
        "A busca so usa os quatro movimentos entre areas, sem desfazer.");
    if (t == NULL || !triagem_resolver(t,&r)) {
        triagem_destruir(t); feedback(j,0,"Falha de memoria/argumento na BFS da triagem."); return 0;
    }
    TELA_DIZER(j->saida,"BFS triagem: %s | menor sequencia: %d acoes.",r.encontrou ? "SOLUCAO ENCONTRADA" : "sem solucao",r.n);
    TELA_DIZER(j->saida,"Expandidos=%ld Gerados=%ld Repetidos podados=%ld Tempo_ms=%.6f",
        r.expandidos,r.gerados,r.podados,r.tempo_ms);
    ok = r.encontrou;
    if (detalhar) triagem_imprimir(t,j->saida);
    for (i = 0; ok && i < r.n; i++) {
        if (detalhar) TELA_DIZER(j->saida,"Passo %d: %s (E%d); %s.",
            i+1,nome_movimento(r.acoes[i]),r.itens[i],porques[r.acoes[i]]);
        ok = triagem_pode(t,r.acoes[i],r.itens[i],NULL,0) && triagem_fazer(t,r.acoes[i],r.itens[i],NULL,0);
        if (detalhar && ok) triagem_imprimir(t,j->saida);
    }
    ok = ok && triagem_concluida(t);
    feedback(j,ok,ok ? "Replay aprovado pela validacao manual; LISTA completa." : "Sem solucao ou replay recusado.");
    triagem_destruir(t); return ok;
}

/* Compara metodos no mapa g, valida caminhos e mostra tabela resumida em j.
   narrar ativa quinze eventos BFS; 1 todos validos/0 erro ou sem caminho.
   Tempo/memoria das tres buscas sequenciais, sem mudar progresso. */
static int solver_mapa_resumo(Jogo *j, const Grafo *g, int narrar)
{
    const char *nomes[] = {"BFS","DFS iterativa","DFS recursiva"};
    int metodo, ok = 1;
    tela_caixa(j->saida,"SOLVER F3 - MESMAS REGRAS DO JOGADOR",
        "BFS olha por camadas e minimiza movimentos de custo 1.\n"
        "DFS segue um ramo; se necessario volta. A recursiva usa chamadas.\n"
        "As tres usam movimento_valido e visitados na AVL, sem ganhar selo.");
    for (metodo = 0; metodo < 3; metodo++) {
        ResultadoBusca *r = busca_executar(g,(MetodoBusca)metodo);
        int passo;
        char motivo[180];
        if (r == NULL) { feedback(j,0,"Falha ao buscar no mapa."); return 0; }
        if (metodo == 0 && narrar) narrar_solver(j,g,r,15);
        if (metodo == 0) { busca_imprimir(g,r,j->saida); pistas_caminho(j,g,r); }
        TELA_DIZER(j->saida,"%-13s | passos=%d | expandidos=%ld | tempo_ms=%.6f",
            nomes[metodo],r->metricas.comprimento,r->metricas.expandidos,r->metricas.tempo_ms);
        if (!r->encontrou || !validar_caminho(g,r->caminho,r->n_caminho,&passo,motivo,sizeof motivo)) ok = 0;
        busca_destruir(r);
    }
    return ok;
}

/* Demonstra chaves e constroi AVL dos estados descobertos pela BFS em j.
   Retorna 1 se estrutura/buscas conferem, 0 erro; O(S log S + desenho S*h). */
static int solver_f4(Jogo *j)
{
    Grafo *g = grafo_cenario(1);
    ResultadoBusca *r = g == NULL ? NULL : busca_executar(g,BUSCA_BFS);
    Avl *a = avl_criar(NULL);
    Estado x = {2,0,5}, y = {2,SEQUENCIA,5};
    int i, ok = r != NULL && a != NULL;
    tela_caixa(j->saida,"SOLVER F4 - ESTADOS E AVL",
        "Mesmo lugar nao significa mesmo estado: pistas liberam portas.\n"
        "Vou inserir os estados descobertos pela BFS numa AVL propria.\n"
        "No desenho de lado: direita em cima; chave(h=altura, fb=fator).");
    TELA_DIZER(j->saida,"C sem pista: (0*100+5)*100+2 = %ld",chave_estado(x));
    TELA_DIZER(j->saida,"C com SEQUENCIA: (1*100+5)*100+2 = %ld",chave_estado(y));
    tela_linha(j->saida,"Chaves diferentes! Mesmos tres valores por outra trilha: mesma chave.");
    if (ok) {
        for (i = 0; i < r->n; i++) {
            if (!r->nos[i].podado_repetido && !avl_inserir(a,chave_estado(r->nos[i].estado),i,NULL)) { ok = 0; break; }
        }
        avl_imprimir(a,j->saida);
        TELA_DIZER(j->saida,"AVL: nos=%lu altura=%d EE=%lu DD=%lu ED=%lu DE=%lu",
            (unsigned long)a->n,avl_altura(a),a->rotacoes[0],a->rotacoes[1],a->rotacoes[2],a->rotacoes[3]);
        TELA_DIZER(j->saida,"Busca existente 800: %s | Busca inexistente -1: %s",
            avl_buscar(a,800) ? "ENCONTRADA" : "FALHOU",avl_buscar(a,-1) ? "FALHOU" : "AUSENTE");
        ok = ok && avl_verificar(a) && avl_buscar(a,800) != NULL && avl_buscar(a,-1) == NULL;
    }
    feedback(j,ok,ok ? "AVL balanceada; buscas conferidas." : "Falha na demonstracao AVL.");
    avl_destruir(a); busca_destruir(r); grafo_destruir(g); return ok;
}

/* Integra resultados reais F1/F2/F3, valida trilha e compara cenarios em j.
   1 consistente/0 erro, custo dos sorts e buscas. Cofre e ilustrativo:
   nao usa selos como pre-requisito nem altera conquistas do modo manual. */
static int solver_f5(Jogo *j)
{
    Grafo *g = NULL;
    ResultadoBusca *r = NULL;
    int ok1, ok2, ok3 = 0, passo, comparou = 0, consistente;
    char motivo[180] = "Falha ao construir mapa/busca.";
    tela_caixa(j->saida,"SOLVER F5 - AUDITORIA AUTOMATICA INTEGRADA",
        "Vou executar F1, F2 e F3 em resumo e conferir seus resultados.\n"
        "O relatorio abaixo usa provas automaticas, nao selos do jogador.\n"
        "O cofre aberto ao final e ilustrativo. Nenhum selo sera concedido.");
    ok1 = solver_f1(j,0); ok2 = solver_f2(j,0);
    g = grafo_cenario(1);
    if (g != NULL) {
        ok3 = solver_mapa_resumo(j,g,0);
        r = busca_executar(g,BUSCA_BFS);
        ok3 = ok3 && r != NULL && r->encontrou &&
            validar_caminho(g,r->caminho,r->n_caminho,&passo,motivo,sizeof motivo);
        comparou = relatorio_comparativo(j->saida,j->semente,1,2);
    }
    consistente = ok1 && ok2 && ok3 && comparou;
    tela_caixa(j->saida,"RELATORIO F5 - CONSISTENCIA FINAL",
        "F1: ordem + integridade. F2: replay valido da menor sequencia.\n"
        "F3: trilha autenticada; comparativo ordenado por estados explorados.");
    TELA_DIZER(j->saida,"F1=%s | F2=%s | F3=%s | Comparativo=%s",
        ok1 ? "OK" : "FALHA",ok2 ? "OK" : "FALHA",ok3 ? "OK" : "FALHA",comparou ? "OK" : "FALHA");
    if (r != NULL) busca_imprimir(g,r,j->saida);
    TELA_DIZER(j->saida,"Trilha: %s",motivo);
    feedback(j,consistente,consistente ? "trilha consistente - auditoria automatica aprovada." : "Auditoria incompleta; revise as falhas acima.");
    if (consistente) tela_cofre(j->saida,31U);
    busca_destruir(r); grafo_destruir(g); return consistente;
}

/* Submenu 1..5 ou execucao sequencial 6 em j; nao escreve selos/trilha.
   Sem retorno, custo das demonstracoes; EOF em qualquer pausa interrompe. */
static void solver(Jogo *j)
{
    int opcao;
    while (!j->fim) {
        topo(j,"SOLVER DAS CINCO FASES - NAO CONCEDE SELO");
        if (!perguntar(j,
            "1) Fase 1 - ordenar e auditar o lote atual\n"
            "2) Fase 2 - BFS real da triagem e replay\n"
            "3) Fase 3 - BFS/DFS do mapa, passo a passo e arvore\n"
            "4) Fase 4 - chaves de estados e desenho da AVL\n"
            "5) Fase 5 - auditoria automatica integrada\n"
            "6) Resolver todas - fases 1 a 5 em sequencia\n"
            "0) VOLTAR - menu principal",0,6,&opcao) || opcao == 0) return;
        if (opcao == 3) { solver_mapa(j); continue; }
        {
            int fase, ok = 1;
            for (fase = opcao == 6 ? 1 : opcao; fase <= (opcao == 6 ? 5 : opcao) && !j->fim; fase++) {
                int passou;
                if (fase == 1) passou = solver_f1(j,1);
                else if (fase == 2) passou = solver_f2(j,1);
                else if (fase == 4) passou = solver_f4(j);
                else if (fase == 5) passou = solver_f5(j);
                else {
                    Grafo *g = grafo_cenario(1);
                    passou = g != NULL && solver_mapa_resumo(j,g,1);
                    grafo_destruir(g);
                }
                ok = ok && passou;
                tela_linha(j->saida,"Demonstracao encerrada: seus selos e sua trilha nao mudaram.");
                pausar(j);
            }
            if (opcao == 6 && !j->fim) feedback(j,ok,ok ? "Resumo: cinco solvers concluidos, nenhum selo concedido." : "Resumo: ocorreu falha em uma demonstracao.");
        }
    }
}

/* Configuracao com parametros limitados. Semente igual reproduz dados/mapas.
   Avaliador libera acesso, nunca concede selos. O(entrada). */
static void configurar(Jogo *j)
{
    char s[512];
    int n;
    topo(j,"CONFIGURAR - Modo avaliador libera acesso, nao concede selos.");
    TELA_DIZER(j->saida,"Semente decimal 0..4294967295 (atual %lu):\n> ",j->semente);
    while (ler(j,s,sizeof s)) {
        if (igual(s,"VOLTAR")) return;
        if (semente_ler(s,&j->semente)) break;
        TELA_DIZER(j->saida,"Semente invalida.\n> ");
    }
    if (j->fim) return;
    if (!perguntar(j,"Quantidade N de registros (0..9999)",0,9999,&n)) return;
    j->quantidade = n;
    if (perguntar(j,"0) Modo normal - liberar fases aos poucos\n1) Modo avaliador - acesso a todas as fases\nVOLTAR - menu principal",0,1,&n)) j->avaliador = n;
}

/* Menu de relatorios, usuario escolhe criterio e R, mostra erros de IO.
   Benchmarks inteiros apenas sob solicitacao; custo dos relatorios. */
static void resultados(Jogo *j)
{
    int op, r;
    Grafo *g;
    char nome[100];
    topo(j,"RESULTADOS / RELATORIO");
    if (!perguntar(j,"1) Ordenacao - comparar Bubble, Merge e Quick\n2) Buscas - comparar caminhos e trabalho\n3) Salvar - gerar relatorio completo\n0) VOLTAR - menu principal",0,3,&op) || op == 0) return;
    if (!perguntar(j,"Repeticoes R (1..20)",1,20,&r)) return;
    if (op != 1 && !perguntar(j,"1) Tempo - mais rapido primeiro\n2) Estados - menos explorados primeiro\nVOLTAR - menu principal",1,2,&j->criterio)) return;
    if (op == 1) {
        if (!relatorio_ordenacao(j->saida,j->semente,r)) TELA_DIZER(j->saida,"[RECUSADO] Falha no benchmark.\n");
    } else if (op == 2) {
        if (!relatorio_comparativo(j->saida,j->semente,r,j->criterio)) TELA_DIZER(j->saida,"[RECUSADO] Falha no comparativo.\n");
    } else {
        g = grafo_cenario(1);
        if (g == NULL) { TELA_DIZER(j->saida,"[RECUSADO] Falha de mapa.\n"); return; }
        if (relatorio_salvar(j->semente,r,j->criterio,g,j->trilha,j->n_trilha,(j->selos & 15U)==15U,nome,sizeof nome))
            TELA_DIZER(j->saida,"Relatorio salvo: %s\n",nome);
        else TELA_DIZER(j->saida,"[RECUSADO] Falha ao salvar; pasta resultados/ deve existir e permitir escrita.\n");
        grafo_destruir(g);
    }
}

/* Instrucoes sinteticas para professora; detalhes e solucao no README.
   Sem retorno, O(1). */
static void instrucoes(Jogo *j)
{
    topo(j,"COMO JOGAR EM 5 MINUTOS");
    tela_caixa(j->saida,"COMECE AQUI",
        "1) No menu principal, digite 1 (Jogar) e depois 1 (fase 1).\n"
        "2) Digite M 4: o programa organiza e confere os registros.\n"
        "3) Ao ganhar um selo, aperte ENTER e escolha a proxima fase.");
    tela_caixa(j->saida,"UM PASSO DE CADA VEZ",
        "Fase 2: compare a frente da FILA e o proximo alvo da LISTA.\n"
        "Fase 2: digite 2 para FILA -> PILHA; o item e automatico.\n"
        "Fase 3: mova por letras. Procure pistas antes das portas.\n"
        "Fase 4: compare lugar, pistas e energia. Experimente a arvore.\n"
        "Fase 5: digite ANTERIOR para conferir a trilha que voce concluiu.");
    tela_caixa(j->saida,"SE PRECISAR DE AJUDA",
        "[DICA] AJUDA explica a fase. R recomeca sem tirar seus selos.\n"
        "0 / VOLTAR retorna ao menu. Nao ha problema em tentar de novo.\n"
        "Para avaliar qualquer fase: menu 6, informe seed/N e avaliador 1.\n"
        "Isso libera acesso, mas nao entrega selos automaticamente.\n"
        "Todos os dados sao ficticios. O solver demonstra sem dar selos.");
    pausar(j);
}

/* Loop principal, sem estado global nem dependencia de terminal.
   Entradas invalidas retornam ao menu; EOF encerra todos os niveis.
   Retorna 0 sucesso/EOF ou 1 streams invalidos; custo das fases escolhidas. */
int jogo_executar(FILE *entrada, FILE *saida)
{
    Jogo j;
    char s[512];
    int op;
    if (entrada == NULL || saida == NULL) return 1;
    memset(&j,0,sizeof j);
    j.entrada = entrada; j.saida = saida; j.semente = 2042UL; j.quantidade = 12; j.criterio = 2;
    apresentacao(&j);
    while (!j.fim) {
        topo(&j,"MENU PRINCIPAL");
        tela_cofre(saida,j.selos);
        tela_caixa(saida,"ESCOLHA UMA OPCAO",
            "1) Jogar ............. comece a investigacao fase a fase\n"
            "2) Solver ............ veja o computador procurar uma trilha\n"
            "3) Instrucoes ........ como jogar em 5 minutos\n"
            "4) Resultados ........ comparar metodos e salvar relatorio\n"
            "5) Registro de IAG ... consultar o uso de inteligencia artificial\n"
            "6) Configurar ........ seed, quantidade e modo avaliador\n"
            "0) Sair / VOLTAR ..... encerrar o jogo");
        TELA_DIZER(saida,"> ");
        if (!ler(&j,s,sizeof s)) break;
        if (igual(s,"VOLTAR")) strcpy(s,"0");
        if (!inteiro(s,0,6,&op)) { TELA_DIZER(saida,"[RECUSADO] Opcao invalida.\n"); continue; }
        if (op == 0) break;
        if (op == 1) {
            int fase;
            if (!perguntar(&j,"1) Arquivo Embaralhado - ordenar registros\n2) Central de Triagem - organizar evidencias\n3) Mapa das Conexoes - reunir pistas\n4) Cofre dos Estados - comparar situacoes\n5) Auditoria Final - reunir os selos\n0) VOLTAR - menu principal",0,5,&fase) || fase == 0) continue;
            if (!j.avaliador && fase > 1 && !(j.selos & (1U << (fase-2)))) {
                TELA_DIZER(saida,"[RECUSADO] Fase bloqueada: conclua a anterior ou ative modo avaliador no menu 6.\n"); continue;
            }
            switch (fase) {
                case 1: fase1(&j); break; case 2: fase2(&j); break; case 3: fase3(&j); break;
                case 4: fase4(&j); break; case 5: fase5(&j); break;
            }
        } else if (op == 2) solver(&j);
        else if (op == 3) instrucoes(&j);
        else if (op == 4) resultados(&j);
        else if (op == 5) {
            topo(&j,"REGISTRO DE IAG");
            relatorio_iag(saida,"dados/iag_log.csv");
        } else configurar(&j);
    }
    topo(&j,j.fim ? "Fim da entrada. Encerrando com seguranca." : "Ate logo!");
    return 0;
}
