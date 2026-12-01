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

Não foram testados Safari, Firefox, Windows ou Dev-C++ nesta rodada.
