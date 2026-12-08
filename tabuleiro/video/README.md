# Vídeo explicativo — Urna Lógica

Arquivo final: `urna_logica_tabuleiro.mp4` (H.264/AAC, 1920×1080, 30 fps).
Narração neural **pt-BR-FranciscaNeural**, edge-tts, ritmo +6%; sem espeak.
`urna_logica_tabuleiro.srt` é o arquivo de legendas separado. A mesma
temporização de palavras alimenta `legendas.ass`, que é queimada no MP4.
As palavras são alinhadas ao roteiro para recuperar sua pontuação original.
Os blocos não atravessam frases, priorizam pausas de oração e têm no máximo
duas linhas de 42 caracteres. Rode `python3 tabuleiro/video/testar_video.py`
para testar segmentação, alinhamento, entradas vazias/inválidas e o roteiro.

## Reproduzir a geração

Na raiz do projeto, após regenerar o kit:

```sh
python3 -m pip install edge-tts pillow pymupdf reportlab
python3 tabuleiro/gerar.py
python3 tabuleiro/video/gerar_video.py
```

Requer FFmpeg/ffprobe com libx264, AAC e libass, GCC e fontes DejaVu do kit.
O primeiro passo de áudio requer rede para o serviço de voz. Não há fallback
silencioso: falha da rede interrompe a geração. Arquivos de áudio por cena
e alinhamento ficam em `audio/`, com chave de cache que inclui voz, ritmo e
texto. Áudio já gerado pode ser reutilizado offline. Não contém credenciais.

Etapas disponíveis: `--etapa audio`, `--etapa render`, `--etapa verificar`.
Depois de mudar só o visual, basta `--etapa render` e `--etapa verificar`.
Não execute duas gerações ao mesmo tempo no mesmo diretório.

## O que é calculado onde

* `../dados/cartas.json` fornece os estados, comparações e PV do duelo
  Ana/Merge × Beto/Bubble, a Triagem T01 e a AVL A03.
* `traco_avl.c` executa inserções do módulo AVL original e de uma cópia com
  observadores. Compara árvores, alturas e invariantes após cada inserção.
  A cópia só acrescenta callbacks e renomeia símbolos; não muda decisões.
* A instrumentação grava em `../dados/video_avl.json` seis fotografias
  reais dos giros, incluindo árvore completa antes e entre os giros ED.
  O resultado final precisa ser idêntico a A03. `proveniencia_c.json`
  registra os hashes das fontes/dados e o comando de compilação.
* Python **não ordena, não insere na AVL, não escolhe rotações nem decide
  vencedores**. Apenas desenha e interpola coordenadas entre estados C.
  Os contadores não interpolam números: exibem só os acumulados do C.
* O dado 3 é uma rolagem ilustrativa do roteiro, não uma métrica de algoritmo.
  A geometria do peão segue as posições impressas do tabuleiro.

As imagens de componentes são renderizadas dos PDFs atuais, inclusive o
recorte cover com foco por imagem das ilustrações. As criaturas aparecem somente na apresentação
das cartas e das lendárias; os demais trechos usam os ícones vetoriais do kit.
Arte original preservada; cidade e paleta vinho/creme mantidas. IPT somente
em texto. Verídia fictícia; sem dados eleitorais reais.

## Verificações e arquivos

`--etapa verificar` exige: duração de 4–6 minutos, resolução/fps/codecs
pedidos, menos de 100 MB e volume médio acima de −40 dB. Salva `ffprobe.json`,
`volumedetect.txt` e seis imagens extraídas do **MP4 final**, não do renderizador,
em `quadros/`. `roteiro.md` e `roteiro.json` contêm texto e cronologia; `render.log`
registra o codificador. O vídeo não precisa de rede para ser reproduzido.

Narração sintética neural; não é uma gravação humana. A medição de volume e
a revisão dos quadros não substituem avaliação auditiva humana completa.
Nenhum commit ou push foi feito.
