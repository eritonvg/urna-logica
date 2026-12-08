#!/usr/bin/env python3
"""Diagrama o Markdown infantil e confere cada trecho contra src/, sem alterá-lo."""
from html import escape
from pathlib import Path
import re

import pymupdf
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import mm
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import Flowable, PageBreak, Paragraph, Preformatted, SimpleDocTemplate, Spacer

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
WINE = colors.HexColor('#701d38')
CREAM = colors.HexColor('#fffaf1')


def conferir_trechos(markdown):
    trechos = re.findall(r'```c (src/[\w.]+)\n(.*?)\n```', markdown, re.S)
    if not trechos:
        raise ValueError('Nenhum trecho C foi encontrado')
    referencias = []
    for nome, codigo in trechos:
        origem = (ROOT/nome).read_text()
        if codigo not in origem:
            raise ValueError(f'Trecho não literal: {nome}: {codigo[:65]}')
        inicio = origem[:origem.index(codigo)].count('\n')+1
        referencias.append((nome, inicio, inicio+codigo.count('\n')))
    return referencias


class Diagrama(Flowable):
    def __init__(self, nome):
        super().__init__()
        self.nome = nome
        self.width = A4[0]-38*mm
        self.height = 87 if nome != 'avl' else 106

    def draw(self):
        c = self.canv
        c.setFillColor(colors.HexColor('#f4e5d8'))
        c.roundRect(0, 2, self.width, self.height-5, 8, fill=1, stroke=0)

        def ligar(x, y, xx, yy):
            c.setStrokeColor(WINE)
            c.setLineWidth(1.3)
            c.line(x, y, xx, yy)

        def no(x, y, texto, largura=67):
            c.setFillColor(colors.white)
            c.setStrokeColor(WINE)
            c.roundRect(x-largura/2, y-12, largura, 24, 4, fill=1, stroke=1)
            c.setFillColor(WINE)
            c.setFont('InfantilBold', 9)
            c.drawCentredString(x, y-3, texto)

        def fila(valores, y=43):
            passo = min(90, (self.width-30)/len(valores))
            x0 = (self.width-(len(valores)-1)*passo)/2
            for i in range(len(valores)-1):
                ligar(x0+i*passo, y, x0+(i+1)*passo, y)
            for i, texto in enumerate(valores):
                no(x0+i*passo, y, texto, passo-9)

        nome = self.nome
        if nome == 'avl':
            ligar(100, 72, 132, 45)
            ligar(132, 45, 164, 19)
            for x, y, s in [(100, 72, '10'), (132, 45, '20'), (164, 19, '30')]:
                no(x, y, s, 33)
            ligar(340, 72, 300, 27)
            ligar(340, 72, 380, 27)
            for x, y, s in [(340, 72, '20'), (300, 27, '10'), (380, 27, '30')]:
                no(x, y, s, 33)
            c.setFont('InfantilBold', 12)
            c.drawCentredString(235, 49, 'giro →')
        elif nome in ['merge', 'bfs']:
            raiz = '7 3 9 1' if nome == 'merge' else 'início'
            a, b = ('7 3', '9 1') if nome == 'merge' else ('1 passo', '1 passo')
            ligar(244, 62, 130, 24)
            ligar(244, 62, 358, 24)
            no(244, 62, raiz, 95)
            no(130, 24, a, 95)
            no(358, 24, b, 95)
        elif nome == 'fila_pilha':
            fila(['fila: 10', '20', '30'], 60)
            fila(['topo: 30', '20', 'base: 10'], 25)
        else:
            valores = {
                'selos': ['Selo 1', 'Selo 2', 'Selo 3', 'Selo 4', 'Selo 5'],
                'fluxo': ['Menu', 'Jogar', 'Fase', 'Conferir'],
                'ordenar': ['7 3 9 1', 'ordenar', '1 3 7 9'],
                'triagem': ['Fila', 'Pilha', 'Lista', 'Lixeira'],
                'caminho': ['A', 'C', 'E', 'C', 'D', 'F'],
                'web': ['Botão', 'JavaScript', 'C / Wasm', 'Resposta'],
                'registro': ['ID', 'Zona', 'Seção', 'Horário', 'Status'],
                'bubble': ['7 3 9 1', '1 7 3 9', '1 3 7 9'],
                'quick': ['≤ pivô', 'PIVÔ', '> pivô'],
                'lista': ['2', '3', '4'],
                'dfs': ['começo', 'corredor', 'mais fundo', 'voltar'],
                'duelo': ['Ana: 5', '5 < 6', 'Beto: 6'],
            }
            if nome not in valores:
                raise ValueError(f'Diagrama desconhecido: {nome}')
            fila(valores[nome])


def inline(s):
    s = escape(s)
    s = re.sub(r'\*\*(.*?)\*\*', r'<b>\1</b>', s)
    return re.sub(r'`([^`]+)`', r'<font color="#701d38">\1</font>', s)


def main():
    for nome, arquivo in [('Infantil', 'DejaVuSans.ttf'), ('InfantilBold', 'DejaVuSans-Bold.ttf'), ('InfantilMono', 'DejaVuSansMono.ttf')]:
        pdfmetrics.registerFont(TTFont(nome, '/usr/share/fonts/truetype/dejavu/'+arquivo))
    pdfmetrics.registerFontFamily('Infantil', normal='Infantil', bold='InfantilBold')
    fonte = HERE/'explicacao_para_criancas.md'
    texto = fonte.read_text()
    referencias = iter(conferir_trechos(texto))
    paginas = texto.split('<!-- pagina -->')
    assert 15 <= len(paginas) <= 25
    corpo = ParagraphStyle('corpo', fontName='Infantil', fontSize=11.1, leading=15.6, spaceAfter=9, textColor=colors.HexColor('#30262a'))
    titulo = ParagraphStyle('titulo', parent=corpo, fontName='InfantilBold', fontSize=23, leading=29, textColor=WINE, spaceAfter=15)
    subtitulo = ParagraphStyle('subtitulo', parent=corpo, fontName='InfantilBold', fontSize=13, leading=18, textColor=WINE)
    codigo = ParagraphStyle('codigo', fontName='InfantilMono', fontSize=8, leading=10.5, backColor=colors.HexColor('#f2e9df'), borderPadding=6, spaceAfter=9)
    legenda = ParagraphStyle('legenda', parent=corpo, fontSize=8, leading=11, textColor=WINE)
    historia = []
    for numero, pagina in enumerate(paginas):
        if numero:
            historia.append(PageBreak())
        else:
            historia.append(Spacer(1, 22*mm))
        linhas = pagina.strip().splitlines()
        i = 0
        while i < len(linhas):
            linha = linhas[i]
            if not linha.strip():
                i += 1
                continue
            if linha.startswith('```c '):
                nome, inicio, fim = next(referencias)
                historia.append(Paragraph(f'Trecho real: {nome}, linhas {inicio}–{fim}.', legenda))
                i += 1
                bloco = []
                while linhas[i] != '```':
                    bloco.append(linhas[i])
                    i += 1
                historia.append(Preformatted('\n'.join(bloco), codigo, maxLineLength=94, splitChars=' ', newLineChars='  '))
            elif linha.startswith('[[figura:'):
                historia.append(Diagrama(linha[9:-2]))
                historia.append(Spacer(1, 7))
            else:
                estilo = corpo
                if linha.startswith('# '):
                    estilo, linha = titulo, linha[2:]
                elif linha.startswith('## '):
                    estilo, linha = subtitulo, linha[3:]
                elif linha.startswith('- '):
                    linha = '• '+linha[2:]
                historia.append(Paragraph(inline(linha), estilo))
            i += 1

    def fundo(c, doc):
        c.saveState()
        c.setFillColor(CREAM)
        c.rect(0, 0, *A4, fill=1, stroke=0)
        c.setFillColor(WINE)
        c.rect(0, A4[1]-12*mm, A4[0], 12*mm, fill=1, stroke=0)
        c.setFont('InfantilBold', 8)
        c.setFillColor(colors.white)
        c.drawString(19*mm, A4[1]-8*mm, 'URNA LÓGICA · APRENDER PASSO A PASSO')
        c.setFillColor(WINE)
        c.setFont('Infantil', 8)
        c.drawString(19*mm, 12*mm, 'IPT · Instituto de Pesquisas Tecnológicas')
        c.drawRightString(A4[0]-19*mm, 12*mm, f'{doc.page} / {len(paginas)}')
        c.restoreState()

    pdf = HERE/'explicacao_para_criancas.pdf'
    documento = SimpleDocTemplate(str(pdf), pagesize=A4, leftMargin=19*mm, rightMargin=19*mm, topMargin=23*mm, bottomMargin=24*mm, title='Urna Lógica — Explicação para crianças', author='Devin (Cognition AI), a pedido de Eriton Gonçalves')
    documento.build(historia, onFirstPage=fundo, onLaterPages=fundo)
    previa = HERE/'preview_criancas'
    previa.mkdir(exist_ok=True)
    with pymupdf.open(pdf) as doc:
        assert len(doc) == len(paginas), (len(doc), len(paginas))
        for i, pagina in enumerate(doc):
            assert '\ufffd' not in pagina.get_text()
            for palavra in pagina.get_text('words'):
                assert palavra[0] >= 17*mm and palavra[2] <= A4[0]-17*mm, (i, palavra)
            pagina.get_pixmap(matrix=pymupdf.Matrix(1.5, 1.5), alpha=False).save(previa/f'pagina_{i+1:02d}.png')
        print(f'PDF: {pdf.name}; {len(doc)} páginas A4; {pdf.stat().st_size:,} bytes.')
    print(f'TRECHOS: {len(conferir_trechos(texto))} citações literais; 0 divergências; arquivos e linhas conferidos.')
    print(f'PRÉVIAS: {len(paginas)} páginas renderizadas em docs/preview_criancas/.')


if __name__ == '__main__':
    main()
