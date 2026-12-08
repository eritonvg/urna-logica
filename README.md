# Urna Lógica: O Enigma da Eleição de Verídia

> **Jogar online (versao HTML):** https://eritonvg.github.io/urna-logica/

## Materiais extras

- [Explicação para crianças — PDF](docs/explicacao_para_criancas.pdf)
  e [fonte Markdown](docs/explicacao_para_criancas.md).
- [Guia detalhado do código C — PDF](docs/guia_codigo_c.pdf)
  e [fonte Markdown](docs/guia_codigo_c.md).
- [Explicação dos algoritmos](docs/explicacao_algoritmos.md).
- [Relatório de uso de IA — PDF](docs/relatorio_uso_ia.pdf)
  e [fonte Markdown](docs/relatorio_uso_ia.md), com declaração do aluno.
- [Relatório de testes](docs/relatorio_testes.md) e
  [apresentação PowerPoint](docs/apresentacao_urna_logica.pptx).
- [Kit de tabuleiro: regras, componentes e geração](tabuleiro/README.md),
  [manual PDF](tabuleiro/pdf/09_manual_de_regras.pdf) e
  [pasta de PDFs para impressão](tabuleiro/pdf/).
- [Cartas microperfuradas Pimaco 7088](tabuleiro/pdf/11_cartas_microperfurado_7088.pdf)
  e [etiquetas Pimaco 6180](tabuleiro/pdf/12_etiquetas_pimaco_6180.pdf).
- [Vídeo explicativo MP4](tabuleiro/video/urna_logica_tabuleiro.mp4),
  [legendas SRT](tabuleiro/video/urna_logica_tabuleiro.srt) e
  [roteiro e reprodução](tabuleiro/video/README.md).

Os documentos incluem geradores e verificadores em `docs/` e `tabuleiro/`.
As prévias e os arquivos ZIP são locais e não entram no Git. O código e os
materiais foram produzidos com uso substancial de IA; consulte o relatório
para distinguir essa produção do QA, da validação funcional e do estudo
declarados pelo aluno.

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
da execução. Voltar/reiniciar não remove conquistas. Não há conta, servidor,
API remota, biblioteca pronta de algoritmos nem serviço pago.

## Versão HTML

### Identificação acadêmica e identidade visual

A interface usa vinho/vermelho, fundos creme/rosados, sucesso em verde-escuro
e dicas douradas. O selo do IPT é **somente texto tipográfico**, não o logotipo
oficial. O ponto de substituição é `#logo-ipt`, em `web/index.html`.
Se houver autorização para usar uma imagem, coloque o PNG autorizado em
`web/logo-ipt.png` e rode `make web`. O `build_web.sh` troca o marcador
`<!-- IPT_LOGO -->` por uma imagem com texto alternativo e uma **data URI**
(`data:image/png;base64,...`), embutida no HTML único. Sem esse arquivo,
o selo continua apenas tipográfico, sem imagem nem arquivo externo.
Não há download de marca oficial nem dependência de imagem na rede.

**Abra `dist/urna_logica.html` com dois cliques**, em Chrome, Edge ou Firefox
recente. Funciona por `file://`, sem instalar nada, sem servidor e sem internet.
Abra o arquivo completo da pasta `dist`, não `web/index.html` (molde do build).

Comece pela fase 1. Cada fase explica **História / O que vai aprender / O que
precisa fazer / Como jogar**. Os botões usam nomes por extenso. Cada selo libera
a próxima fase; o quinto exige os quatro anteriores e uma trilha válida.
Reiniciar uma fase preserva os selos. **Recomeçar investigação** apaga tudo
após confirmação. Fechar/recarregar o HTML também começa uma sessão nova:
não há login ou envio de dados. Apenas o ranking local e o botão de som ficam
guardados no navegador; limpar os dados do navegador apaga essas preferências.

### Estrelas, desafios e animações

- Cada primeiro selo fixa de 1 a 3 estrelas: 100 pontos de conclusão mais
  100 por estrela. A última fase acrescenta 100. Os critérios ficam na tela:
  recusas reduzem estrelas; triagem perfeita usa 7 movimentos; mapa perfeito
  termina com pelo menos 3 de energia. Reiniciar uma fase não limpa recusas.
- **Corrida dos algoritmos:** aposte antes de correr. O C ordena cópias do mesmo
  lote e compara o número real de comparações. Empates aceitam qualquer vencedor;
  uma aposta por investigação, com bônus de 150. Acima de 20.000 fichas, Bubble
  não participa. A corrida usa sempre o critério completo, respeitando as travas.
- Para ver fichas se moverem, gere **10 a 40**. O comparador C fotografa o vetor
  antes de cada comparação e ao final. Os contadores/resultados não mudam; o
  tempo inclui a captura. Merge pode mostrar cópias intermediárias repetidas.
  Acima de 40, a ordenação usa o caminho original sem gravar quadros.
- Na triagem, evidências deslizam; no mapa, clique nas salas ou use o teclado
  para andar com o detetive. O C continua recusando portas e passos inválidos.
  A árvore anima as posições reais dos nós antes/depois da inserção e rotação.
- **Adivinhe a rotação:** cinco perguntas, geradas no C; a resposta fica oculta
  até você escolher. Cada acerto vale 50 pontos. O C insere numa cópia exata da
  árvore para prever o giro, e insere na árvore mostrada após a resposta.
- Medalhas são decididas em C: Sem erros (cinco selos sem recusa até cada selo),
  Mestre da AVL (quatro previsões certas), Corredor (aposta certa), Detetive
  completo (cinco selos). Solver não dá pontos, estrelas, medalhas ou selos.
- Velocidade, pular e `prefers-reduced-motion` controlam animações. Ative o som
  para ouvir notas WebAudio, sem arquivos externos. Som começa silenciado.
- Guarde seu nome opcional e pontuação no **top 10 local** da fase 5. A posição
  vem do C; JavaScript só guarda/desenha os registros em `localStorage`.
  O ranking não é autenticado: dados locais podem ser alterados pelo usuário.

`src/pontuacao.c/.h` calcula notas, bônus e medalhas; instrumenta os algoritmos
C existentes e prevê rotações com `avl_inserir`. `web/diversao.js` só apresenta,
anima, toca som e persiste o ranking/preferência. Não há algoritmo de jogo em JS.

### Arquitetura: o HTML realmente usa C

```text
HTML desenha → JS chama web_api.c → módulos C
                                  ↓
                     JSON com estado, métricas e selos
```

- `src/web_api.c/.h`: guarda a partida e chama ordenação, auditoria, triagem,
  estados, grafo, AVL, buscas e relatórios existentes. Funções públicas usam
  `EMSCRIPTEN_KEEPALIVE`. Cada retorno é JSON escapado, montado com
  `snprintf`/`vsnprintf` em buffer estático de 8 MiB, compartilhado e não
  reentrante: copie o texto antes da próxima chamada.
- `web/index.html`, `style.css`, `app.js`: desenham cartas, barras, esteira,
  caixa, colar, lixeira, mapa SVG, árvore SVG, relatório e cadeados. JavaScript
  envia escolhas e desenha respostas; não valida jogadas, calcula soluções,
  balanceia árvores nem concede selos.
- A triagem chama `triagem_pode`/`triagem_fazer`. Seu desenho lê a codificação
  pública de `triagem_chave` (base 7/separadores documentados no header), sem
  acessar campos privados ou manter outra fila em JavaScript.
- O mapa usa `movimento_valido`/`aplicar_movimento`. A árvore vem da AVL própria.
  O relatório chama `relatorio_consistencia`/`relatorio_comparativo`. Arquivos
  temporários ficam no sistema de arquivos em memória do WebAssembly, não no
  disco do jogador.
- **Solver** usa uma partida separada, sem selos. As cinco demonstrações e a
  opção de rodar todas usam os algoritmos C. Na fase 2, a BFS real calcula a
  sequência mínima; **Próximo passo do replay** reaplica uma ação por vez pela
  validação manual. O cofre do Solver final é apenas ilustrativo.

Na fase 1 web, escolha **10 a 1.000.000 fichas** (padrão: 100) pelo número,
slider logarítmico sincronizado ou botões 10 / 100 / 1.000 / 10.000 / 100.000 /
1.000.000; depois clique em **Gerar e embaralhar lote**. O C valida a faixa.
Cada método recebe uma cópia do mesmo lote. O JSON e a tela mostram só as
primeiras 24 cartas antes/depois, com o total; o C ordena e audita **todas**.
O aviso “Ordenando... aguarde” é pintado antes da chamada síncrona ao C;
durante o cálculo a aba fica ocupada e os controles desabilitados.

**Proteções de desempenho:** Bubble Sort fica bloqueado acima de 20.000
fichas: um milhão exigiria cerca de **500 bilhões** de comparações. Nesse
tamanho, **Comparar os três** usa somente Merge Sort e Quick Sort no critério
4. Nos critérios 1–3, com muitos empates, o Quick Sort de Lomuto pode ser
quadrático: acima de 20.000 fica bloqueado e a comparação usa só Merge Sort.
Não trocamos o algoritmo: Quick Sort já recursa no menor lado e itera no
maior (pilha O(log N)); Merge Sort também tem profundidade O(log N).

Lotes vazios são gerados em O(N), sem procurar cada ID entre os anteriores;
a auditoria acima de 9.999 usa índice numérico próprio O(N+MAX_REGISTROS),
verificando unicidade e cada campo, sem checksum nem biblioteca de ordenação.
Na compilação web (`__EMSCRIPTEN__`, ou `-DURNA_WEB` no teste nativo), IDs
mantêm o mínimo de quatro dígitos e crescem até `VR-1000000`. O console e seu
CSV mantêm o limite 9.999/formato antigo. O Wasm começa com 32 MiB e pode
crescer até 512 MiB; falta de memória retorna erro, sem conceder selo.

Mudar o critério limpa as barras anteriores. Tempos variam por execução;
zero aparece como “menos de 0,1 ms (rápido demais para o relógio do navegador)”.
A tabela compara os mapas pequeno e grande; o relatório completo
inclui também os cenários de 20 e 40 lugares e ordena seus resultados com o
Merge Sort original.

### Recompilar a versão web

O HTML pronto **não precisa de Emscripten**. Para modificá-lo, instale o SDK
fora do projeto (Linux/macOS; requer Git, Python 3 e Bash):

```sh
git clone https://github.com/emscripten-core/emsdk.git "$HOME/repos/emsdk"
"$HOME/repos/emsdk/emsdk" install 7.0.1
"$HOME/repos/emsdk/emsdk" activate 7.0.1
source "$HOME/repos/emsdk/emsdk_env.sh"
make web
# equivalente: ./build_web.sh
```

Versão usada: **Emscripten 7.0.1**, em `~/repos/emsdk`, fora do projeto.
O script encontra `emcc` no PATH ou carrega `${EMSDK:-$HOME/repos/emsdk}`.
Compila os módulos C **sem `src/main.c` nem `src/jogo.c`** (loop de console),
combina os fontes web e gera **somente `dist/urna_logica.html`**, usando
`-sSINGLE_FILE=1`: o WebAssembly está embutido no HTML. A pilha C tem 1 MiB
com verificação de estouro, para acomodar os relatórios e buscas recursivas.
Não há CDN, framework,
fonte remota, `.wasm` separado ou dependência de rede. `build/web/` contém
intermediários descartáveis; `make clean` preserva o HTML de entrega.
Console, `build.bat` e Dev-C++ não dependem do SDK.

### Curadoria de IA no jogo

No console, a opção **5 — Registro de uso de IA** apresenta uma síntese
do relato do aluno: etapas do desenvolvimento, autoria pela IA, papel de
QA/tester e validação manual do C em andamento. Pressione **Enter** para
continuar ao registro existente em `dados/iag_log.csv`, identificado como modelo.
EOF durante a pausa encerra com segurança; um comando digitado é preservado.

Na web, o botão **Curadoria de IA** do menu abre o mesmo texto e permite
voltar ao jogo sem alterar selos, pontuação ou partida. O conteúdo reside
em C (`relatorio_curadoria`), exposto por `web_curadoria`; JavaScript apenas
o exibe. A tela indica `docs/relatorio_uso_ia.pdf` e `docs/guia_codigo_c.pdf`.

### Testes e capturas web

```sh
make test       # inclui tests/test_web_api.c com GCC nativo
make sanitize   # inclui a API com ASan/UBSan
make demo       # console original, sem Emscripten
make web        # C→WebAssembly com -Werror

# Para repetir a verificação visual automatizada:
python3 -m pip install --user playwright
python3 -m playwright install chromium
python3 tests/web_smoke.py
```

O teste nativo reconhece a gramática do JSON e joga as cinco fases pela API:
sorts, recusa de ordem incompleta, lote vazio, movimentos, desfazer, reiniciar,
portas, perguntas, inserções/rotação/buscas AVL, auditoria e requisito dos
quatro selos. Também executa os cinco Solvers e confirma seu isolamento.
O teste do navegador abre `file://`, joga por cliques, testa recusas, executa
o Solver completo, confere zero selos após demonstração isolada, detecta
erros de console/JavaScript e requisições HTTP, e salva capturas reais:

- `docs/web/fase1.png` a `fase5.png`;
- `docs/web/cofre_aberto.png`;
- `docs/web/solver2_replay.png`, `solver4_avl.png`, `solver5_relatorio.png`;
- `docs/web/mobile.png` (390 px).

Verificação em Chromium headless/Linux. Firefox, Safari, Windows e Dev-C++
não foram executados nesta rodada. Dados fictícios e apartidários, offline.

## 2. Compilar e executar

Execute **na raiz do projeto**: dados/ e resultados/ são caminhos relativos.
Fontes e console usam ASCII para o Windows; este documento usa acentos.
O console usa headers padrão: stdio, stdlib, string, time, ctype. A ponte web
usa também stdarg; o header do Emscripten só é incluído no build WebAssembly.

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

### Comece em cinco minutos

Voce e o detetive dos arquivos de Veridia. Tudo e inventado. Nao e preciso
saber jogar: digite um numero e pressione ENTER. O desenho da urna abre o
jogo. Pressione ENTER de novo para ver o menu.

1. Escolha **1) Jogar**, depois **1) Arquivo Embaralhado**.
2. Na fase 1, escolha **2) Merge Sort**. Na pergunta seguinte, escolha
   **4) Ordem completa**. Leia a conferencia das fichas.
3. Ganhou um selo? Leia **VOCE APRENDEU:** e pressione ENTER.
   Escolha Jogar outra vez e abra a proxima fase.
4. Em cada fase, a opcao **Ajuda** repete a explicacao inteira. **9** recomeca
   a tentativa sem tirar seus selos. **0** volta ao menu principal.
5. No menu principal, **3) Instrucoes** repete o guia. **2) Solver** e o
   ajudante que resolve e explica, mas **nao ganha selos por voce**.

Cada fase abre com **A HISTORIA**, **O QUE VOCE VAI APRENDER**,
**O QUE VOCE PRECISA FAZER** e **COMO JOGAR**. Ha uma analogia e um desenho.
Apos cada selo, duas ou tres frases ajudam a lembrar o que voce aprendeu.

O cofre tem cinco cadeados: `[X]` fechado e `[/]` aberto. Cinco selos abrem
a porta. Os selos so duram esta execucao: fechar o jogo apaga o progresso.
Nao ha login, conta ou internet. `[OK]` confirma, `[RECUSADO]` explica
o que faltou e `[DICA]` sugere uma jogada permitida. Tentar de novo nao pune.

As telas usam ASCII sem acentos e ate 78 colunas; a moldura tem 72.
Os atalhos antigos continuam aceitos, mas nao e preciso memorizar letras.
Fim da entrada encerra com seguranca, inclusive nas pausas.

**Para a professora:** no menu 6, informe a semente (2042 por padrao),
a quantidade de fichas (12 por padrao) e **1) Modo avaliador**. Isso abre
todas as fases para visitar. Nao concede selos nem dispensa regras.
Semente e o numero que permite repetir o mesmo embaralhamento.

### Fase 1: arrume as fichas

Pense em arrumar cartas. Cada ficha tem zona, secao, horario e um codigo
chamado id. Primeiro voce escolhe como ordenar:

```text
1) Bubble Sort - compara vizinhos e troca (lento)
2) Merge Sort - divide ao meio e junta (rapido)
3) Quick Sort - escolhe um chefe, o pivo (rapido)
4) Comparar os tres - veja o trabalho de cada um
5) Carregar arquivo CSV - ler uma tabela de texto
6) Ajuda - rever esta explicacao
9) Reiniciar - misturar de novo
0) Voltar - menu principal
```

Depois escolha o que conferir:

```text
1) So zona - nao confere os outros campos
2) Zona e secao - ainda falta conferir horario e id
3) Zona, secao e horario - ainda falta conferir id
4) Ordem completa: zona, secao, horario e id - VALE O SELO
0) Cancelar - voltar aos metodos
```

**Somente a ordem completa ganha selo**, mesmo se outra escolha coincidir
com ela por acaso. A conferencia tambem verifica que nenhuma ficha sumiu
ou mudou. Uma recusa mostra os registros reais e o campo fora de ordem.

Bubble Sort compara vizinhos muitas vezes: costuma demorar com muitas
fichas. Merge Sort divide e junta grupos. Quick Sort separa grupos por um
pivo, como um chefe. Estes dois costumam ser rapidos, mas Quick Sort pode
demorar se dividir mal os grupos. Todos usam copias da mesma entrada.

O resultado diz comparacoes, trocas/movimentos e tempo em milissegundos.
Movimento conta uma copia de registro; uma troca usa tres copias. Nao sao
medidas iguais ao numero de comparacoes. Tempo pequeno pode aparecer como
zero pela precisao do relogio; -1 nos relatorios indica tempo indisponivel.
Na opcao 5, digite o caminho, por exemplo `dados/registros.csv`.

### Fase 2: mova entre FILA, PILHA, LISTA e LIXEIRA

**FILA** e a fila do lanche: sai quem chegou primeiro. **PILHA** e como
pratos: so pegamos o de cima. **LISTA** e um colar de contas na ordem
certa. Evidencia e uma ficha com nome E1, E2 e assim por diante.

Monte este colar:

```text
[E2] -> [E4] -> [E1] -> [E6]
```

Digite so o numero do movimento. A evidencia e escolhida automaticamente:
a frente da FILA ou o topo da PILHA. O menu mostra o item que vai mover.

| Opcao | Movimento | Quando pode |
|---|---|---|
| 1 | FILA -> LISTA | A frente e a proxima evidencia que falta |
| 2 | FILA -> PILHA | Ha vaga; cabem tres evidencias |
| 3 | PILHA -> LISTA | O topo e a proxima evidencia que falta |
| 4 | FILA -> LIXEIRA | A frente nao pertence ao alvo |
| 5 | Desfazer | Existe uma jogada anterior |
| 6 | Ajuda | Rever a fase e a dica do momento |
| 9 | Reiniciar | Voltar a mesa inicial |
| 0 | Voltar | Ir ao menu principal |

Exemplo de solucao em **sete movimentos**:

1. **2: FILA -> PILHA (E1).** Guarde E1: precisamos de E2 primeiro.
2. **1: FILA -> LISTA (E2).** E a primeira conta do colar.
3. **4: FILA -> LIXEIRA (E3).** E3 nao faz parte do alvo.
4. **1: FILA -> LISTA (E4).** E a proxima conta.
5. **3: PILHA -> LISTA (E1).** Agora E1 e a que falta.
6. **4: FILA -> LIXEIRA (E5).** E5 nao pertence ao alvo.
7. **1: FILA -> LISTA (E6).** O colar ficou completo.

**Regra de bolso:** primeiro veja se o topo pode ir da PILHA para a LISTA.
Depois veja se a frente pode ir da FILA para a LISTA. Se a frente nao
pertence ao alvo, mova para a LIXEIRA. Senao, guarde na PILHA se houver vaga.
Sem jogada util? Desfaca e tente outra ideia.

A dica consulta as regras do estado atual, nao uma receita fixa.
Voce tambem pode escrever `MOVER FILA LISTA`, `MOVER FILA PILHA`,
`MOVER PILHA LISTA`, `MOVER FILA LIXEIRA` ou `DESFAZER`.

### Fase 3: labirinto com chaves

Seu estado e uma ficha com **lugar + chaves + energia**. Estar em C sem
chave nao e igual a estar em C com uma chave. Voce comeca com energia 8.
Cada movimento gasta 1; desfazer recupera o estado anterior.

O menu lista os destinos ligados ao lugar atual, com numero, letra, nome
e situacao da porta. **O numero depende do lugar onde voce esta**: nao e
um numero fixo para cada letra. A letra ainda funciona como atalho.

- Em E, pegue **SEQUENCIA**. Ela abre a porta de D.
- Em D, pegue **AUTENTICACAO**. Ela abre a porta de F, sua chegada.
- Somente D e F possuem portas; G e livre.
- **6** desfaz, **7** mostra Ajuda, **9** recomeca e **0** volta.

Legenda abaixo do mapa: `<@>` e voce, `[X]` e porta trancada, `[?]`
lembra uma chave/pista, `#` mostra energia e `+` liga curvas do desenho.
O mapa tem dez ligacoes: A-B, A-C, B-D, C-D, C-E, D-F, E-F, E-G, G-H e H-F.

**Exemplo de trilha:** A -> C -> E -> C -> D -> F. Voltar a C agora faz
sentido: voce tem uma chave nova. E um caminho de cinco movimentos.

### Fase 4: fichas e colecao de figurinhas

Veja as duas fichas lado a lado. Compare **local, chaves e energia**:
**1) Sao iguais** ou **2) Sao diferentes**. A primeira pergunta muda a
chave; a segunda mostra historias diferentes que chegaram ao mesmo final.

O codigo junta os tres valores. Sem chaves vale 0; SEQUENCIA vale 1;
AUTENTICACAO vale 2; ambas valem 3. Os locais comecam em A=0, B=1, C=2.
A tela ensina cada conta: chaves vezes 100, some energia, multiplique por
100 e some o local. Por isso as primeiras fichas de C dao 502 e 10502.

No laboratorio, pense numa colecao de figurinhas numeradas:

```text
1) Colocar um numero na arvore - guardar uma figurinha
2) Procurar um numero - conferir sua colecao
3) Terminar e ganhar o selo
4) Ajuda - rever esta explicacao
9) Reiniciar - limpar a arvore e as perguntas
0) Voltar - menu principal
```

Escolha 1 e digite **10**. Repita com **20** e **30**. A Arvore AVL fica
torta para a direita e faz uma **rotacao simples a esquerda**. A raiz vira
20, com 10 de um lado e 30 do outro. A explicacao aparece quando o giro
real acontece. Repetir um numero nao cria outra figurinha.

O desenho e de lado: a raiz e o numero mais a esquerda, maiores ficam
acima e menores abaixo. Altura conta niveis. Equilibrio e altura esquerda
menos altura direita. Depois das duas perguntas certas, 3 termina e ganha
o selo; as insercoes sao uma experiencia, nao uma regra extra.

### Fase 5: confira sua investigacao

Escolha **1** para usar a ultima trilha concluida da fase 3. **2** permite
escrever outra, incluindo inicio e chegada, como `A C E C D F`.
**3** escolhe se o relatorio coloca primeiro o menor tempo ou menos fichas
examinadas. **6** mostra Ajuda, **9** limpa a trilha em analise e **0** volta.

A conferencia usa as mesmas portas e energia. Depois compara as buscas
e salva `resultados/relatorio_2042.txt` (o numero e sua semente).
Voce precisa dos quatro selos anteriores para ganhar o quinto, mesmo no
modo avaliador. A pasta resultados/ deve existir e permitir escrita.

### Solver das cinco fases: o ajudante do menu 2

Solver e o computador resolvendo e explicando o que fez. Escolha 1 a 5
para ver uma fase ou **6** para ver todas. Ele segue as mesmas regras
do jogador. **Nao entrega selos nem muda sua trilha manual.**
ENTER continua entre demonstracoes; fim da entrada encerra.

- **Fase 1:** Bubble Sort, Merge Sort e Quick Sort arrumam copias do mesmo
  lote, com ordem completa. Mostra antes, depois e conferencia.
- **Fase 2:** a **Busca em Largura (BFS)** experimenta jogadas permitidas.
  Olha todas as opcoes de um movimento, depois de dois, e assim por diante.
  Por isso acha a menor sequencia. A fila organiza a vez; uma **Arvore AVL**
  lembra configuracoes vistas. O computador repete as jogadas e explica
  cada uma. Nao ha receita fixa: pode haver mais de uma solucao minima.
- **Fase 3:** a **Busca em Largura (BFS)** olha por distancia e encontra
  a menor trilha quando cada passo custa 1. A **Busca em Profundidade (DFS)**
  segue um ramo ate o fim, volta e tenta outro. Pode usar pilha ou chamadas
  da propria funcao, a versao recursiva. Nem sempre acha a menor trilha.
- **Fase 4:** compara as fichas, ensina o codigo e desenha a **Arvore AVL**
  com as fichas reais da busca. Mostra giros, procura uma ficha existente
  e outra que nao existe.
- **Fase 5:** resolve as tres primeiras em resumo e confere os resultados.
  Compara quatro mapas: pequeno, grande e dois gerados pela semente.
  Merge Sort coloca os resultados em ordem. O cofre aberto e ilustrativo:
  nao substitui os selos que voce ganha jogando.

Na demonstracao individual do mapa, escolha cenario e estrategia.
Para a previa, **0** pula ou **15** mostra os primeiros eventos; outros
limites entre 1 e 100 continuam aceitos, mas a previa para em quinze.
Para a arvore de exploracao, **-1** pula e **0 a 99** limitam os niveis.
A previa rele a busca real ja terminada, nao simula novas regras.
No mapa grande, a Busca em Largura (BFS) acha cinco movimentos; as duas
Buscas em Profundidade (DFS) acham sete nesta entrada.

**Leia os numeros assim:** fichas examinadas sao situacoes conferidas;
criadas inclui repetidas; ignoradas sao as que a Arvore AVL ja conhecia.
Maior grupo esperando mede fila, pilha ou chamadas simultaneas.
Rotacoes sao giros de equilibrio. Tempo aparece em milissegundos.

No menu principal, **4) Resultados** permite comparar ou salvar.
Escolha quantas vezes repetir (1 a 20) para medir a media. A fase 5 usa
tres repeticoes. O registro de inteligencia artificial fica no menu 5:
e um modelo que o aluno precisa revisar e preencher com honestidade.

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
| Seção 9.3: ordenação na auditoria, três sorts disponíveis | `relatorio_comparativo` chama Merge próprio; `solver_f1` executa Bubble Sort, Merge Sort e Quick Sort |
| Checklist 19: solver explora estados reais | BFS da triagem com fila/AVL; BFS/DFS do mapa, nenhuma solução embutida |
| Checklist 19: registros/vetor e semente reproduzível | `registro.c:lote_gerar/lote_embaralhar`, `aleatorio.c` |
| Checklist 19: AVL, estados completos e árvore | `triagem_chave`, `estado.c:chave_estado`, `solver_f4` desenha AVL |
| Checklist 19: testes, limites e integração | `teste_triagem.c:testar_solver`, `teste_jogo.c`, `teste_integracao.c` |
| Checklist 19: narrativa fictícia, manual e documentação de IAG | cinco fases manuais, README e `dados/iag_log.csv` (modelo para revisão humana) |

### Capturas reais

Veja [docs/capturas_interface.txt](docs/capturas_interface.txt).
Os trechos foram extraidos da demo real: abertura e Bubble Sort da fase 1,
menu de destinos da fase 3, fichas lado a lado e arvore depois de 10, 20 e 30,
com a frase do giro. Tambem ha fase 2 e demonstracoes do Solver.

A demo termina com cinco selos e executa o Solver 6. Foram **3145
linhas de tela/espacamento**, ASCII, largura maxima **72 colunas**.
O teste abre o roteiro real da demo e falha se houver rotulos internos
crus, caracteres fora de ASCII ou linhas com mais de 78 colunas.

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

Comando solicitado e iniciado nesta rodada:

```sh
make clean && make test && make sanitize && make demo
```

**Testes normais**, resultados finais reais depois dos ajustes de texto:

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
Resultado jogo: 112 OK, 0 FALHA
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
Resultado jogo: 112 OK, 0 FALHA
Resultado integracao: 34 OK, 0 FALHA
```

**Zero warnings GCC e zero diagnósticos ASan/UBSan.** Sanitizadores usam
-fsanitize=address,undefined -fno-omit-frame-pointer, link -no-pie no Linux.
A primeira cadeia parou em expectativas antigas do texto de rotacao.
Foram corrigidas as expectativas e capturas dos testes (incluindo quebras
de linha e a legenda nao numerica). Os testes pendentes/falhos foram
retomados, depois make sanitize e make demo concluiram. Testes ja aprovados
com os mesmos arquivos nao foram repetidos sem necessidade.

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

## 7. Metricas reais

Trecho do relatorio salvo pela demo desta rodada. Semente 2042, tres
repeticoes. Os numeros abaixo vieram do programa, nao sao exemplos inventados.
Tempo varia com a maquina; comparacoes e movimentos se repetem com a entrada.

```text
+======================================================================+
| ORDENACAO                                                            |
| Semente do embaralhamento: 2042; repeticoes: 3.                      |
| Tempo medio em milissegundos; -1 significa tempo indisponivel.       |
+======================================================================+
| Fichas | Metodo | Comparacoes | Trocas/movimentos | Tempo medio      |
+======================================================================+
|    100 | Bubble Sort |        4950 |             7419 | 0.077333     |
|    100 | Merge Sort  |         551 |             1344 | 0.014333     |
|    100 | Quick Sort  |         777 |             1498 | 0.014000     |
|   1000 | Bubble Sort |      499500 |           763014 | 9.170000     |
|   1000 | Merge Sort  |        8703 |            19952 | 0.231000     |
|   1000 | Quick Sort  |       11189 |            19384 | 0.194000     |
|   5000 | Bubble Sort |    12497500 |         18828810 | 195.357000   |
|   5000 | Merge Sort  |       55238 |           123616 | 1.395000     |
|   5000 | Quick Sort  |       80563 |           143477 | 1.280333     |
```

Bubble Sort faz muito mais comparacoes com 5000 fichas. Merge Sort e
Quick Sort trabalham menos nesta entrada. Isso nao elimina o pior caso
quadratico do Quick Sort. No mapa grande, Busca em Largura (BFS) encontra
cinco movimentos; Busca em Profundidade (DFS) encontra sete. Velocidade e
comprimento sao medidas diferentes: olhe as duas antes de concluir.

## 8. Checklist da seção 19 do enunciado

| Item | Onde verificar |
|---|---|
| Narrativa fictícia/apartidária | seção 1, instruções, dados/ |
| Cinco fases integradas | jogo.c/fase1..fase5, demo |
| Manual com feedback | jogo.c, triagem_pode, movimento_valido |
| Solver explora estados reais | busca_executar, menu 2 |
| Registros em struct/vetor | Registro/Lote, registro.h/.c |
| Seed reproduzível | aleatorio.c, lote_embaralhar, testes |
| Bubble Sort/Merge Sort/Quick Sort implementados/testados | ordenacao.c, teste_ordenacao |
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
devcontainer e resultados/ vazia. Nesta rodada didatica, o pacote foi regenerado apos os checks,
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
