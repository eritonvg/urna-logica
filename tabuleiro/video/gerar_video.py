#!/usr/bin/env python3
"""Vídeo do kit: C fornece estados; Pillow interpola/desenha; FFmpeg publica.

python3 tabuleiro/video/gerar_video.py [--etapa audio|render|verificar|tudo]
Requer edge-tts, Pillow, PyMuPDF, ffmpeg, ffprobe e GCC. Sem fallback silencioso.
"""
import argparse
import asyncio
import hashlib
import json
import math
import re
import subprocess
import sys
import textwrap
import wave
from functools import lru_cache
from pathlib import Path

import edge_tts
import pymupdf
from PIL import Image, ImageDraw, ImageFont, ImageOps
from reportlab.pdfgen import canvas
from reportlab.lib.units import mm

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import gerar as publicador

ROOT = Path(__file__).resolve().parent
KIT = ROOT.parent
REPO = KIT.parent
W, H, FPS = 1920, 1080, 30
VOICE, RATE = 'pt-BR-FranciscaNeural', '+6%'
WINE, CREAM, GOLD, INK = '#5a0f1a', '#fff6f0', '#b88a28', '#3e1820'
COLORS = dict(Bubble='#9b5909', Merge='#245c83', Quick='#b11735', Triagem='#704381', AVL='#28624b')
DATA = json.loads((KIT/'dados/cartas.json').read_text())
IDX = {d['id']: d for d in DATA['cartas']}
EX = DATA['exemplo_duelo']


def roteiro():
    cenas = []

    def add(kind, title, fala, **campos):
        cenas.append(dict(kind=kind, title=title, fala=fala, **campos))

    add('abertura', 'URNA LÓGICA', 'Bem-vindo a Verídia! Dois detetives usam fichas, criaturas e raciocínio para aprender algoritmos. Vamos conhecer a mesa e jogar um duelo completo!')
    add('objetivo', 'Cinco descobertas abrem o Cofre', 'Reúna os cinco selos: Bubble, Merge, Quick, Triagem e AVL. Depois, passe pelo Início para abrir o Cofre. Não precisa tirar o número exato.')
    add('componentes', 'Abra a caixa de Verídia', 'Estas são imagens reais do kit: tabuleiro de quarenta posições, criaturas, quatro lendárias e lotes. O brilho colorido das lendárias é simulado para impressão comum.')
    add('pecas', 'Fichas, tapetes e energia', 'Temos tapetes, números em duas cores, etiquetas, evidências e peões. Use o dado de montar ou um comum. Este marcador de zero a vinte acompanha sua Energia de Auditoria.')
    add('preparacao', 'Prepare sua investigação', 'Embaralhe os cinco montes separadamente. Cada jogador escolhe uma cor, começa no Início, com vinte PV e sem selos. Para dois algoritmos iguais, use duas cópias do tapete.')
    add('turno', 'Role, avance e resolva a casa', 'Role o dado. No exemplo, saiu três: avance três casas. Só a chegada ativa o desafio. Casas Bubble, Merge e Quick são Arenas para os dois jogadores.')
    add('casas', 'Cada casa ensina uma ideia', 'Triagem e AVL são desafios individuais: o adversário lê e confere. Acertou, recebe o selo. Errou, sem selo e sem dano. Na Sorte, cumpra o efeito da carta.')
    add('cantos', 'Conheça os quatro cantos', 'Praça da Urna: descanso. Auditoria: role novamente. Um a três, perde o próximo turno; quatro a seis, avança duas casas sem ativar. Vá para a Auditoria envia à casa dez e dá uma pausa.')
    add('energia', 'Energia continua entre duelos', 'PV não reiniciam. O valor da criatura é teto, não cura: abaixe se estiver acima. Ao zerar, vá à Auditoria, recupere dez PV e perca o próximo turno.')
    add('duelo_intro', 'Ana × Beto: revelem suas criaturas', 'Ana tirou Merge; Beto, Bolhinha. Montem o lote: sete A, três B, nove C, um D. Cada um usa quatro fichas no próprio tapete. A letra acompanha o número.')
    add('duelo_intro', 'Antes de ordenar: ajuste os PV', f'Ana ajusta seus {EX["ana_pv_antes"]} PV ao teto de {EX["ana_pv_ajustado"]}. Beto mantém {EX["beto_pv_ajustado"]}. Os estados e contadores desta demonstração vieram do código C.')
    textos_merge = [
        'Ana divide em dois pares: sete e três; nove e um. Dividir não compara valores. O contador está em zero.',
        'Ela divide o par esquerdo em fichas sozinhas. Ainda não comparou valores: continua em zero.',
        'Intercale: três vem antes de sete. O par fica três B, sete A. Primeira comparação!',
        'Agora divide o par direito: nove C e um D. O contador permanece em uma comparação.',
        'Intercalando o par direito, um vem antes de nove. Agora são duas comparações acumuladas.',
        f'Junte os pares, escolhendo a menor frente. Resultado: um D, três B, sete A, nove C. Total: {IDX["M01"]["comparacoes"]} comparações.']
    for i, fala in enumerate(textos_merge):
        add('merge', 'Ana organiza com Merge', fala, event=i)
    add('bubble_intro', 'Beto ordena com a Bolhinha', 'No Bubble, compare vizinhos do fim para o começo. Troque se o da direita for menor. Acompanhe o estado após cada passada.')
    textos_bubble = [
        'Na primeira passada, o um chega ao começo. Fica um D, sete A, três B, nove C. Foram três comparações.',
        'Na segunda passada, três fica antes de sete. Já está ordenado, mas não terminou! São cinco comparações acumuladas.',
        f'A terceira passada não muda as posições, mas compara novamente. Esta versão não tem parada antecipada. Total: {IDX["B01"]["comparacoes"]} comparações.']
    for i, fala in enumerate(textos_bubble):
        add('bubble', 'Beto segue as passadas do C', fala, event=i)
    add('resultado', 'Ana vence este duelo!', f'Ambos acertaram. Ana fez {EX["comparacoes_ana"]}; Beto, {EX["comparacoes_beto"]} comparações. Ana ganha selo Merge. Beto perde {EX["dano_beto"]} PV, ficando com {EX["beto_pv_depois"]}, e a Bolhinha avança uma casa sem ativar. Ana permanece com {EX["ana_pv_depois"]}.')
    add('empate', 'Correto primeiro, comparações depois', 'Um errou? O outro vence. Contagens iguais e ambos corretos: empate, sem dano nem selo. Bubble pode empatar com Quick em seis a seis. Ambos erraram: um PV perdido para cada um.')
    add('triagem', 'Triagem: fila do lanche e pilha de pratos', 'Carta T zero um: evidências um, dois, três e quatro na fila. Fila tira o primeiro; pilha tira o último colocado. Siga os estados do C.', step=-1)
    add('triagem', 'Primeiro: da fila para a pilha', 'Desenfileire e empilhe a um, depois a dois. A dois ficou no topo. A fila ficou com três e quatro.', steps=[0, 1])
    add('triagem', 'Depois: escolha a saída certa', 'Desempilhe a dois para a saída. Depois desenfileire a três para a saída. A um ainda está na pilha.', steps=[2, 3])
    add('triagem', 'Confira o resultado da Triagem', 'Desempilhe a um e desenfileire a quatro. Saída: dois, três, um, quatro. Fila e pilha vazias. Acertou? Selo Triagem!', steps=[4, 5])
    add('avl_inicio', 'AVL: uma árvore que se equilibra', 'Carta A zero três: insira três, um, dois. Menores à esquerda; maiores à direita. Surge um cotovelo. O C indica rotação esquerda-direita: ED.')
    add('avl_esquerda', 'ED · primeiro giro à esquerda', 'Primeiro, gire só o ramo esquerdo para a esquerda. Dois sobe; um fica à esquerda dele. São fotografias da rotação real do C.')
    add('avl_direita', 'ED · depois giro à direita', 'Depois, gire a árvore inteira para a direita. Raiz dois, um à esquerda, três à direita. Ficou equilibrada! Acertar dá selo AVL.')
    add('lendarias', 'As quatro lendárias', 'Baleia anula a perda de PV, não a derrota. Dragão vencedor avança duas casas. Raposa vencedora escolhe outra cor de selo. Cervo troca o selo de uma missão individual correta por qualquer cor.')
    add('suportes', 'Ajuda que não altera o cálculo', 'Guarde um suporte e compre até sair criatura. Torre protege PV; Fileira dá turno extra sem encadear; Arvorinha cura três até vinte, antes do teto. Poderes não alteram comparações.')
    add('vitoria', 'Cinco selos? Volte ao Início!', 'Conseguiu os cinco selos? Volte ao Início para abrir o Cofre. Na variante rápida, escolham três cores como meta. O relógio nunca substitui as comparações do C.')
    add('encerramento', 'Aprender é explicar seus passos', 'Explique o que compara e por que troca. Verídia é fictícia, sem dados eleitorais reais. Trabalho acadêmico do IPT, Instituto de Pesquisas Tecnológicas. Boa investigação!')
    return cenas


def run(args, **kwargs):
    return subprocess.run(list(map(str, args)), check=True, **kwargs)


def traco_avl():
    build = ROOT/'build';build.mkdir(exist_ok=True)
    original = (REPO/'src/avl.c').read_text()
    fonte = original
    patches = [
        ('#include "avl.h"', '#include "avl.h"\nvoid video_rotacao(const char *,const NoAvl *);'),
        ('NoAvl *y = x->dir;', 'NoAvl *y = x->dir;\n    video_rotacao("esquerda_antes",x);'),
        ('atualizar(x); atualizar(y);', 'atualizar(x); atualizar(y);\n    video_rotacao("esquerda_depois",y);'),
        ('NoAvl *x = y->esq;', 'NoAvl *x = y->esq;\n    video_rotacao("direita_antes",y);'),
        ('atualizar(y); atualizar(x);', 'atualizar(y); atualizar(x);\n    video_rotacao("direita_depois",x);')]
    patches += [
        ('registrar(a, AVL_ED, no->chave);', 'registrar(a, AVL_ED, no->chave);\n            video_rotacao("ed_antes",no);'),
        ('no->esq = esquerda(no->esq);', 'no->esq = esquerda(no->esq);\n            video_rotacao("ed_meio",no);')]
    for antes, depois in patches:
        assert fonte.count(antes) == 1, antes
        fonte = fonte.replace(antes, depois)
    nomes = sorted(set(re.findall(r'\b(avl_\w+)\s*\(', original)))
    fonte = ''.join(f'#define {n} vid_{n}\n' for n in nomes)+fonte
    observado = build/'avl_observada.c';observado.write_text(fonte)
    cmd = ['gcc', '-Wall', '-Wextra', '-std=c99', '-pedantic', '-Isrc',
           ROOT/'traco_avl.c', observado, 'src/avl.c', '-o', build/'traco_avl']
    r = run(cmd, cwd=REPO, capture_output=True, text=True)
    assert not r.stderr and not r.stdout
    for args in [[], ['x', '1', '2'], ['', '1', '2'], ['9'*100, '1', '2']]:
        assert subprocess.run([str(build/'traco_avl'), *args], capture_output=True).returncode == 2
    r = run([build/'traco_avl', *IDX['A03']['entrada']], capture_output=True, text=True)
    trace = json.loads(r.stdout)
    assert trace['falhas'] == 0 and trace['final'] == IDX['A03']['arvore']
    assert [r['fase'] for r in trace['rotacoes']] == ['ed_antes', 'esquerda_antes', 'esquerda_depois', 'ed_meio', 'direita_antes', 'direita_depois']
    (KIT/'dados/video_avl.json').write_text(json.dumps(trace, indent=2)+'\n')
    (ROOT/'proveniencia_c.json').write_text(json.dumps(dict(comando=list(map(str, cmd)),
        sha256_avl=hashlib.sha256(original.encode()).hexdigest(),
        sha256_instrumentador=hashlib.sha256((ROOT/'traco_avl.c').read_bytes()).hexdigest(),
        sha256_header_avl=hashlib.sha256((REPO/'src/avl.h').read_bytes()).hexdigest(),
        sha256_gabaritos=hashlib.sha256((KIT/'dados/cartas.json').read_bytes()).hexdigest(),
        verificacao='0 falhas; original e observado iguais apos cada insercao; final igual a A03'), indent=2)+'\n')
    print('AVL VIDEO: GCC sem avisos; 6 estados de rotacao reais; 0 falhas contra o C original e A03.', flush=True)
    print('AVL VIDEO: 4 entradas invalidas/vazias/overflow recusadas (codigo 2).', flush=True)


def preparar_assets():
    pasta = ROOT/'assets';pasta.mkdir(exist_ok=True)
    publicador.fontes()
    publicador.edicao2.g = publicador
    publicador.edicao2.icone_original = publicador.icone
    pdf_icones = pasta/'icones.pdf'
    c = canvas.Canvas(str(pdf_icones), pagesize=(100*mm, 100*mm))
    for tipo in COLORS:
        publicador.edicao2.miniatura(c, tipo, 50, 50, 41);c.showPage()
    c.save()
    with pymupdf.open(pdf_icones) as doc:
        for i, tipo in enumerate(COLORS):
            doc[i].get_pixmap(matrix=pymupdf.Matrix(2, 2), alpha=True).save(pasta/('icone_'+tipo+'.png'))
    for nome, pdf, pagina in [('tabuleiro', '01_tabuleiro_A3', 0), ('criaturas', '03_cartas_frente_verso', 0),
            ('lendarias', '03_cartas_frente_verso', 4), ('tapetes', '06_tapetes_dos_algoritmos', 1),
            ('fichas', '07_fichas_e_evidencias', 0), ('energia', '10_marcadores_de_energia', 0)]:
        with pymupdf.open(KIT/'pdf'/(pdf+'.pdf')) as doc:
            doc[pagina].get_pixmap(matrix=pymupdf.Matrix(1.6, 1.6), alpha=False).save(pasta/(nome+'.png'))
    slots = json.loads((KIT/'dados/duplex.json').read_text())
    with pymupdf.open(KIT/'pdf/03_cartas_frente_verso.pdf') as doc:
        for codigo in ['C01', 'C04', 'C07', 'C19', 'C20', 'C21', 'C22', 'C23', 'C24', 'C25', 'L01', 'T01', 'A03']:
            s = next(s for s in slots if s['id'] == codigo and not s['verso'])
            x, y = s['x'], s['y']
            clip = pymupdf.Rect(x*mm, (297-y-88)*mm, (x+63)*mm, (297-y)*mm)
            doc[s['pagina']].get_pixmap(matrix=pymupdf.Matrix(2.7, 2.7), clip=clip, alpha=False).save(pasta/(codigo+'.png'))
    with pymupdf.open(KIT/'pdf/01_tabuleiro_A3.pdf') as doc:
        doc[0].get_pixmap(matrix=pymupdf.Matrix(1.8, 1.8), clip=pymupdf.Rect(72*mm, 10*mm, 348*mm, 286*mm), alpha=False).save(pasta/'percurso.png')


def tempo_srt(t):
    ms = round(t*1000);s, ms = divmod(ms, 1000);m, s = divmod(s, 60);h, m = divmod(m, 60)
    return f'{h:02}:{m:02}:{s:02},{ms:03}'


def tempo_ass(t):
    cs = round(t*100);s, cs = divmod(cs, 100);m, s = divmod(s, 60);h, m = divmod(m, 60)
    return f'{h}:{m:02}:{s:02}.{cs:02}'


async def sintetizar(cenas):
    audio = ROOT/'audio';audio.mkdir(exist_ok=True)
    sem = asyncio.Semaphore(3)

    async def uma(i, cena):
        stem = audio/f'{i:02d}'
        chave = hashlib.sha256((VOICE+RATE+cena['fala']).encode()).hexdigest()
        cache = stem.with_suffix('.json')
        if cache.exists() and json.loads(cache.read_text()).get('chave') == chave and stem.with_suffix('.wav').exists():
            return
        async with sem:
            comunicacao = edge_tts.Communicate(cena['fala'], VOICE, rate=RATE, boundary='WordBoundary')
            palavras = []
            with stem.with_suffix('.mp3').open('wb') as out:
                async for pedaco in comunicacao.stream():
                    if pedaco['type'] == 'audio':
                        out.write(pedaco['data'])
                    elif pedaco['type'] == 'WordBoundary':
                        palavras.append({k: pedaco[k] for k in ['offset', 'duration', 'text']})
            assert palavras, 'TTS sem alinhamento de palavras'
            run(['ffmpeg', '-v', 'error', '-y', '-i', stem.with_suffix('.mp3'), '-ar', '48000', '-ac', '1', stem.with_suffix('.wav')])
            cache.write_text(json.dumps(dict(chave=chave, voz=VOICE, ritmo=RATE, palavras=palavras), ensure_ascii=False, indent=2)+'\n')
            print(f'VOZ {i+1}/{len(cenas)}: {cena["title"]}', flush=True)
    await asyncio.gather(*(uma(i, s) for i, s in enumerate(cenas)))


def alinhar_palavras(fala, palavras):
    originais = fala.split();i = 0;alinhadas = []
    def normalizar(s):
        return ''.join(c for c in s.casefold() if c.isalnum())
    for palavra in palavras:
        alvo = normalizar(palavra['text']);inicio = i;trecho = ''
        if not alvo:
            raise ValueError('Alinhamento TTS vazio')
        while len(trecho) < len(alvo) and i < len(originais):
            trecho += normalizar(originais[i]);i += 1
        if trecho != alvo:
            raise ValueError(f'TTS diverge do roteiro: {trecho!r} != {alvo!r}')
        alinhadas.append(dict(palavra, text=' '.join(originais[inicio:i])))
    if i != len(originais):
        raise ValueError('Alinhamento TTS incompleto')
    return alinhadas


def linhas_legenda(texto):
    return textwrap.wrap(texto, 42, break_long_words=False, break_on_hyphens=False)


def segmentar_legendas(fala, palavras):
    cues = [];grupo = []
    def emitir(parte):
        texto = ' '.join(p['text'] for p in parte)
        linhas = linhas_legenda(texto)
        if len(linhas) > 2 or any(len(linha) > 42 for linha in linhas):
            raise ValueError('Legenda excede duas linhas de 42 caracteres')
        cues.append((parte[0]['offset']/1e7,
                     (parte[-1]['offset']+parte[-1]['duration'])/1e7, texto))
    for palavra in alinhar_palavras(fala, palavras):
        grupo.append(palavra)
        while len(grupo) > 1 and (len(linhas_legenda(' '.join(p['text'] for p in grupo))) > 2 or
                                  (grupo[-1]['offset']+grupo[-1]['duration']-grupo[0]['offset'])/1e7 > 4.5):
            pausas = [i+1 for i, p in enumerate(grupo[:-1]) if re.search(r'[,;:]$', p['text'])]
            corte = pausas[-1] if pausas else len(grupo)-1
            emitir(grupo[:corte]);grupo = grupo[corte:]
        if re.search(r'[.!?][”\"’\')\]]*$', palavra['text']):
            emitir(grupo);grupo = []
    if grupo:emitir(grupo)
    return cues


def juntar_audio(cenas):
    cues = [];inicio = 0
    with wave.open(str(ROOT/'narracao.wav'), 'wb') as out:
        out.setparams((1, 2, 48000, 0, 'NONE', 'not compressed'))
        for i, cena in enumerate(cenas):
            with wave.open(str(ROOT/'audio'/f'{i:02d}.wav'), 'rb') as wav:
                dur = wav.getnframes()/wav.getframerate()
                out.writeframes(wav.readframes(wav.getnframes()))
            meta = json.loads((ROOT/'audio'/f'{i:02d}.json').read_text())
            for start, end, texto in segmentar_legendas(cena['fala'], meta['palavras']):
                cues.append((inicio+start, inicio+end, texto))
            cena['start'], cena['duration'] = inicio, dur+.3
            out.writeframes(bytes(int(.3*48000)*2));inicio += cena['duration']
    assert 240 <= inicio <= 360, f'Duração fora de 4–6 min: {inicio:.2f}s. Ajuste o roteiro/ritmo.'
    srt = [];ass = ['[Script Info]', 'ScriptType: v4.00+', 'PlayResX: 1920', 'PlayResY: 1080', '',
        '[V4+ Styles]', 'Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding',
        'Style: Guia,DejaVu Sans,40,&H00F0F6FF,&H00FFFFFF,&H001A0F5A,&H001A0F5A,0,0,0,0,100,100,0,0,3,10,0,2,100,100,40,1', '',
        '[Events]', 'Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text']
    for i, (start, end, frase) in enumerate(cues):
        linhas = linhas_legenda(frase)
        assert len(linhas) <= 2
        assert start < end <= inicio
        srt += [str(i+1), f'{tempo_srt(start)} --> {tempo_srt(end)}', '\n'.join(linhas), '']
        ass.append(f'Dialogue: 0,{tempo_ass(start)},{tempo_ass(end)},Guia,,0,0,0,,'+r'\N'.join(linhas))
    (ROOT/'urna_logica_tabuleiro.srt').write_text('\n'.join(srt)+'\n')
    (ROOT/'legendas.ass').write_text('\n'.join(ass)+'\n')
    (ROOT/'roteiro.json').write_text(json.dumps(dict(voz=VOICE, ritmo=RATE, duracao=inicio, cenas=cenas), indent=2, ensure_ascii=False)+'\n')
    (ROOT/'roteiro.md').write_text('# Urna Lógica — roteiro narrado\n\n'+'\n\n'.join(f'## {tempo_srt(s["start"])} · {s["title"]}\n\n{s["fala"]}' for s in cenas)+'\n')
    print(f'NARRACAO: {VOICE}; ritmo {RATE}; {inicio:.3f} s; {len(cues)} legendas alinhadas por palavra.', flush=True)


@lru_cache(maxsize=64)
def font(size=32, bold=False):
    return ImageFont.truetype(str(KIT/'fontes'/('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf')), size)


def text(im, x, y, s, size=32, color=INK, bold=False, anchor=None):
    ImageDraw.Draw(im).text((x, y), str(s), font=font(size, bold), fill=color, anchor=anchor)


def paragraph(im, x, y, s, width=700, size=32, color=INK, bold=False, gap=12):
    draw = ImageDraw.Draw(im);ft = font(size, bold)
    for par in s.split('\n'):
        ligne = ''
        for word in par.split():
            essai = (ligne+' '+word).strip()
            if draw.textlength(essai, font=ft) > width and ligne:
                text(im, x, y, ligne, size, color, bold);y += size+gap;ligne = word
            else:
                ligne = essai
        text(im, x, y, ligne, size, color, bold);y += size+gap
    return y


def box(im, xy, fill='white', outline='#dcc8ce', radius=22, width=2):
    ImageDraw.Draw(im).rounded_rectangle(tuple(map(round, xy)), radius, fill=fill, outline=outline, width=width)


@lru_cache(maxsize=40)
def asset(nome):
    caminho = ROOT/'assets'/(nome+'.png')
    if not caminho.exists():
        caminho = KIT/'arte'/(nome+'.png')
    with Image.open(caminho) as f:
        if f.mode == 'RGBA':
            fundo = Image.new('RGB', f.size, CREAM)
            fundo.paste(f, mask=f.getchannel('A'))
            return fundo
        return f.convert('RGB')


@lru_cache(maxsize=160)
def dimensionada(nome, w, h, cover):
    im = asset(nome)
    if cover:
        return ImageOps.fit(im, (w, h), method=Image.Resampling.LANCZOS)
    return ImageOps.contain(im, (w, h), method=Image.Resampling.LANCZOS)


def photo(im, nome, xy, p=0, zoom=False, cover=False):
    x, y, x2, y2 = map(round, xy);w, h = x2-x, y2-y
    a = dimensionada(nome, w, h, cover)
    if zoom:
        escala = 1+.025*p
        b = a.resize((round(a.width*escala), round(a.height*escala)), Image.Resampling.BICUBIC)
        ax, ay = max(0, (b.width-w)//2), max(0, (b.height-h)//2)
        b = b.crop((ax, ay, ax+min(w, b.width), ay+min(h, b.height)))
    else:
        b = a
    im.paste(b, (x+(w-b.width)//2, y+(h-b.height)//2))


def ease(p):
    p = max(0, min(1, p))
    return p*p*(3-2*p)


def mix(a, b, u):
    return a+(b-a)*u


def seals(im, xy, p=1):
    x, y = xy
    for i, tipo in enumerate(['Bubble', 'Merge', 'Quick', 'Triagem', 'AVL']):
        cor = COLORS[tipo];xx = x+i*160
        box(im, (xx, y, xx+132, y+132), 'white', cor, 64, 4)
        text(im, xx+66, y+48, '✓' if p >= (i+1)/5 else '?', 48, cor, True, 'mm')
        text(im, xx+66, y+99, tipo, 21, cor, True, 'mm')


def local_casa(n):
    canto, lado, passo = 36, 276, 204/9
    if n % 10 == 0:
        return [(258, 18), (18, 18), (18, 258), (258, 258)][n//10]
    l, j = n//10, n % 10-1
    return [(lado-canto-(j+.5)*passo, 18), (18, canto+(j+.5)*passo),
            (canto+(j+.5)*passo, 258), (258, lado-canto-(j+.5)*passo)][l]


def peao(im, x, y, cor=WINE):
    d = ImageDraw.Draw(im)
    d.ellipse((x-26, y+11, x+26, y+28), fill='#dcc8ce')
    d.polygon([(x, y-5), (x-20, y+22), (x+20, y+22)], fill=cor, outline='white')
    d.ellipse((x-12, y-25, x+12, y-1), fill=cor, outline='white', width=3)


def board(im, p=0, move=False):
    photo(im, 'percurso', (80, 170, 740, 830))
    if move:
        u = min(3, max(0, (p-.12)/.63)*3)
        i = min(2, int(u));v = ease(u-i)
        a, b = local_casa(i), local_casa(i+1)
    else:
        a = b = local_casa(0);v = 0
    x, y = mix(a[0], b[0], v), mix(a[1], b[1], v)
    peao(im, 80+x/276*660, 170+(1-y/276)*660)


def info(im, title, body, y=210, color=WINE):
    text(im, 840, y, title, 36, color, True)
    paragraph(im, 840, y+67, body, 950, 32, gap=15)


def card_panels(im, scene, p):
    fase = scene['kind']
    m, b = IDX['M01'], IDX['B01']
    for alg, x, nome, d in [('Merge', 64, 'ANA', m), ('Bubble', 990, 'BETO', b)]:
        cor = COLORS[alg]
        box(im, (x, 180, x+866, 835), 'white', cor, 28, 4)
        box(im, (x+16, 196, x+850, 288), cor, cor, 18)
        text(im, x+40, 216, nome+' · '+alg.upper(), 35, 'white', True)
        n = scene.get('event', -1)
        if alg == 'Merge' and fase == 'merge':
            anterior = d['eventos'][n-1] if n else dict(vetor=d['entrada'], comparacoes=0)
            atual = d['eventos'][n]
            u = ease((p-.12)/.5)
        elif alg == 'Bubble' and fase == 'bubble':
            anterior = d['eventos'][n-1] if n else dict(vetor=d['entrada'], comparacoes=0)
            atual = d['eventos'][n]
            u = ease((p-.12)/.5)
        elif alg == 'Merge' and fase in ['bubble_intro', 'bubble']:
            anterior = atual = d['eventos'][-1];u = 1
        else:
            anterior = atual = dict(vetor=d['entrada'], comparacoes=0);u = 1
        cont = atual['comparacoes'] if u >= 1 else anterior['comparacoes']
        text(im, x+54, 327, 'COMPARAÇÕES DO C', 25, cor, True)
        text(im, x+755, 353, cont, 77, cor, True, 'mm')
        if fase in ['merge', 'bubble'] and ((fase == 'merge') == (alg == 'Merge')):
            e = atual
            if fase == 'merge':
                left, right = x+42+e['p']*198, x+42+e['r']*198+147
                box(im, (left-8, 448, right+8, 598), '#eef5fa', cor, 14)
                if e['tipo'] == 'divisao':
                    xx = x+42+e['q']*198+170
                    ImageDraw.Draw(im).line((xx, 438, xx, 608), fill=cor, width=4)
                label = ('Divisão' if e['tipo'] == 'divisao' else 'Intercalação')+f' · posições {e["p"]+1}–{e["r"]+1}'
            else:
                label = f'Após a passada {n+1} · {e["trocas"]} trocas acumuladas'
            text(im, x+42, 653, label, 25, cor, True)
        for valor in anterior['vetor']:
            i, j = anterior['vetor'].index(valor), atual['vetor'].index(valor)
            xx = x+42+mix(i, j, u)*198
            yy = 470+(0 if i == j else math.sin(math.pi*u)*(40 if j > i else -40))
            box(im, (xx, yy, xx+147, yy+105), CREAM, cor, 17, 3)
            text(im, xx+73, yy+49, valor, 45, cor, True, 'mm')
        text(im, x+42, 738, '4 fichas · letras acompanham os valores', 24, INK)
    text(im, 960, 867, 'Números calculados pelo código C do projeto', 24, WINE, False, 'mm')


def estado_triagem(step):
    d = IDX['T01']
    return d['passos'][step] if step >= 0 else dict(fila=d['entrada'], pilha_base_topo=[], saida=[])


def pos_triagem(estado):
    pos = {}
    for i, v in enumerate(estado['fila']):pos[v] = (115+i*121, 490)
    for i, v in enumerate(estado['pilha_base_topo']):pos[v] = (908, 710-i*99)
    for i, v in enumerate(estado['saida']):pos[v] = (1348+i*121, 490)
    return pos


def triagem(im, cena, p):
    for x, title, desc in [(64, 'FILA', 'Frente à esquerda · FIFO'), (690, 'PILHA', 'Topo em cima · LIFO'), (1316, 'SAÍDA', 'Ordem de chegada')]:
        box(im, (x, 205, x+540, 835), 'white', COLORS['Triagem'], 24, 3)
        text(im, x+270, 258, title, 35, COLORS['Triagem'], True, 'mm')
        text(im, x+270, 311, desc, 22, INK, False, 'mm')
    steps = cena.get('steps', [-1])
    if len(steps) == 1:
        n = -1;u = 1
    else:
        fase = min(1, int(p*2))
        n = steps[fase];u = ease((p*2-fase-.08)/.64)
    antes = pos_triagem(estado_triagem(n-1 if n >= 0 else -1))
    depois = pos_triagem(estado_triagem(n))
    for v in IDX['T01']['entrada']:
        a, b = antes[v], depois[v]
        x, y = mix(a[0], b[0], u), mix(a[1], b[1], u)
        if a != b:
            y -= math.sin(math.pi*u)*100
        box(im, (x-48, y-39, x+48, y+39), '#f4e8fc', COLORS['Triagem'], 15, 3)
        text(im, x, y-2, 'E'+str(v), 33, COLORS['Triagem'], True, 'mm')
    text(im, 960, 868, 'Números calculados pelo código C do projeto', 24, WINE, False, 'mm')


def tree_positions(arvore, x=965, y=350, spread=300):
    if not arvore:return {}, []
    pos = {arvore['chave']: (x, y)};arestas = []
    for lado, dx in [('esq', -spread), ('dir', spread)]:
        filho = arvore[lado]
        if filho:
            pp, aa = tree_positions(filho, x+dx, y+170, spread/2)
            pos.update(pp);arestas += [(arvore['chave'], filho['chave'])]+aa
    return pos, arestas


def avl(im, cena, p, trace):
    kind = cena['kind']
    if kind == 'avl_inicio':
        a, b = IDX['A03']['insercoes'][0]['arvore'], IDX['A03']['insercoes'][1]['arvore']
        u = ease((p-.15)/.4)
        legenda = 'A03 · insira 3, 1, 2 · menores à esquerda, maiores à direita'
    else:
        pares = {'avl_esquerda': ('ed_antes', 'ed_meio'), 'avl_direita': ('direita_antes', 'direita_depois')}
        inicio, fim = pares[kind]
        a, b = trace[inicio], trace[fim];u = ease((p-.12)/.55)
        legenda = 'ED · '+('giro no ramo esquerdo' if kind == 'avl_esquerda' else 'giro na raiz da árvore')
    box(im, (400, 190, 1848, 831), 'white', COLORS['AVL'], 30, 3)
    photo(im, 'A03', (65, 205, 340, 610), p, True)
    text(im, 201, 655, 'DESAFIO AVL', 28, COLORS['AVL'], True, 'mm')
    pa, ea = tree_positions(a, 1150, 335, 275)
    pb, eb = tree_positions(b, 1150, 335, 275)
    pos = {}
    for chave in pa.keys() | pb.keys():
        aa, bb = pa.get(chave, (1680, 720)), pb.get(chave, (1680, 720))
        pos[chave] = (mix(aa[0], bb[0], u), mix(aa[1], bb[1], u))
    draw = ImageDraw.Draw(im)
    for raiz, filho in (ea if u < .5 else eb):
        draw.line((*pos[raiz], *pos[filho]), fill=COLORS['AVL'], width=7)
    for chave, (x, y) in pos.items():
        draw.ellipse((x-51, y-51, x+51, y+51), fill='#e6f4ea', outline=COLORS['AVL'], width=5)
        text(im, x, y-3, chave, 47, COLORS['AVL'], True, 'mm')
    if kind == 'avl_inicio':
        box(im, (1485, 600, 1780, 735), CREAM, GOLD, 20)
        text(im, 1632, 640, 'PRÓXIMA CHAVE', 24, WINE, True, 'mm')
        text(im, 1632, 694, IDX['A03']['entrada'][-1], 47, WINE, True, 'mm')
    text(im, 1125, 781, legenda, 25, COLORS['AVL'], True, 'mm')
    text(im, 960, 868, 'Números calculados pelo código C do projeto', 24, WINE, False, 'mm')


def tela(cena, p, total_p, trace):
    im = Image.new('RGB', (W, H), CREAM);d = ImageDraw.Draw(im)
    d.rectangle((0, 0, W, 143), fill=WINE)
    text(im, 62, 17, 'URNA LÓGICA · GUIA DE MESA', 21, '#f3d58b', True)
    text(im, 1856, 27, 'IPT · Instituto de Pesquisas Tecnológicas', 20, CREAM, False, 'rm')
    size = 47
    while d.textlength(cena['title'], font=font(size, True)) > 1785:size -= 1
    text(im, 61, 64, cena['title'], size, CREAM, True)
    kind = cena['kind']
    if kind in ['abertura', 'encerramento']:
        photo(im, 'cidade', (40, 164, 1880, 854), p, True, True)
        overlay = Image.new('RGBA', (W, H), (0, 0, 0, 0))
        ImageDraw.Draw(overlay).rounded_rectangle((230, 330, 1690, 668), 32, fill=(90, 15, 26, 235))
        im = Image.alpha_composite(im.convert('RGBA'), overlay).convert('RGB')
        text(im, 960, 408, 'URNA LÓGICA' if kind == 'abertura' else 'BOA INVESTIGAÇÃO!', 83 if kind == 'abertura' else 70, CREAM, True, 'mm')
        text(im, 960, 515, 'Duas pessoas. Quatro fichas. Muitas descobertas.' if kind == 'abertura' else 'IPT · Instituto de Pesquisas Tecnológicas', 36, '#f5d784', False, 'mm')
        text(im, 960, 598, 'Um jogo para aprender explicando' if kind == 'abertura' else 'Trabalho acadêmico · Verídia fictícia · arte gerada com IA', 29, CREAM, False, 'mm')
    elif kind == 'componentes':
        photo(im, 'tabuleiro', (50, 200, 1000, 815), p, True)
        text(im, 525, 178, 'TABULEIRO REAL DO KIT', 25, WINE, True, 'mm')
        for j, codigo in enumerate(['C01', 'C04', 'C07']):photo(im, codigo, (1080+j*263, 190, 1298+j*263, 495), p, True)
        text(im, 1455, 535, 'LENDÁRIAS · QUATRO ENCONTROS', 25, WINE, True, 'mm')
        for j, codigo in enumerate(['C19', 'C20', 'C21', 'C22']):photo(im, codigo, (1075+j*197, 575, 1252+j*197, 822), p, True)
    elif kind == 'pecas':
        for j, (nome, label) in enumerate([('tapetes', 'TAPETES'), ('fichas', 'FICHAS'), ('energia', 'ENERGIA 0–20'), ('L01', 'LOTES')]):
            photo(im, nome, (70+j*450, 190, 470+j*450, 784), p, True)
            text(im, 270+j*450, 830, label, 29, WINE, True, 'mm')
    elif kind in ['objetivo', 'preparacao', 'turno', 'casas', 'cantos', 'vitoria']:
        board(im, p, kind == 'turno')
        if kind == 'objetivo':
            info(im, 'Colecione os cinco selos', 'Cada um guarda seu próprio conjunto.\nOs selos não são retirados.')
            seals(im, (840, 465), p)
            paragraph(im, 840, 690, '5 selos → passe pelo INÍCIO → abra o Cofre', 950, 37, WINE, True)
        elif kind == 'preparacao':
            info(im, 'Prepare cinco montes', 'Algoritmos · Lotes · Triagem · AVL · Sorte')
            info(im, 'Cada jogador começa com:', 'Peão no INÍCIO · sua cor de fichas\n20 PV · nenhum selo', 407)
            info(im, 'Deixe os tapetes à mão', 'Duas cópias se saírem algoritmos iguais.', 650)
        elif kind == 'turno':
            info(im, 'Exemplo de rolagem: 3', 'Ande seguindo a numeração.\nA chegada ativa a casa; a passagem, não.')
            box(im, (850, 465, 1015, 630), 'white', WINE, 26, 4)
            for dx, dy in [(-42, -42), (0, 0), (42, 42)]:
                ImageDraw.Draw(im).ellipse((932+dx-12, 547+dy-12, 932+dx+12, 547+dy+12), fill=WINE)
            info(im, 'Casas de algoritmo = ARENA', 'Bubble, Merge e Quick chamam os dois.', 680)
        elif kind == 'casas':
            info(im, 'ARENA', 'Os dois compram criatura e usam o mesmo Lote.')
            info(im, 'TRIAGEM / AVL', 'Missão individual: acertou, recebe o selo.\nSem dano por erro.', 402)
            info(im, 'URNA DA SORTE', 'Cumpra o efeito uma vez; não concede selo.', 655)
        elif kind == 'cantos':
            for j, (title, desc) in enumerate([('00 · INÍCIO', 'Passe com os cinco selos para vencer.'), ('10 · AUDITORIA', 'Novo dado: 1–3 pausa; 4–6 avança 2.'), ('20 · PRAÇA DA URNA', 'Descanso, sem efeito.'), ('30 · VÁ PARA A AUDITORIA', 'Envio direto à 10 e pausa de um turno.')]):
                yy = 202+j*158
                text(im, 840, yy, title, 32, WINE, True);text(im, 840, yy+58, desc, 29)
        else:
            seals(im, (840, 230), 1)
            info(im, 'Cinco selos não bastam longe do Início', 'Avance pelo INÍCIO para abrir o Cofre.\nNão precisa tirar o número exato.', 465)
            info(im, 'Variante rápida', 'Escolham juntos três cores de selo.', 691)
    elif kind == 'energia':
        photo(im, 'energia', (60, 170, 590, 840), p, True)
        text(im, 700, 225, 'PV da criatura = teto, não cura', 43, WINE, True)
        info(im, 'Não reinicie a energia no duelo', 'Bolhinha comum: teto 20\nMerge comum: teto 16\nQuick comum: teto 14', 347)
        info(im, 'Se chegar a 0 PV', 'Auditoria → recupere 10 → pause 1 turno', 680)
    elif kind == 'duelo_intro':
        for codigo, x, nome, pv in [('C04', 155, 'ANA · MERGE', EX['ana_pv_ajustado']), ('C01', 1485, 'BETO · BOLHINHA', EX['beto_pv_ajustado'])]:
            photo(im, 'icone_'+('Merge' if nome.startswith('ANA') else 'Bubble'), (x, 225, x+275, 500), p, True)
            text(im, x+137, 630, nome, 29, COLORS['Merge'] if nome.startswith('ANA') else COLORS['Bubble'], True, 'mm')
            text(im, x+137, 700, f'{pv} PV após teto', 32, WINE, True, 'mm')
        photo(im, 'L01', (787, 190, 1133, 673), p, True)
        text(im, 960, 735, 'L01 · 7A  3B  9C  1D', 40, WINE, True, 'mm')
        text(im, 960, 810, 'Mesmo lote · dois algoritmos · quatro fichas por pessoa', 29, INK, False, 'mm')
    elif kind in ['merge', 'bubble', 'bubble_intro']:
        card_panels(im, cena, p)
    elif kind == 'resultado':
        for x, nome, count, cor in [(100, 'ANA · MERGE', EX['comparacoes_ana'], COLORS['Merge']), (1030, 'BETO · BUBBLE', EX['comparacoes_beto'], COLORS['Bubble'])]:
            box(im, (x, 190, x+790, 805), 'white', cor, 30, 4)
            text(im, x+395, 255, nome, 39, cor, True, 'mm')
            text(im, x+395, 405, count, 142, cor, True, 'mm')
            text(im, x+395, 513, 'comparações', 34, cor, False, 'mm')
        text(im, 495, 615, 'VENCE · recebe selo MERGE', 33, COLORS['Merge'], True, 'mm')
        text(im, 495, 708, f'{EX["ana_pv_depois"]} PV', 47, COLORS['Merge'], True, 'mm')
        text(im, 1425, 605, f'−{EX["dano_beto"]} PV  →  {EX["beto_pv_depois"]} PV', 45, WINE, True, 'mm')
        paragraph(im, 1090, 686, 'Bolhinha: +1 casa ao perder,\nsem ativar a casa de chegada.', 670, 30)
    elif kind == 'empate':
        for j, (codigo, title, valor) in enumerate([('icone_Bubble', 'BUBBLE', IDX['B02']['comparacoes']), ('icone_Quick', 'QUICK', IDX['Q02']['comparacoes'])]):
            x = 160+j*1140;photo(im, codigo, (x, 260, x+270, 530), p, True)
            text(im, x+135, 624, title, 32, WINE, True, 'mm');text(im, x+135, 721, valor, 81, WINE, True, 'mm')
        paragraph(im, 635, 290, 'LOTE L02\n6 × 6 = EMPATE\nSem dano. Sem selo.', 590, 40, WINE, True, 24)
        paragraph(im, 640, 575, 'Um errou: o outro vence.\nAmbos erraram: −1 PV para cada.', 590, 31)
    elif kind == 'triagem':
        triagem(im, cena, p)
    elif kind.startswith('avl_'):
        avl(im, cena, p, trace)
    elif kind == 'lendarias':
        legendas = ['Baleia: protege PV.\nA derrota continua.', 'Dragão vencedor:\navance 2 casas.', 'Raposa vencedora:\nescolha outra cor.', 'Cervo: troca o selo\nde missão correta.']
        for j, codigo in enumerate(['C19', 'C20', 'C21', 'C22']):
            x = 75+j*465
            photo(im, codigo, (x, 170, x+385, 708), p, True)
            paragraph(im, x, 745, legendas[j], 425, 28, WINE, True)
    elif kind == 'suportes':
        for j, (codigo, corpo) in enumerate([('C23', 'TORRE\nProtege sua perda de PV.\nNão desfaz o resultado.'), ('C24', 'FILEIRA\nTurno extra, sem encadear.\nNão cancela pausa.'), ('C25', 'ARVORINHA\nRecupere 3 PV até 20.\nDepois aplique o teto.')]):
            x = 160+j*600
            photo(im, codigo, (x, 180, x+300, 599), p, True)
            paragraph(im, x-30, 655, corpo, 540, 28, WINE, True)
        text(im, 960, 850, 'Guarde no máximo 1 suporte · poderes não alteram comparações', 27, WINE, True, 'mm')
    ImageDraw.Draw(im).rectangle((0, 1066, W, H), fill='#dcc8ce')
    ImageDraw.Draw(im).rectangle((0, 1066, round(W*total_p), H), fill=GOLD)
    return im


def renderizar():
    meta = json.loads((ROOT/'roteiro.json').read_text());cenas = meta['cenas'];duracao = meta['duracao']
    traco = json.loads((KIT/'dados/video_avl.json').read_text())
    trace = {e['fase']: e['arvore'] for e in traco['rotacoes']}
    destino = ROOT/'urna_logica_tabuleiro.mp4'
    cmd = ['ffmpeg', '-hide_banner', '-loglevel', 'warning', '-y', '-f', 'rawvideo', '-vcodec', 'rawvideo',
           '-pix_fmt', 'rgb24', '-s', f'{W}x{H}', '-r', str(FPS), '-i', 'pipe:0', '-i', ROOT/'narracao.wav',
           '-vf', f'ass={ROOT}/legendas.ass:fontsdir={KIT}/fontes', '-c:v', 'libx264', '-preset', 'fast',
           '-threads', '4', '-crf', '24', '-maxrate', '1750k', '-bufsize', '3500k', '-pix_fmt', 'yuv420p',
           '-c:a', 'aac', '-b:a', '96k', '-ar', '48000', '-movflags', '+faststart', '-shortest', destino]
    quadros = math.ceil(duracao*FPS)
    with (ROOT/'render.log').open('w') as log:
        processo = subprocess.Popen(list(map(str, cmd)), stdin=subprocess.PIPE, stderr=log)
        i = 0
        try:
            for quadro in range(quadros):
                t = quadro/FPS
                while i+1 < len(cenas) and t >= cenas[i+1]['start']:i += 1
                cena = cenas[i];p = min(1, (t-cena['start'])/cena['duration'])
                frame = tela(cena, p, t/duracao, trace)
                dist = min(t-cena['start'], cena['start']+cena['duration']-t)
                if dist < .23:
                    frame = Image.blend(Image.new('RGB', (W, H), CREAM), frame, max(0, dist/.23))
                processo.stdin.write(frame.tobytes())
                if quadro % (FPS*15) == 0:print(f'RENDER: {t:.0f}/{duracao:.0f}s', flush=True)
        finally:
            processo.stdin.close()
        assert processo.wait() == 0, (ROOT/'render.log').read_text()
    print(f'VIDEO: {destino}; {quadros} quadros a {FPS} fps.', flush=True)


def verificar():
    arquivo = ROOT/'urna_logica_tabuleiro.mp4'
    cmd = ['ffprobe', '-v', 'error', '-show_entries', 'format=duration,size:stream=codec_name,codec_type,width,height,r_frame_rate,sample_rate,channels', '-of', 'json', arquivo]
    probe = run(cmd, text=True, capture_output=True).stdout
    dados = json.loads(probe);print(probe, flush=True)
    (ROOT/'ffprobe.json').write_text(probe)
    video = next(s for s in dados['streams'] if s['codec_type'] == 'video')
    audio = next(s for s in dados['streams'] if s['codec_type'] == 'audio')
    assert (video['codec_name'], video['width'], video['height'], video['r_frame_rate']) == ('h264', 1920, 1080, '30/1')
    assert audio['codec_name'] == 'aac' and int(dados['format']['size']) < 100_000_000
    assert 240 <= float(dados['format']['duration']) <= 360
    vol = run(['ffmpeg', '-hide_banner', '-i', arquivo, '-vn', '-af', 'volumedetect', '-f', 'null', '-'], capture_output=True, text=True).stderr
    (ROOT/'volumedetect.txt').write_text(vol)
    for linha in vol.splitlines():
        if 'mean_volume:' in linha or 'max_volume:' in linha:print(linha, flush=True)
    media = float(re.search(r'mean_volume: ([\-\d.]+) dB', vol)[1])
    assert media > -40
    cues = (ROOT/'urna_logica_tabuleiro.srt').read_text().strip().split('\n\n')
    assert len(cues) >= 50
    meta = json.loads((ROOT/'roteiro.json').read_text());cenas = meta['cenas']
    pasta = ROOT/'quadros';pasta.mkdir(exist_ok=True)
    for nome, kind, p in [('01_abertura', 'abertura', .5), ('02_componentes', 'componentes', .5),
                          ('03_duelo_meio', 'merge', .76), ('04_resultado_duelo', 'resultado', .7),
                          ('05_avl', 'avl_direita', .8), ('06_encerramento', 'encerramento', .5)]:
        candidatas = [s for s in cenas if s['kind'] == kind]
        cena = candidatas[-1] if kind == 'merge' else candidatas[0]
        t = cena['start']+cena['duration']*p
        run(['ffmpeg', '-v', 'error', '-y', '-ss', str(t), '-i', arquivo, '-frames:v', '1', pasta/(nome+'.png')])
        print(f'QUADRO: {nome}.png; t={t:.3f}s', flush=True)
    print(f'VOZ: {meta["voz"]}; ritmo {meta["ritmo"]}; sem espeak.', flush=True)
    print(f'LEGENDAS: {len(cues)} blocos SRT; mesmo alinhamento usado na queima ASS.', flush=True)
    print('VALIDACAO VIDEO: H.264/AAC; 1080p30; 4–6 minutos; <100 MB; audio nao mudo.', flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--etapa', choices=['audio', 'render', 'verificar', 'tudo'], default='tudo')
    args = parser.parse_args()
    if args.etapa in ['audio', 'tudo']:
        cenas = roteiro();asyncio.run(sintetizar(cenas));juntar_audio(cenas)
    if args.etapa in ['render', 'tudo']:
        traco_avl();preparar_assets();renderizar()
    if args.etapa in ['verificar', 'tudo']:verificar()


if __name__ == '__main__':main()
