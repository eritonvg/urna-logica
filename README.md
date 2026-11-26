# Urna Lógica: O Enigma da Eleição de Verídia

EP acadêmico integrado em **C99**, com cinco fases, estruturas próprias,
solver e experimentos. **Verídia, locais, registros, códigos e candidatos são
inteiramente fictícios e apartidários**. Nenhum dado ou resultado é eleitoral
real. O objetivo é conferir regras e consistência, não favorecer candidatos.

## 1. Narrativa e vitória

Em 2042, uma falha de sincronização embaralhou os arquivos de Verídia e
interrompeu sua trilha de auditoria. Como Analista de Integridade da Comissão
Independente de Verificação, recupere cinco selos:

1. **Arquivo Embaralhado:** ordenar e conferir registros.
2. **Central de Triagem:** reconstruir a cadeia de custódia.
3. **Mapa das Conexões:** coletar pistas e chegar ao destino autenticado.
4. **Cofre dos Estados:** distinguir estados e experimentar uma AVL.
5. **Auditoria Final:** validar a trilha, comparar buscas e salvar o relatório.

Cinco selos abrem o Cofre de Verificação. O topo de cada interação mostra
selos, por exemplo **Selos: [1][2][3][ ][ ] 3/5**. Progresso existe apenas na memória
da execução. Voltar/reiniciar não remove conquistas. Não há conta, rede,
API, biblioteca externa nem serviço pago.

## 2. Compilar e executar

Execute **na raiz do projeto**: dados/ e resultados/ são caminhos relativos.
Fontes e console usam ASCII para o Windows; este documento usa acentos.
Só são usados headers padrão: stdio, stdlib, string, time, ctype.

### Linux

```sh
make
./urna
make test
make sanitize
make demo
make clean
```

- make: jogo; make testes: compila testes sem rodar.
- make test: executa todos, retornando erro se qualquer verificação falhar.
- make sanitize: mesmos testes com ASan/UBSan em build_san/.
- make demo: executa dados/demo_completa.txt diretamente e conquista cinco selos.
- make clean: remove build/, build_san/, urna e urna.exe, não relatórios/dados.

Sem make:

```sh
gcc -Wall -Wextra -std=c99 -pedantic -g -Isrc -o urna src/*.c
./urna
```

A pasta resultados/ vazia acompanha o ZIP. Se copiar apenas arquivos,
recrie-a com mkdir resultados antes de salvar. C99 não tem mkdir portável;
o programa informa falha de abertura/permissão e permite tentar de novo.
Os sanitizadores destinam-se ao GCC/Linux; o link usa -no-pie, não
apropriado ao TDM-GCC antigo.

### Windows por linha de comando

1. Instale Dev-C++ 5.11 com TDM-GCC 4.9.2.
2. Abra o Prompt na pasta extraída. Coloque a pasta do gcc.exe do Dev-C++
   no PATH da janela, se necessário (caminho varia com a instalação).
3. Execute build.bat e depois urna.exe.
4. Demonstração: urna.exe < dados\demo_completa.txt.

build.bat cria resultados/ se necessário e compila os 14 fontes do jogo,
com -Wall -Wextra -std=c99 -pedantic, **sem testes**. Não requer make.

### Dev-C++ 5.11, passo a passo

UrnaLogica.dev foi gerado no formato INI do IDE, projeto C/console,
14 unidades src/*.c e flags C99. **Não foi aberto no Dev-C++ neste Linux**;
confira as opções e use o procedimento manual abaixo se necessário:

1. Arquivo → Abrir projeto → UrnaLogica.dev.
2. Projeto → Opções: Console, linguagem C, não C++.
3. Em Parâmetros do compilador C: -Wall -Wextra -std=c99 -pedantic.
4. Confira que todos os src/*.c estão marcados para compilar/ligar.
   Nenhum tests/teste_*.c pertence ao jogo: cada teste tem seu próprio main.
5. Compile com F9. Escolha a raiz do projeto como saída do executável.
6. Execute pelo Prompt nessa raiz se o botão Executar usar outro diretório.

Se o arquivo não for aceito: Arquivo → Novo → Projeto → Console Application
→ C Project; salve na raiz; remova o main de exemplo criado pelo IDE;
Projeto → Adicionar ao projeto → todos os src/*.c. Configure os parâmetros
acima. Headers estão junto dos fontes e usam includes com aspas.
Mantenha dados/ e resultados/ ao lado do executável.

**Linux foi testado; Windows/TDM-GCC e abertura do .dev não foram executados.**
Evitar extensões não substitui validação na máquina de destino.

## 3. Como jogar

### Abertura e cofre

O programa abre diretamente com o banner **URNA LOGICA**, uma urna eletrônica
ASCII e quatro linhas de história. Pressione ENTER para chegar ao menu.
Os selos existem **somente nesta execução**: fechar o programa apaga progresso.
Reiniciar uma fase preserva os selos da sessão. Não há autenticação ou arquivo
de contas. O cofre do menu tem cinco cadeados: `[X]` fechado, `[/]` aberto.
Cada conquista mostra uma medalha, abre seu cadeado e mantém a barra de selos.
No quinto selo, a porta aparece aberta. Todas as telas usam caracteres ASCII
imprimíveis (32–126, além das quebras de linha), com até **78 colunas**;
a moldura continua com 72. EOF na pausa encerra sem esperar outra entrada.

### Como jogar em 5 minutos

**Sem experiência em jogos? Siga uma linha de cada vez.** Digite uma opção
e pressione ENTER. Cada fase mostra história, **SEU OBJETIVO**, **COMO JOGAR**
e exemplos. `[OK]` confirma; `[RECUSADO]` explica o que corrigir sem punição;
`[DICA]` orienta. A moldura ASCII tem 72 colunas e a barra mostra os cinco
selos. Quando aparecer **Pressione ENTER para continuar**, pressione ENTER.

1. No menu, escolha **1) Jogar**, depois **1) Arquivo Embaralhado**.
2. Siga os passos de cada fase abaixo. Ganhou selo? Pressione ENTER,
   escolha **1) Jogar** outra vez e selecione a próxima fase.
3. Travou? Digite **AJUDA**. Quer tentar do começo? **R**. Quer sair da
   fase? **0** ou **VOLTAR**. Os comandos não distinguem maiúsculas.
4. Para a professora testar livremente: menu **6**, informe semente **2042**,
   quantidade **12** e modo avaliador **1**. Isso libera as fases sem dar selos.
5. Menu **3) Instrucoes** repete esse guia; menu **2) Solver** mostra como
   o computador procura caminhos sem mexer nas suas conquistas.

Menu principal:

```text
1) Jogar ............. comece a investigacao fase a fase
2) Solver ............ veja o computador procurar uma trilha
3) Instrucoes ........ como jogar em 5 minutos
4) Resultados ........ comparar metodos e salvar relatorio
5) Registro de IAG ... consultar o uso de inteligencia artificial
6) Configurar ........ seed, quantidade e modo avaliador
0) Sair / VOLTAR ..... encerrar o jogo
```

Um comando por linha, sem distinguir caixa. Nas fases: **AJUDA** dá dica,
**R** reinicia a tentativa sem perder selos, **0** volta.
Entrada usa fgets; EOF encerra todos os níveis sem loop. Linhas longas,
números excessivos e comandos desconhecidos são recusados.

Fases são liberadas pela conquista da anterior. No menu 6:
- seed decimal 0..4294967295, padrão **2042**;
- N=0..9999 registros, padrão 12 para facilitar leitura;
- **modo avaliador=1** libera acesso a todas as fases para a professora.

Modo avaliador **não concede selos**: a fase 5 ainda exige os quatro
anteriores. Solver também não concede selos.

### Fase 1: registros

**Comece assim:** veja a tabela e digite **M 4**. O programa organiza e
confere os registros; `[OK] Selo 1 conquistado!` confirma a conclusão.
Também aceita **2 4** (Merge, critério completo). Para comparar, **COMPARAR 4**.

Abre com lote gerado/embaralhado. Comandos: **B criterio**, **M criterio**,
**Q criterio**, **COMPARAR criterio**, **CSV caminho**, R, AJUDA, 0.
B/M/Q são Bubble/Merge/Quick. Exemplo: **M 4**.

| Critério | Chave crescente |
|---|---|
| 1 | zona |
| 2 | zona, seção |
| 3 | zona, seção, horário |
| 4 | zona, seção, horário, ID |

Cada sort trabalha sobre uma cópia da mesma entrada, sem aproveitar a saída
de outro algoritmo. Mostra lote e métricas. A auditoria verifica a chave
**completa** e a integridade de todos os campos/IDs. Critério incompleto
recusado mostra os dois registros reais e o campo que quebrou a ordem:
zona, seção, horário ou ID. Quando o problema é horário, mostra também os
dois horários. Por exemplo, VR-0003 (zona 3, seção 7) não pode aparecer
antes de VR-0012 (zona 3, seção 6). A dica explica o critério utilizado.
**Somente o critério 4 vale selo**, mesmo quando um critério mais simples
coincide com a ordem completa (inclusive lote vazio ou de um elemento).
Para continuar, digite **M 4**. Os algoritmos de ordenação não mudaram.

CSV dados/registros.csv carrega e embaralha com a seed atual. Formato
estrito separado por vírgula, cabeçalho do exemplo; linhas inválidas/
repetidas recebem motivo. Sem aspas ou vírgula interna.
Erro de carga preserva lote anterior. **R regenera N/seed**, inclusive após CSV.

Dados: id[8] VR-0001..VR-9999; zona 1..5; seção 1..20; opção fictícia 1..10;
horário 08:00:00..17:00:00; PENDENTE/CONFERIDO/DIVERGENTE.

### Fase 2: mover entre FILA, PILHA, LISTA e LIXEIRA

**Digite só o número do movimento, sem informar a evidência.** O menu mostra
qual item será movido: sempre a frente da FILA ou o topo da PILHA. Não se pode
pegar um item do meio. FILA vazia e PILHA vazia aparecem por extenso no menu.

A FILA começa com E1 E2 E3 E4 E5 E6. A PILHA temporária tem limite de 3.
O objetivo é montar a LISTA de custódia **E2 -> E4 -> E1 -> E6**. Esse alvo
continua sendo dado de entrada, não uma sequência fixa de ações no programa.
A LIXEIRA contém as evidências fora do alvo; uma pilha guarda o histórico.

| Número | Movimento | Quando é permitido |
|---|---|---|
| 1 | FILA -> LISTA | a frente é a próxima evidência do alvo |
| 2 | FILA -> PILHA | há vaga na pilha (limite 3) |
| 3 | PILHA -> LISTA | o topo é a próxima evidência do alvo |
| 4 | FILA -> LIXEIRA | a frente não pertence ao alvo |
| 5 | DESFAZER última jogada | existe uma jogada no histórico |
| 6 | AJUDA | mostra a sugestão atual e a regra de bolso |

Também funcionam `MOVER FILA LISTA`, `MOVER FILA PILHA`, `MOVER PILHA LISTA`,
`MOVER FILA LIXEIRA` e `DESFAZER`, sem distinguir maiúsculas de minúsculas.
Use `R` para reiniciar, `0` ou `VOLTAR` para o menu. EOF encerra com segurança.

**Exemplo explicado em 7 movimentos (spoiler):**

1. `2`: **FILA -> PILHA (E1)**. E1 precisa esperar E2 e E4.
2. `1`: **FILA -> LISTA (E2)**. A frente é a primeira evidência que falta.
3. `4`: **FILA -> LIXEIRA (E3)**. E3 não pertence ao alvo; libera a frente.
4. `1`: **FILA -> LISTA (E4)**. Agora é a próxima do alvo.
5. `3`: **PILHA -> LISTA (E1)**. O topo é a evidência que falta.
6. `4`: **FILA -> LIXEIRA (E5)**. E5 não pertence ao alvo.
7. `1`: **FILA -> LISTA (E6)**. Completa a corrente e conquista o selo 2.

**Regra de bolso: leia nesta ordem** (não confunda com os números do menu):

1. Pilha->Lista se topo for a que falta (opção **3**).
2. Fila->Lista se frente for a que falta (opção **1**).
3. Fila->Lixeira se não for do alvo (opção **4**).
4. Senão Fila->Pilha (opção **2**), se houver vaga.

Sem movimento permitido? Use DESFAZER (5) ou R. A dica é local, não promete
resolver qualquer alvo: `triagem_sugerir` consulta `triagem_pode` sem alterar
as estruturas. Após duas jogadas (`2`, `1`), faltará E4, a frente será E3 e
o topo E1. A dica calculada será **opção 4: FILA -> LIXEIRA (E3)**.
Nas recusas, a mensagem explica o destino bloqueado e mostra a dica atual.

**Compatibilidade:** `ACEITAR`, `GUARDAR`, `RECUPERAR` e `DESCARTAR` ainda
funcionam como aliases, sem aparecer no menu. Correspondem, respectivamente,
às opções 1, 2, 3 e 4; aceitam o item automático ou o ID antigo (`GUARDAR E1`).
Um ID explícito errado continua recusado, sem mover outro item. `VER` continua
consultando sem histórico e requer FILA não vazia, como nas regras originais.
DESFAZER reverte exatamente uma ação efetiva.

Validação triagem_pode é separada de triagem_fazer; inválida não muda nada.
Desfazer reconstrói por replay transacional do histórico, usando operações
das estruturas, sem cópia rasa de ponteiros. Pode desfazer repetidamente.
Impasse sugere desfazer/reiniciar. Selo 2 ao completar custódia.

### Fase 3: mapa, portas e pistas

**Comece assim:** `<@>` marca onde você está. Digite a letra de um vizinho
livre (por exemplo **C**) ou seu número (**3** para C). Procure a pista em
E antes da porta em D; D dá a pista de F. **DESFAZER** volta um movimento.
O quadro explica portas trancadas, pistas, energia e trilha a cada passo.

Mapa grande não dirigido: 8 vértices, 10 arestas, início A, energia 8.
Cada aresta custa 1. Comandos: **letra do vizinho**, DESFAZER, R, AJUDA, 0.
Tela mostra local, vizinhos com [TRANCADA: falta X], pistas, energia e caminho.
`[X]` marca porta trancada somente em D/F; G não tem porta. `[?]` identifica pistas em E/D na legenda.
Energia começa em `[########] 8/8`, perdendo um `#` por movimento.

```text
[A]--------[B]
 |          |
[C]--------[D]--------[F]--+
 |                    |   |
[E]-------------------+   |
 |                        |
[G]--------[H]------------+
```

Arestas: A-B, A-C, B-D, C-D, C-E, D-F, E-F, E-G, G-H, H-F.

| Local | Nome | Exige ao entrar | Dá |
|---|---|---|---|
| A | Central de Auditoria, início | — | — |
| B | Arquivo Norte | — | — |
| C | Arquivo Sul | — | — |
| D | Unidade Leste | SEQUENCIA | AUTENTICACAO |
| E | Unidade Oeste | — | SEQUENCIA |
| F | Centro de Validacao, destino | AUTENTICACAO | — |
| G | Arquivo Oeste | — | — |
| H | Torre de Sincronizacao | — | — |

Regra única movimento_valido: estado/destino válidos → vizinhança → porta
liberada → energia positiva. aplicar_movimento gasta uma energia e reúne
pistas por OR. **Manual e solver chamam a mesma implementação.**

O caminho curto A-B-D-F ignora a porta de D (falta SEQUENCIA).
A-C-E-F tem três arestas, mas F exige AUTENTICACAO. Precisa visitar E e
depois D, voltando a C em condições diferentes. Não há sequência-resposta
comparada pelo código: somente regras.

Desfazer usa pilha de estados anteriores, restaurando local/pistas/energia.
A AVL guarda memória dos estados já vistos nesta tentativa, inclusive
desfeitos; refazer pode emitir aviso, mas não bloqueia o manual.
R limpa caminho/pilha/AVL, mantendo selos. Energia 0 sem vitória recomenda
desfazer/reiniciar. Selo 3 ao chegar em F com AUTENTICACAO.
A última trilha **concluída** fica disponível para fase 5.

Mapa pequeno: A..F, 7 arestas, mesmas pistas/portas de D/E/F, energia 6.
Procedural: cadeia garante conectividade; arestas extras são sorteadas sem
laços/repetição; uma pista dupla interna e porta no destino. Energia N-1
garante solução pela cadeia. Rótulos V00..V99. Relatórios usam 20/30 e
40/60 vértices/arestas.

### Fase 4: estados e laboratório AVL

**Comece assim:** leia os dois estados e compare lugar, pistas e energia.
Responda **D** para diferentes ou **I** para iguais. Depois experimente
**I 10**, **I 20**, **I 30** e veja a rotação. Digite **FIM** para concluir.

1. C sem pista vs C com SEQUENCIA, ambos energia 5: responda **D**,
   diferentes; a pista altera os movimentos possíveis.
2. Mesmos posição/pistas/energia, vindos de caminhos diferentes:
   responda **I**, iguais; não expandir novamente.
   O exemplo usa energias iniciais 8/10 para as duas trilhas realmente
   terminarem com energia 5.
3. Laboratório: **I chave** insere, **B chave** busca, **FIM** recebe selo 4.
   Experimente I 10, I 20, I 30, B 20, B 99 (um comando por linha).

A árvore mostra chave(h,fb), altura, fatores e contadores EE/DD/ED/DE;
log informa rotações. Duplicata preserva dado. As duas respostas corretas
habilitam FIM; não é obrigatório usar a sequência sugerida.
R reinicia perguntas/árvore sem remover selos.

### Fase 5: auditoria integrada

**Comece assim:** com quatro selos, digite **ANTERIOR** para usar a trilha
que acabou de concluir na fase 3; ou digite **A C E C D F**. Se uma porta
impedir a passagem, a mensagem aponta o passo. A auditoria compara buscas,
salva relatório e dá o quinto selo: **Cofre de Verificacao aberto!**

Resume conquistas anteriores. Digite trilha completa com letras separadas
ou **ANTERIOR** (última fase 3 concluída). **ORDEM 1** escolhe tempo,
**ORDEM 2** estados expandidos; R reinicia auditoria local.

validar_caminho confere origem, cada movimento e objetivo; erro informa
**índice base zero** do primeiro passo inválido. Exemplo A B D: passo 2.
Rótulo desconhecido é recusado antes. Não precisa ser trilha mínima.

BFS e as duas DFS encontram e validam caminhos. Comparativo cobre quatro
cenários e o vetor de resultados é realmente ordenado por **Merge Sort
próprio**. Consistência exige trilha válida + quatro selos anteriores.
Grava **resultados/relatorio_<semente>.txt**, com benchmark, comparativo,
consistência e IAG/aviso, antes de conceder selo 5. Erro de IO informa e
permite tentar novamente. Mesma seed sobrescreve relatório anterior.

### Solver das 5 fases (menu 2)

O Solver agora demonstra **as cinco fases**. Abra o menu 2 e escolha:
**1** ordenar registros, **2** resolver a triagem, **3** investigar o mapa,
**4** estudar estados/AVL, **5** auditar automaticamente ou **6** executar
todas em sequência. **0** volta. Não precisa do modo avaliador.

Nenhuma opção concede selo, altera a trilha manual ou grava progresso.
A opção 6 pausa entre fases; ENTER continua e EOF encerra limpo. A Fase 3
individual mantém escolha de cenário, estratégia, narrativa e árvore.
Na sequência automática usa o mapa grande e quinze eventos BFS sem perguntas
extras. O resumo final informa se todas as demonstrações foram aprovadas.

- **F1:** mesma semente e N atuais, lote gerado/embaralhado uma vez. Mostra
  até oito registros antes/depois de cada sort; Bubble, Merge e Quick recebem
  cópias independentes, usam critério 4 e passam por ordem + integridade.
- **F2:** busca real, não uma receita de comandos. BFS usa a fila própria e
  AVL de configurações já descobertas. Cada transferência custa 1; a primeira
  solução retirada da fila é mínima. Enumera FILA -> LISTA, FILA -> PILHA,
  PILHA -> LISTA e FILA -> LIXEIRA, com itens E1..E6. Só cria uma transição
  se `triagem_pode` permitir, então aplica `triagem_fazer` em cópia profunda.
  Consultas e DESFAZER ficam fora da busca. O replay mostra, por exemplo,
  `Passo 1: FILA -> PILHA (E1)`, revalida cada ação e explica a permissão.
  Pode haver soluções mínimas diferentes: E5 pode ir da FILA para a PILHA
  ou para a LIXEIRA no fim, desde que a LISTA seja completada.
- **F3:** BFS, DFS iterativa e recursiva compartilham as regras manuais. No
  mapa corrigido, **somente D/F possuem portas**, com pistas em E/D. G é livre.
  Logo abaixo do desenho: <@> local, [X] porta, [?] pista, # energia, + curva.
- **F4:** calcula C sem pista = 502 e C com SEQUENCIA = 10502, insere os
  estados descobertos pela BFS em AVL, desenha altura/fator e informa rotações
  EE/DD/ED/DE. Busca a chave existente 800 e a inexistente -1.
- **F5:** executa novamente F1/F2/F3 resumidos e combina os resultados reais.
  Confere a trilha por `validar_caminho`; compara as três buscas em quatro
  cenários (pequeno, grande, procedural20/40). O vetor do relatório é ordenado
  pelo **Merge próprio**, por estados explorados. Caminho, energia, estados e
  tempo são medidos. O cofre aberto é **ilustrativo**, não são selos manuais.
  O relatório é impresso; exportar arquivo continua disponível no menu 4.

#### Chave canônica e prova do mínimo da triagem

`triagem_chave` serializa **fila frente→fim | pilha base→topo |
custódia início→fim | descartados início→fim** em base 7. IDs são dígitos
1..6, zero separa as quatro partes, e a sentinela inicial 1 preserva partes
vazias iniciais. São seis IDs e três separadores; valor menor que 7^10,
compatível com long de 32 bits. A representação é injetiva nas configurações
válidas, preservando ordem e limites de cada estrutura.

O alvo é constante em uma busca. O histórico não entra na chave porque,
sem DESFAZER, não muda os sucessores: duas histórias que chegam à mesma
configuração representam o mesmo estado. `triagem_copiar` mantém histórico
independente para reutilizar a execução transacional existente.

Para S configurações e histórico h<=12, a BFS custa
**O(S × 24 × (h×6 + log S))**, memória **O(S × (h+6))**. Cada pai testa no
máximo quatro ações × seis itens. Somente sucessores inéditos entram na fila.
Parar no primeiro objetivo evita explorar o restante sem perder a minimalidade.

O teste do alvo padrão prova um limite inferior independente: seis itens
precisam sair da fila para alcançar E6, e E1 precisa de FILA -> PILHA -> LISTA
porque não pode entrar antes de E2/E4. Portanto são **pelo menos sete ações**;
o resultado encontrado tem sete e seu replay é válido. Alvo reverso
E6,E5,E4,E3,E2,E1 é impossível com pilha de três vagas: a BFS esgota a fronteira.
Há testes de vazio, NULL, cópia independente e equivalência de histórias.

#### Requisito -> onde está no código

| Requisito do enunciado | Onde está no código / evidência |
|---|---|
| Seção 6: fila FIFO, pilha LIFO, lista e movimentos legais | `fila.c`, `pilha.c`, `lista.c`; `triagem_pode/fazer`; modo manual e replay F2 |
| Seção 6: desfazer e exibir estruturas | `triagem_fazer(DESFAZER)`, `triagem_imprimir`; testes de snapshots |
| Seção 9.1: integração sem resposta fixa | `jogo.c:solver_f5`; `triagem_resolver`; `busca_executar` |
| Seção 9.1: caminho/custo/energia/estados/tempo, BFS x DFS em 2+ cenários | `solver_mapa_resumo`, `relatorio_comparativo` (4 cenários) |
| Seção 9.2: recursão e árvore de exploração | `busca.c` DFS recursiva comentada; `busca_imprimir_arvore`; solver F3 |
| Seção 9.3: ordenação na auditoria, três sorts disponíveis | `relatorio_comparativo` chama Merge próprio; `solver_f1` executa B/M/Q |
| Checklist 19: solver explora estados reais | BFS da triagem com fila/AVL; BFS/DFS do mapa, nenhuma solução embutida |
| Checklist 19: registros/vetor e semente reproduzível | `registro.c:lote_gerar/lote_embaralhar`, `aleatorio.c` |
| Checklist 19: AVL, estados completos e árvore | `triagem_chave`, `estado.c:chave_estado`, `solver_f4` desenha AVL |
| Checklist 19: testes, limites e integração | `teste_triagem.c:testar_solver`, `teste_jogo.c`, `teste_integracao.c` |
| Checklist 19: narrativa fictícia, manual e documentação de IAG | cinco fases manuais, README e `dados/iag_log.csv` (modelo para revisão humana) |

### Solver F3 e relatórios


**O que é o Solver?** É o computador procurando sozinho um caminho válido.
Usa as mesmas regras do jogador: no mapa grande começa com energia **8**,
gasta **1 por movimento**, pega SEQUÊNCIA em **E** para entrar em **D** e
pega AUTENTICAÇÃO em **D** para entrar em **F**. **Não dá selo.**
Um **estado** reúne local, pistas e energia. A AVL guarda estados já vistos
para evitar trabalho repetido: voltar a C com outra pista é outro estado.

1. Escolha **2) Solver**, depois **3) Fase 3**, e leia **O QUE E O SOLVER**.
   Pressione ENTER. As outras fases têm demonstrações próprias no submenu.
2. Para reproduzir o jogo, escolha **2) Grande**. O mapa pequeno começa
   com energia 6; os procedurais têm locais, destino e energia próprios.
3. Escolha a estratégia que quer ver em detalhes: **1) BFS** olha primeiro
   tudo a um passo, depois a dois; como todo passo custa 1, encontra o menor
   caminho válido. **2) DFS** segue um ramo até o fim e volta se precisar.
   **3) DFS recursiva** faz a mesma ideia usando chamadas e retornos de função.
4. Digite **15** para ver os primeiros eventos em linguagem simples ou
   **0** para pular essa prévia. Valores 1..100 continuam aceitos, mas o texto
   natural fica limitado a 15 eventos. **Não é o total de passos do caminho.**
5. Em árvore, **-1** não imprime; **0..99** limita a profundidade mostrada.
6. Veja o caminho com setas, onde coletou cada pista, a legenda e a tabela
   das **três estratégias no mesmo mapa**. Pressione ENTER para voltar.

O passo a passo é uma **releitura da árvore real após a busca**, não uma
animação em tempo real. Segue a ordem de expansão, reunindo as tentativas
por pai (na DFS, ramos podem ter sido percorridos antes dos irmãos).
Filhos repetidos são identificados pela marca real de poda da AVL;
bloqueios consultam `movimento_valido`, a mesma função do jogador e solver.
Depois de 15 eventos, o resumo informa os totais da busca completa.

**Como ler a legenda:** expandidos são estados examinados; gerados incluem
início e repetidos; podados são os repetidos dispensados pela AVL. Fronteira
máxima é a maior fila/pilha (ou chamadas simultâneas na recursiva). Altura e
rotações mostram como a árvore AVL se manteve equilibrada. Os tempos medem
a busca com `clock()`, sem a impressão posterior da narrativa.

No mapa grande, BFS encontra **A -> C -> E -> C -> D -> F**, com cinco
movimentos: coleta SEQUÊNCIA no segundo e AUTENTICAÇÃO no quarto. As duas
DFS encontram aqui um caminho válido de sete movimentos; não garantem o
menor caminho. A conclusão exibida usa os resultados reais do mapa escolhido.
Capturas reais do submenu, BFS da triagem, AVL e relatório final:
[docs/capturas_interface.txt](docs/capturas_interface.txt).

A API técnica `busca_executar_passos` continua disponível para estudar a
fila/pilha/chamadas reais, sem alterações nos algoritmos ou seus testes.

Menu 4: 1 benchmark de ordenação, 2 comparativo, 3 salvar completo.
Escolha R=1..20 e critério tempo/estados. Fase 5 usa R=3.
Salvar sem trilha anterior indica inconsistente, não inventa resultado.
Tempo da API técnica com rastro inclui E/S; não compare com busca sem rastro.
Menu 5 exibe registro IAG, com aviso se ausente.

### Solução de teste (spoiler)

**O código das regras/jogo/solver não contém a solução.** Apenas
alvos/restrições são dados. Estas sequências ficam na documentação,
nos testes e no roteiro de demonstração:

1. M 4.
2. `2; 1; 4; 1; 3; 4; 1`: FILA -> PILHA (E1); FILA -> LISTA (E2);
   FILA -> LIXEIRA (E3); FILA -> LISTA (E4); PILHA -> LISTA (E1);
   FILA -> LIXEIRA (E5); FILA -> LISTA (E6).
3. C, E, C, D, F. Trilha completa **A C E C D F**: 5 movimentos, sobra 3.
4. D, I; experimente AVL; FIM.
5. ANTERIOR ou A C E C D F. Final **Selos: [1][2][3][4][5] 5/5**.

dados/demo_completa.txt contém o roteiro completo com os menus e mostra
IAG antes de sair. Execute make demo para reproduzir.

### Capturas reais da nova interface

Transcrições reais da abertura, do cofre, da triagem após duas jogadas e do
mapa estão em [docs/capturas_interface.txt](docs/capturas_interface.txt).
A arte mostra relações reais, não estruturas substitutas: a esteira é a fila,
a caixa vertical é a pilha (topo em cima), a corrente é a lista dupla de
custódia e a lixeira é o arquivo morto. Os espaços `[ ? ]` ainda precisam
ser preenchidos na ordem do alvo. O mapa desenha exatamente as dez arestas.

**Abertura real (trecho):**

```text
+======================================================================+
| U   U RRRR  N   N  AAA     L     OOO   GGG  III  CCC   AAA           |
| U   U R   R NN  N A   A    L    O   O G      I  C     A   A          |
| U   U RRRR  N N N AAAAA    L    O   O G  GG  I  C     AAAAA          |
| U   U R  R  N  NN A   A    L    O   O G   G  I  C     A   A          |
|  UUU  R   R N   N A   A    LLLL  OOO   GGG  III  CCC  A   A          |
+======================================================================+
```

**Cofre real, após o selo 1:**

```text
+======================================================================+
|                         COFRE DE VERIFICACAO                         |
+======================================================================+
|       .---------------------------------------------.                |
|       | VERIDIA | CADA SELO ABRE UM CADEADO         |                |
|       |   .-/    .-.    .-.    .-.    .-.           |                |
|       |  [/] 1  [X] 2  [X] 3  [X] 4  [X] 5          |                |
|       |                  .-------.                  |                |
|       |                  |  (+)  |                  |                |
|       '---------------------------------------------'                |
| [X] cadeado fechado   [/] cadeado aberto por um selo                 |
+======================================================================+
```

**Triagem real, após `2` (FILA -> PILHA) e `1` (FILA -> LISTA):**

```text
+======================================================================+
|                           MESA DE TRIAGEM                            |
+======================================================================+
| [FILA] --1--> [LISTA] <--3-- [PILHA]                                 |
|    |--2------------------> [PILHA]                                   |
|    |--4--> [LIXEIRA]         5 = DESFAZER                            |
| FILA / ENTRADA >> [E3][E4][E5][E6] >> (so sai pela frente)           |
| PILHA TEMPORARIA (topo em cima; limite 3)                            |
|        +------+                                                      |
|        |  E1  | <- TOPO                                              |
|        +------+                                                      |
| LISTA:    [E2]->[ ? ]->[ ? ]->[ ? ]                                  |
| ALVO:     [E2]->[E4]->[E1]->[E6]                                     |
| LIXEIRA:                +--------------------------+                 |
| LIXEIRA:                                                             |
|                         +--------------------------+                 |
| ACOES   para desfazer : 2                                            |
| PROXIMA EVIDENCIA QUE FALTA: E4                                      |
| NA FRENTE DA FILA:          E3                                       |
| TOPO DA PILHA:              E1                                       |
| [DICA] Opcao 4: FILA -> LIXEIRA (E3 nao pertence ao alvo).           |
| IMPASSE               : nao                                          |
+======================================================================+
+======================================================================+
|                  ESCOLHA UM MOVIMENTO - SO O NUMERO                  |
+======================================================================+
| 1) FILA  -> LISTA   (move E3)                                        |
| 2) FILA  -> PILHA   (move E3)                                        |
| 3) PILHA -> LISTA   (move E1)                                        |
| 4) FILA  -> LIXEIRA (move E3)                                        |
| 5) DESFAZER ultima jogada                                            |
| 6) AJUDA / R reinicia / 0 volta                                      |
| >                                                                    |
```

**Recusa real ao tentar FILA -> LISTA com E3 na frente:**

```text
+======================================================================+
|                          RESULTADO DA ACAO                           |
+======================================================================+
| [RECUSADO] E3 nao pode ir para a LISTA agora: a proxima que falta e  |
| E4.                                                                  |
+======================================================================+
| [DICA] Opcao 4: FILA -> LIXEIRA (E3 nao pertence ao alvo).           |
```

Verificação da execução completa: **2.557 linhas ASCII**, largura máxima
**72 colunas**, cinco selos e cofre aberto. `teste_jogo` também verifica
ASCII imprimível e limite de 78 colunas no roteiro integrado.

## 4. Arquitetura

Referências por seção/procedimento, sem números de página. Grafos da 3ª
edição Cormen 22.1–22.3 correspondem a 20.1–20.3 da 4ª.

| Módulo | Arquivos em src/ | Responsabilidade | Fase | RQ | Cormen |
|---|---|---|---|---|---|
| aleatorio | aleatorio.h/.c | LCG próprio | 1,5 | 03 | apoio a 5.3 |
| registro | registro.h/.c | vetor, CSV, cópia, Fisher-Yates | 1 | 03 | 5.3 RANDOMIZE-IN-PLACE |
| ordenacao | ordenacao.h/.c | sorts genéricos e auditoria | 1,5 | 04,13 | Problema 2-2, 2.3 MERGE, 7.1 PARTITION |
| pilha | pilha.h/.c | int dinâmico, histórico, DFS | 2,3,5 | 05 | 10.1 PUSH/POP |
| fila | fila.h/.c | circular dinâmica int, BFS | 2,5 | 06 | 10.1 ENQUEUE/DEQUEUE |
| lista | lista.h/.c | duplamente ligada int | 2 | 07 | 10.2 LIST-INSERT/DELETE |
| triagem | triagem.h/.c | validação, cópia, chave canônica, BFS e replay | 2 | 08 | 10.1/10.2 + EP |
| grafo | grafo.h/.c | adjacência e cenários | 3,5 | 09 | 22.1/20.1 |
| estado | estado.h/.c | chave/regra única | 3,4,5 | 09,11 | grafos + regras EP |
| avl | avl.h/.c | estados visitados | 3,4,5 | 11 | 12.2/12.3 TREE-SEARCH/INSERT, 13.2 LEFT-ROTATE, Problema 13-3 |
| busca | busca.h/.c | BFS/DFS/árvore/rastro | 3,5 | 10,12,13 | BFS/PRINT-PATH, DFS/DFS-VISIT |
| tela | tela.h | molduras, títulos e quebra de linhas ASCII | todas | 01,02 | não se aplica |
| relatorio | relatorio.h/.c | benchmark, tabela ordenada, exportação/IAG | 5 | 13,14 | 2.2/3 análise, 2.3 MERGE-SORT |
| jogo | jogo.h/.c | cinco fases e PartidaMapa | todas | 01,02,08–14 | integração, regras EP |
| main | main.c | ponto de entrada | todas | 01 | não se aplica |

```text
main -> jogo -> registro -> aleatorio
             -> tela (tambem usada pelos modulos que imprimem)
             -> ordenacao -> registro
             -> triagem -> fila, pilha, lista
             -> PartidaMapa -> estado -> grafo -> aleatorio
                            -> pilha, avl
             -> busca -> estado, fila, pilha, avl
             -> relatorio -> registro, ordenacao, busca
```

### Modelagem e ownership

- **Registro**: id[8], zona/seção/opção, timestamp em segundos, Status enum.
  **Lote** possui itens/n/capacidade, cresce com malloc/realloc;
  busca linear recusa IDs duplicados. Cópia é profunda.
- **Evidência**: inteiro 1..6, exibido E1..E6. Não exige struct vazia.
  Posição nas estruturas determina custódia e ações possíveis.
- **Estado**: posição, bitmask pistas (SEQUENCIA=1, AUTENTICACAO=2), energia.
- **Vértice**: nome[64], letra[8], pista_que_da/pista_exigida, vizinhos.
  **Aresta** não dirigida = dois nós Vizinho encadeados (destino/prox).
- **NoAvl**: chave long, dado int, altura, filhos. Avl tem raiz, n,
  contadores e FILE de log emprestado (não é fechado pela AVL).
- **NoBusca**: estado, índice pai, destino/ação, profundidade e flags
  expandido/podado. **ResultadoBusca** possui vetores, ordem de expansão,
  caminho, AVL e métricas. Liberar por busca_destruir. Sem solução é
  resultado válido com comprimento -1.
- **Resultado** privado do relatório: nomes, caminho textual e métricas,
  sem ponteiros para resultados liberados; esse vetor de structs é ordenado.
- **PartidaMapa**: grafo possuído, estado, pilha anterior, AVL informativa,
  caminho até 100 estados. Mesma API usada no jogo e teste_integracao.
  Selos pertencem ao contexto do jogo, não à partida.

### Chave de estado

```text
chave = (pistas*100 + energia)*100 + posicao
posicao 0..99; pistas 0..3; energia 0..99; chave 0..39999
```

Codificação sem colisão nessas faixas, cabe em long do Windows/Linux.
C=2, energia 5: sem pista → 502; com SEQUENCIA → 10502.
Mesmo local não significa mesmo estado. A energia também afeta possibilidades;
A-B-A não é o estado inicial, pois gastou energia.

Portas não entram separadamente: pertencem ao grafo fixo e são função das
pistas. Duplicar bits de porta criaria redundância/inconsistência. Se houver
interruptores independentes de pistas, será preciso ampliar estado/chave.

Lista de adjacência: O(V+E) para mapa esparso, contra O(V²) de matriz.
Vizinhos em ordem alfabética garantem repetibilidade; consulta custa O(grau).
Lista dupla: extremos e remover último em O(1), útil ao desfazer custódia;
buscar/posicionar O(n). O replay transacional da triagem restaura todas
as estruturas atomicamente: não alegamos desfazer completo em O(1).

## 5. Algoritmos e análise

n=elementos; S=estados únicos descobertos; T=nós gerados incluindo repetidos;
Δ=grau máximo; d=profundidade; R=repetições.

| Algoritmo / símbolo no código | Ideia | Tempo | Espaço auxiliar |
|---|---|---|---|
| Fisher-Yates, registro.c/lote_embaralhar | fixa último do prefixo trocando com posição sorteada | O(n) | O(1) |
| Bubble, ordenacao.c/bubble_sort | maior restante alcança fim | O(n²), também no já ordenado nesta versão | tamanho do elemento |
| Merge, ordenacao.c/merge_sort | ordena metades, mescla prefixos ordenados | O(n log n) | O(n) elementos + O(log n) chamadas |
| Quick, ordenacao.c/quick_sort | Lomuto, pivô final, prefixo <= pivô | O(n log n) médio/O(n²) pior | O(log n) chamadas + pivô/elemento |
| AVL, avl.c/avl_inserir, avl_buscar | BST, alturas e balanceamento | O(log n) | O(n) nós, O(log n) chamadas |
| Pilha, pilha.c | topo ao fim do vetor | push O(1) amortizado, pop/topo O(1) | O(n) armazenamento |
| Fila, fila.c | circular, preserva FIFO ao crescer | enqueue O(1) amortizado, dequeue O(1) | O(n) armazenamento |
| Lista, lista.c | anterior/prox e extremos | O(1) extremos, O(n) busca/posição | O(n) nós |

Bubble/Merge são estáveis; Quick não. Chave completa com ID único
desempata, dando mesma ordem final. Sorts usam callback genérico
int cmp(const void*,const void*,void* contexto), servindo também para
int e Resultado (testados). Elementos são copiados com memcpy.

Métricas: comparações = chamadas ao comparador; movimento = cópia de
elemento inteiro; troca=3; Quick conta cópia de pivô. clock() mede somente
sort, incluindo alocação interna, **sem copiar entrada/verificar**.
esta_ordenado O(n); conferir_integridade O(n²), confere IDs e todos os campos.
Geração também usa busca linear para unicidade; não confundir seu custo
com O(n) do embaralhamento. clock indisponível retorna -1, não tempo inventado.

### BFS, DFS e estados

BFS usa fila própria, expande níveis e acha o menor número de movimentos
**quando todas as arestas têm custo 1**. Isso **não vale para pesos
diferentes**: exigiria outro algoritmo, como Dijkstra (não implementado).
DFS usa pilha própria, insere sucessores ao contrário para retirar menor
rótulo primeiro. DFS recursiva descobre um sucessor por vez e retoma ao
retornar; ambas acham uma solução, não necessariamente mínima.

As duas DFS podem ter mesmo caminho mas árvores/contagens/rotações
diferentes: a iterativa descobre irmãos juntos; a recursiva, sob demanda.
AVL marca descoberta antes de inserir na fronteira: nenhum estado completo
é expandido duas vezes. Voltar a um local com pistas/energia diferentes
é permitido e necessário.

Na formulação clássica com visitados O(1), BFS/DFS custam O(V+E) **do
grafo pesquisado**. Aqui ele é o espaço de estados, não apenas o mapa;
há consultas AVL O(log S) e validação de vizinhança repetida por sucessor.
Limite conservador do código: **O(S·Δ² + T·log S)**, espaço **O(S+T)**.
Impressão é custo extra. Fronteira da recursiva significa chamadas ativas.

Árvore real guarda cada nó gerado, inclusive repetidos podados, pai, ação
e profundidade. Reconstruir segue pais até raiz e inverte; imprimir limita
profundidade sem inventar nós. Sem podas, ramificação b e profundidade d
produzem 1+b+...+b^d. k pistas independentes dão até 2^k combinações por
local; energia acrescenta outra dimensão. Limite aqui: 100×4×100=40000
estados, até 1+S·Δ nós gerados. Energia diminui, limitando profundidade
a 99 movimentos/100 estados. Mesmo finito, pode consumir muita memória.

### Recursão e rotações

- Merge: caso-base <=1; duas metades menores; retorno mescla.
  T(n)=2T(n/2)+O(n). Referência 2.3 e recorrências 4.5.
- Quick: PARTITION fixa pivô; recursa apenas no lado menor, lado maior
  vira continuação iterativa. Pilha O(log n), mesmo no pior tempo O(n²).
- DFS recursiva: caso-base objetivo ou nenhum sucessor novo. Chama filho;
  retorno retoma próximo vizinho ou propaga sucesso/erro. Energia limita
  chamadas; caso-base não depende do terminal.
- AVL: retorno de inserção recalcula alturas e rebalanceia. fb=altura(esq)
  menos altura(dir), sempre -1/0/1 após operação. EE: simples à direita;
  DD: simples à esquerda; ED/DE: duplas. Evento duplo conta uma ocorrência
  do seu tipo, não dois eventos simples. Duplicata preserva dado original.
  Verificador confere BST, contagem, alturas e fatores recursivamente.

## 6. Testes e verificações

tests/apoio.h imprime [OK]/[FALHA]; cada executável retorna 0 se passar.
tmpfile, fread e streams simulados são C padrão, sem dependência de terminal.

| teste_*.c | Casos principais |
|---|---|
| aleatorio | sequência conhecida, seed, limite, inválidos |
| registro | vazio, um, repetidos, faixas, geração, cópia, CSV válido/inválido |
| ordenacao | vazio/um, ordenado, inverso, empates, critérios, três iguais, métricas, int/struct genérica |
| pilha | vazia, topo, push/pop, crescimento, máximo e consultas |
| fila | vazia, FIFO, circularidade, crescimento, máximo e consultas |
| lista | inserir/remover início/meio/fim, busca, vazio/ausente |
| triagem | solução, recusas, limite 3, sete desfazeres exatos, histórico vazio, impasse, outro alvo |
| grafo | isolado, inalcançável, ciclo, alternativa, repetida/laço, procedural |
| estado | portas D/F, trilha válida, energia, pista e chaves |
| avl | 4 rotações, busca, duplicata, 1000 inserções ordenadas/altura/fb |
| busca | ordem manual conhecida, BFS mínimo, duas DFS válidas, sem expansão repetida, impossível, caminho/árvore |
| relatorio | 9 sorts auditados, 12 buscas, ambos critérios ordenados, consistência, IAG presente/ausente/longa/inválida, parâmetros |
| jogo | comandos reais, quatro selos em memória, ASCII/até 78 colunas, abertura/EOF/cofre/dicas, critérios e recusas reais (seção/horário/ID), lote vazio, Solver narrado/limite/legenda/pistas/comparativo, reinício, AVL e erros da fase 5 |
| integracao | mesma API manual/solver, A C E C D F, portas/pistas/energia, desfazer, reinício, rastro real, EOF em todos os níveis |
| dados/demo_completa.txt | cinco fases por menus, relatório salvo, final 5/5 |

Comando final executado na ordem solicitada:

```sh
make clean && make test && make sanitize && make demo
```

**make test**, saída real depois das melhorias didáticas:

```text
Resultado aleatorio: 7 OK, 0 FALHA
Resultado registro: 30 OK, 0 FALHA
Resultado ordenacao: 83 OK, 0 FALHA
Resultado pilha: 14 OK, 0 FALHA
Resultado fila: 16 OK, 0 FALHA
Resultado lista: 20 OK, 0 FALHA
Resultado triagem: 59 OK, 0 FALHA
Resultado grafo: 19 OK, 0 FALHA
Resultado estado: 15 OK, 0 FALHA
Resultado avl: 23 OK, 0 FALHA
Resultado busca: 44 OK, 0 FALHA
Resultado relatorio: 20 OK, 0 FALHA
Resultado jogo: 81 OK, 0 FALHA
Resultado integracao: 34 OK, 0 FALHA
```

**make sanitize**, saída real:

```text
Resultado aleatorio: 7 OK, 0 FALHA
Resultado registro: 30 OK, 0 FALHA
Resultado ordenacao: 83 OK, 0 FALHA
Resultado pilha: 14 OK, 0 FALHA
Resultado fila: 16 OK, 0 FALHA
Resultado lista: 20 OK, 0 FALHA
Resultado triagem: 59 OK, 0 FALHA
Resultado grafo: 19 OK, 0 FALHA
Resultado estado: 15 OK, 0 FALHA
Resultado avl: 23 OK, 0 FALHA
Resultado busca: 44 OK, 0 FALHA
Resultado relatorio: 20 OK, 0 FALHA
Resultado jogo: 81 OK, 0 FALHA
Resultado integracao: 34 OK, 0 FALHA
```

**Zero warnings GCC e zero diagnósticos ASan/UBSan.** Sanitizadores usam
-fsanitize=address,undefined -fno-omit-frame-pointer, link -no-pie no Linux.
A cadeia completa foi executada após o último ajuste didático no código
do Solver e da auditoria; em seguida houve apenas capturas textuais reais,
documentação e empacotamento.

Última tela real de `make demo`:

```text

+======================================================================+
|                             URNA LOGICA                              |
| Selos: [1][2][3][4][5] 5/5                                           |
+======================================================================+
|                              Ate logo!                               |
+======================================================================+
| 0 / VOLTAR -> voltar ao menu (no principal: sair)                    |
```

A demo passa pela abertura, joga as cinco fases e termina com cinco selos.
Nenhum progresso é persistido entre execuções.

## 7. Métricas reais

Ambiente: Ubuntu **22.04.5 LTS x86_64**, kernel **6.8.0-1060-aws**,
VM KVM, **8 CPUs Intel Xeon family 6/model 94**, gcc **11.4.0**.
Flags normais: -Wall -Wextra -std=c99 -pedantic -g, **sem -O**.
Seed **2042**, **R=3** para sorts e buscas, sem rastro.
Saída abaixo copiada do relatório que make demo realmente produziu.

```text
ORDENACAO seed=2042 R=3 (-Wall -Wextra -std=c99 -pedantic, sem -O)
N | Algoritmo | Comparacoes | Movimentos | Tempo_medio_ms
100 | Bubble | 4950 | 7419 | 0.107667
100 | Merge | 551 | 1344 | 0.018333
100 | Quick | 777 | 1498 | 0.019667
1000 | Bubble | 499500 | 763014 | 10.710333
1000 | Merge | 8703 | 19952 | 0.274000
1000 | Quick | 11189 | 19384 | 0.274000
5000 | Bubble | 12497500 | 18828810 | 259.329667
5000 | Merge | 55238 | 123616 | 1.721000
5000 | Quick | 80563 | 143477 | 1.831000
BUSCAS seed=2042 R=3; tabela ORDENADA por estados expandidos (MERGE-SORT proprio)
Cenario | Algoritmo | Exp | Ger | Pod | Max | Alt | EE/DD/ED/DE | Passos | Energia | ms
Pequeno | BFS | 19 | 36 | 11 | 8 | 6 | 3/0/3/6 | 5 | 5 | 0.013333
  Caminho: A-C-E-C-D-F
Grande | BFS | 22 | 43 | 14 | 9 | 6 | 5/3/3/4 | 5 | 5 | 0.011000
  Caminho: A-C-E-C-D-F
Pequeno | DFS iterativa | 25 | 36 | 11 | 4 | 5 | 4/4/3/2 | 5 | 5 | 0.009667
  Caminho: A-C-E-C-D-F
Pequeno | DFS recursiva | 25 | 35 | 10 | 7 | 5 | 5/4/0/3 | 5 | 5 | 0.009667
  Caminho: A-C-E-C-D-F
Grande | DFS iterativa | 29 | 43 | 12 | 5 | 6 | 6/6/5/4 | 7 | 7 | 0.011333
  Caminho: A-B-A-C-E-C-D-F
Grande | DFS recursiva | 29 | 40 | 11 | 9 | 6 | 6/3/1/4 | 7 | 7 | 0.010000
  Caminho: A-B-A-C-E-C-D-F
Procedural20 | BFS | 33 | 111 | 44 | 35 | 7 | 11/14/13/6 | 3 | 3 | 0.032667
  Caminho: V00-V02-V01-V19
Procedural20 | DFS iterativa | 40 | 98 | 6 | 59 | 7 | 26/6/27/8 | 19 | 19 | 0.029667
  Caminho: V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V02-V01-V19
Procedural20 | DFS recursiva | 40 | 46 | 6 | 20 | 6 | 15/3/4/3 | 19 | 19 | 0.016000
  Caminho: V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V02-V01-V19
Procedural40 | BFS | 67 | 255 | 129 | 60 | 8 | 17/25/27/7 | 4 | 4 | 0.061000
  Caminho: V00-V01-V02-V01-V39
Procedural40 | DFS iterativa | 102 | 293 | 46 | 156 | 9 | 73/28/85/9 | 38 | 38 | 0.090667
  Caminho: V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V02-V01-V39
Procedural40 | DFS recursiva | 102 | 148 | 46 | 40 | 8 | 42/14/11/5 | 38 | 38 | 0.047333
  Caminho: V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V00-V01-V02-V01-V39
```

Exp=expandidos incluindo objetivo; Ger=gerados incluindo raiz/repetidos;
Pod=repetidos na descoberta; Max=máximo de fila/pilha/chamadas recursivas
(inclui raiz); Alt=altura final AVL; Passos=arestas; Energia=gasto.
Descobertos na fronteira contam na AVL, não como expandidos.
Buscas incluem alocações internas; impressão e destruição das execuções
anteriores ficam fora da média. Sem solução: comprimento -1.

Todas as repetições usam cópias do mesmo lote embaralhado por tamanho.
Contadores devem coincidir a cada repetição; ordenação e integridade são
conferidas após cada sort, fora do tempo. Não se misturam tempos normais
e sanitizados. clock() mede CPU; não promete velocidade em outro ambiente.

Bubble 1000→5000 cresce ~25 vezes em comparações, coerente com n².
Merge/Quick crescem muito menos nesta entrada, sem eliminar pior caso
quadrático do Quick com pivô final. BFS grande acha 5 movimentos, DFS 7;
procedurais ampliam a diferença. Isso não prova que BFS sempre gaste menos
tempo/memória. DFS procedural alterna locais com energias diferentes:
são estados diferentes e caminhos legais.

R=3 ainda é pouco para os tempos submilissegundo das buscas: há ruído e
resolução limitada. Aumente R no menu 4, faça várias rodadas e anote
flags/ambiente. Ordenar por estados é reprodutível, por tempo depende da
medição. O cabeçalho descreve o build padrão; se mudar flags, registre.
N=10000 era opcional e não foi implementado (ID suporta até 9999).

## 8. Checklist da seção 19 do enunciado

| Item | Onde verificar |
|---|---|
| Narrativa fictícia/apartidária | seção 1, instruções, dados/ |
| Cinco fases integradas | jogo.c/fase1..fase5, demo |
| Manual com feedback | jogo.c, triagem_pode, movimento_valido |
| Solver explora estados reais | busca_executar, menu 2 |
| Registros em struct/vetor | Registro/Lote, registro.h/.c |
| Seed reproduzível | aleatorio.c, lote_embaralhar, testes |
| Bubble/Merge/Quick implementados/testados | ordenacao.c, teste_ordenacao |
| Pilha/fila/lista próprias e utilizadas | módulos, triagem, busca, partida |
| Recursão implementada/explicada | seção 5, Merge/Quick/DFS/AVL |
| Grafo modelado/documentado | grafo.h/.c, seção 3 |
| BFS/DFS implementadas/comparadas | busca.c, relatorio_comparativo, seção 7 |
| Árvore de busca apresentada | NoBusca, busca_imprimir_arvore, solver |
| AVL usada para estados | avl.c, busca.c, PartidaMapa |
| Estados distinguem posição/pistas/portas/energia | estado.c, chave e portas derivadas na seção 4 |
| Casos-limite/integração | tests/, seção 6, demo |
| Métricas/análise | relatorio.c, seções 5/7, exportação |
| IAG documentada e validada pelo aluno | modelo dados/iag_log.csv, revisão humana **pendente** |
| Professora consegue executar/jogar | instruções/build.bat/.dev/demo; Windows **não executado** |

Avaliação da professora e validação pessoal do aluno não podem ser declaradas
concluídas pela IA. Testes automáticos não substituem compreensão e revisão.

## 9. Uso de IAG e responsabilidade

Projeto e exemplos tiveram apoio substancial de **Devin (Cognition AI)**.
O agente gerou código/testes/documentação e executou verificações Linux.
Isso não equivale a revisão independente do aluno: ele deve compreender,
conferir com enunciado/livro, alterar e reproduzir testes antes de apresentar.

dados/iag_log.csv tem seis linhas **MODELO**, com campos:
ferramenta;data;objetivo;aproveitado;alterado;validacao.
As datas solicitadas 2026-11-07/17/25 são **ilustrativas**, não comprovam
datas reais das interações. Temas correspondem à colaboração (estruturação,
P1, revisão prog05, P2, etapas e integração); detalhes/revisões/validações
pelo aluno devem ser preenchidos por ele. Não alegue validação não realizada.
Menu 5 e relatório identificam modelo; ausência avisa sem travar.

Cormen fundamenta algoritmos, não as regras específicas de pistas/portas
ou desfazer deste jogo. Estas vêm do enunciado/design e estão explicadas aqui.

## 10. Limitações e entrega

- Sem GUI ou rede. Console verificado por capturas textuais reais, roteiros
  e largura ASCII; não houve avaliação interativa pela professora.
- Selos são mantidos somente na memória durante a execução.
- Windows/Dev-C++/.dev ainda não executados; instruções alternativas fornecidas.
- Falhas de malloc/realloc tratadas, mas não injetadas sistematicamente.
  Falha real de disco não foi injetada.
  Exportação direta pode deixar arquivo parcial em erro, sinalizado ao usuário;
  preserve cópia se precisar de histórico. Salvamento atômico é melhoria futura.
- Sem DFS opcional da triagem nem carregador textual de mapa.
  A triagem agora tem BFS real, com caminho mínimo e replay validado.
- LCG determinístico de 32 bits, não criptográfico; módulo tem pequeno viés.
  Adequado a dados didáticos, não a sistemas reais.
- Limites: 9999 IDs, 100 vértices, duas pistas, energia 0..99,
  caminho de até 100 estados. Laboratório limita inteiros para evitar overflow.
- Geração/integridade usam buscas lineares; benchmarks com Bubble podem demorar.
  Zero tempo medido não significa operação gratuita; -1 indica indisponibilidade.
- CSV simples sem escape; IAG valida seis campos/tamanho, sem ; interno.
- Selos anteriores evidenciam validações nesta execução; auditoria final não
  recarrega lotes nem reencena triagem, valida trilha e pré-requisitos.

projeto_urna_entrega.zip inclui fontes/headers, testes, dados, Makefile,
UrnaLogica.dev, build.bat, README, capturas em docs/, configurações Git/CI/
devcontainer e resultados/ vazia. Na etapa B, o pacote foi regenerado após os checks,
sem binários, logs ou histórico Git.
**Sem binários, build/, build_san/ e verificacao_*.txt**.
Relatórios são recriados ao jogar a demo ou pelo menu 4. Saídas e métricas
úteis estão neste README, sem depender de logs externos.

O projeto possui histórico Git local, sem push. `.gitignore` exclui
binários, objetos, relatórios e logs de verificação.
Para abrir no VS Code com Dev Containers, use **Reopen in Container**;
`.devcontainer/devcontainer.json` seleciona uma imagem C++ com GCC e Make,
mas os fontes continuam compilados como C99. O contêiner não foi iniciado aqui.

`.github/workflows/ci.yml` configura `make test` e `make demo` em
`ubuntu-latest` e `windows-latest` (MSYS2/MINGW64 com GCC e Make).
O workflow não foi executado remotamente: não houve push. Isso não equivale
a validação do Dev-C++/TDM-GCC antigo; teste esse ambiente antes da apresentação.
