#!/usr/bin/env python3
"""Gera somente os novos PDFs; lê os dados C e reaproveita a arte/ícones V2."""
import json
from html import escape

from reportlab.pdfgen import canvas
from reportlab.lib.units import mm
from reportlab.lib.colors import HexColor, white

import gerar as g
import edicao2 as e

ROOT = g.ROOT
AVISO = 'Imprimir em tamanho real / 100%, sem ajustar à página'
W, H = 215.9, 279.4
CARTAS = '11_cartas_microperfurado_7088.pdf'
ETIQUETAS = '12_etiquetas_pimaco_6180.pdf'


def preparar():
    g.fontes()
    e.g = g
    e.icone_original = g.icone
    e.ARTES.update({p.stem: p for p in (ROOT/'arte_impressao').glob('*.jpg')})
    dados = json.loads((ROOT/'dados/cartas.json').read_text())
    cartas = e.baralho() + [dict(d, tipo='Lote') for d in dados['lotes']]
    cartas += [d for d in dados['cartas'] if d['tipo'] in ['Triagem', 'AVL', 'Sorte']]
    indice = {d['id']: d for d in dados['cartas']}
    indice.update({d['id']: d for d in cartas})
    assert len(cartas) == 77 and len({d['id'] for d in cartas}) == 77
    return cartas, indice


def topo(c, legenda):
    g.centro(c, W/2, H-5, AVISO, 8, 'Forte', g.WINE)
    g.centro(c, W/2, H-9, legenda, 6.5)


def moldura(c, x, y, w, h):
    c.setStrokeColor(HexColor('#a6a6a6'))
    c.setLineWidth(.25)
    c.rect(x*mm, y*mm, w*mm, h*mm, stroke=1, fill=0)


def bloco(c, texto, topo_y, altura, size=6.5):
    return g.par(c, 2.5, topo_y, 45.8, texto, size, size*1.15, max_h=altura)


def carta(c, d, indice, verso):
    t = d['tipo']
    cor = HexColor(g.COLORS[t]) if t != 'Lote' else e.OURO
    g.caixa(c, 1.5, 1.5, 47.8, 85.9, g.CREAM, cor, 1)
    g.texto(c, 2.5, 83.5, d['id']+' · '+('GABARITO' if verso else t.upper()), 7, 'Forte', cor)
    if verso:
        if d['id'].startswith('C'):
            e.miniatura(c, t, 25.4, 55, 14)
            bloco(c, '<b>Urna Lógica</b><br/>Carta de '+t+'.<br/>Revele apenas quando a regra pedir.', 34, 25, 8)
        elif t == 'Lote':
            bloco(c, '<br/>'.join(e.linhas_lote(d, indice)), 80, 76, 6)
        else:
            bloco(c, '<br/>'.join(escape(s) for s in g.resposta(d)), 79, 75, 6.5)
        return
    if d['id'].startswith('C'):
        bloco(c, '<b>'+escape(d['nome'])+'</b>', 80, 8, 9)
        g.texto(c, 2.5, 70.5, d['raridade']+' · '+(str(d['pv'])+' PV' if d['pv'] else 'Suporte'), 6.5, 'Forte', cor)
        if t in e.TIPOS or 'LENDÁRIA' in d['raridade']:
            e.imagem(c, d['arte'], 2.5, 38, 45.8, 30)
        else:
            e.miniatura(c, t, 25.4, 53, 14)
        corpo = '<b>Poder:</b> '+escape(d['efeito'])
        if d['pv']:
            corpo = escape(d['ataque'])+'<br/><b>Fraqueza:</b> '+escape(d['fraqueza'])+'<br/><b>Resistência:</b> '+escape(d['resistencia'])+'<br/>'+corpo+'<br/>PV impresso é o teto; não repõe energia.'
        else:
            corpo += '<br/>Guarde no máximo 1 suporte. Revele outra carta até sair uma criatura Bubble, Merge ou Quick.'
        bloco(c, corpo, 35, 31, 6.5)
    elif t == 'Lote':
        for n, tipo in enumerate(e.TIPOS):
            e.miniatura(c, tipo, 9+n*16, 65, 8.4)
        entrada = indice[d['resultados'][0]]['entrada']
        for n, v in enumerate(entrada):
            x = 3+(n % 2)*23
            y = 28+(1-n//2)*15
            g.caixa(c, x, y, 21.5, 13, white, cor, 1)
            g.centro(c, x+10.75, y+4, v, 16, 'Forte', cor)
        bloco(c, 'Cada jogador usa seu algoritmo. Narrem os passos; o adversário confere o verso.<br/><b>Menos comparações vence.</b>', 23, 20, 7)
    else:
        if t != 'Sorte':
            e.miniatura(c, t, 25.4, 66, 14)
            valores = ['E'+str(v) for v in d['entrada']] if t == 'Triagem' else d['entrada']
            bloco(c, '<b>'+' · '.join(map(str, valores))+'</b>', 52, 9, 10)
        else:
            g.centro(c, 25.4, 60, '?', 30, 'Forte', cor)
        bloco(c, g.desafios(d), 41 if t != 'Sorte' else 50, 37 if t != 'Sorte' else 46, 7)


def gerar_cartas(cartas, indice):
    c = canvas.Canvas(str(ROOT/'pdf'/CARTAS), pagesize=(W*mm, H*mm))
    c.setTitle('Urna Lógica · Pimaco 7088 · frente e verso')
    for pagina in range(17):
        teste = pagina == 0
        verso = not teste and pagina % 2 == 0
        topo(c, 'TESTE OPCIONAL · papel comum · não imprimir em duplex' if teste else
             f'Pimaco 7088 · folha {(pagina+1)//2}/8 · '+('VERSO · borda longa' if verso else 'FRENTE'))
        for row in range(5):
            for col in range(2):
                # O verso é a reflexão exata da frente, inclusive os 0,1 mm
                # de assimetria causados pelo arredondamento da tabela Pimaco.
                x = 19+col*88.9 + (.1 if verso else 0)
                y = H-12.7-(row+1)*50.8
                moldura(c, x, y, 88.9, 50.8)
                if teste:
                    g.centro(c, x+44.45, y+25.4, f'{row*2+col+1} · 88,9 × 50,8 mm', 10)
                    continue
                numero = ((pagina-1)//2)*10+row*2+(1-col if verso else col)
                if numero >= len(cartas):
                    continue
                c.saveState()
                c.translate((x+88.9)*mm, y*mm)
                c.rotate(90)
                carta(c, cartas[numero], indice, verso)
                c.restoreState()
        c.showPage()
    c.save()


def inventario():
    itens = []
    for j in [1, 2]:
        itens += [dict(grupo='ficha', nome=f'{v}{letra}', detalhe=f'JOGADOR {j} · ficha', tipo='Bubble')
                  for letra in 'ABCD' for v in range(1, 10)]
        itens += [dict(grupo='evidência', nome=f'E{v}', detalhe=f'JOGADOR {j} · evidência', tipo='Triagem') for v in range(1, 7)]
        itens += [dict(grupo='selo', nome=t, detalhe=f'JOGADOR {j} · selo', tipo=t) for t in ['Bubble', 'Merge', 'Quick', 'Triagem', 'AVL']]
        itens.append(dict(grupo='energia', nome='ENERGIA', detalhe=f'JOGADOR {j}', tipo='AVL'))
        itens.append(dict(grupo='cursor', nome=f'PV · J{j}', detalhe='Cursor: mova sobre sua trilha de energia', tipo='AVL'))
    itens += [dict(grupo='peão', nome=f'PEÃO {j}', detalhe='Identificador para colar na base do peão', tipo=t)
              for j, t in enumerate(['Bubble', 'Merge', 'Quick', 'Triagem', 'AVL'], 1)]
    return itens


def gerar_etiquetas(itens):
    c = canvas.Canvas(str(ROOT/'pdf'/ETIQUETAS), pagesize=(W*mm, H*mm))
    for pagina in range(1+(len(itens)+29)//30):
        topo(c, 'Pimaco 6180 · '+('TESTE OPCIONAL · 30 contornos · papel comum' if pagina == 0 else f'adesivos · folha {pagina}/4 · só frente'))
        for i in range(30):
            x = 4.8+(i % 3)*69.8
            y = H-12.7-(i//3+1)*25.4
            moldura(c, x, y, 66.7, 25.4)
            if pagina == 0:
                g.centro(c, x+33.35, y+11, f'{i+1} · 66,7 × 25,4 mm', 8)
                continue
            n = (pagina-1)*30+i
            if n >= len(itens):
                continue
            item = itens[n]
            if item['grupo'] == 'energia':
                g.texto(c, x+2, y+20, 'ENERGIA · '+item['detalhe'], 7, 'Forte')
                for v in range(21):
                    g.centro(c, x+4+(v % 11)*5.8, y+(12 if v < 11 else 4), str(v), 8, 'Forte')
            else:
                e.miniatura(c, item['tipo'], x+10, y+13, 8.4)
                g.centro(c, x+42, y+11, item['nome'], 13, 'Forte')
                g.centro(c, x+33.35, y+3, item['detalhe'], 6)
        c.showPage()
    c.save()


def main():
    cartas, indice = preparar()
    gerar_cartas(cartas, indice)
    itens = inventario()
    gerar_etiquetas(itens)
    (ROOT/'dados/destacar_inventario.json').write_text(json.dumps(dict(cartas=[d['id'] for d in cartas], etiquetas=itens), ensure_ascii=False, indent=2)+'\n')
    print(f'GERAÇÃO: {len(cartas)} cartas; {len(itens)} etiquetas; somente PDFs 11 e 12.')


if __name__ == '__main__':
    main()
