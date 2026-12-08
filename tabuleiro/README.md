# Urna Lógica — edição 2: Duelo de Algoritmos

Kit de impressão para **2 jogadores a partir de 12 anos**, em português do
Brasil. Verídia e as criaturas são fictícias, sem dados eleitorais reais.
Identificação do IPT apenas textual, sem logotipo. Nenhum módulo do console
ou da web é alterado. **Sem commit/push.** Vídeo explicativo em `video/`.

## PDFs em `pdf/`

| Arquivo | Conteúdo |
| --- | --- |
| `01_tabuleiro_A3.pdf` | Cidade ilustrada; 36 casas laterais + 4 cantos = 40 posições |
| `02_tabuleiro_2A4.pdf` | Mesmo tabuleiro reduzido; 2 folhas A4 com sobreposição |
| `03_cartas_frente_verso.pdf` | 77 cartas de 63×88 mm, 9 por A4; 18 páginas alternadas |
| `04_cartas_so_frentes.pdf` | 9 folhas de frentes; alternativa sem duplex |
| `05_gabarito_por_numero.pdf` | L01–L15 com os três algoritmos; C01–C26, T01–T12, A01–A12, S01–S12 |
| `06_tapetes_dos_algoritmos.pdf` | 5 tapetes A4; imprima duas cópias para duelos do mesmo tipo |
| `07_fichas_e_evidencias.pdf` | Números 1–9 repetidos em duas cores, E1–E6 e etiquetas A–D |
| `08_peoes_selos_e_dado.pdf` | 2 peões, 10 selos e rede de dado; pode usar dado comum |
| `09_manual_de_regras.pdf` | 18 páginas; duelo ilustrado nas páginas 8–9 |
| `10_marcadores_de_energia.pdf` | Duas trilhas 0–20 PV e marcadores recortáveis |

O monte Algoritmos tem 26 cartas: Bolhinha comum ×6, Gêmeos comuns ×5,
Pivô comum ×5, Baleia/Dragão/Raposa lendários ×1 cada; Torre ×2, Fileira ×2,
Arvorinha ×2 e Cervo lendário ×1 são suportes. São **19 criaturas que
ordenam e 7 suportes**. Completam o kit 15 Lotes, 12 Triagem, 12 AVL e
12 Sorte/Azar. Quatro espaços da última folha ficam vazios.

As cartas usam linguagem visual própria do gênero TCG: arte grande,
raridades ●/◆/★, moldura dourada e gradiente arco-íris nas lendárias.
O brilho é simulado: impressora comum não produz holografia física.
Não há nomes, marcas ou layout copiado de franquias. Arte fornecida pelo
usuário, gerada com IA, preservada em `arte/`. `arte_impressao/` contém
derivados JPEG de qualidade 88 e metadados 300 dpi. Criaturas com até
750 px têm resolução suficiente para a área de arte de 54×32 mm;
a cidade mantém os 1536×1024 originais (limite de detalhe do A3, não
300 dpi nativos quando ampliada). Não se inventou detalhe por upscaling.

A janela de arte usa **cover com ponto focal por imagem**, sem faixas brancas.
Os focos em `edicao2.FOCOS_ARTE` preservam as cabeças e os chifres; o Pivô
prioriza a parte superior/direita da imagem. Demais imagens usam centro.
A arte de criaturas aparece somente nas cartas de Algoritmo e nas lendárias.
Tabuleiro, cantos, guias centrais, suportes comuns, lotes e desafios usam
ícones vetoriais: barras/troca (Bubble), divisão (Merge), pivô ≤/> (Quick),
fila/pilha (Triagem) e três nós equilibrados (AVL). O manual usa os mesmos
ícones, exceto nas apresentações das próprias cartas (páginas 3 e 14).
O vídeo segue essa mesma separação visual; a cidade permanece no centro.

## Jogar

Reúna os cinco selos diferentes e passe pelo INÍCIO, avançando, para abrir
o Cofre. Números das casas 00–39, sentido horário. Nenhuma compra de ruas,
dinheiro ou aluguel. Os nomes das ruas são ambientação.

* **Bubble/Merge/Quick são Arenas:** ambos compram criatura; suportes
  podem ser reservados (máximo um), continuando a compra até sair criatura.
  Revele um Lote. Cada jogador usa suas quatro fichas e narra seu algoritmo.
  Não precisa usar o algoritmo da cor da rua.
* Um errou: o outro vence. Ambos corretos: menos comparações do C vence.
  Empate não dá selo nem dano. Ambos erraram: 1 PV de perda para cada um,
  sem vencedor. O vencedor recebe o selo do algoritmo que usou.
* Perdedor: diferença absoluta das comparações esperadas, mínimo 1 PV,
  salvo proteção. PV são contínuos entre duelos, nunca reiniciam por compra.
  Comece com 20. **PV impresso é teto:** antes do duelo, baixe a energia
  se estiver acima desse valor. Bolhinha/Baleia 20; Merge comum 16;
  Quick comum 14; Dragão/Raposa 18. Teto não cura nem altera comparações.
* Com zero: envio imediato à casa 10, recuperação de 10 PV e pausa de um
  turno. Pausas não acumulam. Participa dos duelos do rival mesmo em pausa.
* Bolhinha comum avança 1 casa ao perder, salvo se zerou PV. Baleia anula
  sua perda de PV; derrota e selo adversário permanecem. Dragão vencedor
  avança 2; Raposa vencedora troca o selo Quick por qualquer cor ausente.
* **Triagem/AVL:** desafios individuais originais, conferidos no verso;
  acerto dá selo, erro não causa dano. Cervo suporte troca o selo de uma
  missão individual correta por qualquer cor, uma vez.
* **Suportes:** Torre protege de uma perda de PV (não desfaz o teto nem
  o vencedor). Fileira permite um turno extra ao fim do seu, sem encadear
  ou cancelar pausa. Arvorinha cura 3 até 20 antes do Lote, depois aplique
  o teto. Máximo um suporte por jogador por turno, incluindo o extra.
* Sorte/Azar continua editorial; movimentos extras não ativam a chegada.
  Avançar pelo INÍCIO com cinco selos vence; envio direto à Auditoria não.

### Quatro cantos

* **00 INÍCIO:** passar/parar com os cinco selos vence, sem número exato.
* **10 AUDITORIA:** parada normal: role novamente; 1–3 perde o próximo
  turno, 4–6 avança duas casas sem ativar. Passar não ativa. Casas laterais
  de Auditoria usam a mesma regra.
* **20 PRAÇA DA URNA:** descanso, sem efeito.
* **30 VÁ PARA A AUDITORIA:** vá direto à 10 e pause um turno, sem passar
  pelo INÍCIO nem rolar o dado da Auditoria.

### Bubble honesto

O Bubble atual **não tem parada antecipada**: quatro fichas sempre custam
6 comparações. Merge faz 4 ou 5; Quick faz de 4 a 6. A tabela do C informa
vitórias exclusivas e primeiros lugares compartilhados; Bubble tem zero
vitórias por menor contagem. Ele pode vencer se o adversário errar, e pode
**empatar** com Quick em 6×6 (empate não se transforma em vitória).
Seus benefícios são seis cópias comuns, teto de PV maior, avanço na derrota
e proteção da Baleia, nunca uma mudança no cálculo.

No exemplo L01 (`7A 3B 9C 1D`), Ana/Merge faz 5 e Beto/Bubble faz 6:
Ana recebe selo Merge; Beto perde 1 PV e avança 1 casa com Bolhinha comum.
O gabarito e os PV do exemplo estão em `dados/cartas.json`, gerados pelo C.
Variante rápida: três cores escolhidas por ambos. Corrida com relógio só
ilustra ritmo; decisão oficial continua pelo C. Regras completas no manual.

## Imprimir e montar

Imprima **100% / tamanho real**, sem ajustar à página, com fontes embutidas
e margens de texto de pelo menos 5 mm. Duplex A4: **virar na borda longa**.
As colunas dos versos já estão espelhadas. Teste C01/C02/C03 antes do lote.
Versos das criaturas usam `verso.png`; missões/Lotes usam a mesma arte de
fundo com painel legível de gabarito. Sem duplex: arquivos 04 + 05.

A3 ou duas A4: sobreposição reduzida de 17,3 mm; alinhe as marcas, recorte
a margem direita da folha 1 e cole a 2 por baixo. Os montes centrais são
guias reduzidas, não cartas em tamanho real. Repetidas permitem lotes como
5/5/5/5, mas execute com só quatro fichas. Letras viajam junto dos números.

## Regerar: C calcula, Python diagrama

```sh
python3 -m pip install reportlab pymupdf pillow
python3 tabuleiro/gerar.py
python3 tabuleiro/testar.py
```

`gerar.py` compila com `gcc -Wall -Wextra -std=c99 -pedantic`. Injeta
apenas observadores numa cópia de `src/ordenacao.c` em `build/`, compila
essa cópia e o C original juntos, com registro, aleatório, AVL, fila e pilha.
`cartas.c` compara a identidade e ordem das quatro fichas, os contadores
de comparações e de movimentos: 45 ordenações idênticas ao original.
Triagem usa APIs reais, verifica conservação das evidências; AVL verifica
BST/equilíbrio e busca após inserir. São 69 desafios validados; 12 Sorte
são editoriais. Os 15 Lotes referenciam os 45 resultados, sem duplicar uma
implementação de algoritmo. O C também calcula os 135 confrontos possíveis
(3×3 por Lote), dano por erro e a tabela de vencedores, incluindo empates.

`edicao2.py` apenas diagrama o JSON e a arte: não ordena nem calcula
resultados de duelo. `testar.py` contém oráculos de regressão independentes
para verificar tabela, contagens, empates, estabilidade, inventário e exemplo;
seus cálculos não alimentam nenhum PDF. Não altera `src/` nem os algoritmos.
Bubble segue do fim para o começo; Merge escolhe esquerda no empate;
Quick é Lomuto, último pivô. Auto-trocas contam; copiar pivô é movimento,
não troca. Números do gabarito e estados intermediários vêm do C.

Registros em `dados/`: `cartas.json`, `baralho_impressao.json`,
`proveniencia.json` (comando, SHA-256 de ordenação e validação),
`arte_impressao.json` (originais/derivados), `duplex.json`,
`verificacao_pdfs.txt` e `auditoria_impressao.txt`.

O preflight exige cada PDF abaixo de 40 MB, verifica margens, fontes
DejaVu embutidas, IDs dos dois lados, espelhamento, alinhamento e igualdade
entre frentes duplex e só frentes. Prévia de cada primeira página em
`preview/`. Destaques: `01_tabuleiro_A3_alta.png` (3572×2526),
`criaturas.png`, `lendarias.png`, `versos_lotes.png`, `manual_duelo_ana.png`,
`manual_duelo_beto.png`, `manual_tabela.png`, `manual_avl.png`, `emenda_A4.png`.

Fontes e licença em `fontes/`. Se ausentes, são copiadas do diretório padrão
DejaVu do Debian/Ubuntu. Sem rede em tempo de geração após instalar dependências.

**Limitação:** revisão digital não substitui teste físico de duplex, corte,
dado, peões e uma partida de sala de aula. Os demais documentos em `docs/`
não fazem parte do kit e não são editados.

## Imprimir e destacar — arquivos adicionais

Os dez PDFs anteriores permanecem intactos. Novos arquivos:

- `pdf/11_cartas_microperfurado_7088.pdf`: **77 cartas**, em 8 pares
  frente/verso, mais uma primeira página de teste opcional (17 páginas).
  Papel **Pimaco 7088**, Carta **215,9 × 279,4 mm**, dez cartões por folha.
  Cada cartão mede **88,9 × 50,8 mm** na folha; a composição foi redesenhada
  em retrato **50,8 × 88,9 mm** e girada 90° para respeitar a perfuração
  original, que tem duas colunas e cinco linhas. Margens superior/inferior
  de **12,7 mm**, esquerda **19 mm**, direita residual **19,1 mm**;
  passos **88,9 × 50,8 mm**, sem intervalos. Não foi encontrado cartão
  Pimaco A4 equivalente nas fontes consultadas: o modelo confirmado é Carta.
  Sem substituição por Avery. Texto mínimo de **6 pt**, margem interna
  de **1,5 mm** (área segura, não sangria externa), arte e ícones da V2.
  O texto de ambientação foi omitido; efeitos, desafios e gabaritos foram
  preservados. `dados/cartas.json` fornece os resultados C; não há cálculo
  de ordenação neste gerador. As regras das criaturas vêm de `edicao2.py`.
- `pdf/12_etiquetas_pimaco_6180.pdf`: uma folha de teste e quatro folhas
  de adesivos (5 páginas). Papel **Carta 215,9 × 279,4 mm**, **30 etiquetas**
  de **66,7 × 25,4 mm**, três colunas e dez linhas. Margens superior/inferior
  **12,7 mm**, esquerda **4,8 mm**, direita residual **4,8 mm**; passo
  horizontal **69,8 mm** (intervalo **3,1 mm**), vertical **25,4 mm**
  (sem intervalo). Inventário para dois jogadores: **72 fichas** (1–9
  combinados com A–D, por jogador), **12 evidências** E1–E6, **10 selos**,
  **2 trilhas de energia** 0–20 e **2 cursores**, além de **5 identificadores
  de peão** (os três extras são reservas). Total **103 adesivos**, com
  17 posições vazias. Cada peça ocupa uma etiqueta inteira; cole em papelão
  e destaque pelo contorno retangular. Só há ícones, sem criaturas.

**Imprimir em tamanho real / 100%, sem ajustar à página.** Selecione papel
**Carta**, nunca A4. Primeiro imprima a página 1 em papel comum, compare
contra a luz com o papel real e só então use folhas adesivas/microperfuradas.
No PDF 11, exclua a página de teste e imprima **páginas 2–17**, duplex pela
**borda longa**, sem alterar a rotação entre frente e verso. São oito folhas
de cartão. As colunas dos versos estão espelhadas. A margem direita do
gabarito é 0,1 mm maior por arredondamento: os versos recebem deslocamento
de **+0,1 mm** para a reflexão exata da frente; o desvio máximo em relação
às posições nominais é 0,1 mm, abaixo de 0,3 mm. No PDF 12, exclua a página
1 e imprima páginas 2–5 **só frente** (quatro folhas adesivas).

Regeneração independente, sem executar `gerar.py` nem compilar C:

```sh
python3 tabuleiro/gerar_destacar.py
python3 tabuleiro/verificar_destacar.py
```

O segundo script mede as molduras vetoriais extraídas do PDF contra a tabela
oficial (não apenas coordenadas do gerador), confere tamanho da folha,
IDs do duplex, fontes mínimas e hashes dos materiais preservados. Renderiza
todas as páginas e amplia cartas em `preview/destacar/`. Inventário em
`dados/destacar_inventario.json`; referência de preservação em
`dados/destacar_preservados.json`. Essa conferência digital não mede erros
de alimentação, escala, tolerância da perfuração ou registro da impressora.
Não houve teste físico; o teste em papel comum é obrigatório antes da tiragem.

### Fontes das medidas

Parâmetros consultados diretamente nos documentos publicados pela Pimaco
(as tabelas usam centímetros; o projeto converte para milímetros):

1. [Pimaco — parâmetros de impressão](https://editor.pimaco.com.br/downloads/parametros).
2. [Cartões de visita — Microsoft Word](https://editor.pimaco.com.br/documents/parametros/cartoes_visita/params_cartao_visita_word.doc):
   linha **7088**, margens, passos, dimensões e grade 2 × 5.
3. [Inkjet + Laser — Word 2007](https://editor.pimaco.com.br/documents/parametros/inkjet_a4/params_inkjet_a4_especiais_word_2007.doc):
   seção **Carta**, linhas **6080/6180/6280/62580** e **7088/7188/7089**.
   Confirma também a folha Carta 21,59 × 27,94 cm. Cópias desses dois
   documentos estão em `dados/fontes_destacar/`.
4. [Papelex — Pimaco 7088 microserrilhado](https://www.papelex.com.br/personal-cards-pimaco-7088-100-cartoes-visita/p):
   cartão microperfurado de 50,8 × 88,9 mm, 100 cartões/10 folhas, 180 g/m².
5. [Papelaria Bauru — Pimaco 7088](https://papelariabauru.com.br/loja/cartao-de-visita-microsserrilhado-carta-10-folhas-pimaco):
   confirma Carta e dez cartões por folha. A compatibilidade mecânica e
   o suporte a duplex/180 g/m² precisam ser conferidos no manual da impressora.
