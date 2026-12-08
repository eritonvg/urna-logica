# Urna Lógica: vamos investigar!

## Um guia para quem tem 10 anos

Uma cidade inventada. Cinco desafios. Muitas ideias para aprender a programar.

Você não precisa conhecer C para começar. Leia uma página por vez. Faça desenhos e experimente as opções do jogo.

[[figura:selos]]

**Aluno: Eriton Gonçalves**

IPT · Instituto de Pesquisas Tecnológicas

Este material foi escrito pela IA Devin a pedido do aluno. Ele explica o jogo existente. Não é uma urna eleitoral de verdade.

<!-- pagina -->

# 1. O mistério de Verídia

Verídia é uma cidade de faz de conta. Em 2042, uma falha de sincronização embaralhou seus arquivos. A trilha de auditoria foi interrompida. Isso quer dizer que ficou difícil conferir a história dos registros.

Você é o Analista de Integridade. Seu trabalho é organizar informações e conferir regras. Não é escolher um candidato favorito.

Pense numa biblioteca depois de uma mudança. Os livros chegaram misturados. Antes de dizer que está tudo certo, alguém precisa arrumá-los e conferir se nenhum sumiu.

[[figura:selos]]

- **Selo 1:** ordenar registros, sem perder nenhum.
- **Selo 2:** organizar evidências na ordem pedida.
- **Selo 3:** atravessar o mapa com as pistas certas.
- **Selo 4:** entender estados e uma árvore equilibrada.
- **Selo 5:** conferir a trilha e abrir o Cofre de Verificação.

Todos os locais, candidatos e registros são fictícios e apartidários. Os cinco selos pertencem a esta brincadeira educativa.

<!-- pagina -->

# 2. Começando no console

O console é uma janela de texto. O programa escreve uma pergunta. Você digita uma resposta e aperta **Enter**. Digitar uma opção não é escrever um programa novo: é conversar com o programa que já existe.

Peça a um adulto para ajudar na instalação do compilador. Na pasta do projeto, o comando `make` compila o jogo. No Linux, `./urna` o abre. No Windows, siga as instruções do README para gerar e abrir `urna.exe`.

1. Leia a apresentação. Aperte Enter quando o jogo pedir.
2. No menu principal, digite **1**, para jogar.
3. Escolha **1**, para abrir o Arquivo Embaralhado.
4. Depois de conquistar um selo, aperte Enter quando solicitado e escolha a fase seguinte.
5. Leia sempre a pergunta atual. **0** volta ao menu nas fases; no menu principal, encerra o jogo.

[[figura:fluxo]]

O menu **2**, Solver, mostra o computador procurando soluções. Ele é uma demonstração e não dá selos. Tente primeiro e depois compare suas ideias com as dele.

No console, o início do programa chama o jogo assim:

```c src/main.c
    return jogo_executar(stdin,stdout);
```

`stdin` é a entrada, normalmente o teclado. `stdout` é a saída, normalmente a tela. A função `jogo_executar` cuida dos menus.

<!-- pagina -->

# 3. Fase 1: arrumar o arquivo

Imagine fichas de uma biblioteca. Cada uma tem informações. No jogo, os registros têm zona, seção, horário e identificador. A ordem completa compara esses campos nessa sequência.

1. Entre em **Jogar → 1**.
2. Observe o lote que o programa mostra.
3. Escolha **1** para Bubble, **2** para Merge ou **3** para Quick. A opção **4** compara os três.
4. Quando aparecer a escolha do critério, use **4**, a ordem completa.
5. Leia o resultado da auditoria. Ordenar não basta: o programa também confere se as fichas foram preservadas.

[[figura:ordenar]]

**Exemplo pequeno:** ordenar os números 7, 3, 9 e 1 produz 1, 3, 7 e 9. Aqui usamos só números para entender a ideia. Os registros do console têm mais campos.

Uma parte real do comparador começa pela zona:

```c src/ordenacao.c
    int c = comparar_int(x->zona, y->zona);
    if (c != 0 || criterio == 1) return c;
```

Se as zonas forem diferentes, essa comparação já decide. Se forem iguais e o critério pedir mais detalhes, a função continua para o próximo campo.

Não conclua que uma resposta está certa só porque parece arrumada. Uma fila de quatro fichas não pode virar uma fila de três!

<!-- pagina -->

# 4. Fase 2: a mesa de evidências

Há uma **fila**, uma **pilha**, uma **lista de custódia** e uma **lixeira**. A fila começa com E1 até E6. O alvo do console é E2, E4, E1 e E6, nessa ordem.

[[figura:triagem]]

Entre em **Jogar → 2** depois do primeiro selo. Use esta sequência de opções. O jogo escolhe automaticamente o item da frente ou do topo.

1. **2:** guarde E1 na pilha.
2. **1:** leve E2 da fila para a lista.
3. **4:** descarte E3.
4. **1:** leve E4 para a lista.
5. **3:** tire E1 da pilha e coloque na lista.
6. **4:** descarte E5.
7. **1:** leve E6 para a lista. A lista fica E2, E4, E1, E6.

Se errar, **5** desfaz. **6** mostra ajuda. **9** recomeça a mesa. A lixeira não é um atalho para jogar fora uma evidência que pertence ao alvo.

O alvo aparece de verdade no código:

```c src/jogo.c
    const int alvo[] = {2,4,1,6};
    Triagem *t = triagem_criar(alvo,4);
```

A primeira linha guarda os quatro números pedidos. A segunda cria a mesa de triagem usando esse alvo.

<!-- pagina -->

# 5. Fase 3: passear com cuidado

O mapa tem lugares ligados por caminhos. Uma porta pode exigir uma pista. Cada passo gasta energia. Estar perto do destino não basta: é preciso chegar a **F com AUTENTICAÇÃO**.

1. Entre em **Jogar → 3** depois do segundo selo.
2. Veja onde está o símbolo que representa você.
3. Digite a letra de um destino vizinho. O jogo também apresenta opções numéricas.
4. No mapa fixo A–H, experimente a trilha **A → C → E → C → D → F**. Você começa em A; digite apenas C, E, C, D e F, um por vez.
5. Observe as pistas e a energia após cada passo.

[[figura:caminho]]

Essa trilha válida faz cinco movimentos. Começa com oito de energia e termina com três. Voltar a C faz sentido: você volta com uma pista que antes não tinha.

No console, a partida desta fase começa assim:

```c src/jogo.c
    PartidaMapa *p = partida_criar(8);
```

O número 8 define a energia inicial. `p` permite acessar a partida criada. Se a criação falhar, o código trata a falha antes de jogar.

Use **6** para desfazer, **7** para ajuda e **9** para reiniciar. Não invente um caminho que não existe no desenho.

<!-- pagina -->

# 6. Fase 4: comparar situações

Imagine duas fotos de uma viagem. Para saber se mostram a mesma situação do jogo, compare três coisas: **lugar, pistas e energia**.

1. Entre em **Jogar → 4** depois do terceiro selo.
2. Na primeira pergunta, as pistas diferem. Escolha **2**, situações diferentes.
3. Na segunda, os três valores finais combinam. Escolha **1**, situações iguais. O caminho anterior não faz parte dessa comparação.
4. No laboratório AVL, escolha **1** e insira **10**. Repita com **20** e **30**.
5. Observe a rotação. Use **2** para procurar um número. Use **3** para terminar o laboratório e conquistar o selo, quando as condições forem atendidas.

[[figura:avl]]

O jogo transforma cada estado válido em uma chave numérica:

```c src/estado.c
    return ((long)e.pistas * 100L + e.energia) * 100L + e.posicao;
```

Pense em três gavetas dentro de uma etiqueta. Com lugar 2, energia 5 e nenhuma pista, a chave é **502**. Com o bit de pista SEQUÊNCIA, a chave é **10502**. A mesma posição não significa o mesmo estado!

Os limites dos campos são conferidos antes dessa conta. Não use a fórmula para inventar valores fora das regras.

<!-- pagina -->

# 7. Fase 5: conferir antes de abrir

Chegou a hora da auditoria final. Auditar é conferir com cuidado. É como revisar a lista da mochila antes de sair para a escola.

1. Conquiste os quatro primeiros selos.
2. Entre em **Jogar → 5**.
3. Escolha **1**, para usar a última trilha da fase 3.
4. Ou escolha **2** e digite **A C E C D F**, com espaços.
5. Leia a conferência. Uma trilha inválida não deve abrir o cofre. Com os selos anteriores e uma trilha válida, você conclui a investigação.

[[figura:selos]]

A opção **3** muda a ordem do relatório: tempo ou quantidade de estados examinados. No menu principal, **4**, Resultados, permite consultar comparações e salvar relatórios pelas opções apresentadas.

O código confere se os quatro selos anteriores existem:

```c src/jogo.c
        int i, passo, anteriores = (j->selos & 15U) == 15U;
```

Pense em quatro interruptores. `15U` representa os quatro primeiros ligados. Essa linha calcula a resposta; outras linhas ainda precisam conferir a trilha para conceder o último selo.

Não confunda o cofre demonstrado pelo Solver com uma vitória no modo manual.

<!-- pagina -->

# 8. O mesmo C no navegador

Com ajuda de um adulto, abra:

**https://eritonvg.github.io/urna-logica/**

Você verá a versão web. Ela tem botões, mapas e animações. Comece pela fase 1 e leia as instruções de cada tela. Os selos liberam as fases seguintes.

[[figura:web]]

**WebAssembly**, ou Wasm, é uma forma de executar o programa compilado dentro do navegador. Imagine uma receita escrita em C. Uma ferramenta chamada Emscripten prepara essa receita num formato que a cozinha do navegador consegue usar.

O desenho dos botões é a bancada. O JavaScript leva seu pedido até o C e mostra a resposta. As regras, buscas, rotações e ordenações continuam no C. Não é outro jogo que apenas imita o primeiro.

Uma parte real da ponte C é esta declaração:

```c src/web_api.h
const char *web_state(void);
```

Ela anuncia uma função que devolve o estado para a interface. O texto de resposta usa JSON, um jeito organizado de enviar informações.

O arquivo completo `dist/urna_logica.html` também funciona offline. Recarregar a página começa uma investigação nova. O ranking e a preferência de som ficam no navegador. Não há login nem envio das jogadas para um servidor.

<!-- pagina -->

# 9. Como ler os arquivos C

Um arquivo **.c** costuma guardar o trabalho das funções. Um arquivo **.h** apresenta os nomes, tipos e funções que outros arquivos podem usar. Pense no .h como um cardápio e no .c como a cozinha.

Uma **função** recebe uma tarefa. Pode receber dados e devolver uma resposta. `jogo_executar`, por exemplo, organiza a conversa do console.

Uma **struct** junta informações relacionadas. É como uma ficha da biblioteca com vários campos. Veja um trecho real de `Registro`:

```c src/registro.h
    char id[TAM_ID];
    int zona, secao, opcao, timestamp;
    Status status;
```

`id` guarda o identificador. `zona` e `secao` indicam a origem fictícia do registro. `opcao` guarda a opção fictícia. `timestamp` é o horário em segundos. `status` indica sua situação de conferência.

[[figura:registro]]

O programa também pede espaço na memória. `malloc` é como reservar uma caixa. `free` é devolver a caixa quando ela não é mais necessária. Se não houver espaço, o programa precisa reconhecer a falha. Uma seta como `p->n` acessa um campo da estrutura apontada por `p`.

Não tente decorar todos os sinais hoje. Encontre o nome da função, a entrada, a saída e uma regra importante. Depois leia o guia detalhado do código.

<!-- pagina -->

# 10. Bubble: vizinhos e bolhas

Imagine bolhas se movendo numa coluna de água. Cada troca aproxima uma ficha do lugar certo. É só uma analogia: neste código, a comparação anda **da direita para a esquerda**, e o menor valor vai para o começo.

[[figura:bubble]]

Com **7A, 3B, 9C, 1D**, a primeira passada produz **1D, 7A, 3B, 9C**. A segunda produz **1D, 3B, 7A, 9C**. A terceira mantém essa ordem. As letras viajam junto com os números.

```c src/ordenacao.c
            m->comparacoes++;
            if (cmp(a, b, ctx) < 0) trocar(a, b, tmp, bytes, m);
```

A primeira linha soma uma comparação ao contador. Na segunda, `cmp` compara as fichas. Se a ficha da direita for menor, `trocar` muda as duas de lugar.

O Bubble deste projeto não para antes porque a fila já parece pronta. Com quatro fichas, faz **seis comparações**. Por isso, não prometa que ele ganhará de Merge num lote arrumado.

Ele é **estável**: fichas com o mesmo valor mantêm sua ordem relativa. Seu trabalho cresce como **n²**. Se a quantidade de fichas cresce muito, as comparações crescem ainda mais depressa.

<!-- pagina -->

# 11. Merge: juntar dois montes

Você e um colega têm montes de cartas já arrumados. Para formar um monte só, compare a primeira carta de cada monte. Pegue a menor e repita.

O Merge primeiro divide o problema em pedaços. Depois junta os pedaços em ordem. Cada pedaço de uma ficha já está arrumado.

[[figura:merge]]

No exemplo **7A, 3B, 9C, 1D**, os dois primeiros pares viram **3B, 7A** e **1D, 9C**. Ao juntá-los, obtemos **1D, 3B, 7A, 9C**. O gabarito C registra **cinco comparações** nesse lote.

Este trecho real escolhe a ficha da esquerda quando há empate:

```c src/ordenacao.c
            if (cmp(v + (size_t)i * bytes, v + (size_t)j * bytes, ctx) <= 0)
                origem = i++; /* Empate da esquerda garante estabilidade. */
            else origem = j++;
```

`i` aponta para o próximo item da esquerda. `j` aponta para o da direita. `origem` guarda de qual lado o próximo item será copiado. O sinal `<=` inclui o empate.

O Merge é estável e usa espaço auxiliar para juntar os montes. Seu trabalho cresce como **n log n**. A ideia é dividir várias vezes ao meio, não comparar todos com todos.

<!-- pagina -->

# 12. Quick: escolher um pivô

Imagine um chefe de fila que ajuda a separar cartões. Os valores menores ou iguais ao dele ficam de um lado. Os maiores ficam do outro. Esse cartão é o **pivô**.

Neste projeto, o Quick usa o **último elemento** como pivô. O nome dessa forma de separar é **partição de Lomuto**.

[[figura:quick]]

```c src/ordenacao.c
    memcpy(pivo, v + (size_t)r * bytes, bytes);
    m->movimentos++;
```

`r` indica a última posição do trecho. `memcpy` copia essa ficha para o espaço do pivô. A segunda linha conta esse movimento. Copiar o pivô não é a mesma coisa que trocar duas fichas.

No lote **7A, 3B, 9C, 1D**, o primeiro pivô é **1D**. Depois da primeira partição, fica **1D, 3B, 9C, 7A**. O algoritmo continua nas partes restantes e termina em **1D, 3B, 7A, 9C**. São **cinco comparações** no gabarito C.

O Quick costuma trabalhar como **n log n**, mas pode chegar a **n²**. O último pivô é ruim em certas entradas ordenadas ou invertidas. O Quick não garante estabilidade. Na web, existem travas para evitar cálculos enormes com casos lentos.

<!-- pagina -->

# 13. Fila do lanche e pilha de pratos

Na **fila do lanche**, quem chega primeiro é atendido primeiro. Essa regra chama-se FIFO. `fila_enqueue` põe no fim. `fila_dequeue` tira da frente.

Uma fila circular reaproveita posições livres do vetor. Ela não precisa andar fisicamente na tela para funcionar.

```c src/fila.c
    f->inicio = (f->inicio + 1) % f->cap; /* Volta ao zero ao atingir o fim. */
```

`inicio` marca a frente. O resto da divisão, `%`, faz a posição voltar ao zero quando chega ao fim do espaço reservado.

[[figura:fila_pilha]]

Na **pilha de pratos**, o último prato colocado é o primeiro retirado. Essa regra chama-se LIFO. `pilha_push` empilha. `pilha_pop` desempilha.

```c src/pilha.c
    *valor = p->itens[--p->n];
```

Essa linha, depois das verificações de segurança, reduz a quantidade `n` e copia o item do topo para a saída. Com 10 e depois 20 empilhados, o primeiro a sair é **20**.

Uma fila e uma pilha podem guardar os mesmos números. A diferença é a regra para retirar cada um. Na triagem, escolher a estrutura certa muda a ordem das evidências.

<!-- pagina -->

# 14. Lista: um trem de vagões

Pense num trem. Cada vagão sabe qual é o próximo. Na lista duplamente encadeada deste projeto, também sabe qual é o anterior.

Um nó da lista guarda um número e ligações para os vizinhos. Não é preciso reservar um único bloco com todos os vagões juntos.

[[figura:lista]]

```c src/lista.c
    novo->valor = valor;
    novo->ant = esquerda;
    novo->prox = direita;
```

A primeira linha coloca o número no nó novo. A segunda liga o nó ao vizinho anterior. A terceira o liga ao próximo. Outras linhas atualizam os vizinhos para que eles também conheçam o nó novo.

**Exemplo:** comece com 2 e 4. Insira 3 entre eles. O trem vira **2 ↔ 3 ↔ 4**. Ao retirar 3, é preciso ligar 2 diretamente a 4 outra vez.

Inserir nas pontas pode ser rápido porque a lista guarda o início e o fim. Procurar uma posição no meio pode exigir percorrer vários nós. Quando um nó é removido, sua memória precisa ser liberada.

Na fase 2, a lista de custódia guarda a sequência aceita. Você não pode aceitar uma evidência só porque ela apareceu: ela precisa ser a próxima do alvo.

<!-- pagina -->

# 15. Grafo e BFS: mapa e ondas

Um **grafo** é como um mapa de bairros. Os lugares são vértices. Os caminhos que ligam os lugares são arestas. O mapa fixo do jogo é não dirigido: uma ligação permite viajar nos dois sentidos, respeitando as regras das portas.

Um vizinho aparece assim no código:

```c src/grafo.h
typedef struct Vizinho { int vertice; struct Vizinho *prox; } Vizinho;
```

`vertice` diz qual é o vizinho. `prox` aponta para o próximo vizinho da lista. Isso forma a lista de adjacência: a lista de caminhos de cada lugar.

[[figura:bfs]]

A **BFS**, busca em largura, lembra ondas na água. Primeiro examina os estados a um passo. Depois os que estão a dois passos. Ela usa uma fila para manter essa ordem.

Uma parte da busca coloca um estado descoberto na estrutura escolhida:

```c src/busca.c
            if (!(metodo == BUSCA_BFS ? fila_enqueue(fila, filho) : pilha_push(pilha, filho)))
```

Se o método for BFS, usa `fila_enqueue`. Caso contrário, usa `pilha_push`. O restante do bloco trata uma falha ao guardar o estado.

Quando cada movimento custa um passo, a BFS encontra uma solução com o menor número de passos, se existir e a busca conseguir terminar. Ela não significa simplesmente escolher o lugar que parece mais perto no desenho.

<!-- pagina -->

# 16. DFS: explorar um corredor

A **DFS**, busca em profundidade, explora um caminho antes de tentar os outros. Pense em um labirinto e na ideia de seguir uma parede até precisar voltar.

**Cuidado:** a comparação é só uma ajuda para imaginar. O código não põe uma mão numa parede. Ele guarda estados, caminhos e informação sobre o que já descobriu. Há DFS com pilha e DFS recursiva.

[[figura:dfs]]

O trecho abaixo escolhe de onde tirar o próximo estado:

```c src/busca.c
    while (ok && (metodo == BUSCA_BFS ? fila_dequeue(fila, &id) : pilha_pop(pilha, &id))) {
```

Para BFS, sai o primeiro da fila. Para DFS iterativa, sai o topo da pilha. O laço continua enquanto há trabalho e não ocorreu uma falha.

No mapa A–H do exemplo, a BFS encontra **A → C → E → C → D → F**. As DFS registradas no guia encontram **A → B → A → C → E → C → D → F**. Elas gastam sete passos e terminam com uma unidade de energia.

A DFS não promete o caminho mais curto. A ordem de explorar vizinhos também importa. E lembre-se: **estado é lugar + pistas + energia**. Voltar ao mesmo lugar com outra pista não é repetir exatamente a mesma situação.

<!-- pagina -->

# 17. AVL: uma árvore que se equilibra

Imagine uma árvore de números sobre uma balança. Os menores ficam à esquerda. Os maiores ficam à direita. Se um lado cresce demais, a árvore muda suas ligações para ficar equilibrada.

Ela não precisa ser perfeitamente simétrica. Em cada nó, a diferença entre as alturas dos dois lados pode ser, no máximo, um.

[[figura:avl]]

Este trecho real faz uma rotação simples à esquerda:

```c src/avl.c
    NoAvl *y = x->dir;
    x->dir = y->esq; y->esq = x;
    atualizar(x); atualizar(y);
    return y;
```

`y` é o filho da direita. As ligações são reorganizadas. Depois, as alturas são atualizadas. Por fim, a função devolve a nova raiz desse pedaço da árvore.

Com **10, 20 e 30**, o caminho cresce para a direita. A rotação deixa **20** na raiz, **10** à esquerda e **30** à direita. Nenhum número desaparece.

Com **30, 10 e 20**, aparece um cotovelo. O caso **ED** exige dois giros: esquerda no ramo esquerdo e direita na raiz. O resultado também tem 20 na raiz.

A AVL ajuda a guardar estados descobertos e a procurar chaves sem deixar a árvore virar um corredor comprido. Em uma árvore válida com n nós, busca e inserção têm custo **O(log n)**.

<!-- pagina -->

# 18. O tabuleiro na mesa

O tabuleiro físico é uma adaptação do tema. Não confunda suas regras com os menus do console. Aqui há dado, peões, cartas e disputas entre jogadores.

1. Separem cartas, fichas e os cinco tipos de selo. Escolham os peões e preparem a energia conforme o manual.
2. No seu turno, role o dado e ande pelo percurso. Leia a regra da casa. Há arenas, desafios e casas especiais.
3. Nas arenas, cada criatura define o algoritmo. Revelem um lote e façam o duelo. Confiram os passos no gabarito C.
4. Juntem os cinco selos e avancem pelo INÍCIO para abrir o Cofre. Não é preciso tirar um número exato no dado.

[[figura:duelo]]

**Duelo real do manual:** Ana usa Merge. Beto usa Bolhinha, o Bubble. O lote é **7A, 3B, 9C, 1D**. Ambos ordenam corretamente.

- Ana faz **5 comparações**. Beto faz **6 comparações**.
- Ana vence por fazer menos comparações e recebe o selo Merge.
- A diferença é um: Beto perde **1 PV**. A Bolhinha permite avançar uma casa sem ativá-la, desde que ele não tenha chegado a zero PV.
- O PV impresso é um teto. Não recupera a energia só por revelar uma carta.

O empate não dá selo nem dano. As vantagens de regra do Bubble não mudam seu cálculo C. Consulte `tabuleiro/README.md` e o manual para preparação completa, poderes, cantos e desempates. Os PDFs 11 e 12 servem para imprimir e destacar, sempre a 100%.

<!-- pagina -->

# 19. Nosso pequeno dicionário

- **Algoritmo:** receita de passos para resolver uma tarefa.
- **Auditoria:** conferência de regras e resultados.
- **Compilar:** transformar o código em um programa executável.
- **Comparação:** uma pergunta para decidir a ordem de duas fichas.
- **Estado:** a situação do jogo; no mapa, lugar, pistas e energia.
- **Estável:** preserva a ordem relativa das fichas que empatam.
- **Função:** trecho de código com uma tarefa e um nome.
- **Memória:** espaço onde o programa guarda dados enquanto trabalha.
- **Pivô:** ficha usada para separar um trecho no Quick.
- **Recursão:** uma função chama a si mesma para um problema menor.
- **Selo:** marca de conclusão de um desafio.
- **Struct:** conjunto de campos relacionados.
- **Vetor:** sequência de posições numeradas na memória.
- **WebAssembly:** formato executável que permite usar o C compilado no navegador.

## Agora explique com suas palavras

Por que uma fila não é uma pilha? Por que voltar a C com uma pista nova faz diferença? Por que o Bubble não ganhou o duelo? Mostre 10, 20 e 30 numa árvore antes e depois do giro.

**De onde vieram as informações:** `README.md`, `docs/guia_codigo_c.md`, `docs/explicacao_algoritmos.md`, `tabuleiro/README.md`, manual do kit e os arquivos reais citados de `src/`. O gerador confere os trechos literalmente. Analogias e diagramas são explicações, não novas regras nem novas medições.

Aprender é experimentar, perguntar e conseguir explicar. Se uma parte ainda parece difícil, volte ao exemplo e peça ajuda.
