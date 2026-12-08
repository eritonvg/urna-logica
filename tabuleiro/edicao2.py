"""Diagramação da edição de duelo. Estados e decisões vêm do JSON do C."""
import colorsys
import hashlib
import json
import math
import re
from html import escape

import pymupdf
from PIL import Image, ImageOps
from reportlab.lib.colors import HexColor, white
from reportlab.lib.units import mm

TIPOS = ['Bubble', 'Merge', 'Quick']
OURO = HexColor('#a87919')
ARTES = {}
COMUNS = {
    'Bubble': dict(nome='Bolhinha', pv=20, arte='bubble', ataque='Ordenar · O(n²)',
                   fraqueza='Invertidos: muitas trocas.', resistencia='Estável nos empates.',
                   sabor='Pequena bolha, enorme persistência.',
                   efeito='Ao perder: avance 1 casa sem ativá-la. Não avance se seus PV chegaram a 0.'),
    'Merge': dict(nome='Gêmeos do Merge', pv=16, arte='merge', ataque='Ordenar · O(n log n)',
                  fraqueza='Usa memória auxiliar.', resistencia='Estável; divide sempre ao meio.',
                  sabor='Separados, aprendem. Juntos, resolvem.', efeito='Sem poder extra; siga o C.'),
    'Quick': dict(nome='Pivô', pv=14, arte='quick', ataque='Ordenar · médio O(n log n)',
                  fraqueza='Ordenado/inverso: pivô ruim; O(n²).', resistencia='Partições boas reduzem trabalho.',
                  sabor='O último da fila pode guiar a aventura.', efeito='Sem poder extra; siga o C.')}
LENDAS = [
    dict(tipo='Bubble', nome='Baleia das Bolhas', arte='bubble_lendario', pv=20,
         efeito='Anule sua perda de PV neste duelo. A derrota e o selo do rival continuam.'),
    dict(tipo='Merge', nome='Dragão de Cristal', arte='merge_lendario', pv=18,
         efeito='Se vencer, avance 2 casas sem ativá-las, depois de receber o selo.'),
    dict(tipo='Quick', nome='Raposa Dourada', arte='quick_lendario', pv=18,
         efeito='Se vencer, escolha qualquer selo que ainda não tem, em vez do selo Quick.'),
    dict(tipo='AVL', nome='Cervo do Equilíbrio', arte='avl_lendario', pv=None,
         efeito='Suporte: após seu desafio individual correto, escolha qualquer selo em vez do selo da casa.')]
SUPORTES = [
    dict(tipo='Triagem', nome='Torre', arte='triagem', pv=None,
         efeito='Após perder um duelo, desfaça só sua perda de PV. Não desfaça o resultado nem o selo do rival.'),
    dict(tipo='Triagem', nome='Fileira', arte='triagem', pv=None,
         efeito='Ao fim do seu turno, jogue um turno extra. Não use durante uma pausa nem encadeie turnos extras.'),
    dict(tipo='AVL', nome='Arvorinha', arte='avl', pv=None,
         efeito='Antes de revelar o lote, recupere 3 PV, até 20. Depois respeite o teto da criatura revelada.')]


def baralho():
    cartas = []
    for tipo in TIPOS:
        for _ in range(3):
            cartas.append(dict(COMUNS[tipo], tipo=tipo, raridade='● COMUM'))
    for tipo, n in [('Bubble', 3), ('Merge', 2), ('Quick', 2)]:
        cartas += [dict(COMUNS[tipo], tipo=tipo, raridade='● COMUM') for _ in range(n)]
    cartas += [dict(s, raridade='◆ INCOMUM') for s in SUPORTES[:2]]
    for lenda in LENDAS:
        base = COMUNS.get(lenda['tipo'], dict(ataque='Apoiar · não ordena',
                    fraqueza='Não disputa o duelo.', resistencia='Ajuda a completar os selos.',
                    sabor='O equilíbrio também é uma conquista.'))
        cartas.append(dict(base, **{'raridade': '★ LENDÁRIA', **lenda}))
    cartas += [dict(s, raridade='◆ INCOMUM') for s in [SUPORTES[0], SUPORTES[1], SUPORTES[2], SUPORTES[2]]]
    for i, c in enumerate(cartas):
        c['id'] = f'C{i+1:02d}'
    return cartas


def preparar_artes():
    pasta = g.ROOT/'arte_impressao'
    pasta.mkdir(exist_ok=True)
    rel = []
    for origem in sorted((g.ROOT/'arte').glob('*.png')):
        with Image.open(origem) as fonte:
            im = fonte.convert('RGB')
            im.thumbnail((1800, 1800) if origem.stem == 'cidade' else (750, 1050))
            destino = pasta/(origem.stem+'.jpg')
            im.save(destino, quality=88, subsampling=0, optimize=True, dpi=(300, 300))
            ARTES[origem.stem] = destino
            rel.append(dict(fonte=origem.name, pixels=im.size, bytes=destino.stat().st_size,
                            sha256_original=hashlib.sha256(origem.read_bytes()).hexdigest()))
    with Image.open(ARTES['cidade']) as im:
        ImageOps.fit(im, (1024, 1024)).save(pasta/'cidade_quadrada.jpg', quality=88, dpi=(300, 300))
    g.ARTE_CIDADE = pasta/'cidade_quadrada.jpg'
    brilho = Image.new('RGB', (750, 1050))
    for y in range(1050):
        cor = colorsys.hsv_to_rgb((y/1050*.82) % 1, .29, .98)
        brilho.paste(tuple(int(255*c) for c in cor), (0, y, 750, y+1))
    brilho.save(pasta/'brilho.jpg', quality=91, dpi=(300, 300))
    ARTES['brilho'] = pasta/'brilho.jpg'
    (g.ROOT/'dados/arte_impressao.json').write_text(json.dumps(rel, indent=2, ensure_ascii=False)+'\n')
    print(f'ARTE: {len(rel)} originais preservados; JPEGs locais de qualidade 88, metadados 300 dpi.', flush=True)


FOCOS_ARTE = {
    'bubble': (.5, .62), 'merge': (.5, .1), 'quick': (.85, 0),
    'bubble_lendario': (.5, .2), 'merge_lendario': (.5, 0),
    'quick_lendario': (.85, 0), 'avl_lendario': (.5, 0),
}


def recorte_arte(nome, iw, ih, w, h):
    escala = max(w/iw, h/ih)
    largura, altura = iw*escala, ih*escala
    fx, fy = FOCOS_ARTE.get(nome, (.5, .5))
    return (w-largura)*fx, (h-altura)*(1-fy), largura, altura


def imagem(c, nome, x, y, w, h):
    with Image.open(ARTES[nome]) as origem:
        iw, ih = origem.size
    dx, dy, largura, altura = recorte_arte(nome, iw, ih, w, h)
    c.saveState()
    recorte = c.beginPath();recorte.rect(x*mm, y*mm, w*mm, h*mm)
    c.clipPath(recorte, stroke=0)
    c.drawImage(str(ARTES[nome]), (x+dx)*mm,
                (y+dy)*mm, largura*mm, altura*mm, mask='auto')
    c.restoreState()


def miniatura(c, tipo, x, y, t=7):
    if tipo not in ['Bubble', 'Merge', 'Quick', 'Triagem', 'AVL']:
        return icone_original(c, tipo, x, y, t)
    c.saveState()
    c.translate(x*mm, y*mm);c.scale(t/7, t/7)
    cor = HexColor(g.COLORS[tipo])
    c.setStrokeColor(cor);c.setFillColor(cor);c.setLineWidth(1.3)
    if tipo == 'Bubble':
        for xx, altura in [(-5, 3), (-1.5, 6), (2, 4)]:
            c.rect(xx*mm, -4*mm, 2.3*mm, altura*mm, fill=1, stroke=0)
        for a, b in [((-5, 4), (5, 4)), ((-5, 4), (-3.5, 5)), ((-5, 4), (-3.5, 3)), ((5, 4), (3.5, 5)), ((5, 4), (3.5, 3))]:
            g.linha(c, *a, *b, cor, 1.2)
    elif tipo == 'Merge':
        nos = [(0, 4.5), (-3, 0), (3, 0), (-5, -4), (-1.5, -4), (1.5, -4), (5, -4)]
        for a, b in [(0, 1), (0, 2), (1, 3), (1, 4), (2, 5), (2, 6)]:g.linha(c, *nos[a], *nos[b], cor, 1.2)
        c.setFillColor(white)
        for xx, yy in nos:c.circle(xx*mm, yy*mm, .95*mm, fill=1, stroke=1)
    elif tipo == 'Quick':
        c.roundRect(-1.7*mm, -3.5*mm, 3.4*mm, 7*mm, .8*mm, fill=1, stroke=0)
        g.centro(c, 0, -1, 'P', 5, 'Forte', white)
        g.centro(c, -4.5, -1, '≤', 8, 'Forte', cor);g.centro(c, 4.5, -1, '>', 8, 'Forte', cor)
    elif tipo == 'Triagem':
        for xx in [-5, -1.5, 2]:c.rect(xx*mm, 1.5*mm, 2.5*mm, 2.5*mm, fill=0, stroke=1)
        for yy in [-4, -2.5, -1]:c.rect(1.8*mm, yy*mm, 3.5*mm, 1*mm, fill=0, stroke=1)
        for a, b in [((-5, -2), (-1, -2)), ((-5, -2), (-3.5, -1)), ((-5, -2), (-3.5, -3))]:g.linha(c, *a, *b, cor, 1.2)
    else:
        for xx in [-4, 4]:g.linha(c, 0, 3, xx, -3, cor, 1.3)
        c.setFillColor(white)
        for xx, yy in [(0, 3), (-4, -3), (4, -3)]:c.circle(xx*mm, yy*mm, 1.7*mm, fill=1, stroke=1)
    c.restoreState()


def faixa(c, x, y, w, s, cor, size=8):
    g.caixa(c, x, y, w, 7, cor, cor, 1)
    g.texto(c, x+2, y+2, s, size, 'Forte', white)


def fichas_linha(c, valores, x, y, w=172, h=12):
    n = len(valores)
    if not n:
        g.texto(c, x+2, y+3, 'vazio', 9)
        return
    for i, v in enumerate(valores):
        largura = w/n
        g.caixa(c, x+i*largura, y, largura-2, h, white, g.LINE, 2)
        g.centro(c, x+(i+.5)*largura-1, y+h/2-1.4, v, min(13, h*1.1), 'Forte')


def titulo_carta(c, d, cor, categoria):
    g.texto(c, 4, 83, d['id'], 6, 'Forte', cor)
    c.setFont('Forte', 6); c.setFillColor(cor)
    c.drawRightString(59*mm, 83*mm, categoria)


def nome_ajustado(c, nome, y, size=11):
    while g.pdfmetrics.stringWidth(nome, 'Forte', size) > 55*mm:
        size -= .25
    g.texto(c, 4, y, nome, size, 'Forte', g.WINE)


def frente_criatura(c, d):
    lendaria = d['raridade'].startswith('★')
    suporte = d['pv'] is None
    cor = HexColor(g.COLORS[d['tipo']])
    g.caixa(c, .7, .7, 61.6, 86.6, OURO if lendaria else cor, OURO if lendaria else cor, 3)
    if lendaria:
        c.drawImage(str(ARTES['brilho']), 1.5*mm, 1.5*mm, 60*mm, 85*mm)
    g.caixa(c, 2.4, 2.4, 58.2, 83.2, g.CREAM, OURO if lendaria else white, 2)
    titulo_carta(c, d, cor, 'SUPORTE' if suporte else d['tipo'].upper())
    nome_ajustado(c, d['nome'], 76)
    g.texto(c, 4, 71.5, d['raridade']+' · '+('reserve e use' if suporte else f'{d["pv"]} PV · teto'), 6.7, 'Forte', cor)
    g.caixa(c, 4, 36.5, 55, 33, white, OURO if lendaria else cor, 2)
    if not suporte or lendaria:
        imagem(c, d['arte'], 4.5, 37, 54, 32)
    else:
        miniatura(c, d['tipo'], 31.5, 53, 18)
    if lendaria:
        for x, y in [(7, 66), (56, 40), (55, 65)]:
            g.centro(c, x, y, '✦', 13, 'Forte', OURO)
    ataque = d.get('ataque', 'Apoiar · uma utilização')
    g.texto(c, 4.5, 32.7, ataque, 7, 'Forte', cor)
    if suporte:
        corpo = escape(d['efeito'])+'<br/><br/><b>Guarde no máximo 1 suporte.</b> Revele outra carta até sair uma criatura Bubble, Merge ou Quick.'
        g.par(c, 4.5, 29.8, 54, corpo, 6.8, 8.8, max_h=23)
    else:
        corpo = '<b>Fraqueza:</b> '+escape(d['fraqueza'])+'<br/><b>Resistência:</b> '+escape(d['resistencia'])+'<br/><b>Poder:</b> '+escape(d['efeito'])
        g.par(c, 4.5, 30, 54, corpo, 6, 7.6, max_h=21.5)
        g.par(c, 4.5, 8.3, 54, escape(d['sabor']), 5.3, 6.2, color=g.WINE, max_h=5)


def linhas_lote(lote, indice):
    linhas = []
    for codigo in lote['resultados']:
        d = indice[codigo]
        linhas.append(f'<b>{d["tipo"]} · C{d["comparacoes"]} / M{d["movimentos"]} / T{d["trocas"]}</b>')
        for i, e in enumerate(d['eventos']):
            v = e['vetor']
            if e['tipo'] == 'divisao':
                s = 'D: '+' '.join(v[e['p']:e['q']+1])+' | '+' '.join(v[e['q']+1:e['r']+1])
            elif e['tipo'] == 'intercalacao':
                s = 'I: '+' '.join(v[e['p']:e['r']+1])
            elif e['tipo'] == 'passada':
                s = 'P'+str(i+1)+': '+' '.join(v)
            else:
                s = 'Pivô '+e['pivo']+': '+' '.join(v)
            linhas.append(escape(s))
        linhas.append('Fim: '+' '.join(d['final']))
        if d['tipo'] == 'Quick':
            linhas.append(f'Auto-trocas: {d["auto_trocas"]}. Não é estável.')
    linhas += ['C: comparações · M: movimentos · T: trocas.', 'Bubble/Merge estáveis. D: divisão; I: intercalação.']
    return linhas


def carta(c, d, indice, verso=False):
    t = d['tipo']
    criatura = t not in ['Lote', 'Triagem', 'AVL', 'Sorte'] or d['id'].startswith('C')
    cor = OURO if t == 'Lote' else HexColor(g.COLORS[t])
    if verso:
        c.drawImage(str(ARTES['verso']), 0, 0, 63*mm, 88*mm)
        if criatura:
            g.caixa(c, 2.5, 78, 58, 8, g.CREAM, OURO, 1)
            titulo_carta(c, d, g.WINE, 'URNA LÓGICA')
            return
        g.caixa(c, 2.5, 3, 58, 82, white, OURO, 2)
        titulo_carta(c, d, cor, 'GABARITO C' if t != 'Sorte' else 'EFEITO')
        if t == 'Lote':
            g.par(c, 4, 79.5, 55, '<br/>'.join(linhas_lote(d, indice)), 6.1, 7.5, max_h=74)
        else:
            g.par(c, 4, 78, 55, '<br/>'.join(escape(s) for s in g.resposta(d)), 7.2, 9.5, max_h=71)
        return
    if criatura:
        return frente_criatura(c, d)
    g.caixa(c, .8, .8, 61.4, 86.4, g.CREAM, cor, 3)
    titulo_carta(c, d, cor, 'LOTE DE DUELO' if t == 'Lote' else t.upper())
    if t == 'Lote':
        nome_ajustado(c, 'Quatro fichas, um enigma', 75, 9.6)
        for i, codigo in enumerate(d['resultados']):
            miniatura(c, indice[codigo]['tipo'], 13+i*18, 62, 8)
        entrada = indice[d['resultados'][0]]['entrada']
        for i, v in enumerate(entrada):
            x = 5+(i%2)*27; y = 28+(1-i//2)*15
            g.caixa(c, x, y, 25, 13, white, cor, 2);g.centro(c, x+12.5, y+4, v, 17, 'Forte', g.WINE)
        g.par(c, 5, 23, 53, 'Cada jogador usa seu algoritmo. Narrem os passos; o adversário confere o verso.<br/><b>Menos comparações vence.</b>', 7.3, 10, max_h=19)
    elif t == 'Sorte':
        nome_ajustado(c, 'Urna da Sorte', 75)
        g.centro(c, 31.5, 49, '?', 58, 'Titulo', cor)
        g.par(c, 5, 40, 53, escape(d['texto']), 8.8, 12, max_h=31)
        g.centro(c, 31.5, 5, 'Sem selo · não ativa outra casa', 6, 'Forte', cor)
    else:
        nome_ajustado(c, 'Missão da '+('Triagem' if t == 'Triagem' else 'Arvorinha'), 75, 10)
        miniatura(c, t, 31.5, 60, 15)
        g.texto(c, 5, 44, 'MONTE AS FICHAS', 6, 'Forte', cor)
        valores = ['E'+str(v) for v in d['entrada']] if t == 'Triagem' else d['entrada']
        g.centro(c, 31.5, 38.5, ' · '.join(map(str, valores)), 13, 'Forte', cor)
        g.par(c, 5, 34, 53, g.desafios(d), 7.2, 9, max_h=29)


def folhas(cartas, indice):
    slots = []
    for duplex, nome in [(True, '03_cartas_frente_verso.pdf'), (False, '04_cartas_so_frentes.pdf')]:
        c = g.novo(nome)
        for folha in range(math.ceil(len(cartas)/9)):
            grupo = cartas[folha*9:folha*9+9]
            for verso in ([False, True] if duplex else [False]):
                g.marcas(c)
                for j, d in enumerate(grupo):
                    col, row = j % 3, j//3
                    x, y = 10.5+(2-col if verso else col)*63, 192.5-row*88
                    c.saveState();c.translate(x*mm, y*mm);carta(c, d, indice, verso);c.restoreState()
                    if duplex:
                        slots.append(dict(id=d['id'], pagina=folha*2+int(verso), verso=verso, x=x, y=y))
                c.showPage()
        c.save()
    (g.ROOT/'dados/duplex.json').write_text(json.dumps(slots, indent=2)+'\n')


def gabaritos(cartas, indice, dados):
    c = g.novo('05_gabarito_por_numero.pdf'); numero = 0
    for lote in dados['lotes']:
        numero += 1
        g.pagina(c, 210, 297, 'Gabarito do lote · consulte só depois de executar', lote['id']+' · três algoritmos reais', numero)
        entrada = indice[lote['resultados'][0]]['entrada']
        fichas_linha(c, entrada, 15, 232, 182, 18)
        for j, codigo in enumerate(lote['resultados']):
            d = indice[codigo];x = 13+j*63
            faixa(c, x, 217, 59, d['tipo'], HexColor(g.COLORS[d['tipo']]), 9)
            g.par(c, x+1, 211, 57, '<br/>'.join(escape(s) for s in g.resposta(d)), 8, 11, max_h=151)
        faixa(c, 15, 54, 180, 'Confrontos corretos · cálculo C', g.WINE, 9)
        y = 47
        for confronto in lote['confrontos']:
            a, b = confronto['a'], confronto['b']
            if a >= b:
                continue
            vencedor = confronto['vencedor']
            s = 'empate · sem perda de PV' if not vencedor else f'{TIPOS[a if vencedor == 1 else b]} vence; perda de {confronto["dano_a"] or confronto["dano_b"]} PV'
            g.texto(c, 17, y, f'{TIPOS[a]} × {TIPOS[b]}: {s}', 8.5);y -= 7
        c.showPage()
    restantes = [d for d in cartas if d['tipo'] != 'Lote']
    for offset in range(0, len(restantes), 4):
        numero += 1
        g.pagina(c, 210, 297, 'Referência por número · criaturas, desafios e efeitos', 'Conferir sem impressora duplex', numero)
        for j, d in enumerate(restantes[offset:offset+4]):
            x, y = 14+(j % 2)*94, 139-(j//2)*112
            g.caixa(c, x, y, 89, 107, white, g.LINE, 2)
            g.texto(c, x+4, y+98, d['id']+' · '+d.get('nome', d['tipo']), 9, 'Forte', g.WINE)
            if d['id'].startswith('C'):
                corpo = '<b>'+d['raridade']+'</b><br/>'+('Suporte' if d['pv'] is None else f'{d["pv"]} PV · teto de energia')+'<br/>'+escape(d['efeito'])
                miniatura(c, d['tipo'], x+44.5, y+75, 18)
                g.par(c, x+4, y+53, 81, corpo, 9, 12, max_h=48)
            else:
                corpo = '<b>Entrada:</b> '+g.vetor(d.get('entrada', []))+'<br/>' if 'entrada' in d else ''
                if d['tipo'] == 'Triagem':
                    corpo += '<b>Operações:</b> '+'; '.join(g.OPS[o] for o in d['operacoes'])+'<br/>'
                corpo += '<br/>'.join(escape(s) for s in g.resposta(d))
                g.par(c, x+4, y+91, 81, corpo, 8.2, 11, max_h=87)
        c.showPage()
    c.save()


def energia():
    c = g.novo('10_marcadores_de_energia.pdf')
    g.pagina(c, 210, 297, 'Energia de Auditoria · dois marcadores de 0 a 20', 'Cuide da sua energia!', 1)
    for j, cor in enumerate([g.WINE, HexColor(g.COLORS['Merge'])]):
        y = 172-j*97
        g.caixa(c, 15, y, 180, 84, white, cor, 3)
        g.texto(c, 21, y+73, f'JOGADOR {j+1} · COMECE COM 20 PV', 12, 'Forte', cor)
        for v in range(21):
            x, yy = 28+(v % 7)*25, y+53-(v//7)*19
            c.setStrokeColor(cor);c.circle(x*mm, yy*mm, 7*mm, stroke=1, fill=0)
            g.centro(c, x, yy-1.7, v, 12, 'Forte', cor)
        g.texto(c, 21, y+6, 'Use uma moeda ou recorte um dos marcadores abaixo.', 7)
    for j, cor in enumerate([g.WINE, HexColor(g.COLORS['Merge'])]):
        g.caixa(c, 18+j*43, 48, 34, 15, white, cor, 1);g.centro(c, 35+j*43, 54, 'PV · J'+str(j+1), 11, 'Forte', cor)
    g.par(c, 110, 65, 81, 'Ao revelar a criatura, limite os PV ao teto impresso. Depois aplique o dano. Ao chegar a 0: Auditoria, 10 PV e pausa de 1 turno.', 9, 12, max_h=31)
    g.par(c, 18, 37, 175, '<b>Não reinicie os PV a cada duelo.</b> Bolhinha: teto 20; Merge comum: 16; Quick comum: 14. Suportes e resgate podem recuperar energia. Os selos nunca são retirados.', 9, 12, max_h=16)
    c.showPage();c.save()


def manual(indice, dados, criaturas):
    c = g.novo('09_manual_de_regras.pdf')
    e = dados['exemplo_duelo']
    b, m, q = (indice[codigo] for codigo in dados['lotes'][0]['resultados'])

    def pagina(n, titulo, tema='Manual de campo · edição 2'):
        g.pagina(c, 210, 297, tema, titulo, n)

    def blocos(itens, y=254):
        for titulo, corpo in itens:
            y = g.bloco(c, y, titulo, corpo)
        return y

    def exemplo_ordenacao(d, top=221, altura=140):
        cor = HexColor(g.COLORS[d['tipo']])
        fichas_linha(c, d['entrada'], 18, top, 176, 16)
        faixa(c, 18, top-15, 176, d['tipo']+' · estados capturados no C', cor, 9)
        g.par(c, 21, top-20, 170, '<br/>'.join(escape(s) for s in g.resposta(d)), 10, 14, max_h=altura)

    pagina(1, 'Uma aventura em Verídia', 'Urna Lógica · duelo de algoritmos')
    imagem(c, 'cidade', 14, 128, 182, 122)
    faixa(c, 21, 119, 168, '2 JOGADORES · A PARTIR DE 12 ANOS · 5 SELOS', g.WINE, 9)
    for j, tipo in enumerate(TIPOS):
        miniatura(c, tipo, 50+j*55, 99, 14)
    g.par(c, 22, 76, 166, '<b>Escolha o raciocínio. Revele o enigma. Conte cada comparação.</b><br/><br/>Percorra a cidade, invoque criaturas de algoritmos e abra o Cofre de Verificação. Aqui, narrar seus passos vale mais do que mexer as mãos depressa.', 13, 18, max_h=48)
    c.showPage()

    pagina(2, 'Seu guia de aventura')
    itens = [('03', 'O que vem no kit'), ('04', 'Preparar a mesa'), ('05', 'Seu turno e as casas'),
             ('06', 'Quatro cantos e energia'), ('07', 'Duelo, passo a passo'), ('08–09', 'Ana × Beto: um duelo completo'),
             ('10', 'Bubble, Quick e a tabela honesta'), ('11', 'Merge e os empates'), ('12', 'Triagem: Fileira e Torre'),
             ('13', 'AVL: uma árvore que gira'), ('14', 'As quatro lendárias'), ('15', 'Suportes e teto de PV'),
             ('16', 'Perguntas frequentes'), ('17', 'Variantes e guia de 12 anos'), ('18', 'Professora, EP e impressão')]
    for j, (n, titulo) in enumerate(itens):
        y = 250-j*11
        g.texto(c, 17, y, n, 11, 'Forte', OURO);g.texto(c, 40, y, titulo, 11)
        g.linha(c, 16, y-3, 193, y-3)
    g.par(c, 17, 78, 176, '<b>Missão:</b> reúna os cinco selos diferentes e passe pelo INÍCIO, avançando, para abrir o cofre. Não precisa tirar o número exato.<br/><br/><b>A cidade é fictícia.</b> Não há eleições reais, partidos, compra de ruas, dinheiro ou aluguel. Ganhe explicando algoritmos!', 11, 16, max_h=48)
    c.showPage()

    pagina(3, 'O tesouro da caixa')
    for j, d in enumerate([criaturas[0], criaturas[3], criaturas[6]]):
        c.saveState();c.translate((20+j*60)*mm, 160*mm);c.scale(.83, .83);carta(c, d, indice);c.restoreState()
    blocos([
        ('26 cartas no monte Algoritmos', '19 criaturas: Bolhinha ×6, Gêmeos ×5, Pivô ×5 e 3 lendárias que ordenam. Mais 7 suportes: Torre ×2, Fileira ×2, Arvorinha ×2 e Cervo lendário ×1. As quatro lendárias ficam na mesma folha para facilitar a revisão.'),
        ('51 cartas de missão', '15 Lotes (L01–L15), 12 desafios Triagem (T01–T12), 12 AVL (A01–A12) e 12 Sorte/Azar (S01–S12). Total do kit: <b>77 cartas</b>, com quatro espaços vazios na última folha.'),
        ('O resto da expedição', 'Tabuleiro A3 ou 2×A4; 5 modelos de tapete; fichas 1–9 em duas cores, com repetidas; evidências E1–E6; etiquetas A–D; 2 peões, 10 selos, dado e 2 marcadores de energia 0–20. Tenha papel, lápis e uma moeda por jogador.')], 146)
    c.showPage()

    pagina(4, 'Preparar a investigação')
    c.saveState();c.translate(8*mm, 117*mm);c.scale(.46, .46);g.desenho_tabuleiro(c);c.restoreState()
    blocos([
        ('1 · Monte Verídia', 'Escolha A3 ou una as duas A4. Comecem na casa 00, no canto inferior direito. Sigam a numeração 00–39 em sentido horário. As guias centrais são reduzidas; deixe os montes ao lado se cobrirem a cidade.'),
        ('2 · Separe e embaralhe', 'Monte Algoritmos: criaturas + suportes, todos juntos. Separe Lotes, Triagem, AVL e Sorte. Embaralhe cada monte sem ver os gabaritos. Ao esgotar um monte, embaralhe seus descartes; nunca recicle cartas que ainda estão em uso.'),
        ('3 · Escolha seu equipamento', 'Cada jogador usa sua cor de fichas e peão, marcador em 20 PV e zero selos. Deixe os cinco tapetes acessíveis; se ambos tirarem o mesmo algoritmo, use duas cópias do tapete ou desenhe o segundo em papel. Maior dado começa; repitam em caso de empate.')], 116)
    c.showPage()

    pagina(5, 'O que acontece no turno?')
    blocos([
        ('1 · Pausa, dado e caminho', 'Se está devendo uma pausa da Auditoria, pule este turno e apague a pausa. Caso contrário, role 1d6 e avance o total. A passagem por uma casa não ativa seu efeito, exceto a vitória no INÍCIO com os cinco selos.'),
        ('2 · Arena: Bubble, Merge ou Quick', 'Toda casa desses três tipos é uma <b>ARENA</b>. Os dois jogadores tiram uma criatura do monte Algoritmos e enfrentam o mesmo Lote. A cor da rua é ambientação: não obriga usar aquele algoritmo. O vencedor recebe o selo da criatura que usou, não o da rua.'),
        ('3 · Triagem e AVL: missão individual', 'O adversário lê a carta do monte da casa, sem mostrar o verso. Monte as quatro evidências ou as três/quatro chaves, execute narrando e confira. Acerto: um selo da casa. Erro: sem selo; ninguém perde PV. Carta usada vai ao descarte.'),
        ('4 · Sorte, Auditoria ou descanso', 'Sorte: compre uma carta e aplique o efeito uma vez. Auditoria: role outro dado (página 6). Praça da Urna: nada acontece. Movimentos extras nunca ativam casas ou cantos; avançar pelo INÍCIO com cinco selos ainda vence. Teletransporte não conta como passagem.'),
        ('5 · Guarde os resultados', 'Aplique PV e poderes, confira se venceu e descarte as criaturas e o Lote usados. Suportes têm regra própria. Os selos nunca são retirados e não há duplicata: repetir a cor só mantém seu selo.')])
    c.showPage()

    pagina(6, 'Quatro cantos, uma cidade')
    blocos([
        ('00 · INÍCIO → Cofre', 'Passar ou parar aqui, andando para a frente com os cinco selos, vence imediatamente. Ganhar o quinto selo em outra casa não vence ainda: é preciso voltar ao INÍCIO. Em movimento extra, não aplique o efeito da casa de chegada.'),
        ('10 · AUDITORIA: parada normal', 'Ao parar com o dado, role novamente. 1–3: marque uma pausa para seu próximo turno. 4–6: avance duas casas, sem ativá-las. Apenas passar não faz nada. As casas laterais de Auditoria usam a mesma regra.'),
        ('20 · PRAÇA DA URNA / 30 · ENVIO', 'Praça: descanso sem efeito. Na casa 30, vá direto à 10 e marque uma pausa. Não passe pelo INÍCIO e não role o dado da Auditoria ao ser enviado. Várias pausas pendentes não se acumulam: no máximo uma.'),
        ('Energia de Auditoria: 0–20 PV', 'A energia pertence ao jogador e <b>continua entre duelos</b>. Comece com 20. Ao revelar a criatura, baixe a energia, se necessário, até o PV impresso: esse número é um teto, não uma cura. Veja os exemplos na página 15.'),
        ('Chegou a zero?', 'Depois do dano e de uma eventual proteção, se seus PV chegaram a 0, vá à 10, recupere imediatamente 10 PV e marque uma pausa. Não role outro dado, não passe pelo INÍCIO e não use avanço da Bolhinha nessa derrota. Mesmo em pausa, você participa de duelos iniciados pelo rival; só perde seu próximo turno de movimento.')])
    c.showPage()

    pagina(7, 'Duelo de algoritmos')
    blocos([
        ('1 · Encontre sua criatura', 'Quem iniciou o turno compra primeiro; depois o rival. Revele cartas até sair Bubble, Merge ou Quick. Se vier suporte (incluindo Cervo AVL), pode guardar um; se já tem um, escolha qual guardar e descarte o outro. Continue comprando até sair criatura. Não use um suporte recém-comprado para interromper esta compra.'),
        ('2 · Revele um Lote', 'Antes de revelar o Lote, podem usar Arvorinha; então apliquem o teto de PV das criaturas. Comprem um Lote para ambos. Usem quatro fichas com número e letra A–D, cada qual em seu tapete. A letra nunca desempata: ela só mostra a identidade da ficha.'),
        ('3 · Narrem para poder conferir', 'Executem por etapas, alternando a explicação para que o rival acompanhe. Mostrem cada comparação, troca, divisão, intercalação ou partição. Não basta entregar os números em ordem! Só abram o gabarito depois da execução. Professora ou observador pode ajudar a conferir.'),
        ('4 · Decidam sem cronômetro', 'Se apenas um errou, o outro vence, mesmo com mais comparações. Se ambos acertaram, vence o menor total de comparações do C. Mesma contagem: empate, sem dano e sem selo. Se ambos erraram, ninguém recebe selo e cada um perde 1 PV.'),
        ('5 · Aplique o resultado', 'O perdedor perde a diferença absoluta das comparações esperadas no C, mínimo 1 PV, inclusive na vitória por erro. O vencedor recebe seu selo. Aplique uma proteção antes do dano, faça o resgate de 0 PV se necessário e só depois movimentos extras. Baleia protege automaticamente; Torre é opcional. Nunca somem duas proteções nem alterem as comparações.')])
    c.showPage()

    pagina(8, 'Ana chama os Gêmeos', 'Exemplo completo · duelo 1/2 · gabarito do C')
    miniatura(c, 'Merge', 184, 249, 10)
    g.par(c, 18, 255, 150, f'Ana tira <b>Merge comum ({COMUNS["Merge"]["pv"]} PV)</b>; Beto tira <b>Bolhinha ({COMUNS["Bubble"]["pv"]} PV)</b>. Ambos tinham {e["ana_pv_antes"]} PV. Pelo teto, Ana fica com {e["ana_pv_ajustado"]} e Beto com {e["beto_pv_ajustado"]}. Revelem o Lote {e["lote"]}:', 11, 15, max_h=28)
    fichas_linha(c, m['entrada'], 18, 210, 176, 15)
    for j, evento in enumerate(m['eventos']):
        y = 188-j*18
        p, meio, r = evento['p'], evento['q'], evento['r']
        v = evento['vetor']
        divisao = evento['tipo'] == 'divisao'
        g.texto(c, 18, y+4, ('Divida ' if divisao else 'Junte ')+f'{p+1}–{r+1}', 10, 'Forte', HexColor(g.COLORS['Merge']))
        if divisao:
            fichas_linha(c, v[p:meio+1], 77, y, 54, 12)
            g.centro(c, 134, y+4, '|', 11, 'Forte', HexColor(g.COLORS['Merge']))
            fichas_linha(c, v[meio+1:r+1], 139, y, 55, 12)
        else:
            fichas_linha(c, v[p:r+1], 77, y, 117, 12)
    g.caixa(c, 18, 35, 176, 40, white, HexColor(g.COLORS['Merge']))
    g.par(c, 23, 69, 166, f'<b>Ana narra:</b> “Divido em dois pares, depois em fichas sozinhas. Intercalo os pares e junto os dois grupos já ordenados.”<br/><br/>Custo real: <b>{m["comparacoes"]} comparações</b>, {m["movimentos"]} movimentos, {m["trocas"]} trocas. Merge escreve no auxiliar e copia de volta; movimento não é sinônimo de troca.', 10, 14, max_h=33)
    c.showPage()

    pagina(9, 'Beto confia na Bolhinha', 'Exemplo completo · duelo 2/2 · gabarito do C')
    miniatura(c, 'Bubble', 184, 247, 10)
    g.par(c, 18, 255, 150, 'Beto usa o mesmo lote. Compare vizinhos <b>do fim para o começo</b>. A cada passada, o menor da parte ainda bagunçada chega ao início dela.', 11, 15, max_h=26)
    fichas_linha(c, b['entrada'], 18, 210, 176, 15)
    for j, evento in enumerate(b['eventos']):
        y = 178-j*27
        g.texto(c, 18, y+17, f'Passada {j+1} · acumulado: {evento["comparacoes"]} comparações / {evento["trocas"]} trocas', 9, 'Forte', HexColor(g.COLORS['Bubble']))
        fichas_linha(c, evento['vetor'], 18, y, 176, 13)
    g.par(c, 18, 112, 176, f'Beto termina com <b>{b["comparacoes"]} comparações</b>, {b["movimentos"]} movimentos e {b["trocas"]} trocas. Ambos executaram corretamente.<br/><br/><b>Ana vence: {e["comparacoes_ana"]} contra {e["comparacoes_beto"]} comparações.</b> Ela recebe o selo Merge. Beto perde {e["dano_beto"]} PV: fica com {e["beto_pv_depois"]}. Ana permanece com {e["ana_pv_depois"]}. A Bolhinha comum permite a Beto avançar {e["bonus_beto"]} casa, sem ativá-la. Não há revanche automática.', 11, 16, max_h=58)
    g.par(c, 18, 45, 176, '<b>Se Ana tivesse errado:</b> Beto venceria e receberia o selo Bubble. Se ambos usassem algoritmos com o mesmo número de comparações e acertassem, seria empate: ninguém perderia PV nem receberia selo.', 10, 14, max_h=22)
    c.showPage()

    pagina(10, 'Toda velocidade tem um custo')
    g.par(c, 17, 255, 176, '<b>Por que o Bubble fica atrás?</b> Com quatro fichas, esta implementação sempre faz 3 + 2 + 1 = 6 comparações, mesmo no lote já ordenado. Não tem parada antecipada. Merge faz 4 ou 5. Quick faz de 4 a 6. Portanto Bubble não vence os outros dois por menor contagem; o tempo de mãos ou do computador não decide a regra.', 10.5, 15, max_h=36)
    faixa(c, 17, 207, 176, 'Vencedores em 15 lotes · exportado pelo C', g.WINE, 9)
    g.texto(c, 20, 198, 'Algoritmo', 9, 'Forte');g.texto(c, 73, 198, 'Vitória exclusiva', 9, 'Forte');g.texto(c, 131, 198, '1º compartilhado', 9, 'Forte')
    for j, tipo in enumerate(TIPOS):
        y = 187-j*10
        g.texto(c, 20, y, tipo, 10, 'Forte', HexColor(g.COLORS[tipo]));g.texto(c, 89, y, dados['vencedores']['exclusivas'][j], 10);g.texto(c, 149, y, dados['vencedores']['compartilhadas'][j], 10)
    g.par(c, 18, 157, 176, f'Os {dados["vencedores"]["lotes_empatados"]} lotes com 1º lugar compartilhado são empates, não vitórias exclusivas. A tabela compara os três algoritmos; cada duelo real compara só as duas criaturas sorteadas.<br/><b>Bubble pode vencer se o rival errar, ou não perder quando empata.</b> Em {indice["B02"]["id"].replace("B", "L")}, Bubble × Quick dá {indice["B02"]["comparacoes"]} × {indice["Q02"]["comparacoes"]}: empate, sem selo. Balanceamento: 6 comuns, teto de 20 PV, +1 casa na derrota e Baleia que protege PV. Nenhum benefício muda o C.', 9.7, 13, max_h=40)
    g.texto(c, 18, 108, 'QUICK · O ÚLTIMO É O PIVÔ', 11, 'Forte', HexColor(g.COLORS['Quick']))
    g.par(c, 18, 102, 176, 'Para quem tem 12 anos: o pivô é um capitão. Separe os valores ≤ pivô dos maiores, coloque o capitão na posição dele e repita em cada lado. O C usa Lomuto; toda auto-troca também conta.', 9.7, 13, max_h=24)
    g.par(c, 18, 75, 176, '<br/>'.join(escape(s) for s in g.resposta(q)), 9, 12, max_h=48)
    c.showPage()

    pagina(11, 'Merge: empate com memória')
    dm, dq = indice['M04'], indice['Q04']
    g.par(c, 18, 255, 176, '<b>Para quem tem 12 anos:</b> imagine dois montinhos de figurinhas já arrumados. Compare só as duas primeiras e tire a menor. Se empatar, escolha a da esquerda. É assim que Merge mantém a história das letras.', 11, 15, max_h=29)
    exemplo_ordenacao(dm, 211, 118)
    g.par(c, 18, 65, 176, '<b>Estabilidade não é ordenar por letra.</b> Valores iguais mantêm a ordem relativa que tinham na entrada.<br/>Merge: '+g.vetor(dm['final'])+'<br/>Quick no mesmo lote: '+g.vetor(dq['final'])+'<br/><br/>Compare as letras dos valores repetidos. Quick não garante estabilidade; às vezes conserva a ordem por coincidência. Bubble, por só trocar quando é estritamente menor, também é estável.', 10, 14, max_h=42)
    c.showPage()

    pagina(12, 'Triagem: fila ou pilha?')
    d = indice['T01']
    miniatura(c, 'Triagem', 166.5, 233, 23)
    g.par(c, 18, 255, 119, '<b>Para quem tem 12 anos:</b> Fileira lembra a fila do lanche: quem chega primeiro sai primeiro. Torre lembra uma pilha de pratos: só dá para tirar o de cima. Na missão individual, siga as operações sem pular etapas.', 11, 15, max_h=42)
    g.texto(c, 18, 200, d['id']+' · entrada da fila', 11, 'Forte', HexColor(g.COLORS['Triagem']))
    fichas_linha(c, ['E'+str(v) for v in d['entrada']], 18, 179, 176, 15)
    g.par(c, 18, 168, 176, '<b>Operações pedidas:</b><br/>'+'<br/>'.join(f'{j+1}. {g.OPS[o]}' for j, o in enumerate(d['operacoes'])), 10, 14, max_h=62)
    g.par(c, 18, 97, 176, '<b>Estados reais depois de cada operação:</b><br/>'+'<br/>'.join(escape(s) for s in g.resposta(d)), 9.3, 13, max_h=66)
    c.showPage()

    pagina(13, 'AVL: gire sem perder a ordem')
    d = indice['A03']
    g.par(c, 18, 255, 176, '<b>Para quem tem 12 anos:</b> imagine uma árvore de números. Menores ficam à esquerda; maiores, à direita. Se um lado cresce demais, uma rotação equilibra a árvore sem bagunçar essa regra. Repetidos não criam um novo nó.', 11, 15, max_h=30)
    fichas_linha(c, d['entrada'], 18, 205, 176, 16)
    g.texto(c, 18, 193, d['id']+' · insira as chaves nesta ordem', 10, 'Forte', HexColor(g.COLORS['AVL']))
    for j, passo in enumerate(d['insercoes']):
        x = 44+j*61
        g.centro(c, x, 180, 'INSIRA '+str(passo['chave']), 10, 'Forte', HexColor(g.COLORS['AVL']))
        g.mini_arvore(c, passo['arvore'], x, 165, 29)
        g.par(c, x-25, 123, 50, escape(g.nome_rotacao(passo['rotacao'])), 9, 12, max_h=20)
    g.par(c, 18, 92, 176, '<b>Confira no C:</b><br/>'+'<br/>'.join(escape(s) for s in g.resposta(d)), 10, 14, max_h=43)
    g.par(c, 18, 44, 176, '<b>Quatro nomes:</b> EE → giro à direita; DD → giro à esquerda; ED → esquerda no filho, depois direita na raiz; DE → direita no filho, depois esquerda na raiz. Se já está equilibrada: nenhuma.', 9.5, 13, max_h=21)
    c.showPage()

    pagina(14, 'Encontros lendários')
    raras = [d for d in criaturas if d['raridade'].startswith('★')]
    for j, d in enumerate(raras):
        c.saveState();c.translate((26+(j % 2)*99)*mm, (153-(j//2)*97)*mm)
        carta(c, d, indice);c.restoreState()
    g.par(c, 18, 48, 176, '★ Moldura dourada + brilho arco-íris simulado para impressão comum: não é película holográfica real. Cada carta entra uma vez no baralho; seu poder vale no duelo em que saiu. O Cervo é suporte de uma utilização. <b>Nenhum poder muda o gabarito, a contagem ou o vencedor.</b>', 9.5, 13, max_h=24)
    c.showPage()

    pagina(15, 'Suporte e energia contínua')
    blocos([
        ('Um espaço de suporte por jogador', '◆ Incomum não participa da ordenação. Guarde no máximo uma carta com efeito pendente. Quando comprar outra, escolha uma e descarte a outra. Uma vez usada, descarte. No máximo um suporte usado por jogador em cada turno, incluindo o turno extra. Cartas não usadas ficam com você ao reembaralhar o monte.'),
        ('Torre · Fileira · Arvorinha', '<b>Torre:</b> protege de uma perda de PV do duelo atual; não desfaz o teto, o resultado ou o selo. Declare antes do resgate.<br/><b>Fileira:</b> ao terminar seu turno, faça um turno extra; não pode encadear outro nem cancelar pausa da Auditoria.<br/><b>Arvorinha:</b> antes do Lote, recupere 3 PV até 20; depois aplique o teto da criatura.'),
        ('PV na carta é teto, não reposição', 'Bolhinha comum/Baleia: 20. Gêmeos comuns: 16. Pivô comum: 14. Dragão e Raposa lendários: 18. Ao revelar uma criatura, sua energia passa ao menor valor entre energia atual e PV da carta. Se estava com 19 e tirou Pivô comum, ajuste para 14 antes de executar. Se estava com 8 e tirou Bolhinha, continua com 8; ela não cura.'),
        ('Por que isso ajuda o Bubble?', 'Seu teto maior preserva a energia alta que você já tinha, sem baixar para 16 ou 14. Depois disso, a perda do perdedor é exatamente a diferença do C (mínimo 1), salvo proteção. Assim separamos comparação de regra de energia. O limite global segue 20 PV.')])
    for j, tipo in enumerate(['Triagem', 'AVL', 'Bubble']):
        miniatura(c, tipo, 52+j*53, 43, 11)
    c.showPage()

    pagina(16, 'E se acontecer assim?')
    blocos([
        ('Dois iguais? Empate? Erro?', 'Duas criaturas do mesmo tipo podem duelar: os gabaritos e as comparações são iguais; se acertarem, é empate sem selo e sem dano. Um errou? O correto vence; use o dano por erro indicado para o par no JSON, igual à diferença absoluta ou 1, o que for maior. Ambos erraram: cada um perde 1 PV; sem vencedor. Resolver depois de ver o verso só serve para aprender, não recupera a vitória.'),
        ('E se discordarmos da execução?', 'Façam uma pausa e comparem as etapas, a identidade das fichas e os contadores. Final correto com partição, passada ou intercalação errada não é execução correta. Havendo dúvida impossível de resolver, a professora decide ou ambos refazem com outro Lote, sem prêmio nem dano no duelo anulado.'),
        ('Posso trocar de algoritmo ou de selo?', 'Não depois de revelar o Lote. O selo é o da criatura vencedora; só a Raposa lendária troca por outra cor. Cervo troca o selo de um desafio individual correto por qualquer cor, uma vez. O quinto selo não transporta ao Cofre. Selos já ganhos nunca são retirados.'),
        ('Qual efeito vem primeiro?', 'Suporte de cura → teto da criatura → execução → resultado e selo → proteção/dano → resgate se zerar → movimento extra. Torre/Baleia impedem dano, mas não a derrota. Não some +1 da Bolhinha a um resgate. Pausa impede seu turno de movimento, não sua participação nos duelos do rival.'),
        ('Faltaram cartas ou fichas?', 'Embaralhe só os descartes do monte esgotado. Se acabou durante uma compra, continue após reembaralhar. Há 19 criaturas: os suportes não bloqueiam a compra. Fichas repetidas são cópias físicas, não fichas extras no algoritmo. Número e etiqueta devem viajar juntos. Use um dado comum se preferir.')])
    c.showPage()

    pagina(17, 'Jogar, correr e compreender')
    blocos([
        ('Variante rápida · três descobertas', 'Antes de começar, escolham juntos três cores de selo que serão a meta de ambos. Mantenham os duelos, suportes e PV. Vence quem reunir essas cores e passar pelo INÍCIO. Para uma aula com tempo fixo: ao sinal, termine o turno da segunda pessoa; vence quem tem mais selos da meta, depois mais PV; persistindo igualdade, compartilhem a vitória.'),
        ('Variante corrida · relógio não é juiz', 'Usem ampulheta ou cronômetro apenas para sentir o ritmo. Quem termina antes pode comemorar, mas ainda precisa mostrar uma execução correta. <b>O vencedor oficial continua sendo o algoritmo com menos comparações no C</b>, ou o jogador correto se o rival errar. Rapidez das mãos nunca dá pontos, selos ou dano.'),
        ('Para quem tem 12 anos: os cinco amigos', '<b>Bubble:</b> vizinhos trocam de lugar; nesta versão, o menor vem do fim para o começo.<br/><b>Merge:</b> divida montinhos e junte sempre as menores frentes.<br/><b>Quick:</b> o capitão-pivô separa menores/iguais dos maiores.<br/><b>Triagem:</b> fila do lanche é FIFO; pilha de pratos é LIFO.<br/><b>AVL:</b> uma árvore de números gira para não pender demais.'),
        ('Primeira partida com a professora', 'Comecem com gabaritos abertos e sem premiar os resultados: expliquem L01, T01 e A03 em conjunto. Depois embaralhem e iniciem uma partida nova valendo. Registrem previsões antes de conferir: “qual fará menos comparações?” Não confundir empate de valores com empate de custo.')])
    c.showPage()

    pagina(18, 'Da mesa para o código')
    blocos([
        ('Ligação com o EP', 'Cada Lote liga valores, identidade, comparações, movimentos, estabilidade e complexidade. Triagem usa fila e pilha reais; AVL usa inserção, busca e verificação do projeto. Compare a previsão de sala com os registros do programa, sem substituir os algoritmos por regras inventadas.'),
        ('C calcula; o diagramador só mostra', '<b>tabuleiro/cartas.c</b> executa o C original e uma cópia com observadores. Valida números, letras, comparações e movimentos nas 45 ordenações, além dos desafios de estruturas. Exporta 15 Lotes, 135 confrontos e a tabela honesta em <b>dados/cartas.json</b>. O Python lê esse JSON: não implementa Bubble, Merge, Quick ou AVL.'),
        ('Como ler os números', 'Comparação: chamada do comparador de valores. Troca: chamada real de trocar, incluindo auto-troca no Quick. Movimento: atribuição/cópia contada pelo C; uma troca soma três movimentos, mas o Merge também move ao usar o auxiliar, e Quick copia o pivô. O(…) descreve crescimento geral, não mede os segundos desta partida.'),
        ('Imprimir sem surpresas', 'Use 100% / tamanho real. Cartas: 63×88 mm, 9 por A4. Duplex: virar na borda longa; teste a primeira folha. Versos têm colunas espelhadas. Sem duplex, use só frentes + gabarito por número. Tabuleiro 2×A4 é reduzido e tem faixa de cola; alinhe as marcas. Imprima duas cópias dos tapetes para duelos do mesmo tipo. Peça ajuda adulta no corte.'),
        ('Créditos e uso responsável', 'Arte fornecida para este projeto, gerada com IA; criaturas e Verídia são fictícias. Design inspirado no gênero de cartas colecionáveis, sem nomes, marcas ou layout copiado de franquias. Fontes DejaVu e licença incluídas. <b>IPT · Instituto de Pesquisas Tecnológicas</b> somente em texto, sem logotipo. Trabalho acadêmico de Estruturas de Dados e Análise de Algoritmos. Sem dados eleitorais reais. Vídeo fora desta edição.')])
    c.showPage();c.save()


def verificar(cartas):
    rel = []
    for arquivo in sorted(g.PDF.glob('*.pdf')):
        assert arquivo.stat().st_size < 40_000_000, arquivo
        with pymupdf.open(arquivo) as doc:
            doc[0].get_pixmap(matrix=pymupdf.Matrix(1.4, 1.4), alpha=False).save(g.PREVIEW/(arquivo.stem+'.png'))
            for n, pagina in enumerate(doc):
                for bloco in pagina.get_text('blocks'):
                    if len(bloco) > 6 and bloco[6] != 0:
                        continue
                    r = pymupdf.Rect(bloco[:4])
                    if arquivo.name == '02_tabuleiro_2A4.pdf':
                        clip = pymupdf.Rect(10*mm, 25*mm, 200*mm, (25+297*190/220)*mm)
                        if r.intersects(clip):
                            r &= clip
                    if r.x0 < 5*mm-.1 or r.y0 < 5*mm-.1 or r.x1 > pagina.rect.width-5*mm+.1 or r.y1 > pagina.rect.height-5*mm+.1:
                        raise ValueError(f'Texto fora da margem: {arquivo.name}, página {n+1}: {bloco}')
                for fonte in pagina.get_fonts(full=True):
                    if 'DejaVu' in fonte[3]:
                        assert doc.extract_font(fonte[0])[3], fonte
            s = f'{arquivo.name}: {len(doc)} páginas; {arquivo.stat().st_size:,} bytes; < 40 MB'
            print(s, flush=True);rel.append(s)
    (g.ROOT/'dados/verificacao_pdfs.txt').write_text('\n'.join(rel)+'\n')
    with pymupdf.open(g.PDF/'01_tabuleiro_A3.pdf') as doc:
        pix = doc[0].get_pixmap(matrix=pymupdf.Matrix(3, 3), alpha=False)
        assert pix.width >= 2400
        pix.save(g.PREVIEW/'01_tabuleiro_A3_alta.png')
        print(f'PREVIA A3 ALTA: {pix.width} × {pix.height} px', flush=True)
    extras = [('03_cartas_frente_verso', 0, 'criaturas'), ('03_cartas_frente_verso', 4, 'lendarias'),
              ('03_cartas_frente_verso', 5, 'versos_lotes'), ('09_manual_de_regras', 7, 'manual_duelo_ana'),
              ('09_manual_de_regras', 8, 'manual_duelo_beto'), ('09_manual_de_regras', 9, 'manual_tabela'),
              ('09_manual_de_regras', 12, 'manual_avl'), ('02_tabuleiro_2A4', 1, 'emenda_A4')]
    for nome, n, destino in extras:
        with pymupdf.open(g.PDF/(nome+'.pdf')) as doc:
            doc[n].get_pixmap(matrix=pymupdf.Matrix(2, 2), alpha=False).save(g.PREVIEW/(destino+'.png'))
    slots = json.loads((g.ROOT/'dados/duplex.json').read_text())
    with pymupdf.open(g.PDF/'03_cartas_frente_verso.pdf') as duplex, pymupdf.open(g.PDF/'04_cartas_so_frentes.pdf') as frentes:
        assert len(duplex) == 2*len(frentes) == 18
        for n in range(len(frentes)):
            assert frentes[n].get_text() == duplex[2*n].get_text()
            for j in range(2):
                ids = {s[4] for s in duplex[2*n+j].get_text('words') if re.fullmatch(r'[CLTAS]\d{2}', s[4])}
                assert ids == {s['id'] for s in slots if s['pagina'] == 2*n+j}, (n, j, ids)
                for d in (s for s in slots if s['pagina'] == 2*n+j):
                    par = next(s for s in slots if s['id'] == d['id'] and s['verso'] != d['verso'])
                    assert d['x']+par['x']+63 == 210 and d['y'] == par['y']
                    palavras = [s for s in duplex[d['pagina']].get_text('words') if s[4] == d['id']]
                    assert len(palavras) == 1
                    p = palavras[0]
                    assert abs(p[0]-(d['x']+4)*mm) < .15
                    assert abs(p[3]-(297-d['y']-83)*mm) < 3
    assert len(g.LADOS) == 4 and all(len(lado) == 9 for lado in g.LADOS)
    texto = f'PERCURSO: 36 casas laterais + 4 cantos = 40 posições.\nDUPLEX: {len(cartas)} cartas; 9 pares; 4 espaços vazios; versos espelhados, mesma linha, IDs conferidos (0,15 pt em X).\nFRENTES: 9 páginas iguais às frentes duplex.\nMANUAL: 18 páginas; exemplo de duelo nas páginas 8–9.\nPDFS: 10 arquivos, todos abaixo de 40 MB; texto a 5 mm das bordas; fontes DejaVu embutidas.\n'
    print(texto, end='', flush=True)
    (g.ROOT/'dados/auditoria_impressao.txt').write_text(texto)


def gerar(base, dados):
    global g, icone_original
    g = base
    for previa in g.PREVIEW.glob('*.png'):
        previa.unlink()
    preparar_artes()
    icone_original = g.icone;g.icone = miniatura
    criaturas = baralho()
    lotes = [dict(lote, tipo='Lote') for lote in dados['lotes']]
    individuais = [d for d in dados['cartas'] if d['tipo'] in ['Triagem', 'AVL', 'Sorte']]
    cartas = criaturas+lotes+individuais
    indice = {d['id']: d for d in dados['cartas']}
    indice.update({d['id']: d for d in cartas})
    (g.ROOT/'dados/baralho_impressao.json').write_text(json.dumps(cartas, indent=2, ensure_ascii=False)+'\n')
    g.tabuleiro();folhas(cartas, indice);gabaritos(cartas, indice, dados)
    g.tapetes();g.fichas();g.pecas_jogo();energia();manual(indice, dados, criaturas);verificar(cartas)
