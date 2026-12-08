# Relatório de Uso de IA Generativa — Urna Lógica

**O Enigma da Eleição de Verídia**

EP de Estruturas de Dados e Análise de Algoritmos · Linguagem C

**Aluno: Eriton Gonçalves**

IPT · Instituto de Pesquisas Tecnológicas

> **Declaração central de transparência:** o Devin, agente de engenharia de software da Cognition AI, produziu praticamente todo o código C, os testes, a versão web/WebAssembly, a documentação, o PowerPoint, o kit de tabuleiro e o vídeo. O aluno definiu requisitos e decisões de produto. Declara ter atuado como QA, jogando e validando funcionalmente as entregas, e estudado o código com ajuda da IA. Os testes automatizados foram executados pela IA.

**Natureza do documento:** relatório documental, redigido e diagramado pela própria IA a pedido do aluno. Não é certificação independente de autoria, aprendizagem, segurança ou nota acadêmica.

**Consolidação inicial:** 7 de dezembro de 2026 · atualização inclui a declaração posterior do aluno e os novos materiais; datas do histórico Git em UTC.

**Escopo:** desenvolvimento em C e seus desdobramentos digitais e físicos. Verídia e seus dados são fictícios e apartidários.

**Declaração fornecida pelo aluno, apresentada sem assinatura.** Não constitui certificação independente de aprendizagem.

<!-- pagina -->

# 1. Resumo e método

O projeto passou de orientação sobre miniprojetos para uma implementação completa assistida por IA. Os pedidos do aluno (redação revisada) foram, inicialmente, “Não quero código; eu quero programar” e, depois, “Vou ser o avaliador e solicitarei melhorias”. A mudança de escopo impede descrever a IA como mera correção pontual de um programa escrito pelo aluno. [H; S1; S2]

O Devin produziu código e materiais. Eriton definiu prioridades e pediu mudanças incrementais. Declara QA, validação funcional e estudo com explicações da IA, guia e documento dos algoritmos. Informa que está validando manualmente os códigos em C, lendo os módulos e conferindo o funcionamento. A atividade está em andamento; não se especificam módulos concluídos, datas ou bugs encontrados. [H; C; D]

## Como as evidências foram tratadas

- **Fato documental:** pedido, arquivo ou alteração identificável. Um commit não comprova quem digitou cada linha.
- **Registro de execução pelo agente:** resultados transcritos em relatórios e mensagens de ferramentas. Não significam que o aluno executou os comandos pessoalmente.
- **Inferência:** conclusão interpretativa, identificada como tal. Exemplo: a dependência da IA pode dificultar a defesa oral; isso é um risco, não diagnóstico sobre a capacidade do aluno.
- **Declaração do aluno:** QA, estudo e validação manual do C em andamento são informados por ele, não certificados pela IA. [D]
- **Não confirmado:** conclusão da validação manual ou execução pessoal da bateria automatizada.
- **Nota metodológica:** as citações dos pedidos foram revisadas somente na forma (ortografia, pontuação e gramática), mantendo o sentido. São rotuladas como “pedido do aluno (redação revisada)” e não são transcrições literais.

## Recorte e fontes

Foram consultados os dois resumos, em ordem, o histórico arquivado completo, o Git, o CSV de uso de IA e os READMEs e relatório de testes indicados. As mensagens posteriores sobre tabuleiro, vídeo e este relatório complementam o arquivo histórico, que termina na etapa da rubrica. As referências abreviadas usadas em todo o texto estão detalhadas na página 14. [S1; S2; H; G; I; R; T; B; C]

**Limite desta consolidação:** os resultados de testes são evidências históricas, com data e escopo próprios. Não foram reexecutados para produzir este PDF, nem convertidos em garantias sobre toda versão futura do programa.

<!-- pagina -->

# 2. Ferramentas e funções

| Ferramenta ou recurso | Uso efetivamente documentado |
| --- | --- |
| **Devin · Cognition AI** | Agente principal: planejamento, escrita e revisão de código, testes, comandos, investigação de falhas, documentação e geração de artefatos. O trabalho foi substancial, não limitado a autocompletar trechos. [H; R; C] |
| **Geração de imagens por IA** | Ilustrações de Verídia, criaturas, lendárias e verso das cartas. O kit declara a origem artificial das artes. Nome e versão exatos do modelo não foram confirmados nas fontes consultadas. [B; C] |
| **edge-tts** | Cliente de síntese de voz usado na narração do vídeo: `pt-BR-FranciscaNeural`, ritmo `+6%`. Trata-se de voz sintética, não locução humana gravada pelo aluno. Não foi usado espeak na entrega registrada. [B; V; C] |
| **FFmpeg e FFprobe** | Composição, codificação, extração de quadros e inspeção do MP4; medição de volume. São ferramentas de processamento e verificação, não agentes de IA generativa. [V] |
| **Python, ReportLab, Pillow e PyMuPDF** | Diagramação de PDFs, tratamento de imagens e revisão por renderização. No kit, não substituem o C no cálculo dos gabaritos. Este relatório também usa ReportLab e PyMuPDF. [B; V] |
| **GCC, Clang, Make, Emscripten e Git** | Compilação, automação, C para WebAssembly e versionamento. O compilador e o navegador não constituem uma segunda autoria humana. [R; T] |
| **ASan/UBSan, Valgrind, libFuzzer, cppcheck e cobertura** | Ferramentas de validação e diagnóstico. Seus resultados dependem da configuração e das entradas testadas; não provam correção integral. [T] |

## O que não pode ser deduzido

Não há base para informar a versão do modelo de linguagem interno do Devin, quantidade de tokens, custo total, horas efetivas de trabalho humano ou porcentagem exata de linhas geradas. “Praticamente todo” é uma atribuição qualitativa solicitada pelo aluno e coerente com o histórico, não uma medição linha a linha. [H; C]

**Separação necessária:** o agente usou ferramentas determinísticas para construir e conferir artefatos; nem toda ferramenta acionada pela IA é, por isso, uma ferramenta de IA.

<!-- pagina -->

# 3. Aluno × IA

| Dimensão | Papel do aluno | Papel da IA |
| --- | --- | --- |
| **Requisitos** | Trouxe o enunciado e pediu decomposição, referências e adaptação do tema. | Estruturou requisitos, arquitetura e exemplos didáticos. [H; S1] |
| **Código C e estudo** | Declara estudo e validação manual do C em andamento: lê os módulos e confere o funcionamento com explicações e guia. | Produziu praticamente todos os módulos e os materiais explicativos. [H; R; C; D] |
| **Decisões de produto** | Pediu remoção do login, simplificação da Fase 2 e Solver das cinco fases. | Implementou essas decisões e explicou consequências técnicas. [H] |
| **Web e escala** | Escolheu navegador, lotes até um milhão, vermelho/vinho e identificação do IPT. | Criou ponte C/Wasm, interface, publicação e limites de desempenho. [H; G; R] |
| **Validação** | Declara QA, validação funcional e validação manual do C em andamento; jogou versões e pediu melhorias para aprofundar o entendimento. | Escreveu e executou a bateria automatizada, ferramentas de memória, fuzzing, cobertura e verificações de navegador. [T; H; D] |
| **Materiais** | Pediu PowerPoint, tabuleiro, vídeo e menos criaturas nos materiais. | Gerou textos, diagramas, PDFs, artes, animações, TTS e legendas; realizou revisões visuais digitais. [S2; B; C] |
| **Avaliação acadêmica** | Pediu avaliação pela rubrica; deve demonstrar compreensão e cumprir as regras da disciplina. | Analisou a rubrica de forma indicativa. Não é a professora nem atribui nota oficial. [S2; H; C] |

## Responsabilidade e autoria não são sinônimos

Eriton dirigiu o produto e declara QA e estudo assistido. Isso não transfere a autoria do código para ele nem elimina sua responsabilidade pela entrega. O nome nos commits também não prova escrita manual. A compreensão deve ser demonstrada na apresentação; revisão independente continua recomendada. [G; D]

<!-- pagina -->

# 4. Linha do tempo

As datas abaixo são de commits ou do recorte documental indicado. Não foram tomadas das datas ilustrativas do CSV. Horários de commits representam versionamento, não necessariamente o momento exato de cada pedido. [G; I]

| Data / referência | Pedido ou decisão | Entrega registrada |
| --- | --- | --- |
| **Etapa inicial, sem data confirmada** | Estruturar o EP para o aluno programar; depois solicitar o projeto completo. | Requisitos, exemplos e mudança explícita para atuação do aluno como avaliador. [H; S1] |
| **25/11/2026** `0ff4755` | Integrar um jogo didático em C. | “Entrega Urna Logica com interface guiada, usuarios e testes”, às 18:01 UTC. [G] |
| **26/11/2026** `eeab48b` / `04ae418` | Explicar Solver e auditoria; retirar login. | Exemplos didáticos e “Remove login e apresenta triagem com arte e dicas calculadas”. [G; H] |
| **26/11/2026** `0dd61ea` / `2275522` | Solver deve resolver cinco fases; Fase 2 estava confusa. | BFS real da triagem, auditoria automática e movimentos simplificados entre estruturas. [G; H] |
| **27/11/2026** `d17bf08` | Linguagem acessível a uma pessoa de 12 anos. | Menus por extenso e analogias para iniciantes. [G; H] |
| **01/12/2026** `06ed7da` | Versão HTML preservando a lógica C. | Jogo offline com WebAssembly e API C das cinco fases. [G] |
| **02/12/2026** `3065172` / `e68a2af` / `357095d` | Publicar, ampliar até um milhão e adotar vermelho/IPT. | GitHub Pages, proteções de desempenho e identidade vinho com IPT textual. [G; H] |
| **02/12/2026** `0e5d3b2` / `45c9cb0` / `cdf407d` | Bateria robusta e versão mais divertida, mantendo C. | Correção do sorteio e do shell da CI; estrelas, corrida e desafios calculados no C. [G; T] |
| **Etapa posterior, sem data de commit** | Kit, cartas, vídeo, menos criaturas e ajustes de legendas/recortes. | PDFs, gabaritos C, artes e vídeo local; mensagens pediram não fazer commit nem push. [B; C; V] |

**Entregas posteriores:** PowerPoint, explicação dos algoritmos, guia completo do código, explicação para crianças e PDFs destacáveis. A publicação integra a etapa atual autorizada; o resultado do push e das execuções deve ser conferido no GitHub. [S2; C; D]

<!-- pagina -->

# 5. Prompts e consequências

**Nota metodológica:** todos os pedidos abaixo têm redação revisada apenas na forma: ortografia, pontuação e gramática. O sentido foi mantido. Não são transcrições literais. H identifica o histórico; C, a conversa posterior. Um pedido não comprova autoria manual dos arquivos.

| Pedido do aluno (redação revisada) | O que a IA gerou ou alterou | Arquivos / fonte |
| --- | --- | --- |
| “Não quero código; eu quero programar.” | Orientação e divisão em miniprojetos, antes da mudança de escopo. | Planejamento no histórico. [H; S1] |
| “Serei o avaliador e solicitarei melhorias.” | Implementação completa, comentada e integrada. | `src/`, `tests/`, `README.md`. [H] |
| “Retire o login.” | Acesso direto às fases. | `src/jogo.c`, `src/main.c`. [H; G] |
| “O exercício 2 está um pouco confuso. O Solver não deveria resolver as cinco fases?” | BFS real, replay e menus mais simples. | `src/triagem.c`, `src/jogo.c`. [H; G] |
| “Pode incluir até 1.000.000 de fichas.” | Ampliação com bloqueios para caminhos quadráticos. | `src/web_api.c`, `web/app.js`. [H; R] |
| “Melhore as cores da web, usando tons de vermelho, e inclua uma identificação do IPT.” | Vinho/creme e IPT textual. | `web/style.css`, `web/index.html`. [H] |
| “Faça tudo, mas lembre-se de usar sempre o código C para a ordenação e os demais algoritmos.” | Pontuação, corrida, traços e desafios em C. | `src/pontuacao.c`, `web/diversao.js`. [H; R] |
| “Gere uma apresentação do projeto, explicando o código e como cada item atende ao pedido da professora.” | PowerPoint de 16 slides. | `docs/apresentacao_urna_logica.pptx`. [H; S2] |
| “Em paralelo, execute uma bateria de testes bem robusta no projeto.” | Propriedades, fuzzing, memória, cobertura e portabilidade. | `tests/teste_robustez.c`, relatório. [H; T] |
| “Use menos criaturas nos materiais.” | Ícones, exceto nas cartas correspondentes. | `tabuleiro/edicao2.py`, PDFs e vídeo. [C; B] |

**Tabuleiro:** o pedido de cartas inspiradas no gênero TCG e a decisão de manter o Bubble original estão nas mensagens posteriores, não no arquivo H. A adaptação gerou `tabuleiro/cartas.c`, `gerar.py`, `edicao2.py` e os gabaritos; não uma segunda implementação de ordenação em Python. [C; B]

<!-- pagina -->

# 6. Produção por artefato

| Artefato | Produção atribuída à IA e limites |
| --- | --- |
| **Núcleo C e console** | Registros, CSV, Fisher-Yates, Bubble/Merge/Quick, fila, pilha, lista, triagem, grafos, estados, AVL, BFS/DFS, relatórios e integração. Arquivos em `src/`, incluindo `ordenacao.c`, `estado.c`, `avl.c`, `busca.c` e `jogo.c`. Algoritmos didáticos próprios, sem substituição por `qsort` ou estruturas prontas. [R; H] |
| **Testes e automação** | Testes de módulos e integração, oráculos, campanha robusta, fuzzers e configuração de CI. Ferramentas foram executadas pelo agente; testes gerados pela mesma IA podem repetir pressupostos incorretos do código. [T; G] |
| **Web / Wasm** | `src/web_api.c`, `src/pontuacao.c`, `web/`, `build_web.sh` e `dist/urna_logica.html`. Emscripten compila o C; JavaScript apresenta e anima respostas, sem substituir ordenação, buscas e rotações centrais. [R; S2] |
| **Documentação e apresentação** | `docs/guia_codigo_c.md/.pdf`, `explicacao_para_criancas.md/.pdf`, `explicacao_algoritmos.md`, relatório de testes, este relatório e PowerPoint de 16 slides; geradores e verificadores. Foram produzidos pela IA para apoiar leitura e defesa do código. [R; S2; D] |
| **Kit físico e destacáveis** | Tabuleiro de 40 posições, 77 cartas, manual, peças e energia. Novos PDFs: `tabuleiro/pdf/11_cartas_microperfurado_7088.pdf` e `12_etiquetas_pimaco_6180.pdf`. Gabaritos calculados em C; diagramação em Python, sem recalcular algoritmos. Sorte é editorial. [B; D] |
| **Artes** | Imagens de cidade, criaturas, lendárias e versos geradas por IA; versões comprimidas para impressão. Criaturas limitadas às cartas correspondentes; ícones nos demais materiais, conforme revisão pedida. Originais em `tabuleiro/arte/`. [B; C] |
| **Vídeo** | Script, roteiro, animação, narração sintética e legendas. `tabuleiro/video/gerar_video.py`, MP4 e SRT. Estados de ordenação vêm do C; a rotação AVL usa captura e validação C em `traco_avl.c`. [V; C] |

**As cinco fases:** Arquivo Embaralhado → Central de Triagem → mapa em grafo → Cofre dos Estados → Auditoria Final. São partes integradas de uma atividade acadêmica, não componentes de uma urna eleitoral real. [R]

**Atribuição sem exagero:** “praticamente todo” não apaga o enunciado da professora, os pedidos e exemplos trazidos pelo aluno, nem as bibliotecas e ferramentas utilizadas. Também não sustenta chamar o resultado de programação individual sem assistência.

<!-- pagina -->

# 7. Evidências de validação

**Validação humana declarada:** Eriton informa QA, validação funcional e estudo assistido. Declara que está validando manualmente os códigos em C, lendo os módulos e conferindo o funcionamento com explicações e guia. A atividade está em andamento, sem especificar módulos concluídos, datas ou bugs encontrados. A bateria automatizada foi produzida e executada pela IA. [D]

**Campanha automatizada de 02/12/2026, executada pela IA e registrada em T.** Os números abaixo são históricos; adições posteriores têm verificações próprias.

| Parte / procedimento | Resultado registrado e alcance |
| --- | --- |
| **`make test` / `make sanitize`** | 15 executáveis e 769 verificações em cada modalidade; 0 falhas e nenhum diagnóstico ASan/UBSan. Inclui ordenação (83), triagem (59), AVL (23), jogo (112) e API web (273). [T] |
| **`make robustez`** | 47.566.206 verificações, seed `0xc0ffee`, 0 falhas. Inclui 28.848 ordenações, 20.000 operações por modelo de estrutura, 10.000 inserções/buscas AVL, 500 grafos e 20 alvos de triagem. [T] |
| **Fuzzing** | Console: 400 processos; 0 crashes, timeouts finais ou erros ASan/UBSan. CSV/libFuzzer: 20.000 execuções. O timeout inicial foi ajustado de 8 para 30 segundos após falso positivo em prefixo válido da demo. [T] |
| **Valgrind / cobertura** | 17 execuções; 0 erros e 0 bytes em uso ao terminar. Cobertura de `src/`: 97,9% das linhas, 100% das funções e 78,8% dos ramos, na campanha medida. [T] |
| **Compiladores / CI** | GCC e Clang, otimizações distintas, Linux 32 bits e MinGW/Wine. CI registrada como aprovada em Ubuntu e Windows/MSYS2. Não equivale a Windows físico nem a Dev-C++. [T; H; S2] |
| **Navegadores** | Chromium, Firefox e WebKit: cinco fases, Solver, cofre, limites e reinício; 0 erros de console/JS e 0 pedidos HTTP nos testes offline. Não é teste de todos os dispositivos possíveis. [T] |
| **Tabuleiro** | GCC sem avisos; 69 desafios, 0 falhas; 45 ordenações idênticas ao C original. 15 lotes e 135 confrontos calculados pelo C. Também foram registrados duplex espelhado, fontes/margens e prévias. [B; C] |
| **Vídeo e revisão visual** | Registro final: 331,267 s; 17.740.684 bytes; H.264/AAC, 1920×1080/30 fps; 116 blocos de legenda. AVL: 6 estados reais, 0 falhas contra original e desafio A03. Medição prévia de áudio: média −19,2 dB, pico −2,7 dB. [V; C] |

**Revisão pela IA:** houve inspeção digital de telas, slides, PDFs e quadros de vídeo, com correções de enquadramento, excesso de texto e legendas. A análise pela rubrica é indicativa, não nota oficial. Não são verificações humanas independentes. [S2; C]

<!-- pagina -->

# 8. Erros e correções

## 8.1 Viés no embaralhamento

O teste de 48.000 permutações de quatro itens acusou **qui-quadrado 48.032,879**, muito acima do limite 70, com 23 graus de liberdade. O caminho documentado é `lote_embaralhar` → `aleatorio_limite`: reduzir diretamente a saída do LCG por módulo preservava correlações nos bits baixos. A rejeição existente não bastava para eliminar esse problema. [T, seção 2]

A correção em `src/aleatorio.c` adotou faixas contíguas de tamanho `floor(2^32/limite)` e rejeição da sobra superior, com `uint64_t` para representar 2^32 também em 32 bits. Na mesma campanha, o resultado caiu para **18,837**. Duas fixtures de `teste_jogo.c` foram reordenadas porque a sequência produzida pela mesma seed mudou, mantendo os objetivos de recusa dos testes. O HTML foi recompilado. O teste detectou um erro real da implementação produzida com IA; não provou aleatoriedade perfeita. [T; G: `0e5d3b2`]

## 8.2 Configuração de CI

O histórico registra falha antes da execução dos testes por configuração do shell na matriz. O commit **`45c9cb0`** move `shell: ${{ matrix.shell }}` dos passos para `defaults.run.shell`; a execução posterior foi registrada como aprovada em Linux e Windows/MSYS2. Trata-se de erro de integração, não de falha de ordenação. [G; S2; H]

## 8.3 Publicação no Pages

O resumo registra “Found 0 artifact(s)” e “No artifacts named "github-pages" were found for this workflow run.” O histórico também mostra a solicitação para ativar Pages/GitHub Actions, a resposta “feito” e a publicação posterior com comparação byte a byte com `dist/urna_logica.html`. O incidente foi superado, mas as fontes consultadas não isolam toda a causa interna da indisponibilidade do artefato. Não se atribui aqui uma correção técnica específica não demonstrada. [S2, seção de erros; H]

## 8.4 Materiais e comunicação

Foram corrigidos texto excedente em carta, recortes que cortavam a cabeça do Pivô, excesso de criaturas, trace AVL incompleto e legendas que misturavam frases. A versão posterior registrou 116 blocos, até duas linhas de aproximadamente 42 caracteres, com pontuação preservada, e retirou notas técnicas internas das telas. Isso demonstra necessidade de revisão além da compilação. [C; V]

**Lição:** o agente que gera o código pode errar também em testes, infraestrutura e apresentação. A correção precisa de evidência reproduzível, não apenas de uma resposta confiante.

<!-- pagina -->

# 9. Decisões e limites

## Marcas, imagens e contexto

- **IPT apenas em texto:** o agente não copiou o logotipo oficial da internet; adotou identificação tipográfica. O README descreve substituição somente mediante imagem autorizada. Não se presume endosso institucional. [H; R]
- **Cartas inspiradas no gênero TCG:** a orientação foi não usar nomes, marca nem layout copiado de Pokémon. O kit usa personagens fictícios próprios e declara artes por IA. Isso não constitui parecer jurídico nem comprova a licença dos dados de treinamento do modelo de imagem. [B; C]
- **Verídia é ficção:** não há dados eleitorais reais. O projeto não é sistema eleitoral de produção nem deve ser apresentado como auditoria de eleição verdadeira. [R; B]
- **Voz declarada:** a narração usa TTS; não deve ser apresentada como gravação feita pelo aluno. [V; C]

## Fidelidade ao código antes da conveniência

O pedido de lotes em que Bubble vencesse por comparações era incompatível com o C atual: para quatro fichas, Bubble sempre faz seis comparações, enquanto Merge faz quatro ou cinco. A IA expôs a contradição; o aluno escolheu **preservar o algoritmo sem parada antecipada**. [B; C]

Na tabela dos 15 lotes, as vitórias exclusivas são **Bubble 0, Merge 8 e Quick 5**; dois lotes têm primeiro lugar compartilhado entre Merge e Quick. Bubble pode vencer um adversário que erra e pode empatar com Quick em seis comparações; empate não concede vitória exclusiva. O equilíbrio foi feito por regras externas ao cálculo: mais cópias, teto de PV maior, avanço da Bolhinha ao perder e proteção da Baleia lendária. [B; C]

## Limites para um milhão de fichas

Na web, o pedido foi aceito com proteção: **Bubble bloqueado acima de 20.000**; Quick também bloqueado acima disso nos critérios parciais 1–3, sujeitos a muitos empates e pior caso quadrático. O C processa o lote permitido inteiro, embora a tela exiba apenas as primeiras 24 fichas. Não se prometeu Bubble viável para um milhão nem a mesma escala no console. [R; H; S2]

**Ética acadêmica:** assistência deve ser declarada, referências conferidas e regras da disciplina consultadas. Não foi confirmada autorização específica da professora para este grau de geração automática. A entrega não pode ocultar a produção majoritária pela IA.

<!-- pagina -->

# 10. Limitações e incertezas

## Diagnósticos ainda existentes

O relatório T registra **cppcheck: 6 warnings e 48 observações de estilo**; **Clang `--analyze`: 4 warnings**, envolvendo possíveis valores não inicializados em `busca.c`, `grafo.c` e `triagem.c`; **Clang `-Weverything`: 26 warnings**. Incluem padding, casts, comparação de float, wrappers de `snprintf` e possível `Metricas m` não inicializada em `relatorio.c:51`. Há ainda alertas de possível truncamento no GCC otimizado. [T]

Nenhum desses avisos foi confirmado dinamicamente como falha na campanha relatada. Isso não autoriza descartá-los como falsos positivos nem chamar o código de “livre de avisos”. Não houve injeção sistemática de falhas de `malloc`; cobertura, fuzzing e testes finitos não são prova formal de correção.

## Fatos não confirmados pelas fontes

- Conclusão da validação manual ou execução pessoal da bateria automatizada por Eriton. Ele declara QA, estudo assistido e validação manual do C em andamento; não especifica módulos já validados. O código foi escrito pela IA.
- Uso real de Dev-C++/TDM-GCC pelo aluno, teste em Windows físico e funcionamento em todo computador de destino.
- Escuta humana integral da narração; medição de volume não verifica pronúncia nem compreensão. Também não houve confirmação de impressão física, montagem e partida com crianças.
- Nome/versão do modelo de imagem e do modelo interno do Devin; custo, tokens e horas de trabalho; porcentagem exata de autoria por linha.
- Datas exatas das interações iniciais e da etapa posterior do tabuleiro; as linhas `MODELO` do CSV não servem como comprovação cronológica.
- Parecer final completo e nota oficial da rubrica: S2 registra a análise ainda em andamento. Qualquer estimativa atribuída à IA é somente indicativa, não homologação da professora.
- Autorização específica da disciplina para este volume de IA, licença dos dados de treinamento das imagens e causa técnica integral do incidente de artefato do Pages.

## Dependência e divergências documentais

Há risco de o aluno depender das explicações da IA sem conseguir reproduzi-las. Há também divergências temporais: trechos antigos do README dizem “sem push”, “Windows não executado” e mencionam viés do gerador; G, H e T registram publicação, CI Windows/MSYS2 e correção posteriores. Foram tratados como camadas históricas, não como evidências equivalentes da versão atual. **Dev-C++ continua não confirmado.** [R; T; G; H]

<!-- pagina -->

# 11. Apropriação pelo aluno

**Checklist de consolidação.** O aluno declara já ter estudado o código e validado o jogo como QA. Use a lista para registrar o alcance desse estudo e os itens que ainda faltam, sem presumir que toda atividade abaixo já foi feita. Resultados da IA não substituem explicação própria.

## Leitura de todos os módulos

- ☐ Ler `main`, `jogo`, `tela` e `relatorio`: fases, Solver, integração, interface, métricas e exportação.
- ☐ Ler `aleatorio`, `registro` e `ordenacao`: PRNG, Fisher-Yates, CSV, comparador, cópias, contadores e alocação.
- ☐ Ler `fila`, `pilha`, `lista` e `triagem`: FIFO/LIFO, invariantes, desfazer, estado e replay da BFS.
- ☐ Ler `grafo`, `estado`, `avl` e `busca`: adjacência, portas/pistas, chave, visitados, BFS e DFS.
- ☐ Ler `web_api` e `pontuacao`; seguir uma chamada de `web/app.js` até o C e conferir o papel apenas visual da animação.

## Reprodução e explicação

- ☐ Rodar **`make test`**, investigar falhas; executar `make sanitize`, `make demo` e `make robustez` no ambiente compatível. Comparar versão e resultados com T.
- ☐ Explicar **Lomuto**: pivô final, limite da partição, `<=`, trocas, recursão e pior caso; traçar entradas ordenadas e com empates.
- ☐ Explicar **AVL**: BST, alturas, equilíbrio e rotações EE/DD/ED/DE. Desenhar antes/depois e justificar as propriedades.
- ☐ Explicar a **chave de estado**: local, pistas e energia em `chave_estado`; distinguir da serialização das quatro sequências em `triagem_chave`.
- ☐ Explicar **BFS × DFS**: fila versus pilha/recursão, visitados, memória e mínimo de passos com custo unitário.
- ☐ Conferir estabilidade e métricas; justificar seis comparações do Bubble com quatro fichas e seu possível empate com Quick.

## Revisão independente e registro

- ☐ Revisar avisos estáticos, testar no ambiente de apresentação e jogar sem Solver; conferir áudio e impressão do kit.
- ☐ Preencher `dados/iag_log.csv` com ações reais, sem inventar datas. Conferir referências de Cormen e edição utilizada.
- ☐ Consultar a professora sobre IA; apresentar o relatório e demonstrar uma alteração de código, explicando e testando suas consequências.

<!-- pagina -->

# 12. Declaração do aluno

**Declaração fornecida pelo aluno nesta atualização, com redação organizada pela IA. O relato é atribuído ao aluno; não é certificação independente. Assinatura e data permanecem em branco.**

Eu, **Eriton Gonçalves**, declaro, para fins de transparência acadêmica, que o projeto **Urna Lógica: O Enigma da Eleição de Verídia** foi desenvolvido com uso substancial de inteligência artificial generativa.

O **Devin, da Cognition AI**, produziu praticamente todo o código C, os testes, a versão web/WebAssembly, a documentação, o PowerPoint, o kit de tabuleiro e o vídeo. As ilustrações do kit foram geradas por ferramenta de imagem por IA e a narração utilizou síntese de voz por `edge-tts`, com a voz `pt-BR-FranciscaNeural`.

Atuei como **QA (testador)** das entregas da IA: joguei as versões, validei funcionalidades e pedi correções e melhorias como avaliador. Usei esse papel como estratégia para aprofundar meu entendimento do projeto. Também defini requisitos a partir do enunciado e tomei decisões de produto.

**Estudei o código gerado com a ajuda da IA**, por meio de explicações, do guia do código e do documento dos algoritmos.

Estou validando manualmente os códigos em C, lendo os módulos e conferindo o funcionamento com a ajuda das explicações e do guia do código. A validação manual está em andamento; o código foi escrito pela IA.

Os testes automatizados foram escritos e executados pela IA. Seus resultados têm escopo limitado e não são apresentados como comandos executados por mim. Minha validação funcional é distinta dessa campanha. A avaliação pela rubrica feita pela IA é indicativa, não uma nota oficial.

Comprometo-me a informar o uso de IA, observar as normas da disciplina, registrar minhas verificações e assumir responsabilidade pela versão entregue. Se ainda não conseguir explicar ou validar uma parte, indicarei essa limitação, em vez de declarar domínio não demonstrado.

## Registro complementar, se necessário

Módulos estudados, verificações próprias e dúvidas que ainda preciso esclarecer:

____________________________________________________________________

**Local:** __________________________  **Data:** ______ / ______ / __________

**Assinatura:** ______________________________________________________

**Observação:** a assinatura, isoladamente, não substitui a defesa oral nem a demonstração de compreensão do código.

<!-- pagina -->

# 13. Referências e rastreabilidade

**Raiz:** `/home/ubuntu/urna/projeto_urna/`. Fontes históricas até 07/12/2026, complementadas por C e D. Caminhos relativos partem dessa raiz.

**[S1] Resumo anterior, primeiro em ordem:** `~/.devin-files/compaction-summaries/20261202T191627223Z.md`. Estrutura inicial, requisitos, evolução do console e versão HTML.

**[S2] Resumo seguinte:** `~/.devin-files/compaction-summaries/20261202T235952570Z.md`. Web, PowerPoint, campanha robusta, avisos, falhas de publicação e análise da rubrica. Foi lido depois de S1.

**[H] Histórico arquivado completo:** `/home/ubuntu/.devin-files/devin-remote-0.37.172-overflows-1000/6c7f979f2c8d4301ab71702e6bc50152/content.txt`. Pedidos e entregas até a rubrica. As redações revisadas das páginas 2 e 6 correspondem aos pedidos originais, mas não são transcrições literais.

**[G] Git local:** histórico completo; marcos na linha do tempo. Correções: `0e5d3b2` e `45c9cb0`. Último commit da consolidação inicial: `cdf407d`. Datas em UTC; autoria no Git não prova escrita manual.

**[I] Registro de uso:** `dados/iag_log.csv`. Seis linhas com `MODELO`; datas e campos como “ALUNO preencher revisoes” são exemplos e pendências, não comprovação de atividade humana.

**[R] README.md:** arquitetura, execução, Solver, IA e limites; confrontado com G, H e T.

**[T] Validação:** `docs/relatorio_testes.md`, datado de 02/12/2026. Resultados, comandos, oráculos, bug estatístico, portabilidade, análise estática e limitações. Os números foram transcritos, não repetidos nesta consolidação.

**[B] Kit:** `tabuleiro/README.md`. Regras, atribuição das artes, gabaritos C, validação, distribuição e limites de impressão. **[V] Vídeo:** `tabuleiro/video/README.md`, `ffprobe.json`, roteiro, script e SRT; complementados pelos registros de regeneração em C.

**[C] Conversa posterior:** TCG, Bubble original, menos criaturas, vídeo e revisões; fatos centrais fornecidos pelo aluno. Não integra H nem fornece data independente para cada etapa.

**[D] Declarações do aluno:** QA, validação funcional, estudo assistido e validação manual do C em andamento; pedidos de materiais e publicação. Sem inferir módulos concluídos, datas ou bugs específicos.

**Fonte e reprodução:** `docs/relatorio_uso_ia.md`; diagramação: `python3 docs/gerar_relatorio_uso_ia.py`. São necessários ReportLab, PyMuPDF e fontes DejaVu. Nenhum commit ou push integra a geração deste documento.
