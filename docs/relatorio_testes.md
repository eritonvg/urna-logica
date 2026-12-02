# Relatorio da bateria de testes robustos

Data: 2026-12-02. Projeto: Urna Logica. Ambiente: Ubuntu 22.04 x86_64,
Intel Xeon, 8 CPUs virtuais. Os tempos abaixo pertencem a esta VM, nao sao
promessas de desempenho em outro computador.

## Resumo

- `make test` e `make sanitize`: 15 executaveis, 769 verificacoes cada,
  nenhuma falha; nenhum diagnostico ASan/UBSan.
- `make robustez`: **47.566.206 verificacoes**, seed `0xc0ffee`, nenhuma
  falha. Mesmo resultado com GCC, clang, -O0, -O3, Linux 32 bits e MinGW/Wine.
- Console: 400 processos sob ASan/UBSan; CSV: 20.000 entradas com libFuzzer;
  nenhum crash, timeout final ou erro dos sanitizadores.
- Valgrind: 15 testes existentes, robustez e demo, **17 execucoes**, zero
  erros e zero bytes em uso ao terminar.
- Cobertura de `src/`: **97,9% das linhas, 100% das funcoes e 78,8% dos ramos**.
- Chromium, Firefox e WebKit: cinco fases, Solver, cofre, limites e reinicio
  passaram via `file://`, sem erros JavaScript/console ou pedidos HTTP.
- Um bug estatistico real foi corrigido no sorteio limitado do gerador C.
  As regras do jogo e os algoritmos de ordenacao/busca nao foram alterados.
- Analise estatica **nao esta livre de avisos**: detalhes e limitacoes abaixo.

Logs locais desta execucao: `/home/ubuntu/urna/robustez_logs/`.
Sao evidencias locais, nao arquivos necessarios ao build nem incluidos no Git.
Os arquivos `docs/apresentacao*` nao foram editados nem incluidos nesta entrega.

## 1. Propriedades e oraculos

Novo arquivo `tests/teste_robustez.c`, alvo `make robustez`. A CI executa esse
alvo em Ubuntu e Windows/MSYS2. O PRNG dos testes e um xorshift independente
do LCG do jogo; os sorteios dos grafos tem ordem explicita entre compiladores.

| Parte | Campanha e verificacoes |
|---|---|
| Ordenacao | 2.404 entradas x 3 algoritmos x 4 criterios = 28.848 ordenacoes; tamanhos 0, 1, 2, pequenos ate 48 e 10.000; empates, crescente, inversa e aleatoria. Oraculo lexicografico independente, multiconjunto por ID e todos os campos, chamadas reais do comparador iguais ao contador, movimentos nao negativos, Bubble com n(n-1)/2 comparacoes e movimentos multiplos de 3. |
| Fisher-Yates | 48.000 embaralhamentos de quatro itens, unicidade/permutacao a cada vez, 24 categorias e qui-quadrado com 23 graus de liberdade; frequencia esperada 2.000, limiar 70. |
| Pilha/fila/lista | 20.000 operacoes por modelo vetorial independente; insercao/remocao/busca, valores negativos, topo/frente, crescimento desde capacidade 1, circularidade, picos, esvaziamento e indices invalidos. Capacidade SIZE_MAX deve ser recusada sem alocar. |
| Arvore AVL | 10.000 insercoes e buscas, duplicatas preservando o primeiro dado; limites BST estritos, contagem de nos, alturas recalculadas e equilibrio absoluto <=1. A arvore e conferida apos inserir e novamente apos as buscas. |
| BFS/DFS | 500 grafos de 2 a 6 vertices, portas exigindo pistas, energia de 0 a 6, grafos conectados/desconectados. Enumeracao de todos os passeios ate acabar a energia, sem usar aplicar_movimento/validar_caminho, fornece a distancia minima. BFS deve obter esse minimo; ambas as DFS devem concordar sobre existencia e devolver caminho valido conferido independentemente. 164 casos com e 336 sem solucao. |
| Triagem | 20 alvos vazios/parciais/completos, enumeracao exaustiva de sequencias ate 7 movimentos, sem fila/AVL/poda da BFS. Usa as transicoes publicas da triagem, nao reimplementa suas regras. Confere distancia minima ate 7, caso conhecido de 7 passos, replay e fazer+desfazer restaurando a chave das quatro sequencias (fila, pilha, lista, lixeira). Nao promete provar minimalidade de solucoes maiores que 7. |

```sh
make test
make sanitize
make demo
make robustez CFLAGS='-Wall -Wextra -std=c99 -pedantic -O2'
make BIN=build_san \
  CFLAGS='-Wall -Wextra -std=c99 -pedantic -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer' \
  LDFLAGS='-fsanitize=address,undefined -no-pie' robustez
```

O alvo robustez usa `URNA_WEB` para permitir 10.000 IDs canonicos (o console
tem limite 9.999). Os testes existentes tambem exercitam a configuracao normal
do console, enquanto `test_web_api` exercita a configuracao de um milhao.

Saida final, tanto normal quanto sanitizada:

```text
ROBUSTEZ ordenacao: 28848 vetores, 4 criterios, 3 algoritmos, n=0..10000.
ROBUSTEZ estruturas: 20000 operacoes/modelo; crescimento, circularidade, vazio, capacidade impossivel.
ROBUSTEZ AVL: 10000 insercoes/buscas; BST, alturas, equilibrio e duplicatas apos cada insercao.
ROBUSTEZ buscas: 500 grafos, BFS minima vs enumeracao; DFS validas; 164 com/336 sem solucao.
ROBUSTEZ triagem: 20 alvos, forca bruta ate 7; replay e fazer+desfazer restauram estado.
ROBUSTEZ Fisher-Yates: 48000 permutacoes, qui-quadrado=18.837 (limite 70, gl=23).
Resultado robustez: 47566206 verificacoes OK, 0 FALHA; seed=0xc0ffee.
```

Resultados identicos de `make test` e `make sanitize`:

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
Resultado web_api: 273 OK, 0 FALHA
```

## 2. Bug encontrado: sorteio limitado correlacionado

Antes da correcao, o teste de Fisher-Yates falhou:

```text
ROBUSTEZ Fisher-Yates: 48000 permutacoes, qui-quadrado=48032.879 (limite 70, gl=23).
FALHA tests/teste_robustez.c:113: qui < 70 (rng=661568045)
```

Caminho verificado: `lote_embaralhar` chama `aleatorio_limite` para cada indice
do Fisher-Yates; a implementacao anterior usava `x % limite` diretamente na
saida do LCG. Seus bits baixos correlacionados prejudicavam as permutacoes,
mesmo havendo rejeicao para evitar apenas o vies aritmetico do modulo.
O rank das 24 permutacoes e calculado no teste sem usar o gerador C.

Em `src/aleatorio.c`, a reducao agora usa faixas contiguas de tamanho
`floor(2^32/limite)` e rejeita a sobra superior. `uint64_t` representa 2^32
tambem em Windows/32 bits. O LCG bruto e seus vetores conhecidos continuam
inalterados. Reexecutar a mesma campanha reduziu o qui-quadrado para **18,837**.
Esse teste e a regressao estatistica automatizada incluida na CI.

Efeito necessario: uma mesma seed pode gerar fichas/embaralhamentos/grafos
diferentes da versao anterior. Duas fixtures CSV de `teste_jogo.c` foram
reordenadas para continuarem cobrindo recusa por horario/ID com o novo
embaralhamento, sem remover expectativas nem modificar a validacao.
O HTML foi recompilado para incorporar a mesma correcao C.

## 3. Fuzz de console e CSV

```sh
mkdir -p build_san
gcc -Wall -Wextra -std=c99 -pedantic -g -O1 -Isrc \
  -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
  src/main.c $(find src -name '*.c' ! -name main.c ! -name web_api.c) \
  -o build_san/urna
python3 tests/fuzz_console.py --bin build_san/urna --casos 400 --timeout 30

mkdir -p build/fuzz/corpus
cp dados/registros.csv build/fuzz/corpus/valido.csv
clang -std=c99 -Wall -Wextra -pedantic -g -O1 \
  -fsanitize=fuzzer,address,undefined -Isrc \
  tests/fuzz_csv.c src/registro.c src/aleatorio.c -o build/fuzz/csv
build/fuzz/csv -runs=20000 -max_len=20000 -timeout=3 -seed=42 \
  -artifact_prefix=build/fuzz/ build/fuzz/corpus
```

O console recebe bytes arbitrarios, NUL, formatos `%s%n%p`, linhas de 200 KB,
vazio/EOF, prefixos truncados da demo, numeros negativos/gigantes e arquivos
CSV inexistentes, vazios, binarios, cabecalho errado e IDs duplicados. A saida
vai para arquivo temporario, sem acumular em memoria; falha preserva a entrada
em `build/console_falha.bin` ou `build/console_timeout.bin`. O CSV libFuzzer
confere limite, validade e IDs unicos mesmo apos importacao parcial.
O harness de CSV e Linux, usa `/dev/null`, e nao aceita execucoes paralelas
no mesmo diretorio porque compartilha `build/fuzz/entrada.csv`.

```text
FUZZ console: 400 processos, seed=0xc0ffee; EOF, binario, linhas de 200KB, numeros e CSV; 0 crashes/timeouts/ASan/UBSan.
Done 20000 runs in 1 second(s)
```

O timeout inicial de 8 segundos gerou um falso positivo em um prefixo valido
da demo que executa benchmarks. A mesma entrada terminou normalmente em cerca
de 8 segundos com mais tempo. O limite passou a 30 segundos; a campanha final
completa nao teve timeout. Nenhum tratamento especial foi colocado no jogo.
Fuzz finito nao prova ausencia de bugs para todas as entradas.

## 4. Valgrind e analise estatica

Ferramentas instaladas/usadas: GCC 11.4.0, clang 14.0.0, Valgrind 3.18.1,
cppcheck 2.7, lcov 1.14, MinGW GCC 10-win32 e Wine 6.0.3.
Exemplos reproduziveis, executados a partir da raiz:

```sh
for t in build/teste_* build/test_web_api; do
  valgrind --tool=memcheck --leak-check=full --show-leak-kinds=all \
    --errors-for-leak-kinds=all --error-exitcode=99 "$t"
done
valgrind --leak-check=full --show-leak-kinds=all \
  --errors-for-leak-kinds=all --error-exitcode=99 ./urna < dados/demo_completa.txt
cppcheck --enable=all --inconclusive --std=c99 -Isrc src
mkdir -p build/analyzer
for f in src/*.c; do
  gcc -std=c99 -Wall -Wextra -pedantic -fanalyzer -DURNA_WEB -Isrc \
    -c "$f" -o "build/analyzer/$(basename "$f" .c).o"
  clang --analyze -std=c99 -DURNA_WEB -Isrc \
    -Xanalyzer -analyzer-output=text "$f"
  clang -std=c99 -DURNA_WEB -Isrc -Weverything -fsyntax-only "$f"
done
```

Todas as 17 execucoes Valgrind terminaram com:

```text
in use at exit: 0 bytes in 0 blocks
All heap blocks were freed -- no leaks are possible
ERROR SUMMARY: 0 errors from 0 contexts (suppressed: 0 from 0)
```

Classificacao dos avisos (nao foram silenciados para chamar o resultado de limpo):

| Ferramenta | Resultado e relevancia |
|---|---|
| GCC -fanalyzer | Compilacao real com -c: nenhum diagnostico. |
| cppcheck | 6 warnings e 48 observacoes de estilo. Warnings em `tela.h:28/30`: suposta leitura do indice 68 em literais menores. Para strings C validas, a leitura do terminador interrompe o while antes desse indice; se chega a 68, a string tem ao menos 68 caracteres. Demo/fuzz sanitizados nao reproduziram estouro. Nao foi tratado como bug confirmado. |
| clang --analyze | 4 warnings: `busca.c:83` (profundidade do pai), `busca.c:334` (encadeamento de filhos), `grafo.c:153` (pares) e `triagem.c:257` (indice retirado da fila), todos sobre valores possivelmente nao inicializados. Sao locais exercitados, mas o caminho especifico de leitura indefinida nao foi reproduzido. Ha inicializacao/copia dos nos, preenchimento dos pares e teste do retorno de dequeue; os avisos permanecem como pontos de revisao, nao como falhas confirmadas nem prova formal de falsos positivos. |
| clang -Weverything | 26 warnings: padding, declaracoes apos comandos (permitidas em C99), cast para enum, formato nao literal em wrappers de snprintf e comparacao exata de float. O mais relevante e `relatorio.c:51`, `Metricas m` possivelmente nao inicializada; o fluxo retorna antes de ler m se copia/ordenacao falha. Nao houve reproducao dinamica. |
| GCC otimizado | -O3/-m32 emitiram avisos conservadores de truncamento em `registro.c:137` e na montagem de IDs em `test_web_api.c:130`. Os limites reais sao 9.999 no console e 1.000.000 na web; os testes verificaram esses IDs. Nenhum truncamento foi observado; esses avisos nao foram ocultados. |

Nao houve correcao especulativa de regras ou refatoracao para apenas calar
analisadores. Nao foi feita injecao sistematica de falhas de malloc.

## 5. Cobertura por arquivo

Build separado `build/coverage`, GCC `-O0 --coverage` (compilacao e link),
`make test robustez`, console/demo e mais 100 entradas de fuzz. gcov e usado
pelo lcov; percentuais agregam a configuracao console e a da API web.
Nao sao cobertura isolada do browser/Wasm nem 100% das condicoes possiveis.

```sh
make BIN=build/coverage CFLAGS='-Wall -Wextra -std=c99 -pedantic -O0 --coverage' \
  LDFLAGS=--coverage test robustez
gcc -Wall -Wextra -std=c99 -pedantic -O0 --coverage -Isrc \
  src/main.c $(find src -name '*.c' ! -name main.c ! -name web_api.c) \
  -o build/coverage/urna
build/coverage/urna < dados/demo_completa.txt
python3 tests/fuzz_console.py --bin build/coverage/urna --casos 100
lcov --rc lcov_branch_coverage=1 --capture --directory build/coverage \
  --output-file build/coverage/info.total
lcov --rc lcov_branch_coverage=1 --extract build/coverage/info.total '*/src/*' \
  --output-file build/coverage/info.src
lcov --rc lcov_branch_coverage=1 --list build/coverage/info.src
```

| Arquivo | Linhas | Funcoes | Ramos |
|---|---:|---:|---:|
| aleatorio.c | 100% | 100% | 83,3% |
| avl.c | 100% | 100% | 81,4% |
| busca.c | 98,1% | 100% | 75,4% |
| estado.c | 100% | 100% | 75,0% |
| fila.c | 100% | 100% | 81,5% |
| grafo.c | 96,3% | 100% | 77,1% |
| jogo.c | 96,8% | 100% | 78,7% |
| lista.c | 100% | 100% | 79,8% |
| main.c | 100% | 100% | sem ramos |
| ordenacao.c | 100% | 100% | 82,8% |
| pilha.c | 100% | 100% | 81,2% |
| registro.c | 97,7% | 100% | 74,8% |
| relatorio.c | 97,1% | 100% | 75,9% |
| tela.h | 100% | 100% | 92,9% |
| triagem.c | 97,7% | 100% | 81,0% |
| web_api.c | 97,6% | 100% | 78,8% |
| **Total (2.611 linhas / 242 funcoes / 2.956 ramos)** | **97,9%** | **100%** | **78,8%** |

## 6. Portabilidade

Flags de base: `-Wall -Wextra -std=c99 -pedantic`.
Todos os 15 testes existentes e robustez passaram em cada configuracao abaixo.
A demo tambem terminou com 5/5 selos no Linux e no Wine.

| Configuracao | Comando de compilacao/teste |
|---|---|
| clang, -O2 | `make BIN=build/clang CC=clang CFLAGS='-Wall -Wextra -std=c99 -pedantic -O2' test robustez` |
| GCC, -O0 | `make BIN=build/o0 CFLAGS='-Wall -Wextra -std=c99 -pedantic -O0' test robustez` |
| GCC, -O3 | `make BIN=build/o3 CFLAGS='-Wall -Wextra -std=c99 -pedantic -O3' test robustez` |
| GCC, Linux 32 bits | `make BIN=build/m32 CFLAGS='-Wall -Wextra -std=c99 -pedantic -O2 -m32' LDFLAGS=-m32 test robustez` |
| Windows x86_64 | `make BIN=build/windows CC=x86_64-w64-mingw32-gcc CFLAGS='-Wall -Wextra -std=c99 -pedantic -O2' testes build/windows/teste_robustez` e compilacao do console com as mesmas flags. Os executaveis PE foram rodados por Wine. |

Wine usa prefixo separado `/home/ubuntu/urna/robustez_wine`, `WINEARCH=win64`
e `WINEDEBUG=-all`. Exemplo: `wine build/windows/teste_registro.exe`.
Arquivos gerados por algumas regras MinGW nao recebem `.exe` automaticamente;
Wine tambem executa o PE sem essa extensao. Nao houve teste em Windows fisico,
Dev-C++ ou Wine 32 bits; o wrapper Wine avisa que wine32 nao esta instalado.

## 7. Estresse, crescimento e memoria

`tests/benchmark.c`, criterio 4, seed 42, mesmas fichas para cada algoritmo;
cada saida passa por ordenacao e integridade. Uma medicao por par (n, metodo).
Bubble nao e executado acima de 20.000.

```sh
gcc -Wall -Wextra -std=c99 -pedantic -O3 -DURNA_WEB -Isrc \
  tests/benchmark.c src/ordenacao.c src/registro.c src/aleatorio.c \
  -o build/benchmark
/usr/bin/time -v build/benchmark > desempenho.csv 2> memoria.txt
```

| n | Algoritmo | Comparacoes | Movimentos | Tempo (ms) |
|---:|---|---:|---:|---:|
| 100 | Bubble | 4.950 | 7.071 | 0,034 |
| 100 | Merge | 548 | 1.344 | 0,015 |
| 100 | Quick | 587 | 1.266 | 0,011 |
| 1.000 | Bubble | 499.500 | 738.750 | 2,671 |
| 1.000 | Merge | 8.705 | 19.952 | 0,173 |
| 1.000 | Quick | 10.817 | 19.009 | 0,135 |
| 10.000 | Bubble | 49.995.000 | 74.910.135 | 202,235 |
| 10.000 | Merge | 120.564 | 267.232 | 2,109 |
| 10.000 | Quick | 160.398 | 290.986 | 2,082 |
| 20.000 | Bubble | 199.990.000 | 299.834.211 | 909,298 |
| 20.000 | Merge | 260.933 | 574.464 | 4,183 |
| 20.000 | Quick | 324.095 | 525.022 | 3,571 |
| 100.000 | Merge | 1.536.332 | 3.337.856 | 32,669 |
| 100.000 | Quick | 1.946.015 | 3.035.980 | 20,309 |
| 1.000.000 | Merge | 18.674.597 | 39.902.848 | 330,829 |
| 1.000.000 | Quick | 23.802.237 | 39.446.950 | 257,019 |

Comparacoes/n^2 do Bubble: 0,495..0,500. Comparacoes/(n log2 n):
Merge 0,825..0,937; Quick 0,884..1,207. Os contadores sustentam os crescimentos
esperados nesta distribuicao. Isso nao elimina o pior caso quadratico do Quick
Lomuto em entradas ordenadas/com muitos empates; as protecoes web existentes
para criterios 1-3 continuam em vigor.

`time -v`: **95.468 KiB de RSS maximo** (aproximadamente 93,2 MiB),
2,28 s de tempo de parede, exit 0, sem swap. E o pico do processo nativo completo,
incluindo copias e auditorias, nao uma medicao da memoria do navegador.

## 8. Web em tres motores

```sh
make web
python3 tests/web_smoke.py --browser chromium --capturas /home/ubuntu/urna/robustez_logs/chromium
python3 tests/web_smoke.py --browser firefox --capturas /home/ubuntu/urna/robustez_logs/firefox
python3 tests/web_smoke.py --browser webkit --capturas /home/ubuntu/urna/robustez_logs/webkit
```

Em cada motor: lote de 10, 1.000 e 1.000.000, botoes rapidos e slider,
fora da faixa 9/1.000.001, recorte de 24 cartas, aviso antes de ordenar,
criterios 1-3, protecoes Bubble/Quick, 20 cliques rapidos consecutivos,
cinco fases por cliques, Solver das cinco fases, reinicio durante replay da
triagem, nenhum selo concedido pelo Solver, cofre e viewport mobile.
As 273 verificacoes nativas da API incluem limites no C, JSON e selos.

Saida final em Chromium, Firefox e WebKit:

```text
WEB: file://; cinco fases jogadas por cliques; cinco selos; cofre aberto.
SOLVER: cinco fases em sequencia; BFS real com replay; nenhum selo manual concedido.
NAVEGADOR: 0 erros de console/JavaScript; 0 requisicoes HTTP; desktop e mobile sem overflow.
VISUAL: identificacao IPT textual; contraste WCAG AA do texto nas capturas, incluindo SVGs.
```

Capturas por motor no diretorio indicado: `fase1.png`..`fase5.png`,
`fase1_1000.png`, `fase1_1000000.png`, `cofre_aberto.png`,
`solver2_replay.png`, `solver4_avl.png`, `solver5_relatorio.png` e `mobile.png`.
As capturas versionadas anteriores nao foram substituidas, pois nao houve
mudanca visual. A checagem de contraste automatizada nao equivale a auditoria
completa de acessibilidade nem a teste manual em dispositivos reais.

O instalador Playwright inicialmente avisou bibliotecas WebKit ausentes
(GTK4, Graphene, GStreamer GL/codecs e AVIF, entre outras). Foram instaladas
dependencias disponiveis; o smoke WebKit efetivamente terminou com exit 0.
Isso valida este roteiro, nao todos os recursos multimidia do WebKit.
`apt-get update` avisou `Cannot initiate the connection to
ppa.launchpadcontent.net:443 ... Network is unreachable` no PPA git-core;
os pacotes necessarios vieram dos repositorios Ubuntu e foram executados.

## 9. Publicacao e limites da conclusao

O workflow Pages copia `dist/urna_logica.html` sem transformar o conteudo.
Depois do push deve-se aguardar o workflow e comparar o arquivo publicado:

```sh
curl --fail --silent --show-error --location \
  https://eritonvg.github.io/urna-logica/ -o /home/ubuntu/urna/robustez_pages.html
cmp dist/urna_logica.html /home/ubuntu/urna/robustez_pages.html
sha256sum dist/urna_logica.html /home/ubuntu/urna/robustez_pages.html
```

O resultado dessa verificacao posterior ao commit acompanha o resumo final.
Nao se afirma ausencia matematica de defeitos: permanecem os avisos estaticos
descritos, caminhos de falta de memoria nao injetados, amostragem aleatoria
finita e as limitacoes de plataformas/multimidia acima. Nenhuma falha dinamica
permaneceu na campanha final.
