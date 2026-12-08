# Guia do código C — Urna Lógica

## Para compreender e defender o projeto

Eriton Gonçalves · IPT · Instituto de Pesquisas Tecnológicas

Este material foi preparado com assistência de IA para estudar os fontes, não para substituir a leitura nem afirmar que o aluno já domina o programa. Verídia é fictícia. Esta aplicação é um jogo de aprendizagem, não uma urna eleitoral real.

Uma função é uma pequena máquina: recebe dados, faz um trabalho e devolve uma resposta. O arquivo .h é o cardápio público; o .c é a cozinha. static limita uma função ao arquivo; static inline, em tela.h, permite pequenas ajudantes em cada unidade que inclui o header. Os contratos copiados no catálogo de cada capítulo identificam parâmetros, retornos, recusas e custos. As explicações e exemplos não devem ser confundidos com citações do fonte.

Índices começam em zero. NULL significa ausência de endereço. “Dono” libera a memória; “emprestado” não libera. 0 pode ser falha, número ou índice: confira o contrato. O(1) é trabalho limitado; O(n) percorre itens; O(log n) cresce como cortar ao meio; O(n²) pode quadruplicar quando n dobra. Amortizado é uma média sobre muitas operações. n é quantidade de itens; b é tamanho do item; V/E são vértices/arestas; S são estados completos distintos; T inclui nós repetidos; Delta é maior grau; h pode ser altura ou histórico, conforme o capítulo.

## Compilar, executar e testar

Na raiz: make cria urna; ./urna abre o console; make test compila e executa os testes; make testes só compila. make sanitize recompila em build_san com AddressSanitizer/UndefinedBehaviorSanitizer; make demo lê dados/demo_completa.txt. O Makefile atual também contém teste_pontuacao: não use a contagem antiga de uma campanha histórica como inventário atual.

O compilador padrão é gcc, com -Wall -Wextra -std=c99 -pedantic -g. -I aponta headers. Para uma compilação manual de console, selecione main.c e todos os outros .c exceto web_api.c; não ligue os testes junto, pois cada teste tem seu próprio main. O comando exato com a seleção de fontes aparece no Makefile, reproduzido no apêndice de compilação.

Para Dev-C++, use projeto C de console, adicione os fontes de console e habilite C99; preserve dados/ no diretório de execução. Isso é orientação, não comprovação de teste nesse IDE. Não misture main de testes nem flags exclusivas do Linux. O arquivo UrnaLogica.dev e os scripts Windows devem ser avaliados no ambiente real antes da apresentação.

make web chama build_web.sh: usa emcc/Emscripten, exclui main.c e jogo.c e produz dist/urna_logica.html. --no-entry dispensa main; EMSCRIPTEN_KEEPALIVE preserva as funções exportadas; SINGLE_FILE embute Wasm no HTML. O script permite crescer memória até 512 MiB; compilar com __EMSCRIPTEN__ ativa os limites web. O teste nativo da ponte usa -DURNA_WEB. JavaScript desenha; os algoritmos continuam C.

## Dependências e fluxo

```text
main -> jogo -> registro -> aleatorio
             -> ordenacao -> registro
             -> triagem -> fila + pilha + lista + AVL
             -> partida -> estado -> grafo -> aleatorio
                        -> pilha + AVL
             -> busca -> estado + fila + pilha + AVL
             -> relatorio -> busca + ordenacao + registro
             -> tela (também usada por outros módulos)
HTML/JS -> web_api -> módulos C + pontuacao
pontuacao -> ordenacao + AVL
```

Setas indicam uso, não apenas includes diretos. main entrega stdin/stdout a jogo_executar. O menu chama fase1 até fase5; cada fase chama seus módulos. Solver demonstra em contexto separado. A fase5 revalida trilha e quatro selos anteriores. A web recebe chamadas e devolve texto JSON.

# 01. Sorteios reproduzíveis — aleatorio

**Arquivos cobertos:** src/aleatorio.h, src/aleatorio.c.

## Estruturas: declaração e campos

### Aleatorio


**Fonte literal: src/aleatorio.h · linhas 7–7.**

<!-- fonte:src/aleatorio.h:7:7 -->
```c
typedef struct { unsigned long estado; } Aleatorio;
```

- **estado:** Guarda o valor atual da sequência pseudoaleatória. As funções do gerador mantêm apenas os 32 bits inferiores desse número.

## Objetivo e funcionamento

Aleatorio guarda estado, o número atual de um gerador congruencial linear de 32 bits. Duas caixas iniciadas com a mesma seed, avançadas igualmente, devolvem a mesma sequência. Não é criptografia e não serve para senhas ou eleições reais. Exemplo: iniciar duas caixas com 42, avançar uma vez em cada, comparar resultados; depois avançar apenas uma para perceber que os estados são independentes.


**Fonte literal: src/aleatorio.c · linhas 24–34.**

<!-- fonte:src/aleatorio.c:24:34 -->
```c
unsigned long aleatorio_limite(Aleatorio *g, unsigned long limite)
{
    unsigned long x;
    uint64_t faixa, teto;
    if (limite == 0 || limite > 0xffffffffUL)
        return 0;
    faixa = UINT64_C(0x100000000) / limite;
    teto = faixa * limite;
    do { x = aleatorio_proximo(g); } while ((uint64_t)x >= teto);
    return (unsigned long)((uint64_t)x / faixa);
}
```


**Como ler aleatorio_limite, por blocos:**

- As declarações criam x para receber o número sorteado e faixa e teto para os cálculos de 64 bits. Esse tipo maior consegue representar o número 2 elevado a 32.
- O primeiro if devolve zero quando limite é zero ou ultrapassa o maior valor permitido de 32 bits. Nesses casos, a função não avança o gerador.
- A atribuição a faixa divide os resultados possíveis em grupos inteiros. A atribuição a teto calcula onde começa a sobra que não cabe nesses grupos.
- O bloco do/while chama aleatorio_proximo pelo menos uma vez. Se o resultado estiver na sobra, sorteia novamente; caso contrário, encerra a repetição.
- O return divide o valor aceito pelo tamanho da faixa e devolve um índice entre zero e limite menos um. Para limite igual a 3, cada faixa tem 1431655765 valores e teto vale 4294967295; apenas o valor máximo é rejeitado. Não se trata de usar apenas o resto x % limite. A redução evita viés, mas não transforma o gerador em ferramenta criptográfica.

**Memória e custo:** quem chama fornece um gerador válido. Essas funções não alocam nem liberam memória. aleatorio_iniciar e aleatorio_proximo têm custo O(1). aleatorio_limite tem custo esperado O(1), mas a quantidade de sorteios pode variar. Não passe g igual a NULL quando a função precisar acessar seu estado.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### aleatorio_iniciar


**Fonte literal: src/aleatorio.h · linhas 9–9.**

<!-- fonte:src/aleatorio.h:9:9 -->
```c
void aleatorio_iniciar(Aleatorio *g, unsigned long semente);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; semente: seed para reprodução.

**Contrato do header:** Inicializa g com os 32 bits baixos da semente. Retorno: nenhum. O(1).

**Implementação:** Inicializa g (obrigatorio); nenhuma saida. Tempo e espaco O(1).

### aleatorio_proximo


**Fonte literal: src/aleatorio.h · linhas 11–11.**

<!-- fonte:src/aleatorio.h:11:11 -->
```c
unsigned long aleatorio_proximo(Aleatorio *g);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado.

**Contrato do header:** Avanca g; retorna inteiro entre 0 e 2^32-1, inclusive. O(1).

**Implementação:** Avanca g e retorna o estado. O(1). Overflow unsigned e definido em C.

### aleatorio_limite


**Fonte literal: src/aleatorio.h · linhas 14–14.**

<!-- fonte:src/aleatorio.h:14:14 -->
```c
unsigned long aleatorio_limite(Aleatorio *g, unsigned long limite);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; limite: limite exclusivo do sorteio ou do rastro.

**Contrato do header:** Retorna valor em [0, limite), ou 0 se limite invalido (>2^32-1 ou 0). Rejeicao evita vies de modulo; O(1) esperado. g deve ser valido.

**Implementação:** Usa faixas contiguas, nao bits baixos correlacionados do LCG. Rejeita a sobra superior; cada resultado tem a mesma quantidade de estados. uint64_t representa 2^32 inclusive em Windows/compilacao de 32 bits.


# 02. Fichas e lotes — registro

**Arquivos cobertos:** src/registro.h, src/registro.c.

## Estruturas: declaração e campos

### Registro


**Fonte literal: src/registro.h · linhas 16–20.**

<!-- fonte:src/registro.h:16:20 -->
```c
typedef struct {
    char id[TAM_ID];
    int zona, secao, opcao, timestamp;
    Status status;
} Registro;
```

- **id:** Identifica a ficha fictícia com um texto iniciado por VR-. O array também reserva espaço para o caractere que encerra a string.

- **zona:** Guarda a zona fictícia, de 1 a 5. É o primeiro campo comparado na ordenação.

- **secao:** Guarda a seção fictícia, de 1 a 20. É comparada depois da zona quando o critério escolhido inclui seção.

- **opcao:** Guarda a opção fictícia, de 1 a 10. Deve ser preservada na ordenação, mas não faz parte da chave de comparação.

- **timestamp:** Guarda o horário da ficha em segundos desde meia-noite. A validação aceita o intervalo de 08:00:00 a 17:00:00.

- **status:** Indica a situação da ficha: PENDENTE, CONFERIDO ou DIVERGENTE. A ordenação precisa preservar esse valor.

### Lote


**Fonte literal: src/registro.h · linhas 21–24.**

<!-- fonte:src/registro.h:21:24 -->
```c
typedef struct {
    Registro *itens;
    int n, capacidade;
} Lote;
```

- **itens:** Aponta para o vetor de fichas que pertence ao lote. lote_destruir libera esse vetor.

- **n:** Informa quantas posições do vetor já contêm fichas. Apenas os índices de zero até n menos um estão em uso.

- **capacidade:** Informa quantas fichas cabem no vetor alocado. Pode ser maior que n, porque ainda pode haver vagas livres.

## Objetivo e exemplo

Registro representa uma ficha fictícia. Seus campos guardam a identificação, os dados da ficha e a situação da conferência. Lote reúne várias fichas em um vetor que pode crescer. É importante distinguir a quantidade n, que conta as fichas existentes, da capacidade, que conta todas as vagas alocadas, inclusive as livres.

Por exemplo, hora_para_seg(8, 0, 0) devolve 28800. A função seg_para_texto transforma esse horário em 08:00:00; seu destino precisa comportar nove bytes, contando o terminador. Os identificadores começam com VR-. O console aceita até 9999 fichas, enquanto a configuração web permite até um milhão. registro_valido também confere zona, seção, opção e horário; ter um identificador não basta para tornar uma ficha válida.

**Exemplo de crescimento do lote:** suponha duas fichas completas e válidas, identificadas como VR-0001 e VR-0002.

- Primeiro, lote_criar(1) reserva uma vaga. O lote começa com n igual a 0 e capacidade igual a 1.
- Depois, lote_adicionar inclui VR-0001. O vetor passa a conter [VR-0001], com n igual a 1 e capacidade igual a 1.
- Ao incluir VR-0002, lote_adicionar amplia o vetor. Ele passa a conter [VR-0001, VR-0002], com n igual a 2 e capacidade igual a 2.
- Uma nova tentativa de incluir VR-0001 é recusada. O vetor, n e capacidade permanecem iguais, porque o identificador não pode se repetir.
- Por fim, lote_copiar pode criar outro lote com as mesmas fichas, mas em memória independente. Mudar a cópia não muda a origem.

lote_gerar procura identificadores livres. Essa procura aumenta o custo quando o lote já contém fichas. Os rótulos curtos dos exemplos de ordenação, como 7A, são apenas material didático; sozinhos, não constituem registros válidos para a auditoria.


**Fonte literal: src/registro.c · linhas 151–163.**

<!-- fonte:src/registro.c:151:163 -->
```c
void lote_embaralhar(Lote *lote, unsigned long semente)
{
    Aleatorio g;
    int i;
    if (lote == NULL) return;
    aleatorio_iniciar(&g, semente);
    for (i = lote->n - 1; i > 0; i--) {
        int j = (int)aleatorio_limite(&g, (unsigned long)i + 1UL);
        Registro aux = lote->itens[i];
        lote->itens[i] = lote->itens[j];
        lote->itens[j] = aux; /* Sufixo i..n-1 fica definitivamente sorteado. */
    }
}
```


**Como ler lote_embaralhar, por blocos:**

- As declarações criam um gerador local g e o índice i. O primeiro if encerra a função sem alterações quando lote é NULL.
- aleatorio_iniciar prepara g com a semente recebida. Assim, esse embaralhamento não depende de um gerador global compartilhado.
- O laço começa no último índice utilizado e caminha até o índice 1. Em cada volta, aleatorio_limite escolhe j entre zero e i, inclusive.
- A variável aux guarda uma ficha inteira. As duas atribuições seguintes trocam as fichas nas posições i e j sem perder seus outros campos.
- Depois da troca, a posição i está pronta e não participa dos próximos sorteios. Esse é o procedimento de Fisher-Yates.

**Exemplo com escolhas ilustrativas:** os índices abaixo mostram escolhas permitidas, não a sequência prometida para uma semente específica.

- O vetor inicial é [A, B, C, D]. Com i igual a 3 e j igual a 1, a troca produz [A, D, C, B].
- Com i igual a 2 e j igual a 0, a próxima troca produz [C, D, A, B].
- Com i igual a 1 e j igual a 1, o vetor continua [C, D, A, B]. O embaralhamento termina.

**Leitura de CSV:** lote_carregar_csv exige o cabeçalho esperado e seis campos separados por vírgula. O formato não oferece suporte a aspas nem a vírgulas dentro de um campo. A função consome o restante de uma linha longa antes de ler a próxima e rejeita fichas inválidas ou repetidas. O retorno -1 indica problema de abertura, cabeçalho ou parâmetro; -2 indica falha de memória ou leitura e pode deixar no lote as fichas já aceitas. Em lote_gerar, uma falha de crescimento também pode devolver zero; não verifique apenas o retorno -1.

**Memória e custo:** lote_destruir libera o vetor e o descritor. O crescimento usa um ponteiro temporário para não perder o vetor antigo se realloc falhar. lote_adicionar custa O(n), pois procura identificadores repetidos; lote_embaralhar e lote_copiar custam O(n). A leitura do CSV tem custo O(linhas * n). Uma simples atribuição entre descritores não faz uma cópia profunda: os dois apontariam para o mesmo vetor, que não pode ser liberado duas vezes.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### hora_para_seg


**Fonte literal: src/registro.h · linhas 27–27.**

<!-- fonte:src/registro.h:27:27 -->
```c
int hora_para_seg(int h, int m, int s);
```

**Parâmetros:** h: hora (0..23); m: minuto ou métricas, conforme o tipo mostrado; s: segundo/status ou stream, conforme o tipo mostrado.

**Contrato do header:** h/m/s validos viram segundos; invalido retorna -1. O(1).

**Implementação:** Converte horario civil valido; retorna -1 na falha. O(1).

### seg_para_texto


**Fonte literal: src/registro.h · linhas 29–29.**

<!-- fonte:src/registro.h:29:29 -->
```c
void seg_para_texto(int seg, char destino[9]);
```

**Parâmetros:** seg: segundos desde meia-noite; destino: buffer de saída ou índice do local de destino, conforme tipo.

**Contrato do header:** Escreve HH:MM:SS ou ??:??:?? em destino[9]; O(1).

**Implementação:** Formata seg em destino de 9 bytes; aceita destino NULL. O(1).

### status_texto


**Fonte literal: src/registro.h · linhas 31–31.**

<!-- fonte:src/registro.h:31:31 -->
```c
const char *status_texto(Status s);
```

**Parâmetros:** s: segundo/status ou stream, conforme o tipo mostrado.

**Contrato do header:** Retorna nome estatico do status, ou DESCONHECIDO. O(1).

**Implementação:** Nome do enum; retorna literal, nunca memoria alocada. O(1).

### texto_para_status


**Fonte literal: src/registro.h · linhas 33–33.**

<!-- fonte:src/registro.h:33:33 -->
```c
int texto_para_status(const char *texto, Status *s);
```

**Parâmetros:** texto: string de entrada; s: segundo/status ou stream, conforme o tipo mostrado.

**Contrato do header:** Converte texto exato para *s; retorna 1/0, sem alterar na falha. O(1).

**Implementação:** Converte texto em *s; 1 sucesso, 0 erro sem alteracao. O(1).

### registro_valido


**Fonte literal: src/registro.h · linhas 35–35.**

<!-- fonte:src/registro.h:35:35 -->
```c
int registro_valido(const Registro *r);
```

**Parâmetros:** r: registro/resultado consultado.

**Contrato do header:** Valida todos os campos de r, inclusive terminador do id; retorna 1/0. O(1).

**Implementação:** Confere ID canonico e dominio, lendo no maximo TAM_ID bytes. O(1).

### lote_criar


**Fonte literal: src/registro.h · linhas 38–38.**

<!-- fonte:src/registro.h:38:38 -->
```c
Lote *lote_criar(int capacidade);
```

**Parâmetros:** capacidade: vagas iniciais.

**Contrato do header:** Cria lote vazio; capacidade 0 vira 1; fora de 0..MAX_REGISTROS retorna NULL. Alocacao: O(capacidade) espaco, O(1) operacoes locais.

**Implementação:** Cria lote vazio com capacidade limitada; NULL em falha. O(1), espaco O(cap).

### lote_destruir


**Fonte literal: src/registro.h · linhas 40–40.**

<!-- fonte:src/registro.h:40:40 -->
```c
void lote_destruir(Lote *lote);
```

**Parâmetros:** lote: lote consultado/modificado.

**Contrato do header:** Libera lote e itens; aceita NULL. O(1).

**Implementação:** Libera recursos; aceita NULL. Sem retorno, O(1).

### lote_procurar


**Fonte literal: src/registro.h · linhas 42–42.**

<!-- fonte:src/registro.h:42:42 -->
```c
int lote_procurar(const Lote *lote, const char *id);
```

**Parâmetros:** lote: lote consultado/modificado; id: identificador procurado.

**Contrato do header:** Busca id linearmente; retorna indice ou -1 (inclusive argumentos NULL). O(n).

**Implementação:** Busca linear por id; -1 se ausente ou parametros NULL. O(n).

### lote_adicionar


**Fonte literal: src/registro.h · linhas 45–45.**

<!-- fonte:src/registro.h:45:45 -->
```c
int lote_adicionar(Lote *lote, Registro r);
```

**Parâmetros:** lote: lote consultado/modificado; r: registro/resultado consultado.

**Contrato do header:** Acrescenta r valido e unico; cresce ate MAX_REGISTROS. 1 sucesso, 0 falha. O(n) pela busca/realloc; espaco adicional O(n) no crescimento.

**Implementação:** Adiciona r valido/unico, sem alterar lote em erro. Retorna 1/0. O(n).

### lote_gerar


**Fonte literal: src/registro.h · linhas 50–50.**

<!-- fonte:src/registro.h:50:50 -->
```c
int lote_gerar(Lote *lote, int quantidade, unsigned long semente);
```

**Parâmetros:** lote: lote consultado/modificado; quantidade: itens a gerar; semente: seed para reprodução.

**Contrato do header:** Acrescenta quantidade de IDs livres em ordem numerica com gerador proprio. Retorna adicionados, ou -1 se parametros/capacidade invalidos. Lote vazio: O(quantidade); existente: O(MAX_REGISTROS*n + quantidade). Falha de alocacao nao modifica o lote.

**Implementação:** Gera quantidade de novos IDs; -1 invalido, senao total incluido. Seed local; IDs gerados sao unicos por construcao. Lote vazio O(quantidade), lote existente O(MAX_REGISTROS*n + quantidade), espaco O(n+quantidade).

### lote_embaralhar


**Fonte literal: src/registro.h · linhas 52–52.**

<!-- fonte:src/registro.h:52:52 -->
```c
void lote_embaralhar(Lote *lote, unsigned long semente);
```

**Parâmetros:** lote: lote consultado/modificado; semente: seed para reprodução.

**Contrato do header:** Fisher-Yates in-place, seed local; aceita lote NULL/vazio. O(n), espaco O(1).

**Implementação:** Permuta fichas com Fisher-Yates; NULL e vazio nao mudam. O(n)/O(1).

### lote_carregar_csv


**Fonte literal: src/registro.h · linhas 56–56.**

<!-- fonte:src/registro.h:56:56 -->
```c
int lote_carregar_csv(Lote *lote, const char *arquivo);
```

**Parâmetros:** lote: lote consultado/modificado; arquivo: caminho do arquivo a abrir.

**Contrato do header:** Le CSV estrito com cabecalho; imprime rejeicoes. Retorna aceitos, -1 erro de abertura/cabecalho/parametro, -2 memoria/leitura (prefixo mantido). O(linhas*n); nao aceita aspas nem campos com virgula interna.

**Implementação:** Importa CSV estrito com CRLF/LF. Retornos documentados no .h. Linhas muito longas sao drenadas antes da proxima leitura. O(linhas*n).

### lote_mostrar


**Fonte literal: src/registro.h · linhas 58–58.**

<!-- fonte:src/registro.h:58:58 -->
```c
void lote_mostrar(const Lote *lote, FILE *saida);
```

**Parâmetros:** lote: lote consultado/modificado; saida: stream ou endereço de saída conforme tipo.

**Contrato do header:** Mostra tabela em saida; NULL nao imprime. O(n).

**Implementação:** Imprime campos em tabela sem acentos; NULL nao imprime. O(n).

### lote_copiar


**Fonte literal: src/registro.h · linhas 60–60.**

<!-- fonte:src/registro.h:60:60 -->
```c
Lote *lote_copiar(const Lote *origem);
```

**Parâmetros:** origem: lote-fonte emprestado.

**Contrato do header:** Copia profunda; retorna novo lote ou NULL em erro. O(n) tempo/espaco.

**Implementação:** Copia profunda de origem; retorna dono independente ou NULL. O(n)/O(n).


# 03. Três ordenações — ordenacao

**Arquivos cobertos:** src/ordenacao.h, src/ordenacao.c.

## Estruturas: declaração e campos

### Metricas


**Fonte literal: src/ordenacao.h · linhas 8–11.**

<!-- fonte:src/ordenacao.h:8:11 -->
```c
typedef struct Metricas {
    long comparacoes, movimentos;
    double tempo_ms;
} Metricas;
```

- **comparacoes:** Conta quantas vezes o algoritmo de ordenação chamou o comparador de elementos.

- **movimentos:** Conta cópias de elementos inteiros realizadas pela ordenação. Uma troca conta três movimentos; copiar o pivô conta um.

- **tempo_ms:** Guarda o tempo da ordenação em milissegundos. O valor -1 indica que o relógio não forneceu uma medida válida.

## Objetivo, dados e contadores

Este capítulo reutiliza e amplia docs/explicacao_algoritmos.md. Os trechos foram novamente extraídos dos fontes: exemplos antigos abreviados não são citações literais. O sort genérico recebe vetor, quantidade, bytes por item, comparador, contexto e métricas. unsigned char permite caminhar por bytes: base+i*bytes é o item i. Comparador devolve sinal; contexto leva o critério.

As métricas separam chamadas ao comparador, cópias de itens e tempo em milissegundos. Uma troca conta três movimentos, mesmo quando troca uma posição com ela mesma; copiar o pivô conta um. O critério 1 compara zona; o 2 inclui seção; o 3 inclui horário; o 4 também inclui identificador. Os campos opcao e status não decidem a ordem, mas precisam ser preservados. A expressão (a > b) - (a < b) compara inteiros sem o risco de transbordamento de uma subtração a - b.


**Fonte literal: src/ordenacao.c · linhas 61–81.**

<!-- fonte:src/ordenacao.c:61:81 -->
```c
int bubble_sort(void *v, int n, size_t bytes, Comparador cmp, void *ctx, Metricas *m)
{
    unsigned char *base = v, *tmp;
    int i, j;
    clock_t inicio;
    if (!preparar(v, n, bytes, cmp, m)) return 0;
    inicio = clock();
    if (n < 2) { terminar(m, inicio); return 1; }
    tmp = malloc(bytes);
    if (tmp == NULL) return 0;
    for (i = 0; i < n - 1; i++)
        for (j = n - 1; j > i; j--) {
            /* Prefixo anterior a i pronto; minimo do sufixo caminha ate i. */
            unsigned char *a = base + (size_t)j * bytes, *b = a - bytes;
            m->comparacoes++;
            if (cmp(a, b, ctx) < 0) trocar(a, b, tmp, bytes, m);
        }
    free(tmp);
    terminar(m, inicio);
    return 1;
}
```


**Como ler bubble_sort, por blocos:**

- preparar confere os argumentos e zera as métricas. Se a entrada for inválida, bubble_sort devolve zero. clock registra o instante inicial.
- Quando há menos de dois itens, não há pares para ordenar. A função mede o tempo e devolve sucesso sem alocar o auxiliar.
- malloc reserva um elemento temporário para as trocas. Se não houver memória, a função devolve zero.
- O laço de i escolhe a próxima posição que ficará pronta. O laço de j caminha do fim do vetor até essa posição, comparando vizinhos.
- Os ponteiros a e b localizam os dois elementos. A métrica é incrementada antes de chamar cmp; trocar só é chamada se o elemento da direita for menor. Não se comparam os endereços dos ponteiros.
- Ao final dos laços, free libera o auxiliar, terminar calcula o tempo e return 1 informa sucesso. Esta implementação não tem parada antecipada.

**Exemplo do Bubble:** compare apenas os números das fichas. A letra acompanha a ficha durante as trocas. O vetor inicial é [7A, 3B, 9C, 1D].

- Na comparação 1, com i igual a 0, o algoritmo compara 1D com 9C e troca as fichas. O vetor fica [7A, 3B, 1D, 9C].
- Na comparação 2, compara 1D com 3B e troca. O vetor fica [7A, 1D, 3B, 9C].
- Na comparação 3, compara 1D com 7A e troca. O vetor fica [1D, 7A, 3B, 9C]. A primeira posição está pronta.
- Na comparação 4, com i igual a 1, compara 9C com 3B e não troca. O vetor continua [1D, 7A, 3B, 9C].
- Na comparação 5, compara 3B com 7A e troca. O vetor fica [1D, 3B, 7A, 9C].
- Na comparação 6, com i igual a 2, compara 9C com 7A e não troca. O vetor final é [1D, 3B, 7A, 9C]. Foram seis comparações e quatro trocas, que correspondem a doze movimentos.


**Fonte literal: src/ordenacao.c · linhas 85–106.**

<!-- fonte:src/ordenacao.c:85:106 -->
```c
static void intercalar(unsigned char *v, unsigned char *aux, int p, int q, int r,
                       size_t bytes, Comparador cmp, void *ctx, Metricas *m)
{
    int i = p, j = q + 1, k, origem;
    for (k = p; k <= r; k++) {
        /* aux[p..k-1] contem os menores ja retirados das duas metades. */
        if (i > q) origem = j++;
        else if (j > r) origem = i++;
        else {
            m->comparacoes++;
            if (cmp(v + (size_t)i * bytes, v + (size_t)j * bytes, ctx) <= 0)
                origem = i++; /* Empate da esquerda garante estabilidade. */
            else origem = j++;
        }
        memcpy(aux + (size_t)k * bytes, v + (size_t)origem * bytes, bytes);
        m->movimentos++;
    }
    for (k = p; k <= r; k++) {
        memcpy(v + (size_t)k * bytes, aux + (size_t)k * bytes, bytes);
        m->movimentos++;
    }
}
```


**Como ler intercalar, por blocos:**

- A declaração inicial coloca i no começo da metade esquerda e j no começo da metade direita. O índice k percorre as posições do vetor auxiliar que receberão o resultado.
- Os dois primeiros testes verificam se uma das metades terminou. Nesse caso, o próximo item vem da outra metade, sem nova comparação entre elementos.
- Quando as duas metades ainda têm itens, o código aumenta comparacoes e chama cmp. O teste menor ou igual escolhe a esquerda em caso de empate, preservando a estabilidade.
- memcpy copia o item escolhido para aux, e movimentos aumenta em uma unidade. O laço repete esse processo até completar a união.
- O segundo laço copia o intervalo de aux para v, contando outra vez cada movimento. A função dividir chama as duas metades antes de chamar intercalar e para quando o intervalo tem no máximo um item.

**Exemplo do Merge:** o vetor inicial também é [7A, 3B, 9C, 1D].

- Primeiro, a divisão separa os pares [7A, 3B] e [9C, 1D] e depois os itens isolados.
- A comparação 1 reúne o primeiro par na ordem [3B, 7A]. Depois da cópia de retorno, o vetor é [3B, 7A, 9C, 1D].
- A comparação 2 reúne o segundo par na ordem [1D, 9C]. O vetor é [3B, 7A, 1D, 9C].
- Na união final, a comparação 3 escolhe 1D antes de 3B. O prefixo preenchido no auxiliar é [1D].
- A comparação 4 escolhe 3B antes de 9C. O prefixo do auxiliar passa a ser [1D, 3B].
- A comparação 5 escolhe 7A antes de 9C. O prefixo passa a ser [1D, 3B, 7A]; depois, a sobra 9C é copiada sem outra comparação.
- A cópia de retorno deixa o vetor final [1D, 3B, 7A, 9C]. Foram cinco comparações e dezesseis movimentos: oito nas uniões dos pares e oito na união final.


**Fonte literal: src/ordenacao.c · linhas 139–156.**

<!-- fonte:src/ordenacao.c:139:156 -->
```c
static int partition(unsigned char *v, int p, int r, size_t bytes,
                     Comparador cmp, void *ctx, Metricas *m,
                     unsigned char *pivo, unsigned char *tmp)
{
    int i = p - 1, j;
    memcpy(pivo, v + (size_t)r * bytes, bytes);
    m->movimentos++;
    for (j = p; j < r; j++) {
        /* [p,i] <= pivo; [i+1,j-1] > pivo; [j,r-1] ainda nao examinado. */
        m->comparacoes++;
        if (cmp(v + (size_t)j * bytes, pivo, ctx) <= 0) {
            i++;
            trocar(v + (size_t)i * bytes, v + (size_t)j * bytes, tmp, bytes, m);
        }
    }
    trocar(v + (size_t)(i + 1) * bytes, v + (size_t)r * bytes, tmp, bytes, m);
    return i + 1;
}
```


**Como ler partition, por blocos:**

- A declaração coloca i uma posição antes do intervalo. Isso representa uma região ainda vazia para os elementos menores ou iguais ao pivô.
- memcpy guarda o último elemento no buffer pivo. A cópia aumenta movimentos em uma unidade e preserva o pivô durante as trocas.
- O laço de j examina todos os itens anteriores ao pivô. Cada volta aumenta comparacoes antes de chamar cmp.
- Se o item for menor ou igual ao pivô, i avança e trocar coloca esse item na região correspondente. A função também conta a troca quando os dois índices são iguais.
- A troca depois do laço põe o pivô na posição definitiva i + 1. O return devolve esse índice para quick_rec dividir o problema.
- quick_rec chama a si mesma apenas para o lado menor e processa o maior com repetição. Isso limita a profundidade da pilha, mas não elimina o tempo quadrático no pior caso.

**Exemplo do Quick:** o vetor inicial é [7A, 3B, 9C, 1D], e o pivô é sempre o último item do intervalo.

- Na comparação 1, 7A é maior que o pivô 1D. Não há troca, e o vetor continua [7A, 3B, 9C, 1D].
- Na comparação 2, 3B também é maior que 1D. O vetor continua [7A, 3B, 9C, 1D].
- Na comparação 3, 9C é maior que 1D. O vetor ainda é [7A, 3B, 9C, 1D].
- A troca de encerramento da primeira partição coloca 1D no começo. O vetor passa a ser [1D, 3B, 9C, 7A]. Essa troca não acrescenta comparação.
- O próximo intervalo é [3B, 9C, 7A], com pivô 7A. Na comparação 4, 3B é menor que 7A. A troca é da posição com ela mesma, então o vetor continua [1D, 3B, 9C, 7A], mas os três movimentos são contados.
- Na comparação 5, 9C é maior que 7A. O vetor continua [1D, 3B, 9C, 7A].
- A troca final põe 7A antes de 9C. O vetor final é [1D, 3B, 7A, 9C]. O total é de cinco comparações, três trocas contadas e duas cópias de pivô: onze movimentos.

Se os quatro valores já estivessem ordenados, esta escolha de pivô faria o Quick usar seis comparações, a mesma quantidade usada pelo Bubble.

**Estabilidade e auditoria:** se apenas o número for comparado, as fichas [2A, 2B] empatam. Uma ordenação estável mantém A antes de B. Bubble e Merge oferecem essa garantia; Quick não. Incluir o identificador na chave de desempate é outra decisão e não transforma o Quick em algoritmo estável. esta_ordenado devolve -1 para ordem correta, -2 para argumento inválido ou o índice esquerdo da primeira inversão. conferir_integridade verifica quantidade, identificadores únicos e todos os campos. Para até 9999 fichas, essa conferência custa O(n²) com auxiliar O(1); acima desse limite, usa um índice por identificador, com custo O(n + MAX_REGISTROS).

**Memória e custo:** considerando constantes o tamanho do item e o custo do comparador, Bubble custa O(n²), Merge custa O(n log n) e Quick custa O(n log n) em média, mas O(n²) no pior caso. O Bubble reserva O(b) bytes auxiliares; Merge reserva O(n * b), além da pilha O(log n); Quick reserva O(b), além da pilha O(log n). As funções liberam seus auxiliares, mas não o vetor emprestado. Uma entrada vazia permite vetor NULL, porém as métricas, o comparador e o tamanho em bytes ainda precisam ser válidos.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### comparar_registros


**Fonte literal: src/ordenacao.h · linhas 19–19.**

<!-- fonte:src/ordenacao.h:19:19 -->
```c
int comparar_registros(const void *a, const void *b, void *contexto);
```

**Parâmetros:** a: primeiro item ou árvore consultada; b: segundo item; contexto: dados auxiliares fornecidos ao comparador/callback.

**Contrato do header:** Compara registros pelo criterio 1..4 em *contexto; NULL usa 4. O(1). Contexto nao NULL deve apontar para int valido de 1 a 4.

**Implementação:** Compara dois Registro validos; contexto int 1..4 ou NULL=4. O(1).

### bubble_sort


**Fonte literal: src/ordenacao.h · linhas 27–27.**

<!-- fonte:src/ordenacao.h:27:27 -->
```c
int bubble_sort(void *v, int n, size_t bytes, Comparador cmp, void *ctx, Metricas *m);
```

**Parâmetros:** v: vetor emprestado ou índice do vértice, conforme tipo; n: quantidade usada; bytes: sizeof de cada elemento; cmp: callback que devolve sinal da comparação; ctx: contexto passado sem alteração ao comparador; m: minuto ou métricas, conforme o tipo mostrado.

**Contrato do header:** Bubble generico; v contem n elementos de bytes bytes. Todos os sorts: 0<=n<=MAX_REGISTROS, bytes>0, cmp e m obrigatorios; v pode ser NULL so se n=0. Retornam 1 sucesso, 0 invalido/memoria. Metricas zeradas por chamada; falha de clock retorna tempo_ms=-1. Comparacoes contam chamadas de cmp; movimentos contam copias de elementos inteiros, troca=3 e copia do pivo=1. Copia inicial/verificacao excluidas. Bubble: O(n^2) tempo, O(bytes) auxiliar, estavel.

**Implementação:** Bubble generico: parametros/retorno no .h. O(n^2), auxiliar O(bytes).

### merge_sort


**Fonte literal: src/ordenacao.h · linhas 30–30.**

<!-- fonte:src/ordenacao.h:30:30 -->
```c
int merge_sort(void *v, int n, size_t bytes, Comparador cmp, void *ctx, Metricas *m);
```

**Parâmetros:** v: vetor emprestado ou índice do vértice, conforme tipo; n: quantidade usada; bytes: sizeof de cada elemento; cmp: callback que devolve sinal da comparação; ctx: contexto passado sem alteração ao comparador; m: minuto ou métricas, conforme o tipo mostrado.

**Contrato do header:** Mesmos parametros/retorno; O(n log n) tempo, O(n*bytes+log n) memoria. Aloca auxiliar uma vez antes de alterar v; estavel.

**Implementação:** Interface MERGE-SORT; parametros/retorno no .h. O(n log n), O(n*bytes).

### quick_sort


**Fonte literal: src/ordenacao.h · linhas 35–35.**

<!-- fonte:src/ordenacao.h:35:35 -->
```c
int quick_sort(void *v, int n, size_t bytes, Comparador cmp, void *ctx, Metricas *m);
```

**Parâmetros:** v: vetor emprestado ou índice do vértice, conforme tipo; n: quantidade usada; bytes: sizeof de cada elemento; cmp: callback que devolve sinal da comparação; ctx: contexto passado sem alteração ao comparador; m: minuto ou métricas, conforme o tipo mostrado.

**Contrato do header:** Mesmos parametros/retorno; Lomuto ultimo pivo. O(n log n) medio, O(n^2) pior; pilha O(log n) em todos os casos, auxiliar O(bytes). Nao estavel. Recursa apenas no menor lado para limitar a pilha O(log n); o outro lado e uma cauda iterativa, sem mudar PARTITION nem as metricas.

**Implementação:** Interface QUICKSORT; parametros/retorno no .h. Custos descritos acima.

### ordenar_registros


**Fonte literal: src/ordenacao.h · linhas 38–38.**

<!-- fonte:src/ordenacao.h:38:38 -->
```c
int ordenar_registros(Registro *v, int n, int algoritmo, int criterio, Metricas *m);
```

**Parâmetros:** v: vetor emprestado ou índice do vértice, conforme tipo; n: quantidade usada; algoritmo: 1 Bubble,2 Merge,3 Quick (4 todos somente na API); criterio: 1 zona,2 seção composta,3 horário composto,4 ID composto; m: minuto ou métricas, conforme o tipo mostrado.

**Contrato do header:** Ordena Registro com algoritmo 1=Bubble/2=Merge/3=Quick e criterio 1..4. Retorna 1/0; mesmos custos dos algoritmos acima.

**Implementação:** Adaptador de registros: algoritmo 1..3, criterio 1..4; retorna 1/0. Custos da rotina selecionada; original deve ser copiado pelo chamador.

### esta_ordenado


**Fonte literal: src/ordenacao.h · linhas 41–41.**

<!-- fonte:src/ordenacao.h:41:41 -->
```c
int esta_ordenado(const Registro *v, int n, int criterio);
```

**Parâmetros:** v: vetor emprestado ou índice do vértice, conforme tipo; n: quantidade usada; criterio: 1 zona,2 seção composta,3 horário composto,4 ID composto.

**Contrato do header:** Retorna indice esquerdo do primeiro par invertido; -1 ordenado (inclui n=0/1), -2 parametros invalidos. O(n), espaco O(1).

**Implementação:** Primeiro indice esquerdo de par invertido; -1 ordenado, -2 invalido. O(n).

### conferir_integridade


**Fonte literal: src/ordenacao.h · linhas 45–45.**

<!-- fonte:src/ordenacao.h:45:45 -->
```c
int conferir_integridade(const Registro *antes, int n, const Registro *depois, int qtd);
```

**Parâmetros:** antes: vetor original preservado; n: quantidade usada; depois: vetor a auditar; qtd: quantidade do vetor/caminho.

**Contrato do header:** Confere tamanhos, IDs unicos e todos os campos preservados, em qualquer ordem. 1 confere; 0 sumiu/duplicou/alterou/invalido. Ate 9999: O(n^2)/O(1); acima: indice por ID, O(n+MAX_REGISTROS) tempo e O(MAX_REGISTROS) espaco.

**Implementação:** Valida permutacao completa: O(n^2)/O(1) ate 9999; acima usa indice linear. Duplicatas no antes tambem sao erro, nao um lote valido a preservar.


# 04. Pilha — pilha

**Arquivos cobertos:** src/pilha.h, src/pilha.c.

## Estruturas: declaração e campos

### Pilha


**Fonte literal: src/pilha.c · linhas 6–6.**

<!-- fonte:src/pilha.c:6:6 -->
```c
struct Pilha { int *itens; size_t n, cap, max; };
```

- **itens:** Aponta para o vetor dinâmico de inteiros da pilha. Os elementos usados ocupam os índices de zero até n menos um.

- **n:** Conta os inteiros atualmente empilhados. Quando n é maior que zero, o topo está no índice n menos um.

- **cap:** Informa quantas posições estão alocadas no vetor. pilha_push aumenta essa capacidade quando precisa de mais espaço.

- **max:** Registra a maior quantidade de elementos que esta pilha já teve. Retirar um elemento não diminui esse recorde.

## Objetivo e exemplo LIFO

O header apresenta Pilha como um tipo opaco: quem usa as funções não acessa diretamente seus campos. pilha_push coloca um inteiro no topo; pilha_pop retira o inteiro do topo. pilha_topo apenas consulta esse valor. Já pilha_consultar com índice zero consulta a base, não o topo.

**Exemplo da pilha, da base para o topo:**

- pilha_criar(2) produz uma pilha vazia: o conteúdo usado é [], n vale 0 e cap vale 2.
- pilha_push com o valor 10 deixa o conteúdo [10], com n igual a 1 e cap igual a 2.
- pilha_push com o valor 20 deixa o conteúdo [10, 20], com n igual a 2 e cap igual a 2.
- pilha_push com o valor 30 amplia a capacidade. O conteúdo passa a ser [10, 20, 30], n vale 3 e cap vale 4.
- pilha_topo informa 30 sem remover nada. O conteúdo, n e cap permanecem iguais.
- pilha_pop informa 30 e deixa [10, 20], com n igual a 2 e cap igual a 4. O campo max continua valendo 3, pois registra o recorde de ocupação.
- Mais duas chamadas a pilha_pop deixam [], com n igual a 0 e cap igual a 4. Outra tentativa falha sem escrever no destino. Só use uma saída quando a função confirmar sucesso.


**Fonte literal: src/pilha.c · linhas 33–50.**

<!-- fonte:src/pilha.c:33:50 -->
```c
int pilha_push(Pilha *p, int valor)
{
    if (p == NULL) return 0;
    if (p->n == p->cap) {
        size_t limite = (size_t)-1 / sizeof *p->itens;
        size_t nova;
        int *v;
        if (p->cap == limite) return 0;
        nova = p->cap > limite / 2 ? limite : p->cap * 2;
        v = realloc(p->itens, nova * sizeof *v);
        if (v == NULL) return 0;
        p->itens = v;
        p->cap = nova;
    }
    p->itens[p->n++] = valor;
    if (p->n > p->max) p->max = p->n;
    return 1;
}
```


**Como ler pilha_push, por blocos:**

- O primeiro if recusa uma pilha NULL. O teste seguinte verifica se n alcançou cap e, portanto, não há vaga para o novo inteiro.
- O cálculo de limite impede que o tamanho em bytes ultrapasse o que size_t consegue representar. A variável nova recebe o dobro da capacidade, ou o limite quando dobrar não for seguro.
- realloc tenta ampliar o vetor e guarda a resposta no ponteiro temporário v. Se falhar, a função devolve zero e preserva o vetor antigo.
- Depois do sucesso, itens e cap recebem os novos valores. A atribuição com n++ escreve o inteiro na primeira vaga e só então aumenta n.
- O último teste atualiza max se a ocupação atual for um novo recorde. A função devolve sucesso. Retirar itens depois não reduz a capacidade nem esse recorde.

**Memória e custo:** pilha_destruir libera o descritor e o vetor de inteiros. pilha_push custa O(1) amortizado, mas uma ampliação isolada pode custar O(n). pilha_pop e as consultas custam O(1). Um crescimento pode mudar o endereço do vetor, por isso não se deve guardar um endereço de item esperando que continue válido depois de realloc.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### pilha_criar


**Fonte literal: src/pilha.h · linhas 8–8.**

<!-- fonte:src/pilha.h:8:8 -->
```c
Pilha *pilha_criar(size_t cap);
```

**Parâmetros:** cap: capacidade de vetor/buffer em unidades do tipo.

**Contrato do header:** Cria vazia; cap=0 usa 4; retorna dono ou NULL. O(1), espaco O(cap).

**Implementação:** Aloca vetor de cap inteiros (0 vira 4). Retorna pilha/NULL; O(1), O(cap).

### pilha_destruir


**Fonte literal: src/pilha.h · linhas 10–10.**

<!-- fonte:src/pilha.h:10:10 -->
```c
void pilha_destruir(Pilha *p);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura).

**Contrato do header:** Libera p; aceita NULL; sem retorno. O(1).

**Implementação:** Libera vetor e descritor; NULL permitido. Sem retorno; O(1).

### pilha_push


**Fonte literal: src/pilha.h · linhas 12–12.**

<!-- fonte:src/pilha.h:12:12 -->
```c
int pilha_push(Pilha *p, int valor);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura); valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Empilha valor; 1 sucesso/0 memoria ou NULL. O(1) amortizado, O(n) pior.

**Implementação:** Empilha valor; retorna 1 ou 0 sem modificar em falha. O(1) amortizado/O(n) pior; duplicacao geometrica de capacidade.

### pilha_pop


**Fonte literal: src/pilha.h · linhas 15–15.**

<!-- fonte:src/pilha.h:15:15 -->
```c
int pilha_pop(Pilha *p, int *valor);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura); valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Retira topo para *valor; NULL/vazia/saida NULL: 0, sem alterar. Sucesso 1. O(1).

**Implementação:** Remove ultimo para *valor; 0 em underflow/NULL, 1 sucesso. O(1).

### pilha_topo


**Fonte literal: src/pilha.h · linhas 17–17.**

<!-- fonte:src/pilha.h:17:17 -->
```c
int pilha_topo(const Pilha *p, int *valor);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura); valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Consulta topo sem remover; retorno 1/0 como pop. O(1).

**Implementação:** Consulta sem alterar p; 1 sucesso/0 vazio ou NULL. O(1).

### pilha_vazia


**Fonte literal: src/pilha.h · linhas 19–19.**

<!-- fonte:src/pilha.h:19:19 -->
```c
int pilha_vazia(const Pilha *p);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura).

**Contrato do header:** Retorna 1 se vazia ou NULL; senao 0. O(1).

**Implementação:** Retorna predicado de vazio; NULL equivale a vazio. O(1).

### pilha_tamanho


**Fonte literal: src/pilha.h · linhas 21–21.**

<!-- fonte:src/pilha.h:21:21 -->
```c
size_t pilha_tamanho(const Pilha *p);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura).

**Contrato do header:** Numero atual de itens; NULL retorna 0. O(1).

**Implementação:** Retorna ocupacao atual, ou 0 para NULL. O(1).

### pilha_tamanho_max


**Fonte literal: src/pilha.h · linhas 23–23.**

<!-- fonte:src/pilha.h:23:23 -->
```c
size_t pilha_tamanho_max(const Pilha *p);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura).

**Contrato do header:** Maior ocupacao desde criar; nao diminui com pop. NULL=0. O(1).

**Implementação:** Retorna pico historico, ou 0 para NULL. O(1).

### pilha_consultar


**Fonte literal: src/pilha.h · linhas 26–26.**

<!-- fonte:src/pilha.h:26:26 -->
```c
int pilha_consultar(const Pilha *p, size_t indice, int *valor);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura); indice: posição lógica, começando em zero; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Consulta indice (0=base), sem remover; 1/0, O(1). Permite mostrar/copiar a pilha preservando o topo.

**Implementação:** Consulta indice a partir da base; 1 sucesso/0 invalido, O(1).


# 05. Fila circular — fila

**Arquivos cobertos:** src/fila.h, src/fila.c.

## Estruturas: declaração e campos

### Fila


**Fonte literal: src/fila.c · linhas 6–6.**

<!-- fonte:src/fila.c:6:6 -->
```c
struct Fila { int *itens; size_t inicio, n, cap, max; };
```

- **itens:** Aponta para o vetor dinâmico de inteiros da fila circular. A ordem física desse vetor pode ser diferente da ordem de atendimento.

- **inicio:** Guarda o índice físico do primeiro elemento da fila dentro de itens. Não é um ponteiro para nó. O índice de um elemento lógico i é calculado por (inicio + i) % cap.

- **n:** Conta quantos inteiros estão esperando na fila. O valor zero indica uma fila vazia; n igual a cap indica que todas as vagas estão ocupadas.

- **cap:** Informa quantas posições estão alocadas no vetor circular. Ao crescer, a fila copia seus elementos na ordem de atendimento para um vetor maior.

- **max:** Registra a maior quantidade de elementos que esta fila já teve. fila_dequeue não reduz esse recorde.

## Objetivo e exemplo circular

Uma fila atende os elementos na ordem em que chegaram. fila_enqueue acrescenta um inteiro ao final, enquanto fila_dequeue retira o inteiro que está na frente. O vetor é circular: depois de alcançar a última posição física, a inserção pode continuar na posição zero. A expressão (inicio + i) % cap localiza o elemento lógico i. O campo n permite distinguir uma fila cheia de uma fila vazia, sem desperdiçar uma vaga.

**Exemplo da fila circular:** em cada passo, mostramos o vetor físico, a ordem de atendimento e os campos de controle. A palavra livre marca uma posição ainda não usada; ela não é um inteiro escrito pelo programa.

- **Passo 1 — criar:** fila_criar(3) reserva o vetor [livre, livre, livre]. A ordem de atendimento é []; inicio vale 0, n vale 0 e cap vale 3.
- **Passo 2 — inserir 10:** fila_enqueue coloca 10 na posição zero. O vetor é [10, livre, livre] e a ordem é [10]; inicio vale 0, n vale 1 e cap vale 3.
- **Passo 3 — inserir 20:** fila_enqueue usa a posição um. O vetor é [10, 20, livre] e a ordem é [10, 20]; inicio vale 0, n vale 2 e cap vale 3.
- **Passo 4 — inserir 30:** fila_enqueue usa a posição dois. O vetor é [10, 20, 30] e a ordem é [10, 20, 30]; inicio vale 0, n vale 3 e cap vale 3. A fila está cheia.
- **Passo 5 — retirar:** fila_dequeue devolve 10. O vetor físico ainda contém [10, 20, 30], mas o primeiro valor já não pertence à fila. A ordem é [20, 30]; inicio vale 1, n vale 2 e cap vale 3.
- **Passo 6 — inserir 40:** fila_enqueue calcula (1 + 2) % 3, que resulta no índice zero. O vetor fica [40, 20, 30], mas a ordem é [20, 30, 40]; inicio vale 1, n vale 3 e cap vale 3. A fila deu a volta.
- **Passo 7 — inserir 50:** como não há vaga, crescer copia os inteiros na ordem de atendimento para um vetor maior. Após a inserção, o vetor é [20, 30, 40, 50, livre, livre] e a ordem é [20, 30, 40, 50]; inicio vale 0, n vale 4 e cap vale 6.


**Fonte literal: src/fila.c · linhas 33–48.**

<!-- fonte:src/fila.c:33:48 -->
```c
static int crescer(Fila *f)
{
    size_t i, limite = (size_t)-1 / sizeof *f->itens, nova;
    int *v;
    if (f->cap == limite) return 0;
    nova = f->cap > limite / 2 ? limite : f->cap * 2;
    v = malloc(nova * sizeof *v);
    if (v == NULL) return 0;
    for (i = 0; i < f->n; i++)
        v[i] = f->itens[(f->inicio + i) % f->cap];
    free(f->itens);
    f->itens = v;
    f->inicio = 0;
    f->cap = nova;
    return 1;
}
```


**Como ler crescer, por blocos:**

- A primeira declaração prepara o índice de cópia, o limite de alocação e a nova capacidade. O teste de limite recusa um crescimento que não pode ser representado com segurança.
- A atribuição a nova tenta dobrar a capacidade, sem ultrapassar o limite. malloc reserva outro vetor, e o if seguinte devolve falha se não houver memória. Até aqui a fila antiga não mudou.
- O laço copia cada elemento usando (inicio + i) % cap. Dessa forma, a primeira posição do vetor novo recebe a frente da fila, mesmo que ela estivesse no meio do vetor antigo.
- Somente depois da cópia, free libera o vetor antigo. As atribuições finais publicam o vetor novo, colocam inicio em zero e atualizam cap.
- A função devolve sucesso. Usar apenas realloc não reorganizaria automaticamente os elementos de uma fila que já deu a volta.


**Fonte literal: src/fila.c · linhas 62–70.**

<!-- fonte:src/fila.c:62:70 -->
```c
int fila_dequeue(Fila *f, int *valor)
{
    if (f == NULL || f->n == 0 || valor == NULL) return 0;
    *valor = f->itens[f->inicio];
    f->inicio = (f->inicio + 1) % f->cap; /* Volta ao zero ao atingir o fim. */
    f->n--;
    if (f->n == 0) f->inicio = 0;
    return 1;
}
```


**Como ler fila_dequeue, por blocos:**

- O primeiro if verifica se a fila existe, se há um elemento e se o endereço de saída é válido. Se alguma condição falhar, devolve zero sem alterar a fila nem o destino.
- A atribuição a *valor entrega o inteiro que está em itens[inicio]. Ela lê a frente antes de atualizar os campos de controle.
- A expressão (inicio + 1) % cap avança a frente e permite voltar ao índice zero. Em seguida, n diminui em uma unidade.
- Se a fila ficou vazia, inicio volta a zero para manter uma representação padronizada. Por fim, return 1 informa que a retirada foi aceita.

**Memória e custo:** fila_destruir libera o descritor e o vetor. fila_enqueue custa O(1) amortizado, ou O(n) em uma ampliação; fila_dequeue e as consultas custam O(1). Quando usada pela BFS, a fila guarda índices inteiros. Os nós da busca pertencem ao resultado da busca, não à fila.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### fila_criar


**Fonte literal: src/fila.h · linhas 8–8.**

<!-- fonte:src/fila.h:8:8 -->
```c
Fila *fila_criar(size_t cap);
```

**Parâmetros:** cap: capacidade de vetor/buffer em unidades do tipo.

**Contrato do header:** Cria vazia, cap=0 usa 4; retorna dono/NULL. O(1), espaco O(cap).

**Implementação:** Cria vetor cap (0 vira 4), retorna dono/NULL. O(1), espaco O(cap).

### fila_destruir


**Fonte literal: src/fila.h · linhas 10–10.**

<!-- fonte:src/fila.h:10:10 -->
```c
void fila_destruir(Fila *f);
```

**Parâmetros:** f: fila consultada/modificada.

**Contrato do header:** Libera f; aceita NULL. Sem retorno; O(1).

**Implementação:** Libera vetor/descritor; NULL permitido. Sem retorno; O(1).

### fila_enqueue


**Fonte literal: src/fila.h · linhas 12–12.**

<!-- fonte:src/fila.h:12:12 -->
```c
int fila_enqueue(Fila *f, int valor);
```

**Parâmetros:** f: fila consultada/modificada; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Poe valor no fim; 1 sucesso/0 erro sem alterar. O(1) amortizado/O(n) pior.

**Implementação:** Insere no fim, expandindo se preciso; 1/0. O(1) amortizado/O(n) pior.

### fila_dequeue


**Fonte literal: src/fila.h · linhas 14–14.**

<!-- fonte:src/fila.h:14:14 -->
```c
int fila_dequeue(Fila *f, int *valor);
```

**Parâmetros:** f: fila consultada/modificada; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Retira frente para *valor; 1 sucesso, 0 vazia/NULL (nao altera). O(1).

**Implementação:** Retira primeiro para *valor; falha nao altera fila nem saida. O(1).

### fila_frente


**Fonte literal: src/fila.h · linhas 16–16.**

<!-- fonte:src/fila.h:16:16 -->
```c
int fila_frente(const Fila *f, int *valor);
```

**Parâmetros:** f: fila consultada/modificada; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Consulta frente sem retirar; mesmos retornos de dequeue. O(1).

**Implementação:** Consulta primeiro sem remover; 1 sucesso/0 vazio ou NULL. O(1).

### fila_vazia


**Fonte literal: src/fila.h · linhas 18–18.**

<!-- fonte:src/fila.h:18:18 -->
```c
int fila_vazia(const Fila *f);
```

**Parâmetros:** f: fila consultada/modificada.

**Contrato do header:** Predicado de vazio; NULL retorna 1. O(1).

**Implementação:** Retorna se vazia; NULL equivale a vazia. O(1).

### fila_tamanho


**Fonte literal: src/fila.h · linhas 20–20.**

<!-- fonte:src/fila.h:20:20 -->
```c
size_t fila_tamanho(const Fila *f);
```

**Parâmetros:** f: fila consultada/modificada.

**Contrato do header:** Ocupacao atual; NULL retorna 0. O(1).

**Implementação:** Retorna quantidade atual ou 0 para NULL. O(1).

### fila_tamanho_max


**Fonte literal: src/fila.h · linhas 22–22.**

<!-- fonte:src/fila.h:22:22 -->
```c
size_t fila_tamanho_max(const Fila *f);
```

**Parâmetros:** f: fila consultada/modificada.

**Contrato do header:** Maior ocupacao historica desde criar; NULL retorna 0. O(1).

**Implementação:** Retorna pico historico ou 0 para NULL. O(1).

### fila_consultar


**Fonte literal: src/fila.h · linhas 25–25.**

<!-- fonte:src/fila.h:25:25 -->
```c
int fila_consultar(const Fila *f, size_t indice, int *valor);
```

**Parâmetros:** f: fila consultada/modificada; indice: posição lógica, começando em zero; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Consulta indice logico (0=frente), sem remover; 1/0, O(1). Util para visualizar e copiar uma fila sem mudar a ordem.

**Implementação:** Consulta indice logico em *valor; 1 sucesso/0 invalido, O(1).


# 06. Lista duplamente ligada — lista

**Arquivos cobertos:** src/lista.h, src/lista.c.

## Estruturas: declaração e campos

### No


**Fonte literal: src/lista.c · linhas 7–7.**

<!-- fonte:src/lista.c:7:7 -->
```c
typedef struct No { int valor; struct No *ant, *prox; } No;
```

- **valor:** Guarda o inteiro deste nó da lista duplamente ligada.

- **ant:** Aponta para o nó anterior da lista. É NULL quando este nó é o primeiro.

- **prox:** Aponta para o próximo nó da lista. É NULL quando este nó é o último.

### Lista


**Fonte literal: src/lista.c · linhas 8–8.**

<!-- fonte:src/lista.c:8:8 -->
```c
struct Lista { No *inicio, *fim; size_t n; };
```

- **inicio:** Aponta para o primeiro nó da lista. É NULL quando a lista está vazia.

- **fim:** Aponta para o último nó da lista. É NULL quando a lista está vazia. Esse ponteiro permite remover o último elemento sem percorrer todos os nós.

- **n:** Conta os nós que pertencem à lista. Cada inserção aceita aumenta esse número; cada remoção aceita o diminui.

## Objetivo e exemplo duplamente ligado

A lista duplamente ligada guarda um inteiro em cada nó e permite caminhar nos dois sentidos. Ela não usa um nó sentinela: o elo anterior do primeiro nó e o elo seguinte do último são NULL. Valores repetidos são permitidos. A função interna no_posicao começa pela ponta mais próxima da posição desejada, mas encontrar o meio ainda pode exigir O(n) passos.

**Exemplo de inserção e remoção:**

- lista_criar produz []. Os ponteiros inicio e fim são NULL, e n vale 0.
- lista_inserir_fim com 10 produz [10]. As duas pontas apontam para o nó que contém 10, e n vale 1.
- lista_inserir_fim com 30 produz [10, 30]. inicio aponta para 10, fim aponta para 30 e n vale 2.
- lista_inserir_posicao na posição 1, com valor 20, produz [10, 20, 30]. O novo nó aponta para os vizinhos 10 e 30; os elos desses vizinhos também são atualizados. As pontas não mudam, e n vale 3.
- lista_remover_posicao na posição 1 devolve 20 e produz [10, 30]. Os nós restantes passam a se ligar diretamente, e n volta a 2. O nó removido é liberado.
- Se as duas pontas forem retiradas depois, a lista ficará vazia: inicio e fim serão NULL, e n será 0. Já lista_remover_valor remove somente a primeira ocorrência do valor procurado.


**Fonte literal: src/lista.c · linhas 50–65.**

<!-- fonte:src/lista.c:50:65 -->
```c
int lista_inserir_posicao(Lista *l, size_t pos, int valor)
{
    No *direita, *esquerda, *novo;
    if (l == NULL || pos > l->n || l->n == (size_t)-1) return 0;
    direita = pos == l->n ? NULL : no_posicao(l, pos);
    esquerda = direita == NULL ? l->fim : direita->ant;
    novo = malloc(sizeof *novo);
    if (novo == NULL) return 0;
    novo->valor = valor;
    novo->ant = esquerda;
    novo->prox = direita;
    if (esquerda != NULL) esquerda->prox = novo; else l->inicio = novo;
    if (direita != NULL) direita->ant = novo; else l->fim = novo;
    l->n++;
    return 1;
}
```


**Como ler lista_inserir_posicao, por blocos:**

- O primeiro teste verifica se a lista existe e se a posição vai de zero até n. A posição n é permitida porque representa inserir no final.
- O código localiza o vizinho da direita e, a partir dele ou da ponta final, identifica o vizinho da esquerda.
- malloc reserva o novo nó. Se falhar, a função devolve zero antes de modificar qualquer elo da lista.
- As atribuições preenchem o valor e os ponteiros ant e prox do novo nó. Depois, o código liga o vizinho da esquerda ao novo nó, ou atualiza inicio se não houver esse vizinho.
- O mesmo cuidado é aplicado ao lado direito, atualizando fim quando necessário. Por último, n aumenta e a função devolve sucesso.


**Fonte literal: src/lista.c · linhas 81–89.**

<!-- fonte:src/lista.c:81:89 -->
```c
static int retirar(Lista *l, No *no, int *valor)
{
    *valor = no->valor;
    if (no->ant != NULL) no->ant->prox = no->prox; else l->inicio = no->prox;
    if (no->prox != NULL) no->prox->ant = no->ant; else l->fim = no->ant;
    free(no);
    l->n--;
    return 1;
}
```


**Como ler retirar, por blocos:**

- A primeira atribuição guarda no destino o inteiro que será removido. Isso precisa acontecer antes de liberar o nó.
- O primeiro par de alternativas liga o nó anterior ao seguinte, ou muda inicio se o nó removido era o primeiro.
- O segundo par liga o nó seguinte ao anterior, ou muda fim se o nó removido era o último.
- free libera o nó, n diminui e a função devolve sucesso. Os argumentos dessa ajudante já foram validados pelas funções públicas que a chamam.

**Memória e custo:** cada inserção aceita aloca um nó e cada remoção aceita o libera. lista_destruir guarda o próximo endereço antes de liberar o nó atual e percorre toda a lista em O(n). Operações nas pontas custam O(1); busca e acesso por posição podem custar O(n). lista_percorrer também executa o callback recebido para cada valor. Não altere a lista durante esse percurso nem use um nó depois de liberá-lo.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### lista_criar


**Fonte literal: src/lista.h · linhas 11–11.**

<!-- fonte:src/lista.h:11:11 -->
```c
Lista *lista_criar(void);
```

**Parâmetros:** nenhum.

**Contrato do header:** Cria vazia; retorna dono/NULL. O(1).

**Implementação:** Cria descritor vazio; retorna lista/NULL, O(1).

### lista_destruir


**Fonte literal: src/lista.h · linhas 13–13.**

<!-- fonte:src/lista.h:13:13 -->
```c
void lista_destruir(Lista *l);
```

**Parâmetros:** l: lista consultada/modificada.

**Contrato do header:** Libera todos os nos e descritor; NULL permitido. Sem retorno; O(n).

**Implementação:** Libera cada no antes do descritor; NULL permitido. O(n), sem retorno.

### lista_inserir_inicio


**Fonte literal: src/lista.h · linhas 15–15.**

<!-- fonte:src/lista.h:15:15 -->
```c
int lista_inserir_inicio(Lista *l, int valor);
```

**Parâmetros:** l: lista consultada/modificada; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Insere valor no inicio; 1 sucesso/0 NULL ou memoria. O(1).

**Implementação:** Insere no inicio; 1 sucesso/0 falha. O(1).

### lista_inserir_fim


**Fonte literal: src/lista.h · linhas 17–17.**

<!-- fonte:src/lista.h:17:17 -->
```c
int lista_inserir_fim(Lista *l, int valor);
```

**Parâmetros:** l: lista consultada/modificada; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Insere valor no fim; 1 sucesso/0 NULL ou memoria. O(1).

**Implementação:** Insere no fim; 1 sucesso/0 falha. O(1), nao percorre a lista.

### lista_inserir_posicao


**Fonte literal: src/lista.h · linhas 19–19.**

<!-- fonte:src/lista.h:19:19 -->
```c
int lista_inserir_posicao(Lista *l, size_t pos, int valor);
```

**Parâmetros:** l: lista consultada/modificada; pos: posição ou endereço para recebê-la; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Insere antes de pos; 0<=pos<=n (n significa fim). Retorna 1/0. O(n).

**Implementação:** Insere antes de pos (n significa fim); 1/0, erro deixa lista intacta. O(n) no meio, O(1) nas pontas; um no de memoria adicional.

### lista_remover_inicio


**Fonte literal: src/lista.h · linhas 21–21.**

<!-- fonte:src/lista.h:21:21 -->
```c
int lista_remover_inicio(Lista *l, int *valor);
```

**Parâmetros:** l: lista consultada/modificada; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Remove inicio para *valor; 1 sucesso/0 vazio ou NULL; nao altera em erro. O(1).

**Implementação:** Remove primeira ficha para *valor; 1/0, O(1).

### lista_remover_fim


**Fonte literal: src/lista.h · linhas 23–23.**

<!-- fonte:src/lista.h:23:23 -->
```c
int lista_remover_fim(Lista *l, int *valor);
```

**Parâmetros:** l: lista consultada/modificada; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Remove fim para *valor; mesmos retornos de remover_inicio. O(1).

**Implementação:** Remove ultima ficha para *valor; 1/0, O(1).

### lista_remover_posicao


**Fonte literal: src/lista.h · linhas 25–25.**

<!-- fonte:src/lista.h:25:25 -->
```c
int lista_remover_posicao(Lista *l, size_t pos, int *valor);
```

**Parâmetros:** l: lista consultada/modificada; pos: posição ou endereço para recebê-la; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Remove indice pos<n para *valor; retorna 1/0. O(n).

**Implementação:** Remove pos para *valor; 0 invalido sem alterar, 1 sucesso. O(n).

### lista_remover_valor


**Fonte literal: src/lista.h · linhas 27–27.**

<!-- fonte:src/lista.h:27:27 -->
```c
int lista_remover_valor(Lista *l, int valor);
```

**Parâmetros:** l: lista consultada/modificada; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Remove primeira ocorrencia de valor; 1 removeu/0 ausente ou NULL. O(n).

**Implementação:** Remove primeira ocorrencia de valor; 1 removeu/0 ausente. O(n).

### lista_buscar


**Fonte literal: src/lista.h · linhas 29–29.**

<!-- fonte:src/lista.h:29:29 -->
```c
int lista_buscar(const Lista *l, int valor, size_t *pos);
```

**Parâmetros:** l: lista consultada/modificada; valor: inteiro a inserir ou endereço para receber inteiro; pos: posição ou endereço para recebê-la.

**Contrato do header:** Busca primeira ocorrencia; 1 escreve *pos, 0 ausente/NULL sem alterar. O(n).

**Implementação:** Busca primeira ocorrencia e grava indice; 1 sucesso/0 ausente. O(n).

### lista_primeiro


**Fonte literal: src/lista.h · linhas 31–31.**

<!-- fonte:src/lista.h:31:31 -->
```c
int lista_primeiro(const Lista *l, int *valor);
```

**Parâmetros:** l: lista consultada/modificada; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Consulta primeiro sem remover; 1 sucesso/0 vazio ou NULL. O(1).

**Implementação:** Consulta inicio sem remover; retorna 1/0. O(1).

### lista_ultimo


**Fonte literal: src/lista.h · linhas 33–33.**

<!-- fonte:src/lista.h:33:33 -->
```c
int lista_ultimo(const Lista *l, int *valor);
```

**Parâmetros:** l: lista consultada/modificada; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Consulta ultimo sem remover; 1 sucesso/0 vazio ou NULL. O(1).

**Implementação:** Consulta fim sem remover; retorna 1/0. O(1).

### lista_tamanho


**Fonte literal: src/lista.h · linhas 35–35.**

<!-- fonte:src/lista.h:35:35 -->
```c
size_t lista_tamanho(const Lista *l);
```

**Parâmetros:** l: lista consultada/modificada.

**Contrato do header:** Quantidade atual, ou 0 para NULL. O(1).

**Implementação:** Retorna ocupacao atual, NULL equivale a zero. O(1).

### lista_percorrer


**Fonte literal: src/lista.h · linhas 38–38.**

<!-- fonte:src/lista.h:38:38 -->
```c
void lista_percorrer(const Lista *l, VisitarInteiro visitar, void *contexto);
```

**Parâmetros:** l: lista consultada/modificada; visitar: callback chamado para cada inteiro; contexto: dados auxiliares fornecidos ao comparador/callback.

**Contrato do header:** Visita em ordem do inicio ao fim, sem permitir mutacao da lista pelo callback. NULL nao faz nada; O(n * custo de visitar). Sem retorno.

**Implementação:** Chama visitar(valor,contexto) para cada no; nao modifica l. NULL e no-op; O(n*custo do callback), sem retorno.

### lista_imprimir


**Fonte literal: src/lista.h · linhas 40–40.**

<!-- fonte:src/lista.h:40:40 -->
```c
void lista_imprimir(const Lista *l, FILE *saida);
```

**Parâmetros:** l: lista consultada/modificada; saida: stream ou endereço de saída conforme tipo.

**Contrato do header:** Imprime valores na ordem e newline em saida; NULL nao imprime. O(n).

**Implementação:** Imprime a ordem em saida; NULL nao imprime. Sem retorno; O(n).


# 07. Central de triagem — triagem

**Arquivos cobertos:** src/triagem.h, src/triagem.c.

## Estruturas: declaração e campos

### SolucaoTriagem


**Fonte literal: src/triagem.h · linhas 47–53.**

<!-- fonte:src/triagem.h:47:53 -->
```c
typedef struct {
    int encontrou, n;
    AcaoTriagem acoes[12];
    int itens[12];
    long expandidos, gerados, podados;
    double tempo_ms;
} SolucaoTriagem;
```

- **encontrou:** Indica se a busca encontrou uma configuração que completa a custódia. Pode ser zero mesmo quando o cálculo terminou sem erro.

- **n:** Informa quantas ações fazem parte da solução encontrada. É a quantidade de posições válidas nos arrays acoes e itens, limitada a 12.

- **acoes:** Guarda, na ordem de execução, as ações necessárias para chegar à solução. Cada posição usa um valor do enum AcaoTriagem.

- **itens:** Guarda a evidência usada em cada ação da solução. itens[i] deve ser aplicado junto com acoes[i]. É um array fixo de 12 inteiros, não um vetor realocado.

- **expandidos:** Conta as configurações retiradas da fila da busca e examinadas, incluindo a configuração final quando ela é encontrada.

- **gerados:** Conta a configuração inicial e cada configuração sucessora criada antes da verificação de repetição.

- **podados:** Conta as configurações sucessoras descartadas porque sua chave já estava no conjunto de visitados.

- **tempo_ms:** Guarda o tempo total do cálculo da solução em milissegundos. O valor -1 indica relógio indisponível.

### Triagem


**Fonte literal: src/triagem.c · linhas 17–22.**

<!-- fonte:src/triagem.c:17:22 -->
```c
struct Triagem {
    Fila *entrada;
    Pilha *temporaria, *historico;
    Lista *custodia, *morto;
    int alvo[6], n;
};
```

- **entrada:** Aponta para a fila das evidências que ainda aguardam processamento. A criação coloca nela E1 até E6, nessa ordem.

- **temporaria:** Aponta para a pilha de evidências guardadas para depois. As regras da triagem permitem no máximo três evidências nessa pilha.

- **historico:** Aponta para a pilha dos movimentos já executados. Cada inteiro combina a ação e a evidência na forma acao * 10 + item, permitindo reconstruir a tentativa.

- **custodia:** Aponta para a lista de evidências aceitas na ordem correta. Seu conteúdo é sempre um prefixo da sequência alvo.

- **morto:** Aponta para a lista de evidências descartadas. Uma evidência que pertence ao alvo não pode entrar nessa lista.

- **alvo:** Guarda uma cópia da sequência que deve ser formada na custódia. O array comporta até seis identificadores distintos de evidência.

- **n:** Informa o comprimento da sequência alvo. Não conta a fila de entrada nem a quantidade de movimentos feitos.

### NoTriagem


**Fonte literal: src/triagem.c · linhas 208–212.**

<!-- fonte:src/triagem.c:208:212 -->
```c
typedef struct {
    Triagem *estado;
    int pai, item;
    AcaoTriagem acao;
} NoTriagem;
```

- **estado:** Aponta para uma configuração completa da triagem, possuída por este nó da busca. Essa configuração é independente das configurações dos outros nós.

- **pai:** Guarda o índice do nó que originou esta configuração. A raiz usa -1, pois não tem pai.

- **item:** Guarda a evidência usada para chegar a este nó. É lida ao reconstruir os movimentos da solução.

- **acao:** Guarda a ação que produziu esta configuração a partir do pai. A solução recupera essa ação junto com item.

## Objetivo e sete movimentos

A central de triagem organiza seis evidências, de E1 a E6. Uma fila mantém as que ainda serão processadas, uma pilha guarda temporariamente até três evidências e duas listas registram a custódia e os descartes. A custódia cresce apenas na ordem do alvo, porque triagem_pode recusa uma evidência fora de vez. O histórico permite reconstruir a tentativa para desfazer um movimento.

O enum associa VER a 0, ACEITAR a 1, GUARDAR a 2, RECUPERAR a 3, DESCARTAR a 4 e DESFAZER a 5. O histórico combina ação e evidência como acao * 10 + item. VER apenas consulta e não entra no histórico.

**Exemplo completo da fase 2:** o alvo é [E2, E4, E1, E6]. Nas listas abaixo, a pilha aparece da base para o topo.

- No início, a fila é [E1, E2, E3, E4, E5, E6], a pilha é [] e a custódia é [].
- Na opção 2, triagem_fazer guarda E1. A fila fica [E2, E3, E4, E5, E6], a pilha fica [E1] e a custódia continua [].
- Na opção 1, aceita E2. A fila fica [E3, E4, E5, E6], a pilha continua [E1] e a custódia fica [E2].
- Na opção 4, descarta E3. A fila fica [E4, E5, E6], a pilha continua [E1], a custódia continua [E2] e os descartes são [E3].
- Na opção 1, aceita E4. A fila fica [E5, E6], a pilha continua [E1] e a custódia fica [E2, E4].
- Na opção 3, recupera E1 do topo da pilha. A fila continua [E5, E6], a pilha fica [] e a custódia fica [E2, E4, E1].
- Na opção 4, descarta E5. A fila fica [E6], a pilha continua [], a custódia não muda e os descartes ficam [E3, E5].
- Na opção 1, aceita E6. A fila e a pilha ficam vazias, e a custódia é [E2, E4, E1, E6]. A sequência de opções foi 2, 1, 4, 1, 3, 4, 1. Os seis itens saíram da fila, e E1 exigiu um movimento adicional pela pilha: foram sete movimentos.


**Fonte literal: src/triagem.c · linhas 137–159.**

<!-- fonte:src/triagem.c:137:159 -->
```c
int triagem_fazer(Triagem *t, AcaoTriagem acao, int item, char *buf, size_t cap)
{
    Triagem *nova;
    size_t i, manter;
    if (!triagem_pode(t, acao, item, buf, cap)) return 0;
    if (acao == VER) return 1;
    nova = triagem_criar(t->alvo, t->n);
    if (nova == NULL) { mensagem(buf, cap, "Sem memoria; estado preservado."); return 0; }
    manter = pilha_tamanho(t->historico) - (acao == DESFAZER ? 1U : 0U);
    for (i = 0; i < manter; i++) {
        int codigo;
        pilha_consultar(t->historico, i, &codigo);
        if (!aplicar(nova, (AcaoTriagem)(codigo / 10), codigo % 10)) break;
    }
    if (i != manter || (acao != DESFAZER && !aplicar(nova, acao, item))) {
        triagem_destruir(nova);
        mensagem(buf, cap, "Sem memoria; estado preservado."); return 0;
    }
    { Triagem antiga = *t; *t = *nova; *nova = antiga; }
    triagem_destruir(nova);
    mensagem(buf, cap, acao == DESFAZER ? "Acao desfeita." : "Acao executada.");
    return 1;
}
```


**Como ler triagem_fazer, por blocos:**

- triagem_pode confere a ação antes de qualquer alteração. Se a ação for VER, a função termina com sucesso sem modificar as estruturas.
- triagem_criar monta em nova uma candidata vazia com o mesmo alvo e a entrada inicial. Se a criação falhar, a tentativa original permanece intacta.
- manter recebe a quantidade de ações que devem ser repetidas. Para DESFAZER, essa quantidade exclui a última ação do histórico.
- O laço consulta cada código antigo, separa ação e item e chama aplicar na candidata. Se uma operação falhar, a candidata é destruída, sem mudar a tentativa original.
- Quando tudo dá certo, as atribuições trocam os descritores. O ponteiro original passa a representar a candidata pronta, enquanto nova passa a conter os recursos antigos.
- triagem_destruir libera esses recursos antigos, e a mensagem confirma a operação. Desfazer significa reconstruir um prefixo do histórico, não inserir diretamente na frente da fila.


**Fonte literal: src/triagem.c · linhas 190–206.**

<!-- fonte:src/triagem.c:190:206 -->
```c
long triagem_chave(const Triagem *t)
{
    long chave = 1;
    size_t i;
    int valor;
    if (t == NULL) return -1;
    for (i = 0; i < fila_tamanho(t->entrada); i++) {
        fila_consultar(t->entrada,i,&valor); codificar_item(valor,&chave);
    }
    chave *= 7L;
    for (i = 0; i < pilha_tamanho(t->temporaria); i++) {
        pilha_consultar(t->temporaria,i,&valor); codificar_item(valor,&chave);
    }
    chave *= 7L; lista_percorrer(t->custodia,codificar_item,&chave);
    chave *= 7L; lista_percorrer(t->morto,codificar_item,&chave);
    return chave;
}
```


**Como ler triagem_chave, por blocos:**

- Uma entrada NULL devolve -1. Para uma triagem válida, a chave começa em 1, que funciona como marcador inicial.
- Cada laço acrescenta as evidências como dígitos de 1 a 6 em base 7. Multiplicar a chave por 7 abre espaço para o próximo dígito.
- Entre a fila, a pilha, a custódia e os descartes, uma multiplicação sem somar evidência acrescenta um separador zero. Assim, as fronteiras entre as quatro partes não se confundem.
- A pilha é lida da base para o topo. O alvo não entra na chave porque permanece fixo durante uma mesma busca; o histórico também não muda os sucessores que o Solver explora sem DESFAZER.

triagem_resolver usa uma fila de índices e uma árvore AVL para explorar as combinações permitidas. Ele considera quatro ações para as seis evidências e registra os estados antes de colocá-los na fila. A sequência de sete passos não está embutida como receita: é encontrada pela busca. Retornar 1 significa que o cálculo terminou; o campo encontrou informa se houve solução. Já triagem_sugerir oferece uma dica local e não promete o menor caminho.

**Memória e custo:** triagem_destruir libera todas as estruturas da tentativa. Cada candidato da BFS possui uma cópia profunda, e os candidatos repetidos são destruídos. triagem_fazer e triagem_copiar custam O(h * 6); triagem_chave percorre os seis itens. O custo do Solver é O(S * 24 * (h * 6 + log S)), com espaço O(S * (h + 6)) e histórico limitado a 12 ações. Mesmo com limites pequenos, uma alocação pode falhar e precisa ser tratada.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### triagem_criar


**Fonte literal: src/triagem.h · linhas 11–11.**

<!-- fonte:src/triagem.h:11:11 -->
```c
Triagem *triagem_criar(const int *alvo, int n);
```

**Parâmetros:** alvo: sequência desejada de evidências; n: quantidade usada.

**Contrato do header:** Cria entrada E1..E6 e copia alvo unico de IDs 1..6 (0<=n<=6). Retorna dono/NULL. O(6+n) tempo/espaco.

**Implementação:** Cria estruturas e copia alvo validado; retorna dono/NULL, O(6+n).

### triagem_destruir


**Fonte literal: src/triagem.h · linhas 13–13.**

<!-- fonte:src/triagem.h:13:13 -->
```c
void triagem_destruir(Triagem *t);
```

**Parâmetros:** t: triagem ou traço de saída conforme tipo.

**Contrato do header:** Libera toda a memoria; NULL permitido. O(6+h).

**Implementação:** Libera componentes inclusive em criacao parcial; aceita NULL, O(6+h).

### triagem_pode


**Fonte literal: src/triagem.h · linhas 17–17.**

<!-- fonte:src/triagem.h:17:17 -->
```c
int triagem_pode(const Triagem *t, AcaoTriagem acao, int item, char *buf, size_t cap);
```

**Parâmetros:** t: triagem ou traço de saída conforme tipo; acao: enum AcaoTriagem ou endereço de saída; item: evidência ou endereço para sugestão; buf: buffer opcional para mensagem; cap: capacidade de vetor/buffer em unidades do tipo.

**Contrato do header:** Valida sem alterar. item deve ser frente/topo para acoes de movimento; VER/DESFAZER ignoram item. Retorna 1/0 e motivo em buf de cap bytes, podendo buf ser NULL/cap=0. O(6).

**Implementação:** Checa acao e item sem efeitos colaterais; 1/0 com motivo. O(6).

### triagem_fazer


**Fonte literal: src/triagem.h · linhas 21–21.**

<!-- fonte:src/triagem.h:21:21 -->
```c
int triagem_fazer(Triagem *t, AcaoTriagem acao, int item, char *buf, size_t cap);
```

**Parâmetros:** t: triagem ou traço de saída conforme tipo; acao: enum AcaoTriagem ou endereço de saída; item: evidência ou endereço para sugestão; buf: buffer opcional para mensagem; cap: capacidade de vetor/buffer em unidades do tipo.

**Contrato do header:** Valida e executa atomicamente (inclusive falta de memoria). Retorna 1 sucesso/0 recusa com motivo. O(h*6), h<=12. VER nao entra no historico. DESFAZER reconstroi o prefixo anterior de acoes validas.

**Implementação:** Executa sobre copia reconstruida; so troca descritores ao concluir. Retorna 1/0 com motivo. O(h*6) tempo, O(h+6) auxiliar.

### triagem_concluida


**Fonte literal: src/triagem.h · linhas 23–23.**

<!-- fonte:src/triagem.h:23:23 -->
```c
int triagem_concluida(const Triagem *t);
```

**Parâmetros:** t: triagem ou traço de saída conforme tipo.

**Contrato do header:** Retorna 1 se custodia coincide integralmente com alvo, 0 senao/NULL. O(1).

**Implementação:** Compara comprimento com alvo; prefixo e garantido pela validacao. O(1).

### triagem_impasse


**Fonte literal: src/triagem.h · linhas 26–26.**

<!-- fonte:src/triagem.h:26:26 -->
```c
int triagem_impasse(const Triagem *t);
```

**Parâmetros:** t: triagem ou traço de saída conforme tipo.

**Contrato do header:** Retorna 1 se incompleta e nenhuma acao de progresso e possivel. Desfazer continua disponivel para recuperar tentativa; NULL=0. O(6).

**Implementação:** Detecta ausencia de progresso sem considerar DESFAZER. O(6), retorna 1/0.

### triagem_imprimir


**Fonte literal: src/triagem.h · linhas 28–28.**

<!-- fonte:src/triagem.h:28:28 -->
```c
void triagem_imprimir(const Triagem *t, FILE *saida);
```

**Parâmetros:** t: triagem ou traço de saída conforme tipo; saida: stream ou endereço de saída conforme tipo.

**Contrato do header:** Imprime fila, pilha, custodia, morto, historico e proximo alvo. O(6+h).

**Implementação:** Mostra estruturas alinhadas sem altera-las; O(6+h), memoria constante.

### triagem_consultar


**Fonte literal: src/triagem.h · linhas 33–33.**

<!-- fonte:src/triagem.h:33:33 -->
```c
void triagem_consultar(const Triagem *t, int *frente, int *topo, int *proxima);
```

**Parâmetros:** t: triagem ou traço de saída conforme tipo; frente: endereço opcional que recebe frente ou zero; topo: endereço opcional que recebe topo ou zero; proxima: endereço opcional que recebe próximo alvo ou zero.

**Contrato do header:** Consulta frente/topo/proxima para a interface, sem mover estruturas. Saidas opcionais: frente/topo=0 se vazios; proxima=0 se concluido. Triagem NULL zera todas as saidas fornecidas. Sem retorno; O(1), memoria constante.

**Implementação:** Le as pontas e o proximo alvo de t; saidas opcionais recebem 0 se ausentes. Sem retorno nem alteracao de t; O(1), usado pelo menu automatico.

### triagem_sugerir


**Fonte literal: src/triagem.h · linhas 37–37.**

<!-- fonte:src/triagem.h:37:37 -->
```c
int triagem_sugerir(const Triagem *t, AcaoTriagem *acao, int *item, char *buf, size_t cap);
```

**Parâmetros:** t: triagem ou traço de saída conforme tipo; acao: enum AcaoTriagem ou endereço de saída; item: evidência ou endereço para sugestão; buf: buffer opcional para mensagem; cap: capacidade de vetor/buffer em unidades do tipo.

**Contrato do header:** Calcula dica local consultando triagem_pode, nao uma solucao fixa. Grava acao/item opcionais e texto em buf/cap; 1 sugestao valida, 0 concluida/NULL/sem acao. Nao muda t; O(6), memoria constante.

**Implementação:** Consulta regras e prioriza recuperar, aceitar, descartar e guardar. Parametros de saida sao opcionais; 1 dica valida/0 fim ou erro, O(6). Dica e local, nao promete resolver todo alvo: impasse permite desfazer.

### triagem_copiar


**Fonte literal: src/triagem.h · linhas 40–40.**

<!-- fonte:src/triagem.h:40:40 -->
```c
Triagem *triagem_copiar(const Triagem *t);
```

**Parâmetros:** t: triagem ou traço de saída conforme tipo.

**Contrato do header:** Copia profunda por replay do historico de t; dono/NULL, O(h*6). A copia preserva alvo, configuracao e possibilidade de desfazer.

**Implementação:** Reconstroi t em memoria independente; dono/NULL, O(h*6). Historico ja validado e reaplicado pela mesma operacao interna do jogo.

### triagem_chave


**Fonte literal: src/triagem.h · linhas 46–46.**

<!-- fonte:src/triagem.h:46:46 -->
```c
long triagem_chave(const Triagem *t);
```

**Parâmetros:** t: triagem ou traço de saída conforme tipo.

**Contrato do header:** Codifica fila, pilha base->topo, custodia e morto em base 7, separados por zero, com sentinela inicial 1. Retorna chave positiva ou -1 (NULL). Alvo e constante do problema, historico nao afeta sucessores sem undo. Seis IDs e tres separadores: menos de 7^10, cabe em long de 32 bits. Tempo O(6), memoria O(1); ordens e limites das quatro partes preservados.

**Implementação:** Codifica quatro sequencias ordenadas de t; -1 se NULL, O(6). A sentinela impede que separadores iniciais sejam perdidos.

### triagem_resolver


**Fonte literal: src/triagem.h · linhas 58–58.**

<!-- fonte:src/triagem.h:58:58 -->
```c
int triagem_resolver(const Triagem *inicio, SolucaoTriagem *saida);
```

**Parâmetros:** inicio: triagem inicial emprestada; saida: stream ou endereço de saída conforme tipo.

**Contrato do header:** BFS real desde configuracao inicial emprestada, fila e AVL proprias. Saida recebe caminho minimo e metricas, sem alterar inicio; 1 calculou (encontrou=0 significa sem solucao), 0 argumento/memoria. Ignora undo/VER. O(S*24*(h*6+log S)), memoria O(S*(h+6)), h<=12; clock=-1 indisponivel.

**Implementação:** Explora por camadas com validacao publica unica; retorna 1 calculado, 0 erro, com caminho/metricas em saida. inicio e emprestado e imutavel. Cada estado descoberto entra uma vez na fila; O(S*24*(h*6+log S)).


# 08. Grafo de Verídia — grafo

**Arquivos cobertos:** src/grafo.h, src/grafo.c.

## Estruturas: declaração e campos

### Vizinho


**Fonte literal: src/grafo.h · linhas 10–10.**

<!-- fonte:src/grafo.h:10:10 -->
```c
typedef struct Vizinho { int vertice; struct Vizinho *prox; } Vizinho;
```

- **vertice:** Guarda o índice de um local adjacente ao local cuja lista contém este elo.

- **prox:** Aponta para o próximo elo da mesma lista de adjacência. É NULL no último vizinho.

### Vertice


**Fonte literal: src/grafo.h · linhas 11–15.**

<!-- fonte:src/grafo.h:11:15 -->
```c
typedef struct {
    char nome[64], letra[8];
    unsigned int pista_que_da, pista_exigida;
    Vizinho *vizinhos;
} Vertice;
```

- **nome:** Guarda o nome legível do local em até 63 caracteres, mais o terminador da string.

- **letra:** Guarda o rótulo curto e único do local, como A ou V00. Esse texto determina a ordem alfabética dos vizinhos.

- **pista_que_da:** Guarda a máscara de bits das pistas obtidas ao entrar neste local. Zero significa que ele não oferece pista.

- **pista_exigida:** Guarda a máscara de bits das pistas necessárias para entrar neste local. Zero significa que nenhuma pista é exigida.

- **vizinhos:** Aponta para o primeiro elo da lista de adjacência deste local. Cada elo informa outro local conectado a ele.

### Grafo


**Fonte literal: src/grafo.h · linhas 17–20.**

<!-- fonte:src/grafo.h:17:20 -->
```c
typedef struct {
    int n, arestas, inicio, destino, energia_inicial;
    Vertice vertices[NUM_MAX_VERTICES];
} Grafo;
```

- **n:** Informa quantos locais do array vertices estão em uso. O limite é NUM_MAX_VERTICES, definido como 100.

- **arestas:** Conta as ligações não dirigidas do mapa. Cada par de locais conectados conta uma vez, embora seja representado por dois elos.

- **inicio:** Guarda o índice do local em que a caminhada começa. Esse índice se refere ao array vertices.

- **destino:** Guarda o índice do local que representa o objetivo da caminhada. As regras de estado também verificam a pista de autenticação.

- **energia_inicial:** Informa quantos movimentos o jogador recebe ao começar uma caminhada neste mapa.

- **vertices:** É o array fixo com os dados e a lista de vizinhos de cada local. Somente as primeiras n posições estão em uso.

### Par


**Fonte literal: src/grafo.c · linhas 130–130.**

<!-- fonte:src/grafo.c:130:130 -->
```c
    typedef struct { int a, b; } Par;
```

- **a:** Guarda o índice de uma extremidade de uma aresta candidata durante a geração procedural do mapa.

- **b:** Guarda o índice da outra extremidade dessa mesma aresta candidata. O par é sorteado antes de se escolher quais ligações extras serão incluídas.

## Objetivo e mapa

O grafo representa os locais e as ligações de Verídia. Cada vértice reúne um nome, um rótulo e as regras de pistas do local. Sua lista de vizinhos informa para onde é possível tentar andar. Como as ligações são de mão dupla, cada aresta usa dois elos alocados, mas é contada apenas uma vez em arestas.

O mapa grande tem os locais de A até H e as ligações A-B, A-C, B-D, C-D, C-E, D-F, E-F, E-G, G-H e H-F. O local D exige SEQUENCIA e oferece AUTENTICACAO; E oferece SEQUENCIA; F exige AUTENTICACAO e é o destino. A caminhada começa em A com energia 8. O cenário pequeno usa A até F, as sete primeiras ligações e energia 6.


**Fonte literal: src/grafo.c · linhas 68–79.**

<!-- fonte:src/grafo.c:68:79 -->
```c
int grafo_ligar(Grafo *g, int a, int b)
{
    Vizinho *ab, *ba;
    if (g == NULL || a < 0 || b < 0 || a >= g->n || b >= g->n ||
        a == b || grafo_adjacente(g, a, b)) return 0;
    ab = malloc(sizeof *ab); ba = malloc(sizeof *ba);
    if (ab == NULL || ba == NULL) { free(ab); free(ba); return 0; }
    ab->vertice = b; ba->vertice = a;
    encaixar(g, a, ab); encaixar(g, b, ba);
    g->arestas++;
    return 1;
}
```


**Como ler grafo_ligar, por blocos:**

- O primeiro if confere o mapa e os índices. Também recusa ligar um local a ele mesmo ou repetir uma ligação existente.
- As chamadas a malloc reservam os dois elos, ab e ba. Se qualquer uma falhar, free libera o que foi reservado e a função retorna sem modificar o mapa.
- Cada elo recebe o índice da outra extremidade. encaixar inclui os elos nas duas listas em ordem de rótulo.
- O contador arestas aumenta uma vez, pois a ligação é única apesar dos dois elos. O retorno 1 confirma o sucesso. Para preservar a ordem das listas, os metadados dos locais precisam ser definidos antes da primeira ligação.

**Exemplo de construção do mapa:**

- grafo_criar(3) prepara os locais V00, V01 e V02. Ainda não há ligação, então arestas vale 0.
- grafo_ligar com os índices 0 e 2 deixa a lista de V00 com [V02]. O contador arestas passa a 1.
- grafo_ligar com 0 e 1 deixa a lista de V00 com [V01, V02], mesmo que V02 tenha sido incluído antes. O contador passa a 2.
- Repetir a ligação entre 0 e 1 é recusado. As listas e o contador permanecem iguais.

grafo_procedural monta primeiro uma cadeia de locais do índice zero ao índice n menos um. Um local interno sorteado oferece ambas as pistas; depois, o gerador escolhe ligações extras. A cadeia e a energia inicial de n menos um permitem passar pelo portador das pistas e chegar ao destino.

**Memória e custo:** grafo_criar aloca um descritor que contém o array de vértices. grafo_destruir libera os elos e depois o descritor. Definir metadados custa O(V); ligar dois locais custa O(grau(a) + grau(b)); conferir adjacência custa O(grau(a)). Destruir e imprimir percorrem O(V + E). A geração procedural tem limite conservador O(n³) e usa espaço auxiliar O(n²) para pares candidatos. Quem usa o módulo não deve editar os elos diretamente.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### grafo_criar


**Fonte literal: src/grafo.h · linhas 23–23.**

<!-- fonte:src/grafo.h:23:23 -->
```c
Grafo *grafo_criar(int n);
```

**Parâmetros:** n: quantidade usada.

**Contrato do header:** Cria n vertices 1..100, rotulados V00..; inicio 0, destino n-1, energia 8. Retorna dono/NULL; O(n) tempo, O(100) espaco.

**Implementação:** Cria n vertices com dados padrao; retorna dono/NULL. O(n), espaco O(100).

### grafo_definir_vertice


**Fonte literal: src/grafo.h · linhas 26–27.**

<!-- fonte:src/grafo.h:26:27 -->
```c
int grafo_definir_vertice(Grafo *g, int v, const char *letra, const char *nome,
                         unsigned int da, unsigned int exige);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; v: vetor emprestado ou índice do vértice, conforme tipo; letra: rótulo único do local; nome: nome legível; da: máscara de pistas dadas; exige: máscara de pistas exigidas.

**Contrato do header:** Define vertice antes de inserir qualquer aresta; rotulo unico nao vazio, nomes limitados aos buffers, bits apenas 1/2. 1/0, O(n).

**Implementação:** Define metadados antes das arestas, mantendo rotulos unicos. 1/0, O(V).

### grafo_ligar


**Fonte literal: src/grafo.h · linhas 30–30.**

<!-- fonte:src/grafo.h:30:30 -->
```c
int grafo_ligar(Grafo *g, int a, int b);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; a: primeiro item ou árvore consultada; b: segundo item.

**Contrato do header:** Insere ambos os sentidos em ordem de rotulo; recusa laco/repeticao. 1 sucesso/0 erro sem mudar g. O(grau(a)+grau(b)), dois nos novos.

**Implementação:** Liga dois vertices atomicamente; 1/0, O(grau(a)+grau(b)).

### grafo_adjacente


**Fonte literal: src/grafo.h · linhas 32–32.**

<!-- fonte:src/grafo.h:32:32 -->
```c
int grafo_adjacente(const Grafo *g, int a, int b);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; a: primeiro item ou árvore consultada; b: segundo item.

**Contrato do header:** Retorna 1 se ha aresta valida, senao 0. O(grau(a)).

**Implementação:** Testa aresta a-b; invalido retorna 0, O(grau(a)).

### grafo_destruir


**Fonte literal: src/grafo.h · linhas 34–34.**

<!-- fonte:src/grafo.h:34:34 -->
```c
void grafo_destruir(Grafo *g);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado.

**Contrato do header:** Libera todos os vizinhos e descritor; NULL permitido. O(V+E).

**Implementação:** Libera listas e grafo, NULL permitido; O(V+E).

### grafo_cenario


**Fonte literal: src/grafo.h · linhas 37–37.**

<!-- fonte:src/grafo.h:37:37 -->
```c
Grafo *grafo_cenario(int grande);
```

**Parâmetros:** grande: 0 cenário pequeno,1 grande.

**Contrato do header:** Constroi mapas da especificacao: grande=0 pequeno A..F energia 6; grande=1 A..H energia 8; outro valor NULL. O(V+E).

**Implementação:** Monta cenario fixo pequeno/grande; retorna dono/NULL. O(V+E).

### grafo_procedural


**Fonte literal: src/grafo.h · linhas 42–42.**

<!-- fonte:src/grafo.h:42:42 -->
```c
Grafo *grafo_procedural(int n, int m, unsigned long semente);
```

**Parâmetros:** n: quantidade usada; m: minuto ou métricas, conforme o tipo mostrado; semente: seed para reprodução.

**Contrato do header:** Conectado por cadeia 0..n-1, mais arestas sorteadas sem repeticao. 3<=n<=100; n-1<=m<=n(n-1)/2. Pista dupla em vertice interno sorteado, porta no destino exige ambas: cadeia sempre da solucao com energia n-1. Retorna dono/NULL. O(n^3) limite conservador, auxiliar O(n^2).

**Implementação:** Gera cadeia conectada e sorteia arestas extras por Fisher-Yates. Retorno dono/NULL; O(n^3) conservador por buscas nas listas.

### grafo_imprimir


**Fonte literal: src/grafo.h · linhas 44–44.**

<!-- fonte:src/grafo.h:44:44 -->
```c
void grafo_imprimir(const Grafo *g, FILE *saida);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; saida: stream ou endereço de saída conforme tipo.

**Contrato do header:** Imprime vertices, portas/pistas e vizinhos ordenados. NULL no-op; O(V+E).

**Implementação:** Imprime adjacencias em ordem lexical; NULL no-op. O(V+E).


# 09. Estado completo — estado

**Arquivos cobertos:** src/estado.h, src/estado.c.

## Estruturas: declaração e campos

### Estado


**Fonte literal: src/estado.h · linhas 8–8.**

<!-- fonte:src/estado.h:8:8 -->
```c
typedef struct { int posicao; unsigned int pistas; int energia; } Estado;
```

- **posicao:** Guarda o índice do local ocupado no mapa. O movimento aceito substitui esse índice pelo destino escolhido.

- **pistas:** Guarda as pistas já coletadas em uma máscara de bits: 1 representa SEQUENCIA, 2 representa AUTENTICACAO e 3 representa ambas.

- **energia:** Informa quantos movimentos ainda podem ser feitos. Cada movimento aceito consome uma unidade; a faixa codificável é de 0 a 99.

## Objetivo, bits e chave

Um estado descreve a situação inteira do jogador: onde ele está, quais pistas já reuniu e quantos movimentos ainda pode fazer. O bit 1 representa SEQUENCIA, o bit 2 representa AUTENTICACAO e o valor 3 representa as duas. A energia vai de 0 a 99. Não há um campo separado para cada porta, porque sua abertura depende das pistas. O operador |= acrescenta pistas sem apagar as anteriores; o operador & ajuda a testar uma exigência.


**Fonte literal: src/estado.c · linhas 27–32.**

<!-- fonte:src/estado.c:27:32 -->
```c
long chave_estado(Estado e)
{
    if (e.posicao < 0 || e.posicao >= 100 || e.energia < 0 ||
        e.energia > 99 || e.pistas > 3U) return -1;
    return ((long)e.pistas * 100L + e.energia) * 100L + e.posicao;
}
```


**Como ler chave_estado:** o if recusa posição, energia ou pistas fora das faixas codificáveis. O return combina os três campos em base 100, reservando duas casas para a energia e duas para a posição. O maior resultado permitido é 39999. Dentro dessas faixas, estados diferentes têm chaves diferentes. Isso não prova que o jogador consegue chegar a qualquer um deles: essa pergunta também depende do grafo e dos movimentos válidos.

- Para posição 2, pistas 0 e energia 5, a conta é ((0 * 100 + 5) * 100) + 2. A chave é 502.
- Para posição 2, pistas 1 e energia 5, a conta é ((1 * 100 + 5) * 100) + 2. A chave é 10502. O lugar e a energia são os mesmos, mas a pista muda as possibilidades futuras.


**Fonte literal: src/estado.c · linhas 63–73.**

<!-- fonte:src/estado.c:63:73 -->
```c
int aplicar_movimento(const Grafo *g, Estado e, int destino, Estado *saida,
                      char *buf, size_t cap)
{
    if (saida == NULL) { motivo(buf, cap, "Saida invalida."); return 0; }
    if (!movimento_valido(g, e, destino, buf, cap)) return 0;
    e.posicao = destino;
    e.energia--;
    e.pistas |= g->vertices[destino].pista_que_da;
    *saida = e;
    return 1;
}
```


**Como ler aplicar_movimento, por blocos:**

- O primeiro teste exige um endereço válido para receber o próximo estado. movimento_valido confere adjacência, pistas e energia usando a regra compartilhada com o jogo e as buscas.
- As três atribuições seguintes alteram apenas a cópia local e: mudam a posição, consomem uma unidade de energia e acrescentam a pista do destino.
- Só depois de todos os testes, *saida recebe o estado pronto. Assim, uma recusa não sobrescreve a saída. O retorno 1 confirma o movimento.

**Exemplo de caminhada:** cada passo mostra local, máscara de pistas e energia restante.

- No início, o jogador está em A, com pistas 0 e energia 8.
- Ao ir para C, fica em C, com pistas 0 e energia 7.
- Ao ir para E, coleta SEQUENCIA: fica em E, com pistas 1 e energia 6.
- Ao voltar para C, fica em C, com pistas 1 e energia 5. Esse estado é diferente da primeira visita a C.
- Ao entrar em D, coleta AUTENTICACAO: fica em D, com pistas 3 e energia 4.
- Ao chegar a F, fica com pistas 3 e energia 3. eh_objetivo confirma o destino com autenticação.

Tentar ir diretamente de A para D falha por falta de ligação. Tentar entrar em D a partir de C antes de visitar E falha por falta de pista. Com energia zero, um novo movimento também é recusado.

**Memória e custo:** o módulo usa cópias de valores e arrays temporários de tamanho fixo, sem malloc nem free. gerar_sucessores primeiro prepara os candidatos em um temporário e só depois os publica, evitando uma saída parcial se a capacidade for insuficiente. Validar um movimento custa O(grau). Gerar sucessores custa O(grau²), porque cada candidato passa novamente pela busca de adjacência. Calcular a chave e testar o objetivo custam O(1).


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### estado_valido


**Fonte literal: src/estado.h · linhas 10–10.**

<!-- fonte:src/estado.h:10:10 -->
```c
int estado_valido(const Grafo *g, Estado e);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; e: estado copiado por valor.

**Contrato do header:** Valida faixas e posicao existente em g; 1/0, O(1).

**Implementação:** Checa faixas codificaveis e vertice existente; 1/0, O(1).

### estado_inicial


**Fonte literal: src/estado.h · linhas 13–13.**

<!-- fonte:src/estado.h:13:13 -->
```c
int estado_inicial(const Grafo *g, Estado *saida);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; saida: stream ou endereço de saída conforme tipo.

**Contrato do header:** Cria estado inicial coletando pista de inicio; 1/0 em *saida, O(1). Recusa inicio trancado; nao altera saida em erro.

**Implementação:** Monta inicio, checando porta inicial; 1/0, O(1), saida intacta em erro.

### chave_estado


**Fonte literal: src/estado.h · linhas 17–17.**

<!-- fonte:src/estado.h:17:17 -->
```c
long chave_estado(Estado e);
```

**Parâmetros:** e: estado copiado por valor.

**Contrato do header:** Chave (pistas*100+energia)*100+posicao; -1 em faixa invalida. Base 100 generaliza a formula do design a 100 vertices sem colisao. Retorno long (maximo 39999), O(1).

**Implementação:** Codifica campos em bases fixas; -1 invalido, O(1).

### movimento_valido


**Fonte literal: src/estado.h · linhas 20–20.**

<!-- fonte:src/estado.h:20:20 -->
```c
int movimento_valido(const Grafo *g, Estado e, int destino, char *buf, size_t cap);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; e: estado copiado por valor; destino: buffer de saída ou índice do local de destino, conforme tipo; buf: buffer opcional para mensagem; cap: capacidade de vetor/buffer em unidades do tipo.

**Contrato do header:** UNICA regra de movimento para jogador/solver. 1/0 e motivo em buf/cap; NULL/0 permite ignorar motivo. Nao muda estado. O(grau(posicao)).

**Implementação:** Regra compartilhada por interface e buscas; 1/0, O(grau(origem)).

### aplicar_movimento


**Fonte literal: src/estado.h · linhas 23–24.**

<!-- fonte:src/estado.h:23:24 -->
```c
int aplicar_movimento(const Grafo *g, Estado e, int destino, Estado *saida,
                      char *buf, size_t cap);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; e: estado copiado por valor; destino: buffer de saída ou índice do local de destino, conforme tipo; saida: stream ou endereço de saída conforme tipo; buf: buffer opcional para mensagem; cap: capacidade de vetor/buffer em unidades do tipo.

**Contrato do header:** Valida, gasta uma energia e coleta pista em *saida; 1/0, saida intacta na falha. Mesma complexidade de movimento_valido.

**Implementação:** Revalida pela mesma regra, depois altera copia local; 1/0, O(grau).

### eh_objetivo


**Fonte literal: src/estado.h · linhas 26–26.**

<!-- fonte:src/estado.h:26:26 -->
```c
int eh_objetivo(const Grafo *g, Estado e);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; e: estado copiado por valor.

**Contrato do header:** Destino com AUTENTICACAO, estado valido: 1; senao 0. O(1).

**Implementação:** Objetivo exige AUTENTICACAO mesmo se grafo nao tiver porta. 1/0, O(1).

### gerar_sucessores


**Fonte literal: src/estado.h · linhas 30–30.**

<!-- fonte:src/estado.h:30:30 -->
```c
int gerar_sucessores(const Grafo *g, Estado e, Estado *saida, int cap);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; e: estado copiado por valor; saida: stream ou endereço de saída conforme tipo; cap: capacidade de vetor/buffer em unidades do tipo.

**Contrato do header:** Grava sucessores alfabeticos em saida de capacidade cap (ate 100). Retorna quantidade ou -1 invalido/espaco insuficiente; O(grau^2), pois cada aplicar chama a regra publica. Nao grava se cap insuficiente.

**Implementação:** Enumera adjacencias alfabeticas e aplica a unica regra. O(grau^2). Temporario fixo de 100 (nao VLA) preserva saida em capacidade invalida.


# 10. Árvore AVL — avl

**Arquivos cobertos:** src/avl.h, src/avl.c.

## Estruturas: declaração e campos

### NoAvl


**Fonte literal: src/avl.h · linhas 7–11.**

<!-- fonte:src/avl.h:7:11 -->
```c
typedef struct NoAvl {
    long chave;
    int dado, altura;
    struct NoAvl *esq, *dir;
} NoAvl;
```

- **chave:** Guarda o número que decide a posição deste nó na árvore. Chaves menores ficam à esquerda e chaves maiores ficam à direita.

- **dado:** Guarda um inteiro associado à chave. Inserir uma chave que já existe não substitui esse dado.

- **altura:** Guarda a altura deste nó, calculada como um mais a maior altura de seus filhos. Uma folha tem altura 1.

- **esq:** Aponta para a raiz da subárvore com chaves menores. É NULL quando não há filho esquerdo.

- **dir:** Aponta para a raiz da subárvore com chaves maiores. É NULL quando não há filho direito.

### Avl


**Fonte literal: src/avl.h · linhas 13–18.**

<!-- fonte:src/avl.h:13:18 -->
```c
typedef struct {
    NoAvl *raiz;
    size_t n;
    unsigned long rotacoes[4]; /* eventos por tipo; dupla conta um evento */
    FILE *log; /* emprestado: caller abre/fecha; NULL desliga mensagens */
} Avl;
```

- **raiz:** Aponta para o primeiro nó da árvore. É NULL enquanto a árvore não contém chaves.

- **n:** Conta as chaves distintas armazenadas. A inserção de uma chave repetida não aumenta esse número.

- **rotacoes:** Conta os eventos de rebalanceamento nas posições EE, DD, ED e DE, nessa ordem. Uma rotação dupla soma um evento na sua categoria.

- **log:** Aponta para um FILE emprestado que recebe as explicações dos giros. Pode ser NULL para não registrar mensagens; avl_destruir não fecha esse arquivo.

## Objetivo, invariantes e rotações

A árvore AVL mantém as chaves em ordem e evita ficar alta demais. Em cada nó, todas as chaves da esquerda são menores e todas as da direita são maiores. A altura de uma subárvore vazia é 0; a de uma folha é 1. O fator de equilíbrio é a altura da esquerda menos a altura da direita. Depois de uma inserção, as rotações mantêm esse fator entre -1 e 1 em todos os nós.

**Exemplo com 10, 20 e 30 — caso DD:**

- avl_inserir inclui 10. A raiz é 10, não há filhos e sua altura é 1.
- A inserção de 20 o coloca à direita de 10. A raiz continua 10, com altura 2; o nó 20 tem altura 1.
- Ao inserir 30 à direita de 20, o fator do nó 10 passa a -2. O ramo está pesado à direita da direita, por isso o caso recebe o nome DD.
- O giro à esquerda coloca 20 na raiz, com 10 à esquerda e 30 à direita. A raiz tem altura 2 e cada filho tem altura 1. O contador DD aumenta uma vez.

**Exemplo com 30, 10 e 20 — caso ED:**

- A inserção de 30 produz uma raiz sem filhos, com altura 1.
- A inserção de 10 coloca um filho à esquerda de 30. A raiz passa a ter altura 2.
- A inserção de 20 o coloca à direita de 10. Surge um cotovelo no ramo esquerdo de 30: esse é o caso esquerda-direita, ou ED.
- O primeiro giro é à esquerda no nó 10. Nesse passo intermediário, 30 ainda é a raiz, mas seu filho esquerdo passa a ser 20, que tem 10 à esquerda.
- O segundo giro é à direita no nó 30. O resultado é raiz 20, filho esquerdo 10 e filho direito 30. As alturas são 2, 1 e 1. O código conta um evento ED, e não dois eventos simples adicionais.


**Fonte literal: src/avl.c · linhas 26–32.**

<!-- fonte:src/avl.c:26:32 -->
```c
static NoAvl *esquerda(NoAvl *x)
{
    NoAvl *y = x->dir;
    x->dir = y->esq; y->esq = x;
    atualizar(x); atualizar(y);
    return y;
}
```


**Como ler esquerda, por blocos:**

- A primeira atribuição guarda em y o filho direito de x, que será a nova raiz do trecho. A função pressupõe que esse filho existe.
- A subárvore esquerda de y passa a ser o filho direito de x. Em seguida, x passa a ser o filho esquerdo de y. Essas duas ligações preservam a ordem das chaves.
- atualizar recalcula primeiro a altura da antiga raiz x e depois a da nova raiz y, porque a altura de y depende da de x.
- O return entrega y para que o chamador reconecte o trecho ao restante da árvore. O giro não aloca nem destrói nós. A função direita faz o procedimento espelhado.


**Fonte literal: src/avl.c · linhas 63–81.**

<!-- fonte:src/avl.c:63:81 -->
```c
static NoAvl *balancear(Avl *a, NoAvl *no)
{
    int fb = avl_fator(no);
    if (fb > 1) {
        if (avl_fator(no->esq) < 0) {
            registrar(a, AVL_ED, no->chave);
            no->esq = esquerda(no->esq);
        } else registrar(a, AVL_EE, no->chave);
        return direita(no);
    }
    if (fb < -1) {
        if (avl_fator(no->dir) > 0) {
            registrar(a, AVL_DE, no->chave);
            no->dir = direita(no->dir);
        } else registrar(a, AVL_DD, no->chave);
        return esquerda(no);
    }
    return no;
}
```


**Como ler balancear, por blocos:**

- avl_fator calcula o equilíbrio do nó atual. Um resultado maior que 1 significa que o lado esquerdo ficou alto demais.
- Nesse lado, um filho esquerdo com fator negativo indica o cotovelo ED. O código registra esse evento e gira primeiro o filho à esquerda. Sem cotovelo, registra EE. Em ambos os casos, termina com um giro à direita no nó atual.
- Um fator menor que -1 indica excesso de altura à direita. O bloco seguinte faz o procedimento espelhado: escolhe DE ou DD e termina com giro à esquerda.
- Se não houver desequilíbrio, o último return devolve o mesmo nó, sem giro.

A ajudante inserir só aloca uma folha ao encontrar um ponteiro NULL. Uma chave repetida mantém o dado original e marca ja_existia. Se a alocação falhar, os ancestrais não são reescritos. No caminho de volta de uma inserção aceita, cada ancestral tem sua altura atualizada e passa por balancear.

**Memória e custo:** a árvore possui seu descritor e seus nós. avl_destruir os libera recursivamente, mas não fecha o FILE de log emprestado. O nó devolvido por avl_buscar também é emprestado e não deve receber free. Buscar e inserir custam O(log n); cada giro custa O(1). avl_verificar custa O(n), pois confere ordem, alturas, contagem e equilíbrio. Esta AVL não oferece remoção de chave. Inserir uma duplicata é sucesso com ja_existia igual a 1, não um erro.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### avl_criar


**Fonte literal: src/avl.h · linhas 20–20.**

<!-- fonte:src/avl.h:20:20 -->
```c
Avl *avl_criar(FILE *log);
```

**Parâmetros:** log: FILE opcional emprestado, não fechado.

**Contrato do header:** Cria vazia, log opcional emprestado; dono/NULL, O(1).

**Implementação:** Cria AVL vazia com log emprestado opcional; dono/NULL, O(1).

### avl_destruir


**Fonte literal: src/avl.h · linhas 22–22.**

<!-- fonte:src/avl.h:22:22 -->
```c
void avl_destruir(Avl *a);
```

**Parâmetros:** a: primeiro item ou árvore consultada.

**Contrato do header:** Libera nos/descritor, nao fecha log; NULL permitido; O(n).

**Implementação:** Libera arvore mas nao log emprestado; NULL permitido, O(n).

### avl_inserir


**Fonte literal: src/avl.h · linhas 26–26.**

<!-- fonte:src/avl.h:26:26 -->
```c
int avl_inserir(Avl *a, long chave, int dado, int *ja_existia);
```

**Parâmetros:** a: primeiro item ou árvore consultada; chave: chave da árvore; dado: inteiro associado à chave; ja_existia: endereço opcional para flag de duplicata.

**Contrato do header:** Insere chave e dado int (-1 pode significar ausente). Retorna 1 sucesso, incluindo duplicata; 0 NULL/memoria. *ja_existia (opcional)=1 so duplicata. Duplicata preserva dado original. O(log n) tempo/pilha.

**Implementação:** Interface de insercao; duplicata e sucesso com flag, O(log n).

### avl_buscar


**Fonte literal: src/avl.h · linhas 28–28.**

<!-- fonte:src/avl.h:28:28 -->
```c
const NoAvl *avl_buscar(const Avl *a, long chave);
```

**Parâmetros:** a: primeiro item ou árvore consultada; chave: chave da árvore.

**Contrato do header:** Retorna no emprestado ou NULL; O(log n).

**Implementação:** TREE-SEARCH iterativo; retorna no emprestado ou NULL, O(log n).

### avl_altura


**Fonte literal: src/avl.h · linhas 30–30.**

<!-- fonte:src/avl.h:30:30 -->
```c
int avl_altura(const Avl *a);
```

**Parâmetros:** a: primeiro item ou árvore consultada.

**Contrato do header:** Altura da arvore, vazia/NULL=0, folha=1. O(1).

**Implementação:** Altura da AVL; NULL/vazia=0, O(1).

### avl_fator


**Fonte literal: src/avl.h · linhas 32–32.**

<!-- fonte:src/avl.h:32:32 -->
```c
int avl_fator(const NoAvl *no);
```

**Parâmetros:** no: nó emprestado.

**Contrato do header:** Altura(esq)-altura(dir), NULL=0. O(1).

**Implementação:** Fator do no (esquerda menos direita), NULL=0; O(1).

### avl_verificar


**Fonte literal: src/avl.h · linhas 35–35.**

<!-- fonte:src/avl.h:35:35 -->
```c
int avl_verificar(const Avl *a);
```

**Parâmetros:** a: primeiro item ou árvore consultada.

**Contrato do header:** Verifica BST estrita, alturas armazenadas, contagem e fatores -1..1. Retorna 1 valido (inclusive vazia), 0 invalido/NULL. O(n), pilha O(h).

**Implementação:** Confere invariante completo e contagem; 1/0, O(n).

### avl_imprimir


**Fonte literal: src/avl.h · linhas 38–38.**

<!-- fonte:src/avl.h:38:38 -->
```c
void avl_imprimir(const Avl *a, FILE *saida);
```

**Parâmetros:** a: primeiro item ou árvore consultada; saida: stream ou endereço de saída conforme tipo.

**Contrato do header:** Imprime de lado direita-raiz-esquerda com chave(h,fb); NULL no-op. O(n*h) caracteres incluindo recuos, pilha O(h).

**Implementação:** Mostra Arvore AVL de lado e ensina a leitura; NULL no-op, O(n*h).


# 11. BFS e DFS — busca

**Arquivos cobertos:** src/busca.h, src/busca.c.

## Estruturas: declaração e campos

### NoBusca


**Fonte literal: src/busca.h · linhas 9–12.**

<!-- fonte:src/busca.h:9:12 -->
```c
typedef struct {
    Estado estado;
    int pai, destino, profundidade, podado_repetido, expandido;
} NoBusca;
```

- **estado:** Guarda por valor a posição, as pistas e a energia desta situação descoberta na busca do mapa.

- **pai:** Guarda o índice do nó que gerou esta situação. A raiz usa -1; o caminho final é reconstruído seguindo esses índices.

- **destino:** Guarda a posição do estado deste nó. Na implementação atual, recebe o mesmo valor de estado.posicao quando o nó é criado.

- **profundidade:** Conta os movimentos desde a situação inicial até este nó. A raiz tem profundidade zero.

- **podado_repetido:** Indica que a chave completa desta situação já havia sido descoberta. O nó permanece no registro da busca, mas não deve ser expandido novamente.

- **expandido:** Indica que este nó foi retirado da fronteira e examinado pela busca. O objetivo também é marcado como expandido quando encontrado.

### MetricasBusca


**Fonte literal: src/busca.h · linhas 13–19.**

<!-- fonte:src/busca.h:13:19 -->
```c
typedef struct {
    long expandidos, gerados, podados;
    size_t fronteira_max;
    int altura_avl, comprimento, energia_gasta, repeticoes;
    unsigned long rotacoes[4];
    double tempo_ms;
} MetricasBusca;
```

- **expandidos:** Conta os nós examinados ao sair da fronteira, incluindo o objetivo quando a busca termina com sucesso.

- **gerados:** Conta os nós criados, incluindo a raiz e os sucessores que depois serão marcados como repetidos.

- **podados:** Conta os nós que não entram novamente na fronteira porque representam estados completos repetidos.

- **fronteira_max:** Guarda o maior tamanho da fila na BFS, da pilha na DFS iterativa ou da cadeia de chamadas na DFS recursiva.

- **altura_avl:** Guarda a altura do índice de estados visitados ao terminar a busca.

- **comprimento:** Guarda o número de movimentos da rota encontrada, sem contar o local inicial. Vale -1 quando não foi encontrada uma solução.

- **energia_gasta:** Guarda a diferença entre a energia inicial e a energia no objetivo da rota encontrada.

- **repeticoes:** Informa quantas execuções contribuíram para a medida. busca_repetir calcula a média dos tempos dessas execuções.

- **rotacoes:** Guarda os contadores de rebalanceamento do índice de visitados, na ordem EE, DD, ED e DE.

- **tempo_ms:** Guarda o tempo em milissegundos, incluindo as alocações internas da busca. Em busca_repetir, guarda a média; -1 indica relógio indisponível.

### ResultadoBusca


**Fonte literal: src/busca.h · linhas 20–27.**

<!-- fonte:src/busca.h:20:27 -->
```c
typedef struct {
    NoBusca *nos;             /* vetor da arvore real, incluindo podados */
    int *ordem;              /* indices dos nos em ordem de expansao */
    int n, capacidade, encontrou, objetivo;
    int *caminho, n_caminho;  /* sequencia de vertices incluindo origem */
    Avl *visitados;           /* dado = indice da primeira descoberta */
    MetricasBusca metricas;
} ResultadoBusca;
```

- **nos:** Aponta para o vetor de nós gerados pela busca, inclusive aqueles marcados como repetidos. O resultado é dono desse vetor.

- **ordem:** Aponta para o vetor dos índices dos nós na ordem em que foram examinados. Não é o caminho final até o objetivo.

- **n:** Conta quantos nós estão em uso no vetor nos, incluindo repetidos registrados.

- **capacidade:** Informa quantas posições foram reservadas nos vetores nos e ordem. A ampliação troca ambos os buffers de forma coordenada.

- **encontrou:** Indica se a busca encontrou o objetivo. O valor zero também pode representar uma busca válida que terminou sem solução.

- **objetivo:** Guarda o índice do nó de solução dentro de nos. Começa com -1 e só recebe um nó quando o objetivo é encontrado.

- **caminho:** Aponta para o vetor da rota final, expresso em índices de locais e incluindo a origem. Permanece NULL quando não há solução.

- **n_caminho:** Informa quantos locais estão no vetor caminho. Uma rota com cinco movimentos tem seis locais.

- **visitados:** Aponta para a árvore de chaves dos estados completos já descobertos. Cada chave guarda o índice de sua primeira descoberta.

- **metricas:** Reúne as contagens, a medida de tempo e as informações do caminho desta execução.

### Rastro


**Fonte literal: src/busca.c · linhas 16–16.**

<!-- fonte:src/busca.c:16:16 -->
```c
typedef struct { FILE *saida; int limite, mostrados; } Rastro;
```

- **saida:** Aponta para o FILE emprestado em que as etapas da busca serão impressas. A rotina de busca não fecha esse stream.

- **limite:** Define o número máximo de etapas do rastro a mostrar. Quando é zero, o rastro fica silencioso, mas a busca continua.

- **mostrados:** Conta quantas etapas já foram impressas, para respeitar o limite escolhido.

## Objetivo, resultados e fronteira

O módulo oferece três estratégias: BFS, DFS iterativa e DFS recursiva. O resultado não guarda só a rota vencedora: ele também registra os nós gerados, a ordem de exame, as repetições e as métricas. Isso permite explicar por que uma busca fez mais trabalho que outra. O rastro opcional mostra a fronteira real enquanto a execução acontece.

A BFS usa uma fila e examina os estados por camadas de distância. A DFS usa uma pilha ou chamadas recursivas e tenta aprofundar um ramo antes de voltar. Na DFS iterativa, os sucessores são empilhados em ordem inversa para que o menor rótulo saia primeiro. A recursiva descobre sucessores conforme desce. Por isso, não se deve prometer que as duas versões da DFS sempre produzirão a mesma árvore.


**Fonte literal: src/busca.c · linhas 92–102.**

<!-- fonte:src/busca.c:92:102 -->
```c
static int descobrir(ResultadoBusca *r, Estado e, int pai)
{
    int id = adicionar_no(r, e, pai), repetido;
    if (id < 0) return -1;
    if (!avl_inserir(r->visitados, chave_estado(e), id, &repetido)) return -1;
    if (repetido) {
        r->nos[id].podado_repetido = 1;
        r->metricas.podados++;
    }
    return id;
}
```


**Como ler descobrir, por blocos:** adicionar_no registra a situação no vetor, mesmo que depois ela seja identificada como repetida. Se não conseguir criar o registro, devolve -1. avl_inserir tenta associar a chave completa ao índice recém-criado. Quando a chave já existia, o código marca podado_repetido e aumenta a contagem de podas. O índice do nó ainda é devolvido para manter o rastro, mas o chamador só coloca estados inéditos na fronteira. Registrar a descoberta antes de enfileirar evita expandir duas vezes o mesmo estado completo.

**Exemplo da BFS no mapa A–H:** os estados abaixo são escritos como (local, pistas, energia).

- A fronteira começa com [(A, 0, 8)]. Ao examinar A, a busca inclui (B, 0, 7) e (C, 0, 7).
- Ao examinar B, ainda não pode entrar em D por falta de pista. Pode gerar (A, 0, 6), que é diferente da origem porque tem menos energia. A fronteira fica [(C, 0, 7), (A, 0, 6)].
- Ao examinar C, a tentativa de gerar (A, 0, 6) é marcada como repetida, D continua trancado e E fornece SEQUENCIA. A fronteira passa a [(A, 0, 6), (E, 1, 6)].
- A execução continua por camadas até encontrar a rota [A, C, E, C, D, F]. São cinco movimentos, com energia final 3. A seção de Estado mostra os campos da rota a cada passo.

Este não é um percurso que marca apenas oito letras. A energia e as pistas fazem parte da chave de cada situação.

**Exemplo da DFS no mesmo cenário:** uma rota encontrada é [A, B, A, C, E, C, D, F]. Seus estados são (A, 0, 8), (B, 0, 7), (A, 0, 6), (C, 0, 5), (E, 1, 4), (C, 1, 3), (D, 3, 2) e (F, 3, 1). Ela aprofunda o retorno a A antes de encontrar as pistas e chega ao destino em sete movimentos, com energia final 1. A rota final não é a lista de todos os nós examinados; o rastro mostra também os ramos que não entraram nessa rota.


**Fonte literal: src/busca.c · linhas 179–194.**

<!-- fonte:src/busca.c:179:194 -->
```c
static int reconstruir(ResultadoBusca *r, int energia_inicial)
{
    int id, i;
    if (!r->encontrou) return 1;
    r->n_caminho = r->nos[r->objetivo].profundidade + 1;
    r->caminho = malloc((size_t)r->n_caminho * sizeof *r->caminho);
    if (r->caminho == NULL) return 0;
    id = r->objetivo;
    for (i = r->n_caminho-1; i >= 0; i--) {
        r->caminho[i] = r->nos[id].estado.posicao;
        id = r->nos[id].pai;
    }
    r->metricas.comprimento = r->n_caminho-1;
    r->metricas.energia_gasta = energia_inicial - r->nos[r->objetivo].estado.energia;
    return 1;
}
```


**Como ler reconstruir, por blocos:** quando não há solução, a ajudante devolve sucesso sem criar um caminho. Quando há, calcula n_caminho como a profundidade mais um, pois a origem também ocupa uma posição. malloc reserva o vetor, e id começa no nó objetivo. O laço preenche o vetor de trás para frente, seguindo o índice pai em cada volta. Por fim, comprimento registra apenas os movimentos e energia_gasta recebe a diferença entre energia inicial e final. Um resultado com encontrou igual a zero pode ser válido; um ponteiro NULL indica erro na criação ou execução da busca.

**Memória e custo:** os vetores nos e ordem crescem juntos em buffers novos. Os vínculos usam índices, e não endereços de elementos, porque o crescimento muda os buffers. busca_destruir libera os vetores, o caminho e a árvore de visitados. A energia máxima de 99 limita a profundidade recursiva. O custo é O(S * Delta² + T log S), com espaço O(S + T) e T no máximo 1 + S * Delta. A fórmula clássica O(V + E) não inclui todo o trabalho desta implementação; imprimir o rastro ainda acrescenta custo de saída.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### busca_executar


**Fonte literal: src/busca.h · linhas 36–36.**

<!-- fonte:src/busca.h:36:36 -->
```c
ResultadoBusca *busca_executar(const Grafo *g, MetodoBusca metodo);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; metodo: enum BFS/DFS/DFS recursiva.

**Contrato do header:** Executa metodo desde estado_inicial. Retorna dono/NULL por erro. Sem solucao e resultado valido com encontrou=0, comprimento=-1. Gerados inclui raiz e repetidos; podados sao duplicatas na descoberta; expandidos inclui objetivo retirado da fronteira. Visitados na AVL incluem descobertos ainda nao expandidos quando a busca termina. O(S*Delta^2 + T log S), espaco O(S+T), T<=1+S*Delta, S<=40000. S: estados completos; Delta: maior grau. A validacao publica custa busca linear de adjacencia, logo nao alegamos O(V+E) do mapa original.

**Implementação:** Interface de uma execucao, retorna dono/NULL; custos descritos no .h.

### busca_executar_passos


**Fonte literal: src/busca.h · linhas 40–41.**

<!-- fonte:src/busca.h:40:41 -->
```c
ResultadoBusca *busca_executar_passos(const Grafo *g, MetodoBusca metodo,
                                     int limite, FILE *saida);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; metodo: enum BFS/DFS/DFS recursiva; limite: limite exclusivo do sorteio ou do rastro; saida: stream ou endereço de saída conforme tipo.

**Contrato do header:** Mesma busca, com rastro da fronteira REAL antes de cada expansao. limite=0 silencia; 1..100 limita linhas. DFS rec mostra chamadas ativas. FILE emprestado; NULL silencia. Busca continua apos limite. Mesmos custos.

**Implementação:** Interface com rastro opcional limitado; retorna dono/NULL. A instrumentacao nao muda a ordem nem os nos da busca. Mesmos custos.

### busca_repetir


**Fonte literal: src/busca.h · linhas 45–45.**

<!-- fonte:src/busca.h:45:45 -->
```c
ResultadoBusca *busca_repetir(const Grafo *g, MetodoBusca metodo, int repeticoes);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; metodo: enum BFS/DFS/DFS recursiva; repeticoes: quantidade de medições (1..20 onde validado).

**Contrato do header:** Repete 1..1000 vezes; devolve arvore/caminho da ultima e tempo_ms MEDIO, incluindo alocacoes internas; retorna NULL em erro. O(R*custo da busca). clock indisponivel: tempo_ms=-1. Demais metricas deterministicas.

**Implementação:** Repete buscas, mantem ultima arvore e tempo medio. NULL em erro. O(R*custo); liberacao de execucoes anteriores nao entra no tempo medido.

### busca_destruir


**Fonte literal: src/busca.h · linhas 47–47.**

<!-- fonte:src/busca.h:47:47 -->
```c
void busca_destruir(ResultadoBusca *r);
```

**Parâmetros:** r: registro/resultado consultado.

**Contrato do header:** Libera vetores, caminho, AVL e descritor; NULL permitido. O(T+S).

**Implementação:** Libera todos os recursos, NULL permitido. O(T+S), sem retorno.

### busca_imprimir


**Fonte literal: src/busca.h · linhas 49–49.**

<!-- fonte:src/busca.h:49:49 -->
```c
void busca_imprimir(const Grafo *g, const ResultadoBusca *r, FILE *saida);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; r: registro/resultado consultado; saida: stream ou endereço de saída conforme tipo.

**Contrato do header:** Imprime caminho, ordem de expansao e metricas. NULL no-op, O(T+S).

**Implementação:** Mostra resultados reais; ordem usa indices guardados durante expansao. NULL no-op, O(T+comprimento).

### busca_imprimir_arvore


**Fonte literal: src/busca.h · linhas 53–53.**

<!-- fonte:src/busca.h:53:53 -->
```c
void busca_imprimir_arvore(const Grafo *g, const ResultadoBusca *r, int limite, FILE *saida);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; r: registro/resultado consultado; limite: limite exclusivo do sorteio ou do rastro; saida: stream ou endereço de saída conforme tipo.

**Contrato do header:** Imprime arvore gerada com recuo, pai, profundidade e repetidos. limite>=0 limita niveis; -1 mostra todos. O(T*100) caracteres/tempo usando listas de filhos temporarias, pilha <=100. NULL/erro no-op.

**Implementação:** Monta filhos em O(T) sem busca quadratica e imprime com limite. Falha de memoria so informa, sem alterar resultado. O(T*100).

### validar_caminho


**Fonte literal: src/busca.h · linhas 57–58.**

<!-- fonte:src/busca.h:57:58 -->
```c
int validar_caminho(const Grafo *g, const int *vertices, int qtd,
                    int *passo, char *buf, size_t cap);
```

**Parâmetros:** g: gerador/mapa consultado ou modificado; vertices: sequência de índices do caminho; qtd: quantidade do vetor/caminho; passo: endereço que recebe posição do erro (-1 no sucesso); buf: buffer opcional para mensagem; cap: capacidade de vetor/buffer em unidades do tipo.

**Contrato do header:** Valida caminho COMPLETO com mesmas regras. passo recebe indice base zero do destino que viola regra (0 origem invalida); -1 sucesso. Retorna 1/0 e motivo em buf/cap (opcionais). O(comprimento*Delta).

**Implementação:** Valida origem, cada transicao e objetivo com regras unicas. 1/0. Passos numerados pelos indices da sequencia; O(qtd*Delta).


# 12. Relatórios — relatorio

**Arquivos cobertos:** src/relatorio.h, src/relatorio.c.

## Estruturas: declaração e campos

### Resultado


**Fonte literal: src/relatorio.c · linhas 12–15.**

<!-- fonte:src/relatorio.c:12:15 -->
```c
typedef struct {
    char cenario[24], algoritmo[24], caminho[800];
    MetricasBusca m;
} Resultado;
```

- **cenario:** Guarda o nome do mapa usado em uma linha do relatório comparativo.

- **algoritmo:** Guarda o nome da estratégia de busca medida nessa linha do relatório.

- **caminho:** Guarda o texto da rota encontrada, com os rótulos separados por hífen, ou o aviso de que não houve solução. É um array de caracteres, não um vetor de índices.

- **m:** Guarda uma cópia das métricas dessa busca para que o relatório possa destruir o resultado original e ainda comparar as medições.

## Objetivo e auditoria

O relatório reúne medições que podem ser reproduzidas com a mesma semente. relatorio_ordenacao usa lotes de 100, 1000 e 5000 fichas, com 1 a 20 repetições. Cada algoritmo recebe uma cópia da mesma origem. As contagens devem se repetir para entradas iguais, embora o tempo possa variar. A cópia inicial e a auditoria ficam fora do tempo do sort; a alocação do auxiliar dentro do próprio sort faz parte desse tempo.


**Fonte literal: src/relatorio.c · linhas 147–160.**

<!-- fonte:src/relatorio.c:147:160 -->
```c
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
```


**Como ler relatorio_consistencia:** validar_caminho aplica as regras à origem, a cada movimento e ao objetivo. Se houver um stream de saída, o bloco seguinte imprime os selos recebidos, a mensagem de validação e o resultado. O return só aceita a auditoria quando a trilha é válida e os quatro selos anteriores foram informados.

- Com a trilha [A, C, E, C, D, F] e os quatro selos, o resultado é 1, indicando consistência.
- Com a mesma trilha e sem os quatro selos, o resultado é 0. Um caminho correto sozinho não abre o cofre final.

relatorio_comparativo cria doze resultados, combinando quatro mapas e três estratégias de busca. Copia as métricas antes de destruir cada busca e usa o Merge genérico para ordenar a tabela. No critério 1, prioriza tempos disponíveis e depois a quantidade de nós examinados; no critério 2, prioriza essa quantidade. Os nomes dos cenários e dos algoritmos resolvem os empates restantes. Assim, o mesmo sort que ordena fichas também consegue ordenar linhas de relatório.

Por exemplo, relatorio_salvar com semente 2042 tenta abrir resultados/relatorio_2042.txt. A pasta precisa existir, pois a biblioteca C padrão adotada no projeto não fornece mkdir portável. O retorno dessa função informa se os cálculos, a escrita e o fechamento deram certo; a consistência do cofre é apresentada separadamente no texto. relatorio_iag lê seis campos separados por ponto e vírgula e avisa que o CSV é um modelo a ser preenchido.

**Memória e custo:** as funções liberam seus lotes, grafos e buscas temporários. Os streams recebidos são emprestados, mas relatorio_salvar abre e fecha seu próprio arquivo; uma falha pode deixar um arquivo parcial. O benchmark de ordenação custa O(R * N²), enquanto o comparativo soma o custo das buscas à ordenação de doze resultados. A consistência custa O(passos * grau), e a leitura do registro de IA custa O(bytes). Tempo medido como zero não significa trabalho zero; -1 pode indicar medida indisponível.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### relatorio_ordenacao


**Fonte literal: src/relatorio.h · linhas 9–9.**

<!-- fonte:src/relatorio.h:9:9 -->
```c
int relatorio_ordenacao(FILE *saida, unsigned long semente, int repeticoes);
```

**Parâmetros:** saida: stream ou endereço de saída conforme tipo; semente: seed para reprodução; repeticoes: quantidade de medições (1..20 onde validado).

**Contrato do header:** Benchmarks 100/1000/5000, R=1..20, criterio completo, mesma entrada por N. Retorna 1/0. O(R*N^2) incluindo verificacao de integridade fora do tempo.

**Implementação:** Executa os tres sorts em copias por N e R; 1/0, O(R*N^2). Os contadores devem se repetir exatamente para a entrada fixa.

### relatorio_comparativo


**Fonte literal: src/relatorio.h · linhas 13–13.**

<!-- fonte:src/relatorio.h:13:13 -->
```c
int relatorio_comparativo(FILE *saida, unsigned long semente, int repeticoes, int criterio);
```

**Parâmetros:** saida: stream ou endereço de saída conforme tipo; semente: seed para reprodução; repeticoes: quantidade de medições (1..20 onde validado); criterio: 1 zona,2 seção composta,3 horário composto,4 ID composto.

**Contrato do header:** Compara 3 buscas em pequeno/grande/procedural 20/procedural 40. criterio=1 tempo/2 expandidos; MERGE-SORT proprio ordena resultados. Retorna 1/0; O(R*custo das buscas + 12 log 12) e memoria das buscas.

**Implementação:** Executa 12 experimentos e ordena structs com MERGE-SORT proprio. Retorna 1/0, custo agregado das buscas, auxiliar O(12).

### relatorio_consistencia


**Fonte literal: src/relatorio.h · linhas 17–18.**

<!-- fonte:src/relatorio.h:17:18 -->
```c
int relatorio_consistencia(FILE *saida, const Grafo *g, const int *caminho,
                           int n, int selos_anteriores);
```

**Parâmetros:** saida: stream ou endereço de saída conforme tipo; g: gerador/mapa consultado ou modificado; caminho: sequência de locais a auditar; n: quantidade usada; selos_anteriores: flag booleana dos quatro selos anteriores.

**Contrato do header:** Imprime validacao da trilha e pre-requisitos. selos_anteriores deve ser 1 se os quatro selos anteriores existem. Retorna consistencia 1/0. O(comprimento*grau); aceita caminho NULL para relatar ausencia.

**Implementação:** Aplica mesmas regras do jogo ao caminho final e confere quatro selos. Retorna 1 consistente/0 nao; O(n*grau), sem alterar dados.

### relatorio_salvar


**Fonte literal: src/relatorio.h · linhas 22–24.**

<!-- fonte:src/relatorio.h:22:24 -->
```c
int relatorio_salvar(unsigned long semente, int repeticoes, int criterio,
                     const Grafo *g, const int *caminho, int n, int selos_anteriores,
                     char *caminho_arquivo, size_t cap);
```

**Parâmetros:** semente: seed para reprodução; repeticoes: quantidade de medições (1..20 onde validado); criterio: 1 zona,2 seção composta,3 horário composto,4 ID composto; g: gerador/mapa consultado ou modificado; caminho: sequência de locais a auditar; n: quantidade usada; selos_anteriores: flag booleana dos quatro selos anteriores; caminho_arquivo: buffer para nome gravado; cap: capacidade de vetor/buffer em unidades do tipo.

**Contrato do header:** Salva benchmarks, comparativo e consistencia no diretorio resultados/ ja existente. Retorna 1 sucesso/0 falha de abertura/escrita/calculo. caminho_arquivo recebe nome se buffer presente. Custos dos relat. acima.

**Implementação:** Salva em pasta previamente criada (C99 nao possui mkdir). Semente, repeticoes e criterio controlam benchmarks; g/caminho/n e selos_anteriores alimentam consistencia; caminho_arquivo/cap recebem nome. Retorna 1/0; trata falha de escrita/fechamento e de calculo. Custo dos benchmarks (Bubble O(R*N^2)) mais buscas e escrita do texto.

### relatorio_iag


**Fonte literal: src/relatorio.h · linhas 28–28.**

<!-- fonte:src/relatorio.h:28:28 -->
```c
int relatorio_iag(FILE *saida, const char *arquivo);
```

**Parâmetros:** saida: stream ou endereço de saída conforme tipo; arquivo: caminho do arquivo a abrir.

**Contrato do header:** Mostra CSV separado por ;, cabecalho mais 6 campos por linha, modelo explicitamente identificado. Ausente avisa e retorna 0; sucesso 1. O(bytes do arquivo), memoria O(1024).

**Implementação:** Le modelo de IAG limitado por linha, imprime seis colunas separadas. Linhas longas sao drenadas; 1 sucesso, 0 ausente/erro. O(bytes).


# 13. Pontuação e traço — pontuacao

**Arquivos cobertos:** src/pontuacao.h, src/pontuacao.c.

## Estruturas: declaração e campos

### Pontuacao


**Fonte literal: src/pontuacao.h · linhas 6–10.**

<!-- fonte:src/pontuacao.h:6:10 -->
```c
typedef struct {
    int tentativas[5], erros[5], passos[5], estrelas[5], pontos[5];
    int total, corrida, aposta, vencedor, quiz, acertos, respondido;
    unsigned medalhas;
} Pontuacao;
```

- **tentativas:** Conta os eventos de jogada registrados em cada uma das cinco fases. O índice zero corresponde à primeira fase.

- **erros:** Conta as jogadas recusadas em cada fase, antes de sua primeira premiação.

- **passos:** Conta as jogadas aceitas em cada fase, antes de sua primeira premiação.

- **estrelas:** Guarda a nota final de cada fase, de uma a três estrelas. Zero indica que essa fase ainda não foi premiada.

- **pontos:** Guarda o prêmio fixado para cada uma das cinco fases. Reiniciar uma fase premiada não acumula outro prêmio.

- **total:** Soma os pontos das fases e os bônus de corrida e de respostas sobre rotações.

- **corrida:** Indica a situação da corrida: 0 significa não realizada, 1 significa aposta correta e -1 significa aposta incorreta.

- **aposta:** Guarda o algoritmo escolhido na corrida: 1 para Bubble, 2 para Merge e 3 para Quick.

- **vencedor:** Guarda o primeiro algoritmo medido que alcançou o menor número de comparações. Outro algoritmo empatado também pode tornar a aposta correta.

- **quiz:** Conta quantas respostas aos desafios de rotação foram registradas, até o máximo de cinco.

- **acertos:** Conta quantas respostas aos desafios de rotação estavam corretas.

- **respondido:** Indica se a pergunta de rotação atual já foi respondida. Impede que uma mesma pergunta dê pontos mais de uma vez.

- **medalhas:** Guarda conquistas em bits: 1 para terminar sem erros, 2 para pelo menos quatro acertos de rotação, 4 para corrida correta e 8 para concluir as cinco fases.

### Traco


**Fonte literal: src/pontuacao.h · linhas 11–16.**

<!-- fonte:src/pontuacao.h:11:16 -->
```c
typedef struct {
    int n, quantidade, criterio;
    Registro *v;
    int quadros[802][40];
    int comparados[802][2];
} Traco;
```

- **n:** Informa quantas fichas do vetor pequeno serão fotografadas em cada quadro. A captura é usada para lotes de até 40 fichas.

- **quantidade:** Conta os quadros já gravados nos arrays, até o máximo de 802.

- **criterio:** Guarda o critério de comparação que o comparador instrumentado deve repassar ao comparador original.

- **v:** Aponta temporariamente para o vetor de fichas que está sendo ordenado. O ponteiro é emprestado e volta a NULL no fim do caminho de captura.

- **quadros:** Guarda os identificadores numéricos das fichas em cada fotografia. Cada linha tem espaço para 40 fichas, e o array tem 802 linhas.

- **comparados:** Guarda os dois identificadores comparados em cada quadro de comparação. A fotografia final não corresponde a uma nova comparação.

## Objetivo, prêmios e traço

O módulo oferece recompensas opcionais para a web, sem alterar as regras dos algoritmos. Pontuacao registra o desempenho nas cinco fases e os bônus. Traco registra fotografias reais das fichas para a animação. Seus arrays têm tamanho fixo dentro da própria estrutura; cada quadro não exige uma alocação separada.


**Fonte literal: src/pontuacao.c · linhas 20–33.**

<!-- fonte:src/pontuacao.c:20:33 -->
```c
void pontuacao_jogada(Pontuacao *p, int fase, int ok, int concluiu, int energia)
{
    int i = fase-1, estrelas;
    if (!p || i < 0 || i >= 5 || p->estrelas[i]) return;
    p->tentativas[i]++;
    if (!ok) p->erros[i]++; else p->passos[i]++;
    if (!concluiu) return;
    estrelas = p->erros[i] == 0 ? 3 : p->erros[i] <= 2 ? 2 : 1;
    if (fase == 2 && p->passos[i] > 7 && estrelas == 3) estrelas = 2;
    if (fase == 3 && energia < 3 && estrelas == 3) estrelas = 2;
    p->estrelas[i] = estrelas;
    p->pontos[i] = 100 + estrelas*100 + (fase == 5 ? 100 : 0);
    p->total += p->pontos[i]; medalhas(p);
}
```


**Como ler pontuacao_jogada, por blocos:**

- O cálculo fase - 1 converte as fases de 1 a 5 para os índices de 0 a 4. O primeiro if ignora um ponteiro inválido, uma fase fora da faixa ou uma fase que já recebeu estrelas.
- A função aumenta tentativas e registra erro ou passo aceito. Se concluiu for falso, termina sem fixar uma nota.
- Ao concluir, zero erros dão três estrelas; um ou dois erros dão duas; mais erros dão uma. Na triagem, mais de sete passos reduzem uma nota perfeita para duas estrelas. No mapa, terminar com energia menor que 3 causa a mesma redução.
- A função grava as estrelas e calcula 100 + 100 * estrelas, acrescentando mais 100 na quinta fase. Depois atualiza o total e as medalhas. O prêmio só é fixado uma vez.

- Por exemplo, concluir a primeira fase sem erro dá três estrelas e 400 pontos.
- Registrar outra conclusão dessa mesma fase não duplica os pontos, porque suas estrelas já foram fixadas.

Na corrida, suponha as contagens [6, 5, 5] para Bubble, Merge e Quick. Uma aposta no Quick é aceita como correta, pois ele empata no mínimo, e rende 150 pontos. O campo vencedor guarda o primeiro mínimo encontrado, que nesse exemplo é o Merge. O quiz rende 50 pontos por acerto, com até cinco respostas. prever_rotacao faz uma cópia exata da forma da árvore e usa avl_inserir para prever o giro; devolve -2 em erro, -1 quando não há giro ou um tipo de 0 a 3. Reinserir as chaves em outra ordem não seria uma cópia fiel da forma.


**Fonte literal: src/pontuacao.c · linhas 105–119.**

<!-- fonte:src/pontuacao.c:105:119 -->
```c
int ordenar_com_traco(Registro *v, int n, int algoritmo, int criterio, Metricas *m, Traco *t)
{
    int ok;
    if (!t) return 0;
    memset(t,0,sizeof *t);
    if (n < 0 || algoritmo < 1 || algoritmo > 3 || criterio < 1 || criterio > 4) return 0;
    if (n > 40) return ordenar_registros(v,n,algoritmo,criterio,m);
    t->n = n; t->v = v; t->criterio = criterio;
    ok = algoritmo == 1 ? bubble_sort(v,n,sizeof *v,comparar_traco,t,m) :
         algoritmo == 2 ? merge_sort(v,n,sizeof *v,comparar_traco,t,m) :
         quick_sort(v,n,sizeof *v,comparar_traco,t,m);
    if (ok) fotografar(t);
    t->v = NULL;
    return ok;
}
```


**Como ler ordenar_com_traco, por blocos:**

- O primeiro teste exige um destino t válido, e memset limpa esse destino. Os testes seguintes conferem quantidade, algoritmo e critério.
- Se houver mais de 40 fichas, a função chama ordenar_registros sem fotografar. Para um lote pequeno, registra o vetor emprestado, sua quantidade e o critério.
- O seletor escolhe bubble_sort, merge_sort ou quick_sort. comparar_traco fotografa os estados e delega a decisão ao comparador original.
- Se o sort terminar com sucesso, fotografar registra a ordem final. A função limpa o ponteiro v e devolve o resultado do sort. Durante a cópia de retorno do Merge, uma foto pode mostrar valores temporariamente repetidos; isso não significa que a saída final perdeu integridade.

**Memória e custo:** o chamador fornece as estruturas de pontuação e traço. pontuacao_iniciar usa memset e exige um ponteiro válido, pois não verifica NULL. prever_rotacao copia os nós em O(n), faz a inserção em O(log n) e libera a cópia. Cada fotografia percorre O(n) fichas, para n de no máximo 40, dentro de um limite fixo de quadros. Lotes maiores seguem apenas o custo da ordenação. O ponteiro t.v é emprestado e não deve ser tratado como um vetor que pertence ao traço.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### pontuacao_iniciar


**Fonte literal: src/pontuacao.h · linhas 17–17.**

<!-- fonte:src/pontuacao.h:17:17 -->
```c
void pontuacao_iniciar(Pontuacao *p);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura).

**Implementação:** Inicia recompensas sem dependencias de relogio ou navegador.

**Retorno, recusas e custo:** Zera toda a estrutura; p precisa ser válido. Sem retorno; O(1), pois tamanho é fixo.

### pontuacao_jogada


**Fonte literal: src/pontuacao.h · linhas 18–18.**

<!-- fonte:src/pontuacao.h:18:18 -->
```c
void pontuacao_jogada(Pontuacao *p, int fase, int ok, int concluiu, int energia);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura); fase: fase de 1 a 5; no Solver, 6 seleciona todas; ok: ação aceita ou recusada; concluiu: flag de conclusão da fase; energia: energia final ou inicial conforme operação.

**Implementação:** Primeiro selo fixa a nota; reiniciar uma fase nao permite acumular pontos.

**Retorno, recusas e custo:** Registra tentativa e fixa nota na primeira conclusão. Sem retorno; NULL/fase inválida/já premiada são ignorados. O(1).

### pontuacao_corrida


**Fonte literal: src/pontuacao.h · linhas 19–19.**

<!-- fonte:src/pontuacao.h:19:19 -->
```c
void pontuacao_corrida(Pontuacao *p, int aposta, const long comparacoes[3], const int medidos[3]);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura); aposta: algoritmo escolhido, de 1 a 3; comparacoes: contadores dos três algoritmos; medidos: flags das medições válidas.

**Implementação:** Corrida usa menor numero de comparacoes; empate aceita qualquer vencedor.

**Retorno, recusas e custo:** Premia aposta pelo mínimo medido; empate vale. Sem retorno; ignora p NULL, corrida feita ou aposta não medida. Arrays c/medidos devem ser válidos. O(3).

### pontuacao_rotacao


**Fonte literal: src/pontuacao.h · linhas 20–20.**

<!-- fonte:src/pontuacao.h:20:20 -->
```c
void pontuacao_rotacao(Pontuacao *p, int correto);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura); correto: resposta do quiz certa ou errada.

**Implementação:** Uma resposta por pergunta, no maximo cinco; pontuacao limitada a 250.

**Retorno, recusas e custo:** Registra uma resposta e concede 50 pontos se estiver correta. Não devolve valor e ignora ponteiro NULL, pergunta já respondida ou limite de cinco respostas. Seu custo é O(1).

### prever_rotacao


**Fonte literal: src/pontuacao.h · linhas 21–21.**

<!-- fonte:src/pontuacao.h:21:21 -->
```c
int prever_rotacao(const Avl *a, long chave);
```

**Parâmetros:** a: primeiro item ou árvore consultada; chave: chave da árvore.

**Implementação:** Simula no C com avl_inserir real; -1 nenhuma, -2 falha, 0..3 EE/DD/ED/DE.

**Retorno, recusas e custo:** Retorna -2 erro/NULL/memória, -1 nenhum giro,0 EE,1 DD,2 ED,3 DE; copia árvore sem alterar original. Tempo/espaço O(n).

### ordenar_com_traco


**Fonte literal: src/pontuacao.h · linhas 22–22.**

<!-- fonte:src/pontuacao.h:22:22 -->
```c
int ordenar_com_traco(Registro *v, int n, int algoritmo, int criterio, Metricas *m, Traco *t);
```

**Parâmetros:** v: vetor emprestado ou índice do vértice, conforme tipo; n: quantidade usada; algoritmo: 1 Bubble,2 Merge,3 Quick (4 todos somente na API); criterio: 1 zona,2 seção composta,3 horário composto,4 ID composto; m: minuto ou métricas, conforme o tipo mostrado; t: triagem ou traço de saída conforme tipo.

**Implementação:** N>40 usa o caminho original sem capturar nem aumentar memoria por ficha.

**Retorno, recusas e custo:** Devolve 1 em sucesso e 0 em erro de argumento ou da ordenação. Acima de 40 fichas, ordena sem capturar quadros. Para lotes pequenos, cada fotografia custa O(n), com limite de 802 fotos.


# 14. Jogo de console — jogo

**Arquivos cobertos:** src/jogo.h, src/jogo.c.

## Estruturas: declaração e campos

### PartidaMapa


**Fonte literal: src/jogo.h · linhas 8–14.**

<!-- fonte:src/jogo.h:8:14 -->
```c
typedef struct {
    Grafo *grafo;
    Estado estado;
    Pilha *historico;
    Avl *visitados;
    int caminho[100], n_caminho;
} PartidaMapa;
```

- **grafo:** Aponta para o mapa grande que pertence a esta tentativa. partida_destruir libera esse mapa.

- **estado:** Guarda por valor a posição atual, as pistas coletadas e a energia restante do jogador.

- **historico:** Aponta para a pilha de chaves dos estados anteriores. partida_desfazer retira uma chave para restaurar posição, pistas e energia.

- **visitados:** Aponta para o índice das situações já visitadas durante a tentativa. Serve para avisar sobre repetições; não bloqueia um movimento manual válido.

- **caminho:** Guarda os índices dos locais percorridos, incluindo a origem, em um array fixo de 100 posições.

- **n_caminho:** Conta os locais usados no array caminho. Ao desfazer um movimento, esse número diminui em uma unidade.

### Jogo


**Fonte literal: src/jogo.c · linhas 15–23.**

<!-- fonte:src/jogo.c:15:23 -->
```c
typedef struct {
    FILE *entrada, *saida;
    unsigned long semente;
    unsigned int selos;
    int quantidade, avaliador, fim, criterio;
    int trilha[100], n_trilha;
    char pendente[512];
    int tem_pendente;
} Jogo;
```

- **entrada:** Aponta para o FILE emprestado de onde o menu lê os comandos. jogo_executar não fecha esse stream.

- **saida:** Aponta para o FILE emprestado que recebe menus, mensagens e resultados. jogo_executar não fecha esse stream.

- **semente:** Guarda a semente configurada para gerar e embaralhar os lotes e reproduzir os experimentos.

- **selos:** Guarda as cinco conquistas do console nos bits 1, 2, 4, 8 e 16. Elas duram somente durante a execução atual.

- **quantidade:** Guarda a quantidade de fichas escolhida na configuração do console.

- **avaliador:** Indica se o modo avaliador permite acessar as fases sem passar pelo bloqueio de acesso sequencial.

- **fim:** Indica que a leitura encontrou o fim da entrada e que os menus devem encerrar. Não é um ponteiro para o fim de uma lista.

- **criterio:** Guarda o critério configurado para ordenar a tabela de comparação dos relatórios.

- **trilha:** Guarda os índices dos locais do último caminho preservado para a auditoria final.

- **n_trilha:** Conta as posições válidas do array trilha.

- **pendente:** Guarda uma linha lida durante uma pausa que precisa ser reaproveitada como comando, em vez de ser perdida.

- **tem_pendente:** Indica que pendente contém uma linha que a próxima leitura deve consumir antes de acessar o stream.

## Objetivo: diretor do console

O módulo coordena o console. Jogo mantém a configuração, a entrada, a saída e as conquistas da sessão. PartidaMapa representa uma tentativa de caminhada, com seu mapa, estado, histórico e caminho. Separar esses contextos permite reiniciar a caminhada sem transformar o menu inteiro em uma única estrutura confusa.


**Fonte literal: src/jogo.c · linhas 66–88.**

<!-- fonte:src/jogo.c:66:88 -->
```c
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
```


**Como ler partida_mover, por blocos:**

- A função zera a saída opcional repetido e chama aplicar_movimento para preparar proximo. Se o movimento for recusado, o estado atual não muda.
- A consulta à árvore verifica se a chave do próximo estado já foi visitada. Antes de publicar o movimento, a função verifica espaço no caminho e empilha a chave do estado antigo.
- avl_inserir registra o próximo estado. Se faltar memória nessa etapa, pilha_pop desfaz a inclusão no histórico e a função informa falha.
- Só depois dessas etapas o código atualiza estado e caminho e escreve a mensagem de sucesso. O conjunto de visitados apenas avisa sobre repetições; não bloqueia movimentos manuais válidos.


**Fonte literal: src/jogo.c · linhas 92–100.**

<!-- fonte:src/jogo.c:92:100 -->
```c
int partida_desfazer(PartidaMapa *p)
{
    int chave;
    if (p == NULL || !pilha_pop(p->historico, &chave)) return 0;
    p->estado.posicao = chave % 100; chave /= 100;
    p->estado.energia = chave % 100; p->estado.pistas = (unsigned int)(chave/100);
    p->n_caminho--;
    return 1;
}
```


**Como ler partida_desfazer:** pilha_pop tenta obter a chave do estado anterior. Se não houver histórico, a função devolve zero. O resto da divisão por 100 recupera a posição; dividir por 100 remove esse campo. O próximo resto recupera a energia, e a divisão restante recupera as pistas. A função reduz n_caminho e devolve sucesso. A árvore histórica de visitados permanece, pois registra que uma situação já ocorreu.

- Antes de andar de A para C, o estado é (A, pistas 0, energia 8), e o caminho é [A].
- Depois do movimento, o estado é (C, pistas 0, energia 7), e o caminho é [A, C].
- Depois de partida_desfazer, o estado volta a (A, pistas 0, energia 8), e o caminho volta a [A]. Desfazer restaura todos os campos, não apenas a letra do local.

**Fluxo das cinco fases:**

- fase1 gera as fichas, ordena uma cópia e confere tanto a ordem quanto a integridade.
- fase2 transforma a escolha do menu em uma ação sobre a frente da fila ou o topo da pilha e chama as funções da triagem.
- fase3 traduz o local escolhido e usa as funções da partida para mover ou desfazer.
- fase4 compara estados completos e apresenta um laboratório de inserção e busca em AVL.
- fase5 lê a trilha, confere a consistência e apresenta os experimentos comparativos. O modo avaliador libera o acesso às fases, mas não dispensa essa conferência final. Os selos só duram a execução atual.

A ajudante ler usa fgets e consome o excesso de uma linha longa antes da próxima leitura. O fim da entrada, indicado por EOF, encerra os menus com segurança. inteiro e semente_ler verificam a conversão e a faixa permitida, enquanto igual permite comparar comandos sem distinguir maiúsculas. O buffer pendente preserva uma escolha que tenha sido lida durante uma pausa. As funções de demonstração, como solver_f1 e solver_mapa, chamam os módulos reais sem conceder selos ao modo manual.

**Memória e custo:** partida_destruir libera o mapa, a pilha e a árvore de visitados. partida_reiniciar cria as estruturas substitutas antes de liberar as antigas. Mover custa O(grau + log S), e desfazer custa O(1); reiniciar inclui o custo de liberar os visitados. A duração do menu depende dos comandos e algoritmos escolhidos. jogo_executar devolve 1 se receber streams NULL e 0 no encerramento normal, sem fechar os streams emprestados.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### partida_criar


**Fonte literal: src/jogo.h · linhas 16–16.**

<!-- fonte:src/jogo.h:16:16 -->
```c
PartidaMapa *partida_criar(int energia);
```

**Parâmetros:** energia: energia final ou inicial conforme operação.

**Contrato do header:** Cria partida do mapa grande com energia 0..99, dono/NULL. O(V+E).

**Implementação:** Constroi mapa grande e estruturas da partida; dono/NULL, O(V+E).

### partida_destruir


**Fonte literal: src/jogo.h · linhas 18–18.**

<!-- fonte:src/jogo.h:18:18 -->
```c
void partida_destruir(PartidaMapa *p);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura).

**Contrato do header:** Libera partida, NULL permitido, O(S+V+E).

**Implementação:** Libera partida e estruturas possuidas, aceita NULL; O(S+V+E).

### partida_reiniciar


**Fonte literal: src/jogo.h · linhas 21–21.**

<!-- fonte:src/jogo.h:21:21 -->
```c
int partida_reiniciar(PartidaMapa *p);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura).

**Contrato do header:** Reinicia somente a partida, mantendo configuracao de energia. 1 sucesso/0 erro atomico; O(S+V+E) pela liberacao de visitados.

**Implementação:** Reinicia transacionalmente, preserva a energia inicial; 1/0, O(S).

### partida_mover


**Fonte literal: src/jogo.h · linhas 25–25.**

<!-- fonte:src/jogo.h:25:25 -->
```c
int partida_mover(PartidaMapa *p, int destino, int *repetido, char *buf, size_t cap);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura); destino: buffer de saída ou índice do local de destino, conforme tipo; repetido: endereço opcional de aviso de estado já visitado; buf: buffer opcional para mensagem; cap: capacidade de vetor/buffer em unidades do tipo.

**Contrato do header:** Usa aplicar_movimento, guarda estado anterior em pilha e consulta AVL. Retorna 1/0 e aviso em buf; repetido opcional recebe flag. O(log S+grau). Falhas/acoes invalidas nao mudam estado, caminho ou historico.

**Implementação:** Valida com a MESMA regra do solver e so entao registra historico/AVL. 1 sucesso/0 erro, O(log S+grau); pop desfaz push se AVL nao alocar.

### partida_desfazer


**Fonte literal: src/jogo.h · linhas 28–28.**

<!-- fonte:src/jogo.h:28:28 -->
```c
int partida_desfazer(PartidaMapa *p);
```

**Parâmetros:** p: estrutura da operação (tipo na assinatura).

**Contrato do header:** Restaura ultimo estado da pilha; 1/0, O(1). Visitados historicos permanecem para avisar retornos (nao bloqueiam movimentos).

**Implementação:** Decodifica chave guardada na pilha, restaura energia/pistas/local. Visitados e memoria historica da partida, nao bloqueio. Retorna 1/0, O(1).

### jogo_executar


**Fonte literal: src/jogo.h · linhas 31–31.**

<!-- fonte:src/jogo.h:31:31 -->
```c
int jogo_executar(FILE *entrada, FILE *saida);
```

**Parâmetros:** entrada: FILE de comandos emprestado; saida: stream ou endereço de saída conforme tipo.

**Contrato do header:** Menu completo em streams emprestados. Retorna 0 inclusive EOF; 1 se streams NULL. Custos das operacoes escolhidas.

**Implementação:** Loop principal, sem estado global nem dependencia de terminal. Entradas invalidas retornam ao menu; EOF encerra todos os niveis. Retorna 0 sucesso/EOF ou 1 streams invalidos; custo das fases escolhidas.


# 15. main e interface ASCII — main/tela

**Arquivos cobertos:** src/main.c, src/tela.h.

## Estruturas: declaração e campos

Não declara novas structs. Reutiliza os tipos dos módulos incluídos.

## Objetivo: entrada e moldura

main.c entrega a entrada padrão stdin e a saída padrão stdout ao menu e repassa seu código de saída. tela.h reúne a macro de formatação e as pequenas funções static inline que desenham a interface. Não existe um arquivo tela.c faltando: essa organização é intencional. Esses dois arquivos não declaram novas structs.


**Fonte literal: src/main.c · linhas 9–12.**

<!-- fonte:src/main.c:9:12 -->
```c
int main(void)
{
    return jogo_executar(stdin,stdout);
}
```


**Como ler main:** int informa que a função devolve o código de saída do processo. void dentro dos parênteses informa que ela não recebe parâmetros. A única instrução chama jogo_executar com stdin e stdout e devolve seu resultado. Os streams podem representar o teclado e a tela ou um redirecionamento. Assim, ./urna < dados/demo_completa.txt usa exatamente o mesmo main, mas lê comandos de um arquivo.


**Fonte literal: src/tela.h · linhas 24–41.**

<!-- fonte:src/tela.h:24:41 -->
```c
static inline void tela_linha(FILE *s, const char *texto)
{
    do {
        size_t n = 0, corte, i;
        while (texto[n] && texto[n] != '\n' && n < 68) n++;
        corte = n;
        if (n == 68 && texto[n] && texto[n] != '\n' && texto[n] != ' ') {
            while (corte > 0 && texto[corte] != ' ') corte--;
            if (corte == 0) corte = n;
        }
        fputs("| ",s); fwrite(texto,1,corte,s);
        for (i = corte; i < 68; i++) fputc(' ',s);
        fputs(" |\n",s);
        texto += corte;
        if (*texto == '\n') texto++;
        else while (*texto == ' ') texto++;
    } while (*texto);
}
```


**Como ler tela_linha, por blocos:**

- O do/while garante pelo menos uma linha desenhada, mesmo para um texto vazio. As variáveis locais controlam o comprimento e o ponto de corte.
- O primeiro while procura até 68 bytes, uma quebra de linha ou o final do texto. Se o limite cair dentro de uma palavra, o bloco seguinte tenta recuar até um espaço.
- Se a palavra inteira for longa demais, o código mantém o corte no limite, para não ficar preso sem avançar.
- As chamadas de saída desenham a borda esquerda, o trecho escolhido, os espaços de preenchimento e a borda direita.
- Por último, o ponteiro avança pelo trecho impresso e consome a quebra ou os espaços separadores. A repetição continua se ainda houver texto. A largura externa é de 72 colunas e o conteúdo ocupa 68; o cálculo foi pensado para bytes ASCII, não para a largura visual geral de Unicode.

TELA_DIZER formata a mensagem com snprintf em um buffer local de 4096 bytes e depois chama tela_linha. Seu do/while com condição zero permite usar a macro como um único comando. Isso não significa que um texto de tamanho arbitrário caiba no buffer. tela_titulo centraliza títulos curtos e encaminha os maiores para quebra; tela_caixa combina bordas, título e texto. tela_cofre desenha cinco cadeados conforme os bits 1, 2, 4, 8 e 16 dos selos, sem alterar o progresso. Quando os cinco bits estão presentes, o valor é 31 e o desenho mostra a porta aberta. As funções de nome devolvem strings emprestadas.

**Memória e custo:** as funções usam buffers locais fixos, sem malloc nem free. Processar texto custa O(bytes), enquanto nomes e desenho do cofre têm trabalho limitado, O(1). As ajudantes em geral pressupõem stream e texto válidos. Não afirme que aceitam NULL sem conferir os testes daquela função.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### main


**Fonte literal: src/main.c · linhas 9–9.**

<!-- fonte:src/main.c:9:9 -->
```c
int main(void)
```

**Parâmetros:** nenhum.

**Contrato do header:** Inicia menu e devolve codigo do jogo; recursos pertencem a jogo_executar. Tempo/espaco dependem das fases e algoritmos escolhidos pelo usuario.

**Retorno, recusas e custo:** Devolve jogo_executar(stdin,stdout); O(duração da sessão), sem alocação própria.

### tela_borda


**Fonte literal: src/tela.h · linhas 17–17.**

<!-- fonte:src/tela.h:17:17 -->
```c
static inline void tela_borda(FILE *s)
```

**Parâmetros:** s: segundo/status ou stream, conforme o tipo mostrado.

**Contrato do header:** Desenha borda de 72 colunas; O(72), sem retorno.

### tela_linha


**Fonte literal: src/tela.h · linhas 24–24.**

<!-- fonte:src/tela.h:24:24 -->
```c
static inline void tela_linha(FILE *s, const char *texto)
```

**Parâmetros:** s: segundo/status ou stream, conforme o tipo mostrado; texto: string de entrada.

**Contrato do header:** Enquadra texto multilinha em 72 colunas, quebra em espacos quando possivel. Nao modifica texto; O(bytes), memoria constante.

### tela_titulo


**Fonte literal: src/tela.h · linhas 44–44.**

<!-- fonte:src/tela.h:44:44 -->
```c
static inline void tela_titulo(FILE *s, const char *titulo)
```

**Parâmetros:** s: segundo/status ou stream, conforme o tipo mostrado; titulo: título emprestado da caixa.

**Contrato do header:** Centraliza titulo curto, texto maior usa quebra normal; O(bytes).

### tela_caixa


**Fonte literal: src/tela.h · linhas 57–57.**

<!-- fonte:src/tela.h:57:57 -->
```c
static inline void tela_caixa(FILE *s, const char *titulo, const char *texto)
```

**Parâmetros:** s: segundo/status ou stream, conforme o tipo mostrado; titulo: título emprestado da caixa; texto: string de entrada.

**Contrato do header:** Caixa com titulo e texto, O(bytes); FILE emprestado.

### tela_cofre


**Fonte literal: src/tela.h · linhas 65–65.**

<!-- fonte:src/tela.h:65:65 -->
```c
static inline void tela_cofre(FILE *s, unsigned int selos)
```

**Parâmetros:** s: segundo/status ou stream, conforme o tipo mostrado; selos: máscara das cinco conquistas.

**Contrato do header:** Desenha cofre e cinco cadeados segundo os bits de selos; s e emprestado. Sem retorno, O(5); [X] fechado e [/] aberto, nao muda o progresso.

### tela_nome_sort


**Fonte literal: src/tela.h · linhas 92–92.**

<!-- fonte:src/tela.h:92:92 -->
```c
static inline const char *tela_nome_sort(int numero)
```

**Parâmetros:** numero: seletor numérico do nome didático.

**Contrato do header:** Nomes completos para escolhas numericas; retorno emprestado, O(1).

### tela_nome_busca


**Fonte literal: src/tela.h · linhas 99–99.**

<!-- fonte:src/tela.h:99:99 -->
```c
static inline const char *tela_nome_busca(int numero)
```

**Parâmetros:** numero: seletor numérico do nome didático.

**Contrato do header:** Traduz metodo 0..2 para nome didatico; retorno emprestado, O(1).

### tela_nome_pistas


**Fonte literal: src/tela.h · linhas 108–108.**

<!-- fonte:src/tela.h:108:108 -->
```c
static inline const char *tela_nome_pistas(unsigned int pistas)
```

**Parâmetros:** pistas: dado da operação, com tipo e direção indicados no contrato.

**Contrato do header:** Nomeia as duas pistas pelos bits do estado, sem mudar regras; O(1).

### tela_rotacoes


**Fonte literal: src/tela.h · linhas 116–116.**

<!-- fonte:src/tela.h:116:116 -->
```c
static inline void tela_rotacoes(FILE *saida, const unsigned long *rotacoes)
```

**Parâmetros:** saida: stream ou endereço de saída conforme tipo; rotacoes: dado da operação, com tipo e direção indicados no contrato.

**Contrato do header:** Explica contadores de rotacoes ja medidos; saida emprestada, O(1). As posicoes seguem EE/DD/ED/DE da implementacao, nao novos calculos.


# 16. Ponte WebAssembly — web_api

**Arquivos cobertos:** src/web_api.h, src/web_api.c.

## Estruturas: declaração e campos

### PartidaWeb


**Fonte literal: src/web_api.c · linhas 22–35.**

<!-- fonte:src/web_api.c:22:35 -->
```c
typedef struct {
    Lote *origem, *ordenado;
    unsigned int seed, selos;
    int criterio, ultimo, medido[3], auditado[3], pergunta;
    Metricas metricas[3];
    Triagem *triagem;
    Grafo *grafo;
    Estado estado;
    int caminho[100], n_caminho;
    Avl *avl;
    char rotacao[256], relatorio[32768];
    ResultadoBusca *buscas[2][3];
    int consistente, comparativo;
} PartidaWeb;
```

- **origem:** Aponta para o lote original desta partida, mantido para ordenar cópias e conferir integridade.

- **ordenado:** Aponta para a cópia do lote produzida pela última ordenação. Pode ser NULL antes de ordenar ou depois de gerar outro lote.

- **seed:** Guarda a semente usada na geração e no embaralhamento das fichas desta partida.

- **selos:** Guarda as cinco conquistas desta partida nos bits 1, 2, 4, 8 e 16. A demonstração e a partida manual usam contextos separados.

- **criterio:** Guarda o critério escolhido para a ordenação atual das fichas, de 1 a 4.

- **ultimo:** Guarda o número do último algoritmo de ordenação executado. Começa com zero, antes de haver resultado.

- **medido:** Indica quais dos três algoritmos têm métricas disponíveis. Os índices zero, um e dois correspondem a Bubble, Merge e Quick.

- **auditado:** Indica quais resultados passaram tanto pela conferência de integridade quanto pela verificação da ordem completa.

- **pergunta:** Registra o progresso nas duas perguntas de comparação de estados que antecedem o laboratório de árvores.

- **metricas:** Guarda as medições dos três algoritmos de ordenação, nas posições de Bubble, Merge e Quick.

- **triagem:** Aponta para a central de evidências desta partida. Seus movimentos não são compartilhados com a outra partida de demonstração ou manual.

- **grafo:** Aponta para o mapa usado pela caminhada desta partida.

- **estado:** Guarda a posição, as pistas e a energia atuais da caminhada desta partida.

- **caminho:** Guarda até 100 índices de locais da caminhada, incluindo o ponto de partida.

- **n_caminho:** Conta quantos locais estão registrados no array caminho.

- **avl:** Aponta para a árvore de chaves inseridas no laboratório da quarta fase. Ela pertence a esta partida.

- **rotacao:** Guarda a mensagem que descreve o último evento de rebalanceamento apresentado pelo laboratório.

- **relatorio:** Guarda o texto produzido para a auditoria e o comparativo da quinta fase, em um buffer fixo de 32768 caracteres.

- **buscas:** Guarda os seis resultados usados no painel comparativo: dois cenários de mapa, cada um com BFS, DFS iterativa e DFS recursiva.

- **consistente:** Indica se a auditoria aprovou a trilha desta partida com a condição de selos recebida.

- **comparativo:** Indica se a geração do relatório comparativo terminou com sucesso.

## Objetivo: ponte C com a página

A ponte mantém duas partidas independentes: manual e demonstracao. Cada uma possui seus próprios lotes, sua triagem, seu mapa, sua árvore e seus resultados. Outros dados estáticos controlam o Solver, as mensagens, a serialização JSON, a pontuação e o quiz. O vetor ranking_local recebe dez pontuações fornecidas pelo JavaScript; isso não é um sistema de autenticação.


**Fonte literal: src/web_api.c · linhas 384–397.**

<!-- fonte:src/web_api.c:384:397 -->
```c
WEB const char *web_f1_generate(unsigned int seed, int n)
{
    Lote *novo;
    if (!preparar()) return responder();
    if (n < 10 || n > MAX_REGISTROS) { informar(0,"Escolha de 10 a 1000000 fichas. Voce pode usar os botoes rapidos para comecar."); return responder(); }
    novo = lote_criar(n);
    if (!novo || lote_gerar(novo,n,seed) != n) { lote_destruir(novo); informar(0,"Nao consegui gerar as fichas."); return responder(); }
    lote_embaralhar(novo,seed);
    lote_destruir(manual.origem); lote_destruir(manual.ordenado);
    manual.origem = novo; manual.ordenado = NULL; manual.seed = seed; manual.ultimo = 0;
    memset(&traco,0,sizeof traco);
    memset(manual.medido,0,sizeof manual.medido); memset(manual.auditado,0,sizeof manual.auditado);
    informar(1,"Lote gerado e embaralhado. Escolha como arrumar as fichas."); return responder();
}
```


**Como ler web_f1_generate, por blocos:**

- preparar inicializa os recursos se necessário. O teste seguinte aceita uma quantidade entre 10 e MAX_REGISTROS; fora da faixa, devolve uma resposta JSON de recusa.
- lote_criar e lote_gerar preparam um candidato novo. Se houver falha, apenas esse candidato é destruído, preservando os lotes anteriores.
- lote_embaralhar organiza o candidato com a semente recebida. Só depois disso os lotes antigos são liberados e o novo lote é publicado na partida manual.
- As últimas instruções limpam o traço e as flags de medição, escrevem a mensagem e chamam responder. O comentário de web_api.h que ainda diz de 0 a 9999 está desatualizado: a implementação exige no mínimo 10 e a configuração web de registro.h permite até um milhão.

**Exemplo de chamadas da página:**

- web_init prepara 100 fichas com semente 42 e nenhum selo manual.
- web_f1_sort(2, 4) ordena com Merge e critério completo. Quando a auditoria é aprovada, o primeiro selo é concedido e libera a segunda fase.
- web_f2_move(2) guarda E1 na pilha temporária da triagem. web_state pode então consultar o retrato atualizado da partida em JSON.
- Uma demonstração do Solver altera suas próprias estruturas, sem dar selos à partida manual.
- web_shutdown libera os recursos. Uma consulta posterior pode inicializar outra partida, porque preparar também é usado para inicialização sob demanda.


**Fonte literal: src/web_api.c · linhas 63–73.**

<!-- fonte:src/web_api.c:63:73 -->
```c
static void anexar(const char *formato, ...)
{
    int n;
    va_list args;
    if (excedeu) return;
    va_start(args,formato);
    n = vsnprintf(json+usado,sizeof json-usado,formato,args);
    va_end(args);
    if (n < 0 || (size_t)n >= sizeof json-usado) excedeu = 1;
    else usado += (size_t)n;
}
```


**Como ler anexar, por blocos:**

- O primeiro teste encerra a ajudante se uma escrita anterior já excedeu o buffer. Assim, não se continua montando uma resposta que já falhou.
- va_start prepara os argumentos variáveis, e vsnprintf tenta escrever somente no espaço que resta a partir de json + usado. va_end encerra o uso desses argumentos.
- Um retorno negativo indica erro de formatação; um tamanho maior ou igual ao espaço disponível indica que o conteúdo não coube. Em ambos os casos, excedeu passa a 1.
- Quando tudo cabe, usado aumenta pelo número de bytes acrescentados. A ajudante texto faz o escape de aspas, barras e caracteres de controle das strings. Se excedeu estiver marcado, responder devolve um JSON de erro completo, e não uma estrutura cortada.

O buffer json é estático e tem 8 MiB. Quem chama precisa copiar a resposta antes da próxima chamada, não deve usar free nela e não pode tratar a API como reentrante.

Os seletores precisam ser interpretados conforme a chamada. Para ordenar, 1 escolhe Bubble, 2 escolhe Merge, 3 escolhe Quick e 4 escolhe todos. Os critérios vão de 1 a 4, e os movimentos da triagem vão de 1 a 5. Nas perguntas de igualdade, 1 significa iguais e 2 significa diferentes. Nas rotações, 0 significa nenhum giro e 1 a 4 representam EE, DD, ED e DE. As funções de ranking usam void ou int; as demais devolvem um ponteiro const char* para JSON. Os campos ok e message informam sucesso ou recusa, como acesso bloqueado, argumento inválido ou falta de memória.

Acima de 20000 fichas, o Bubble é bloqueado ou pulado na comparação conjunta. O Quick também é limitado nos critérios parciais, que podem gerar muitos empates. A ajudante fichas serializa apenas as primeiras 24 fichas para exibição, embora o C processe o lote inteiro. Na quinta fase, o painel apresenta seis buscas em dois cenários, enquanto o relatório textual compara quatro cenários. São duas tabelas com propósitos diferentes.

**Memória e custo:** liberar destrói os recursos de uma partida e zera seu descritor. As reinicializações preparam estruturas substitutas antes da troca quando necessário. No navegador, tmpfile usa o sistema de arquivos em memória MEMFS, e não o disco do aluno. A montagem da resposta acrescenta serialização ao custo do algoritmo; portanto, web_state não tem custo O(1) universal. A pontuação é calculada no C, mas os registros locais fornecidos pelo usuário ainda podem ser adulterados.


## Catálogo público: assinatura, parâmetros e contrato

Os contratos do header e da implementação são apresentados separadamente; se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; custos incluem a operação principal, e a API web acrescenta serialização.

### web_init


**Fonte literal: src/web_api.h · linhas 9–9.**

<!-- fonte:src/web_api.h:9:9 -->
```c
const char *web_init(void);
```

**Parâmetros:** nenhum.

**Contrato do header:** Inicializa/reinicia tudo; libera a partida anterior. Retorna JSON.

**Implementação:** Reinicia ambas as memorias e o cofre; JSON. O(memoria anterior+N^2).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_state


**Fonte literal: src/web_api.h · linhas 11–11.**

<!-- fonte:src/web_api.h:11:11 -->
```c
const char *web_state(void);
```

**Parâmetros:** nenhum.

**Contrato do header:** Consulta sem jogar; inicializa na primeira chamada. Retorna JSON.

**Implementação:** Consulta completa sem efeitos na partida; JSON. O(snapshot).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_race


**Fonte literal: src/web_api.h · linhas 13–13.**

<!-- fonte:src/web_api.h:13:13 -->
```c
const char *web_race(int aposta);
```

**Parâmetros:** aposta: algoritmo escolhido, de 1 a 3.

**Contrato do header:** Corrida por comparacoes, aposta 1..3; bonus unico calculado no C.

**Implementação:** Roda os sorts existentes no mesmo lote e premia uma unica aposta.

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_rotation_start


**Fonte literal: src/web_api.h · linhas 15–15.**

<!-- fonte:src/web_api.h:15:15 -->
```c
const char *web_rotation_start(void);
```

**Parâmetros:** nenhum.

**Contrato do header:** Gera desafio AVL ou responde: 0 nenhuma; 1 EE; 2 DD; 3 ED; 4 DE.

**Implementação:** Sequencias didaticas em C; previsao usa copia exata e a insercao AVL real.

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_rotation_answer


**Fonte literal: src/web_api.h · linhas 16–16.**

<!-- fonte:src/web_api.h:16:16 -->
```c
const char *web_rotation_answer(int resposta);
```

**Parâmetros:** resposta: seletor de resposta conforme função (igualdade ou rotação).

**Implementação:** So aceita uma resposta por desafio e mostra o giro feito no C.

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_rank_slot


**Fonte literal: src/web_api.h · linhas 18–18.**

<!-- fonte:src/web_api.h:18:18 -->
```c
void web_rank_slot(int indice, int valor);
```

**Parâmetros:** indice: posição lógica, começando em zero; valor: inteiro a inserir ou endereço para receber inteiro.

**Contrato do header:** Ranking: slots ausentes recebem -1; posicao calculada no C, empate apos.

**Retorno, recusas e custo:** Grava o valor na posição indicada, de 0 a 9. Ignora índice inválido e não devolve valor. Seu custo é O(1). O JavaScript precisa fornecer -1 para uma posição ausente.

### web_rank_position


**Fonte literal: src/web_api.h · linhas 19–19.**

<!-- fonte:src/web_api.h:19:19 -->
```c
int web_rank_position(void);
```

**Parâmetros:** nenhum.

**Retorno, recusas e custo:** Conta valores locais maiores ou iguais à pontuação atual e devolve uma posição de 0 a 10, depois dos empatados. O custo é O(10), sem inicialização automática.

### web_f1_generate


**Fonte literal: src/web_api.h · linhas 21–21.**

<!-- fonte:src/web_api.h:21:21 -->
```c
const char *web_f1_generate(unsigned int seed, int n);
```

**Parâmetros:** seed: semente da geração web; n: quantidade usada.

**Contrato do header:** Gera N=0..9999 fichas e embaralha pela semente; retorna JSON.

**Implementação:** Gera lote novo atomicamente, entre 10 e um milhao; tempo/espaco O(N).

**Retorno, recusas e custo:** Aceita de 10 a 1000000 fichas na configuração web. O intervalo de 0 a 9999 no comentário antigo do header está desatualizado. Devolve JSON com ok e message e recusa faixa inválida ou falha de alocação. Usa tempo e espaço O(n), além da serialização.

### web_f1_shuffle


**Fonte literal: src/web_api.h · linhas 23–23.**

<!-- fonte:src/web_api.h:23:23 -->
```c
const char *web_f1_shuffle(void);
```

**Parâmetros:** nenhum.

**Contrato do header:** Embaralha o lote atual com a mesma semente; retorna JSON.

**Implementação:** Embaralha de novo o lote atual; nao apaga conquistas. O(N).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_f1_sort


**Fonte literal: src/web_api.h · linhas 25–25.**

<!-- fonte:src/web_api.h:25:25 -->
```c
const char *web_f1_sort(int algoritmo, int criterio);
```

**Parâmetros:** algoritmo: 1 Bubble,2 Merge,3 Quick (4 todos somente na API); criterio: 1 zona,2 seção composta,3 horário composto,4 ID composto.

**Contrato do header:** Ordena copias: algoritmo 1..3 ou 4=todos; criterio 1..4. Retorna JSON.

**Implementação:** Ordena pelo modulo C; selos apenas na memoria manual; O(N^2).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_f2_move


**Fonte literal: src/web_api.h · linhas 27–27.**

<!-- fonte:src/web_api.h:27:27 -->
```c
const char *web_f2_move(int movimento);
```

**Parâmetros:** movimento: opção de 1 a 5 da triagem.

**Contrato do header:** Move pela frente/topo: 1..4 movimentos, 5 desfazer. Retorna JSON.

**Implementação:** Movimento automatico, incluindo desfazer, pela regra publica. O(h*6).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_f2_reset


**Fonte literal: src/web_api.h · linhas 29–29.**

<!-- fonte:src/web_api.h:29:29 -->
```c
const char *web_f2_reset(void);
```

**Parâmetros:** nenhum.

**Contrato do header:** Reinicia so a triagem, preservando selos. Retorna JSON.

**Implementação:** Troca a triagem somente se a alocacao der certo; O(6+h).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_f3_move


**Fonte literal: src/web_api.h · linhas 31–31.**

<!-- fonte:src/web_api.h:31:31 -->
```c
const char *web_f3_move(int destino);
```

**Parâmetros:** destino: buffer de saída ou índice do local de destino, conforme tipo.

**Contrato do header:** Aplica a regra unica de movimento ao indice do vizinho. Retorna JSON.

**Implementação:** Movimento do mapa sem duplicar portas, pistas ou energia. O(grau).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_f3_reset


**Fonte literal: src/web_api.h · linhas 33–33.**

<!-- fonte:src/web_api.h:33:33 -->
```c
const char *web_f3_reset(void);
```

**Parâmetros:** nenhum.

**Contrato do header:** Reinicia mapa e trilha, preservando selos. Retorna JSON.

**Implementação:** Volta ao estado inicial do grafo, mantendo conquistas; O(1).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_f4_answer


**Fonte literal: src/web_api.h · linhas 35–35.**

<!-- fonte:src/web_api.h:35:35 -->
```c
const char *web_f4_answer(int resposta);
```

**Parâmetros:** resposta: seletor de resposta conforme função (igualdade ou rotação).

**Contrato do header:** Responde 1=iguais ou 2=diferentes; duas perguntas. Retorna JSON.

**Implementação:** Compara chaves completas das mesmas duas perguntas do console; O(1).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_f4_insert


**Fonte literal: src/web_api.h · linhas 37–37.**

<!-- fonte:src/web_api.h:37:37 -->
```c
const char *web_f4_insert(int chave);
```

**Parâmetros:** chave: chave da árvore.

**Contrato do header:** Insere chave de -99999999..99999999 na AVL propria. Retorna JSON.

**Implementação:** Guarda numero na AVL e explica rotacoes a partir dos contadores. O(log A).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_f4_find


**Fonte literal: src/web_api.h · linhas 39–39.**

<!-- fonte:src/web_api.h:39:39 -->
```c
const char *web_f4_find(int chave);
```

**Parâmetros:** chave: chave da árvore.

**Contrato do header:** Busca chave na AVL propria, sem inserir. Retorna JSON.

**Implementação:** Busca nao altera a arvore nem as rotacoes; O(log A).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_f4_reset


**Fonte literal: src/web_api.h · linhas 41–41.**

<!-- fonte:src/web_api.h:41:41 -->
```c
const char *web_f4_reset(void);
```

**Parâmetros:** nenhum.

**Contrato do header:** Limpa perguntas e AVL, preservando selos. Retorna JSON.

**Implementação:** Reinicia perguntas e laboratorio de modo atomico; O(A).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_f4_finish


**Fonte literal: src/web_api.h · linhas 43–43.**

<!-- fonte:src/web_api.h:43:43 -->
```c
const char *web_f4_finish(void);
```

**Parâmetros:** nenhum.

**Contrato do header:** Termina laboratorio apos as duas respostas corretas. Retorna JSON.

**Implementação:** Mantem o criterio do console: duas respostas permitem terminar; O(1).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_f5_run


**Fonte literal: src/web_api.h · linhas 46–46.**

<!-- fonte:src/web_api.h:46:46 -->
```c
const char *web_f5_run(void);
```

**Parâmetros:** nenhum.

**Contrato do header:** Audita a ultima trilha; compara BFS/DFS nos cenarios existentes. Selo 5 exige explicitamente os quatro anteriores. Retorna JSON.

**Implementação:** A quinta conquista depende explicitamente dos quatro bits anteriores. Mesmo uma trilha correta sem esses selos nao concede selo 5.

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_solver_start


**Fonte literal: src/web_api.h · linhas 48–48.**

<!-- fonte:src/web_api.h:48:48 -->
```c
const char *web_solver_start(int fase);
```

**Parâmetros:** fase: fase de 1 a 5; no Solver, 6 seleciona todas.

**Contrato do header:** Demonstra fase 1..5 ou 6=todas em contexto separado, sem selos. JSON.

**Implementação:** Inicia Solver em contexto proprio, preservando inclusive trilha manual. Custos dos algoritmos demonstrados, nenhuma conquista manual.

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_solver_next


**Fonte literal: src/web_api.h · linhas 50–50.**

<!-- fonte:src/web_api.h:50:50 -->
```c
const char *web_solver_next(void);
```

**Parâmetros:** nenhum.

**Contrato do header:** Reaplica uma acao real da BFS da triagem ou avanca de fase. JSON.

**Implementação:** Replay usa as acoes/itens retornados pela BFS, jamais uma lista fixa. Ao concluir pode avancar de fase no Solver de todas. O(acao ou busca).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.

### web_shutdown


**Fonte literal: src/web_api.h · linhas 52–52.**

<!-- fonte:src/web_api.h:52:52 -->
```c
const char *web_shutdown(void);
```

**Parâmetros:** nenhum.

**Contrato do header:** Libera memoria para teste nativo/encerramento; retorna JSON minimo.

**Implementação:** Libera memorias para encerramento e testes de vazamento; O(S+N+A).

**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. Os testes de fase, acesso, opções e memória são feitos conforme a implementação. O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, da árvore e do traço.


# Perguntas que a professora pode fazer

## Por que Lomuto e o último pivô?

A partição de Lomuto é apresentada na seção 7.1 do Cormen e é simples de acompanhar com fichas. O índice i marca a região com valores menores ou iguais ao pivô. Essa simplicidade não torna o algoritmo sempre mais rápido. Com o último item como pivô, um lote já ordenado, invertido ou com muitos empates pode exigir O(n²). Processar recursivamente só o lado menor protege a pilha de chamadas, mas não elimina esse pior tempo.

## Estabilidade é o mesmo que integridade?

Não. Estabilidade significa manter a ordem original das fichas que empatam na comparação. O Bubble só troca quando encontra um valor estritamente menor, e o Merge escolhe a metade esquerda no empate. O Quick não oferece essa garantia. Integridade significa preservar todas as fichas e todos os seus campos. Uma saída que perdeu uma ficha pode parecer ordenada, mas continua incorreta.

## Por que AVL para visitados e não vetor de letras?

Porque a busca precisa distinguir posição, pistas e energia. Marcar apenas uma letra como visitada confundiria situações com possibilidades futuras diferentes. A AVL guarda a chave do estado completo, garante busca e inserção em O(log n) e permite estudar rotações. O domínio limitado também permitiria outras estruturas. A AVL foi escolhida pelo objetivo didático do projeto, não por ser a melhor escolha em todos os problemas.

## BFS é melhor que DFS?

Depende da pergunta. Com custo de um por movimento e estados completos corretamente representados, a BFS encontra uma solução com o menor número de passos. A DFS pode encontrar uma solução cedo, mas não garante esse mínimo. O uso de memória depende da fronteira e do cenário. Neste programa, a árvore de visitados acrescenta custo logarítmico e a geração de sucessores repete testes de adjacência. Portanto, O(V + E) não descreve sozinho todo o custo da implementação.

## Por que não qsort? malloc e memcpy estão permitidos?

O objetivo do exercício é implementar, medir e explicar os algoritmos. Usar qsort esconderia os passos que o aluno precisa demonstrar. As funções de alocação, cópia de bytes, entrada, saída e relógio servem de infraestrutura. Elas não substituem as implementações de ordenação, fila, pilha, AVL, BFS ou DFS.

## Quem libera? E se malloc falha?

Quem possui a memória deve liberá-la uma única vez. Quem recebe um ponteiro emprestado não deve liberá-lo. Guardar a resposta de realloc em um temporário evita perder o endereço antigo em uma falha. A triagem prepara uma cópia antes de publicar a mudança; no mapa, uma falha da AVL desfaz a inclusão no histórico. Esses cuidados não provam que todos os erros possíveis foram injetados em testes. Confira cada contrato, pois nem toda função aceita NULL.

## Por que 502 e 10502 diferem? O Solver trapaceia?

As pistas mudam as possibilidades futuras, mesmo quando o jogador permanece em C com energia 5. A codificação em base 100 preserva os três campos e distingue essas situações. O Solver usa as buscas e as regras implementadas em C, não uma receita fixa. Sua demonstração roda em contexto separado e não concede selos manuais. O JavaScript desenha a interface, mas isso não torna o ranking local protegido contra adulteração.

## Comparações, movimentos e tempo são equivalentes?

Não. Uma chamada ao comparador, uma cópia de ficha e uma medida de relógio descrevem trabalhos diferentes. Uma troca conta três movimentos; copiar o pivô conta um; uma troca da posição com ela mesma também é contada. O Merge usa um vetor auxiliar e conta essas cópias. Um tempo registrado como zero pode resultar da resolução limitada do relógio. As fotografias do traço acrescentam trabalho, mas não inventam comparações.

## O que demonstrar sem ler?

Pratique explicar os três sorts com fichas pequenas, desenhar a fila circular e o caso ED da AVL, distinguir dono de ponteiro emprestado e executar as sete ações da triagem. Depois, explique por que a busca distingue estados completos e compare BFS com DFS. Na web, siga um botão até a função C chamada. O uso de IA deve ser declarado e não substitui a compreensão do aluno.

# Cormen: capítulos e seções

As referências abaixo usam capítulos e seções, sem números de página. Confirme a edição e a tradução disponíveis. O capítulo sobre grafos é o 22 na terceira edição e o 20 na quarta.

- Aleatoriedade: a seção 5.3 apresenta RANDOMIZE-IN-PLACE/Fisher-Yates. O LCG específico é uma escolha do projeto, não uma prescrição do livro.
- Bubble: consulte o Problema 2-2. Para Merge e divisão e conquista, consulte a seção 2.3; para análise, a seção 2.2 e o capítulo 3.
- Quick e PARTITION: consulte o capítulo 7, especialmente a seção 7.1 e a análise nas seções seguintes.
- Pilha e fila: consulte a seção 10.1; para listas, a seção 10.2. A reconstrução transacional da triagem é uma escolha do EP.
- Busca em árvores: consulte as seções 12.2 e 12.3. Para rotações, consulte a seção 13.2; para AVL, o Problema 13-3 indicado pelos fontes. A AVL não é a árvore rubro-negra apresentada no capítulo 13.
- Grafos: consulte as seções 22.1 na terceira edição e 20.1 na quarta. Para BFS e PRINT-PATH, consulte 22.2 ou 20.2; para DFS, 22.3 ou 20.3.
- JSON, Wasm, menu, pontuação e apresentação são integração própria, não algoritmos do livro.

# Compilação: trechos exatos


**Fonte literal: Makefile · linhas 1–27.**

<!-- fonte:Makefile:1:27 -->
```c
# Urna Logica: jogo integrado, testes e demonstracao reproduzivel.
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pedantic -g
CPPFLAGS = -Isrc -Itests
LDFLAGS =
BIN = build
NOMES = aleatorio registro ordenacao pilha fila lista triagem grafo estado avl busca relatorio jogo integracao pontuacao
EXECUTAVEIS = $(addprefix $(BIN)/teste_,$(NOMES)) $(BIN)/test_web_api

all: urna

testes: $(EXECUTAVEIS)

$(EXECUTAVEIS): src/tela.h

FONTES = $(filter-out src/main.c src/web_api.c,$(wildcard src/*.c))
HEADERS = $(wildcard src/*.h)
urna: src/main.c $(FONTES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ src/main.c $(FONTES) $(LDFLAGS)

$(BIN)/teste_relatorio: tests/teste_relatorio.c tests/apoio.h $(FONTES) $(HEADERS) | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_relatorio.c $(FONTES) $(LDFLAGS)

$(BIN)/teste_integracao: tests/teste_integracao.c tests/apoio.h $(FONTES) $(HEADERS) | $(BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/teste_integracao.c $(FONTES) $(LDFLAGS)

$(BIN)/teste_jogo: tests/teste_jogo.c tests/apoio.h $(FONTES) $(HEADERS) | $(BIN)
```

**Fonte literal: build_web.sh · linhas 29–39.**

<!-- fonte:build_web.sh:29:39 -->
```c
for arquivo in src/*.c; do
    case "$arquivo" in src/main.c|src/jogo.c) ;; *) fontes+=("$arquivo");; esac
done
emcc -std=c99 -Wall -Wextra -pedantic -Werror -O2 -Isrc "${fontes[@]}" \
    --no-entry --shell-file build/web/shell.html \
    -sSINGLE_FILE=1 -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web \
    -sINITIAL_MEMORY=33554432 -sMAXIMUM_MEMORY=536870912 -sABORTING_MALLOC=0 \
    -sSTACK_SIZE=1048576 -sSTACK_OVERFLOW_CHECK=2 \
    -sEXPORTED_RUNTIME_METHODS='["ccall"]' \
    -o dist/urna_logica.html
printf 'Web: dist/urna_logica.html (HTML unico, WebAssembly embutido, offline).\n'
```


# Inventário e checagem literal

Para conferir as citações e as regras editoriais sem gerar o PDF, execute python3 docs/gerar_guia_codigo_c.py --verificar. Para regenerar o PDF e todas as imagens deste Markdown editável, execute python3 docs/gerar_guia_codigo_c.py. O gerador requer Python 3, reportlab, PyMuPDF e fontes DejaVu. Ele localiza os arquivos a partir de seu próprio caminho, por isso também aceita ser chamado pelo caminho absoluto.

Execute as regressões com python3 -m unittest discover -s docs -p testar_guia_codigo_c.py. Elas cobrem entradas normais, vazias e adulteradas, incluindo citações, campos fora de contexto e palavras coladas. O programa docs/verificar_exemplos_guia.c confere números, estados intermediários e caminhos com os módulos originais; ele não integra o jogo. Esses resultados não substituem o estudo de cada linha nem comprovam execução no Dev-C++.

- aleatorio: src/aleatorio.h, src/aleatorio.c
- registro: src/registro.h, src/registro.c
- ordenacao: src/ordenacao.h, src/ordenacao.c
- pilha: src/pilha.h, src/pilha.c
- fila: src/fila.h, src/fila.c
- lista: src/lista.h, src/lista.c
- triagem: src/triagem.h, src/triagem.c
- grafo: src/grafo.h, src/grafo.c
- estado: src/estado.h, src/estado.c
- avl: src/avl.h, src/avl.c
- busca: src/busca.h, src/busca.c
- relatorio: src/relatorio.h, src/relatorio.c
- pontuacao: src/pontuacao.h, src/pontuacao.c
- jogo: src/jogo.h, src/jogo.c
- main/tela: src/main.c, src/tela.h
- web_api: src/web_api.h, src/web_api.c

Os blocos com fonte e intervalo são literais, incluindo espaços e comentários. A numeração apresentada ao lado é externa ao código. O manifesto registra o SHA-256 dos 32 arquivos. Se o fonte mudar, é preciso revisar exemplos e citações, não apenas aceitar outros números de linha. O gerador normalmente lê este Markdown. A opção --expandir só deve ser usada quando ainda houver marcadores de expansão. As descrições de campos ficam em campos_guia_codigo_c.json, organizadas pelo nome da struct. A verificação exige uma explicação específica para cada campo e compara essas descrições com o guia.
