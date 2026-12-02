# Web jogavel: estrelas, desafios e animacoes reais

## Nova rodada

O modulo `src/pontuacao.c/.h` decide pontos, estrelas e medalhas, observa a
ordenacao original e preve giros com uma copia estrutural e `avl_inserir` real.
Os contadores e resultados coincidem nos quatro criterios e tres algoritmos;
o tempo de lotes pequenos inclui fotografar o vetor. O console nao mudou.
JavaScript apenas desenha/interpola estados recebidos, gera notas WebAudio e
guarda ranking/silencio. A posicao de insercao no top 10 e calculada no C.

Novas capturas reais:

- `traco_ordenacao.png`: 10 fichas, fotografia 2 do Bubble Sort e comparados
  destacados; a animacao interpola as posicoes fornecidas pelo C.
- `quiz_avl.png`: cinco respostas, arvore apos insercao e medalha Mestre da AVL.
- `ranking.png`: mural local com limite de dez registros e nomes escapados.
- `fase1.png` a `fase5.png`, `cofre_aberto.png` e `mobile.png`: notas, criterios,
  controles de animacao/som, medalhas, salas clicaveis, personagem e cofre.

O roteiro verifica animacoes ativas nas fichas, evidencias, personagem e AVL;
tambem verifica pular, velocidade zero e `prefers-reduced-motion`. As respostas
do quiz ficam ocultas ate a escolha; replay e Solver nao acumulam pontos.
O teste checa armazenamento do mute, top 10, limpeza e nomes com `<`/`>`.

Verificacao local em Chromium, Firefox e WebKit, via `file://`, sem rede:

```text
Resultado pontuacao: 91 OK, 0 FALHA
Resultado web_api: 389 OK, 0 FALHA
Resultado robustez: 47566206 verificacoes OK, 0 FALHA; seed=0xc0ffee.
WEB: file://; cinco fases jogadas por cliques; cinco selos; cofre aberto.
SOLVER: cinco fases em sequencia; BFS real com replay; nenhum selo manual concedido.
NAVEGADOR: 0 erros de console/JavaScript; 0 requisicoes HTTP; desktop e mobile sem overflow.
DIVERSAO: C calcula estrelas/corrida/quiz/medalhas; traco, mapa clicavel, som/mute, ranking top 10 e reduced-motion verificados.
```

`make test`, `make sanitize`, `make robustez`, `make demo` e `make web`
concluidos sem warnings GCC ou diagnosticos de sanitizadores. Apos um ajuste
de limpeza no shutdown da API, seus testes normais/sanitizados foram refeitos
isoladamente (389 verificacoes). Os demais testes nao tiveram entradas alteradas.
Capturas versionadas sao do Chromium; as outras duas execucoes ficam em
`/home/ubuntu/urna/diversao_{firefox,webkit}_capturas/` no ambiente de verificacao.
Nao foi feita escuta humana do audio nem teste em Windows fisico/Safari.

## Historico: lotes grandes na Fase 1

## Identidade vinho/vermelha e IPT

As capturas foram atualizadas com barra lateral vinho, ações vermelhas,
fundos creme/rosados, sucesso verde-escuro e dicas douradas. A identificação
IPT é tipográfica, com disciplina na lateral, menção na primeira tela e
crédito acadêmico completo no rodapé; nenhum logotipo oficial foi copiado.
O ponto opcional de imagem autorizada está documentado no README principal.

Playwright percorreu cinco fases, cofre e Solver via `file://`, sem erros
de JavaScript/console ou requisições HTTP. O teste verifica contraste AA do
texto nos estados capturados, inclusive mapa, árvore e cadeados SVG; controles
desabilitados são isentos conforme WCAG. Separador do topo e setas da lista
foram escurecidos após a auditoria apontar contraste insuficiente.
Capturas: `fase1.png` até `fase5.png`, `cofre_aberto.png`, `mobile.png`,
os três estados de Solver e os dois lotes grandes abaixo.

- `fase1_1000.png`: 1.000 fichas, três algoritmos auditados.
- `fase1_1000000.png`: 1.000.000 fichas, Bubble bloqueado e Merge/Quick
  auditados; 24 cartas antes/depois, controles sincronizados e aviso de custo.

Medição real no Chromium headless/Linux, via `file://`, semente 42,
critério 4; não é promessa de desempenho em outros computadores:

| Quantidade | Bubble Sort (C) | Merge Sort (C) | Quick Sort (C) |
|---|---:|---:|---:|
| 1.000 | 13 ms | 0,4 ms | 0,4 ms |
| 1.000.000 | bloqueado (~500 bilhões de comparações) | 519,9 ms | 448,5 ms |

Com um milhão: gerar + embaralhar + UI = **281,3 ms**; comparar Merge +
Quick + cópias + auditorias + UI = **1.613,6 ms**; total **1.894,9 ms**.
Os tempos de UI incluem espera para pintar o aviso. Os tempos individuais
acima são os cronômetros C, excluindo cópias, auditoria e desenho.

Critérios 1/2/3, um milhão: Quick Sort e Bubble Sort bloqueados no C/UI;
comparação executa só Merge Sort (394,4 / 427,4 / 477,2 ms). A auditoria
recusa ordem incompleta, como antes. A limitação evita o custo quadrático
de Lomuto com muitos empates; a recursão já é limitada ao menor lado.

`make test` e `make sanitize`: `Resultado web_api: 273 OK, 0 FALHA`, sem
warnings nem diagnósticos. `make web` passou com `-Werror`. Playwright
validou limites 10/1.000.000 e recusas, os seis botões, slider/número, aviso
pintado antes do C, recorte e as cinco fases/Solver: zero erros de console
ou JavaScript, zero requisições HTTP e nenhum overflow desktop/mobile.

Para repetir preservando as dez capturas históricas abaixo:
`python3 tests/web_smoke.py --preservar-capturas` (depois de `make web`).
As duas capturas de lotes grandes são sempre atualizadas.

# Capturas da versão HTML

Capturas reais de `dist/urna_logica.html`, aberto por `file://` no Chromium
headless/Linux, pelo roteiro `python3 tests/web_smoke.py`. A investigação
manual e as demonstrações foram operadas por cliques, sem escrever estados
ou chamar a API diretamente no roteiro de jogo.

| Arquivo | Estado conferido |
| --- | --- |
| `fase1.png` | Os três sorts, cartas antes/depois, barras, auditoria e selo 1 |
| `fase2.png` | Após FILA→PILHA e FILA→LISTA, com uma recusa e dica atual |
| `fase3.png` | Em E com SEQUÊNCIA, energia 6, D aberta, F fechada, G livre |
| `fase4.png` | Fichas e contas, árvore 10/20/30 e rotação à esquerda |
| `fase5.png` | Auditoria disponível com os quatro primeiros selos |
| `cofre_aberto.png` | Auditoria aprovada, cinco cadeados abertos e tabela de buscas |
| `solver2_replay.png` | BFS real: sequência mínima calculada, após dois passos |
| `solver4_avl.png` | Estados reais da BFS inseridos na AVL; árvore tem rolagem horizontal |
| `solver5_relatorio.png` | Relatório consistente e cofre explicitamente ilustrativo |
| `mobile.png` | Layout a 390 px, sem transbordamento horizontal |

Desktop: 1440×1060; mobile: 390×844; arquivos com página completa. O roteiro
também verifica respostas erradas, porta trancada, busca AVL existente/ausente,
recomeço e Solver isolado com **zero selos manuais** após a demonstração.

Saída da verificação:

```text
WEB: file://; cinco fases jogadas por cliques; cinco selos; cofre aberto.
SOLVER: cinco fases em sequencia; BFS real com replay; nenhum selo manual concedido.
NAVEGADOR: 0 erros de console/JavaScript; 0 requisicoes HTTP; desktop e mobile sem overflow.
```

O build web usa Emscripten 7.0.1 com `-Wall -Wextra -pedantic -Werror`,
WebAssembly embutido, pilha C de 1 MiB e verificação de estouro. O teste
nativo da API e sua execução ASan/UBSan produziram:

```text
Resultado web_api: 219 OK, 0 FALHA
```

Na rodada original abaixo, nao foram testados Safari, Firefox, Windows ou
Dev-C++. A nova rodada acima inclui os tres motores Playwright no Linux.
