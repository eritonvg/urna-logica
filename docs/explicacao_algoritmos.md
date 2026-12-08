# Algoritmos de ordenação e árvore AVL — explicação detalhada do código C

Arquivos: `src/ordenacao.c`, `src/ordenacao.h`, `src/avl.c`, `src/avl.h`.
Referências: Cormen, *Algoritmos: Teoria e Prática* — seção 2.3 (Merge Sort),
Problema 2-2 (Bubble Sort), capítulo 7 (Quicksort), capítulos 12 e 13 e Problema 13-3 (árvores de busca, rotações e AVL).

---

## Parte 1 — Ordenação

### 1.1 Peças comuns aos três algoritmos

**Ordenação genérica.** As três funções têm a mesma assinatura:

```c
int bubble_sort(void *v, int n, size_t bytes, Comparador cmp, void *ctx, Metricas *m);
```

| Parâmetro | Significado |
|---|---|
| `v` | início do vetor (qualquer tipo, por isso `void *`) |
| `n` | quantidade de elementos |
| `bytes` | tamanho de cada elemento (`sizeof(Registro)`) |
| `cmp` | função que compara dois elementos: negativo, zero ou positivo |
| `ctx` | contexto extra passado ao comparador (aqui, o critério 1..4) |
| `m` | onde gravar comparações, movimentos e tempo |

É a mesma ideia do `qsort` da biblioteca padrão, mas implementada à mão. Como o vetor é
`void *`, o código o trata como bytes (`unsigned char *`) e calcula o endereço do elemento
`i` com `base + i * bytes`. Os elementos são copiados com `memcpy`.

**Comparador com chave composta** (`comparar_registros`):

```c
int c = comparar_int(x->zona, y->zona);
if (c != 0 || criterio == 1) return c;      /* critério 1: só zona          */
c = comparar_int(x->secao, y->secao);
if (c != 0 || criterio == 2) return c;      /* critério 2: zona, seção      */
c = comparar_int(x->timestamp, y->timestamp);
if (c != 0 || criterio == 3) return c;      /* critério 3: + horário        */
return strcmp(x->id, y->id);                /* critério 4: + id (desempate) */
```

Funciona como ordem de dicionário: só se olha o campo seguinte quando o anterior empata.
`comparar_int` devolve `(a > b) - (a < b)`, ou seja, -1, 0 ou 1 sem risco de overflow
(fazer `a - b` poderia estourar). Só o critério 4 gera ordem única, porque o id não se repete.

**Métricas.**
- `preparar` zera os contadores e valida a entrada (vetor nulo, `n` fora do limite,
  `n * bytes` que estouraria `size_t`).
- `terminar` mede o tempo de CPU com `clock()`:
  `tempo_ms = 1000 * (fim - inicio) / CLOCKS_PER_SEC`.
- `trocar` usa um buffer `tmp` e conta **3 movimentos** (tmp←a, a←b, b←tmp).
- Cada chamada a `cmp` soma 1 em `comparacoes`.

---

### 1.2 Bubble Sort — O(n²)

```c
for (i = 0; i < n - 1; i++)
    for (j = n - 1; j > i; j--) {
        unsigned char *a = base + j * bytes, *b = a - bytes;   /* a = v[j], b = v[j-1] */
        m->comparacoes++;
        if (cmp(a, b, ctx) < 0) trocar(a, b, tmp, bytes, m);
    }
```

**Ideia.** O laço interno anda **de trás para frente**, comparando vizinhos. O menor
elemento do trecho ainda não ordenado "borbulha" até a posição `i`. Depois da volta
`i`, as posições `0..i` estão prontas (é a versão do Problema 2-2 do Cormen).

**Exemplo** com `[4, 3, 1]`:
- i=0: j=2 compara 1<3 → troca → `[4,1,3]`; j=1 compara 1<4 → troca → `[1,4,3]`.
- i=1: j=2 compara 3<4 → troca → `[1,3,4]`. Fim.

**Custo.** O laço interno roda (n-1) + (n-2) + … + 1 = **n(n-1)/2** vezes, sempre: não há
parada antecipada. Com 1.000 fichas são 499.500 comparações; com 1.000.000 seriam cerca de
500 bilhões, por isso a versão web bloqueia o Bubble acima de 20.000.

**Propriedades.** É estável (só troca quando `< 0`, nunca em empate) e usa memória extra O(1)
(apenas `tmp`).

---

### 1.3 Merge Sort — O(n log n)

São três funções:

**1. `merge_sort` (interface).** Aloca **um único** vetor auxiliar `aux` de n elementos e
chama `dividir(v, aux, 0, n-1, …)`. Se o `malloc` falhar, o vetor original fica intacto.

**2. `dividir` (recursão, MERGE-SORT do Cormen):**

```c
if (p < r) {
    int q = p + (r - p) / 2;     /* meio, sem overflow de p + r */
    dividir(v, aux, p, q, …);    /* ordena a metade esquerda    */
    dividir(v, aux, q + 1, r, …);/* ordena a metade direita     */
    intercalar(v, aux, p, q, r, …);
}
```

O caso base é `p >= r` (um elemento já está ordenado).

**3. `intercalar` (MERGE):** junta as metades `[p..q]` e `[q+1..r]`, já ordenadas.

```c
for (k = p; k <= r; k++) {
    if (i > q)      origem = j++;        /* esquerda acabou: pega da direita */
    else if (j > r) origem = i++;        /* direita acabou: pega da esquerda */
    else {
        m->comparacoes++;
        if (cmp(v[i], v[j]) <= 0) origem = i++;   /* empate fica com a esquerda */
        else                      origem = j++;
    }
    aux[k] = v[origem];  m->movimentos++;
}
/* depois copia aux[p..r] de volta para v[p..r] */
```

É como juntar dois montes de cartas já ordenados: olha o topo de cada monte e pega o menor.
O `<= 0` faz o empate sair da esquerda, e isso torna o Merge Sort **estável**.

**Exemplo** com `[5, 2, 4, 1]`: divide em `[5,2]` e `[4,1]` → `[2,5]` e `[1,4]` →
intercala: 1 (direita), 2, 4, 5 → `[1,2,4,5]`.

**Custo.** A árvore de recursão tem log₂ n níveis e cada nível intercala n elementos:
**O(n log n)** em todos os casos (melhor, médio e pior). Usa memória extra O(n) para `aux`.
Por ser previsível mesmo com muitos empates, é o único liberado nos critérios 1–3 com mais de 20.000 fichas.

---

### 1.4 Quick Sort (partição de Lomuto) — O(n log n) médio, O(n²) pior

**`partition` (PARTITION do Cormen):**

```c
int i = p - 1;
pivo = v[r];                                  /* pivô = último elemento */
for (j = p; j < r; j++) {
    /* invariante: [p..i] <= pivô ; [i+1..j-1] > pivô ; [j..r-1] não examinado */
    m->comparacoes++;
    if (cmp(v[j], pivo) <= 0) { i++; trocar(v[i], v[j]); }
}
trocar(v[i+1], v[r]);                         /* pivô vai para o lugar definitivo */
return i + 1;
```

O vetor é dividido em três zonas, e `j` varre da esquerda para a direita. Quem é menor ou
igual ao pivô é jogado para a zona da esquerda. No fim, o pivô fica entre as duas zonas, e
essa é a posição final dele.

**Exemplo** com `[3, 8, 2, 5]` (pivô 5): j=0: 3≤5 → i=0; j=1: 8>5; j=2: 2≤5 → i=1, troca
8 e 2 → `[3,2,8,5]`; troca v[2] com o pivô → `[3,2,5,8]`, e o pivô 5 fica no índice 2.

**`quick_rec` (recursão otimizada):**

```c
while (p < r) {
    int q = partition(v, p, r, …);
    if (q - p < r - q) { quick_rec(v, p, q - 1, …); p = q + 1; }  /* recursão no lado menor */
    else               { quick_rec(v, q + 1, r, …); r = q - 1; }  /* laço no lado maior     */
}
```

A recursão vai sempre para o **lado menor**, e o lado maior é tratado pelo próprio `while`.
Isso garante que a pilha de chamadas tem no máximo O(log n) níveis, mesmo no pior caso.

**Custo.**
- **Médio, O(n log n):** os pivôs dividem o vetor em partes razoáveis.
- **Pior, O(n²):** o pivô é sempre o maior ou o menor do trecho. Isso acontece com o vetor
  já ordenado ou com **muitos empates**: com `<= pivô`, todos os iguais vão para a esquerda e
  a partição fica 'n-1 contra 0'. Por isso a web bloqueia o Quick nos critérios 1–3 acima de
  20.000 fichas, já que nesses critérios há muitas fichas empatadas.

O Quick Sort **não é estável**, porque as trocas longas embaralham os iguais. Usa memória
extra O(1), mais a pilha de recursão.

---

### 1.5 Funções de apoio

- `ordenar_registros`: escolhe o algoritmo (1 = Bubble, 2 = Merge, 3 = Quick) e passa
  `&criterio` como `ctx`.
- `esta_ordenado`: percorre o vetor e devolve o primeiro par invertido (-1 se está ordenado), em O(n).
- `conferir_integridade`: confirma que o vetor depois de ordenado é uma **permutação** do
  original, ou seja, que nenhuma ficha sumiu, duplicou ou foi alterada. Até 9.999 fichas compara
  todos com todos (O(n²)). Acima disso usa um vetor de índices pelo número do id (O(n)).

### 1.6 Resumo

| | Bubble | Merge | Quick (Lomuto) |
|---|---|---|---|
| Melhor caso | O(n²) | O(n log n) | O(n log n) |
| Caso médio | O(n²) | O(n log n) | O(n log n) |
| Pior caso | O(n²) | O(n log n) | O(n²) |
| Memória extra | O(1) | O(n) | O(log n) de pilha |
| Estável? | sim | sim | não |

---

## Parte 2 — Árvore AVL (`src/avl.c`)

### 2.1 Estruturas

```c
typedef struct NoAvl {
    long chave;               /* chave do estado (Fase 4)       */
    int dado;                 /* informação associada           */
    int altura;               /* altura da subárvore deste nó   */
    struct NoAvl *esq, *dir;  /* filhos                         */
} NoAvl;
typedef enum { AVL_EE, AVL_DD, AVL_ED, AVL_DE } TipoRotacao;
```

A estrutura `Avl` guarda a raiz, o número de nós `n`, os contadores `rotacoes[4]` e um `log`
opcional, onde as rotações são explicadas na tela.

**Regras de uma AVL:**
1. É uma **árvore binária de busca**: à esquerda ficam as chaves menores e à direita as maiores.
2. Em todo nó, **fator = altura(esq) − altura(dir)** vale −1, 0 ou +1.

### 2.2 Altura e fator

```c
static int altura_no(const NoAvl *no) { return no == NULL ? 0 : no->altura; }
static void atualizar(NoAvl *no) { no->altura = 1 + max(altura(esq), altura(dir)); }
int avl_fator(const NoAvl *no) { return altura_no(no->esq) - altura_no(no->dir); }
```

A altura fica **guardada** no nó, então calcular o fator custa O(1) e não exige percorrer a árvore.

### 2.3 Rotações (Cormen 13.2)

**Rotação à esquerda** (o nó pesa para a direita):

```c
static NoAvl *esquerda(NoAvl *x) {
    NoAvl *y = x->dir;
    x->dir = y->esq;   /* subárvore do meio troca de dono */
    y->esq = x;        /* x desce para a esquerda de y    */
    atualizar(x); atualizar(y);   /* primeiro o que desceu */
    return y;          /* y é a nova raiz deste trecho    */
}
```

```
   x                y
    \              / \
     y     →      x   c
    / \            \
   b   c            b
```

A ordem continua válida: x < b < y < c. A **rotação à direita** é o espelho dessa.
Cada rotação custa O(1), porque só troca três ponteiros.

### 2.4 `balancear`: os 4 casos

```c
int fb = avl_fator(no);
if (fb > 1) {                              /* pesado à ESQUERDA */
    if (avl_fator(no->esq) < 0) {          /* cotovelo: caso ED */
        no->esq = esquerda(no->esq);       /*   1ª rotação      */
    }                                      /* senão: caso EE    */
    return direita(no);                    /*   rotação final   */
}
if (fb < -1) {                             /* pesado à DIREITA  */
    if (avl_fator(no->dir) > 0)            /* cotovelo: caso DE */
        no->dir = direita(no->dir);
    return esquerda(no);                   /* caso DD           */
}
return no;                                 /* já equilibrado    */
```

| Caso | Situação | Solução |
|---|---|---|
| EE | inseriu na esquerda da esquerda (linha reta) | 1 rotação à direita |
| DD | inseriu na direita da direita | 1 rotação à esquerda |
| ED | inseriu na direita da esquerda (cotovelo) | esquerda no filho e depois direita no nó |
| DE | inseriu na esquerda da direita | direita no filho e depois esquerda no nó |

Cada caso é contado em `rotacoes[]` pela função `registrar`, que também escreve na tela
a explicação ("A árvore ficou torta para a direita, então girou para a esquerda.").

### 2.5 Inserção (TREE-INSERT + balanceamento)

```c
static NoAvl *inserir(Avl *a, NoAvl *no, long chave, int dado, int *ok, int *repetido) {
    if (no == NULL) { /* cria folha: altura 1, sem filhos, a->n++ */ }
    if (chave == no->chave) { *repetido = 1; return no; }   /* duplicata não entra */
    if (chave < no->chave) no->esq = inserir(a, no->esq, …);
    else                   no->dir = inserir(a, no->dir, …);
    atualizar(no);
    return balancear(a, no);
}
```

1. Desce pela árvore como numa busca binária até achar um lugar vazio, onde cria a folha.
2. Na **volta da recursão**, cada ancestral recalcula a altura e se reequilibra se precisar.
3. Cada chamada devolve a raiz (possivelmente nova) do seu trecho, e o pai liga esse retorno no filho certo.
4. Uma chave repetida não é inserida: a função marca `repetido = 1`. É isso que o Solver
   usa para saber que **já visitou aquele estado**.
5. Se o `malloc` falhar, `ok = 0` e nenhum ancestral é alterado.

**Exemplo do laboratório (10, 20, 30):**

```
I 10:  10          I 20:  10          I 30:  10   fator(10) = 0 - 2 = -2  → caso DD
                            \                  \                         rotação à esquerda
                             20                 20         →        20
                                                  \                /  \
                                                   30             10   30
```

A altura volta a ser 2, e o 20 vira a raiz.

### 2.6 Busca (TREE-SEARCH)

```c
const NoAvl *avl_buscar(const Avl *a, long chave) {
    const NoAvl *no = a->raiz;
    while (no != NULL && no->chave != chave)
        no = chave < no->chave ? no->esq : no->dir;
    return no;    /* NULL = não existe */
}
```

A busca é iterativa e cada passo descarta metade da árvore. Como a AVL tem altura no máximo
cerca de 1,44·log₂ n, ela custa **O(log n)**.

### 2.7 Outras funções

- `avl_destruir` / `liberar`: liberam os nós em **pós-ordem** (primeiro os filhos, depois o pai), em O(n).
- `avl_verificar`: confere a árvore inteira (chaves dentro dos limites dos ancestrais, altura
  guardada correta, fator entre −1 e +1 e número de nós). Os testes chamam essa função depois de cada inserção.
- `avl_imprimir`: desenha a árvore "deitada" (direita em cima, raiz à esquerda), com a altura
  e o fator de cada nó.

### 2.8 Onde a AVL é usada no jogo

- **Fase 4:** no laboratório, com inserção, busca e rotações.
- **BFS/DFS da Fase 5 e do Solver** (`busca.c`): antes de explorar um estado, o Solver chama
  `avl_inserir(visitados, chave_estado(e), …)`. Se a chave já existe, o estado é podado.
- **BFS da triagem** (`triagem.c`): faz o mesmo com os estados da Fase 2.

### 2.9 Complexidade

| Operação | Custo |
|---|---|
| buscar | O(log n) |
| inserir (com rotações) | O(log n) |
| uma rotação | O(1) |
| verificar, imprimir, destruir | O(n) |
