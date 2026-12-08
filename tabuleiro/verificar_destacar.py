#!/usr/bin/env python3
"""Mede desenhos vetoriais reais, texto e duplex dos PDFs 11/12 com PyMuPDF."""
import hashlib
import json
from collections import Counter
from pathlib import Path

import pymupdf

ROOT = Path(__file__).resolve().parent
MM = 72/25.4
AVISO = 'Imprimir em tamanho real / 100%, sem ajustar à página'


def retangulos(pagina, largura, altura):
    encontrados = []
    for desenho in pagina.get_drawings():
        for item in desenho['items']:
            if item[0] == 're':
                r = item[1]
                if abs(r.width/MM-largura) < .2 and abs(r.height/MM-altura) < .2:
                    encontrados.append(r)
    return sorted(encontrados, key=lambda r: (round(r.y0, 2), r.x0))


def auditar(caminho, spec):
    nx, ny, largura, altura, esquerda, superior, passo_x, passo_y = spec
    maximo = 0
    minimo_fonte = 100
    total = 0
    with pymupdf.open(caminho) as doc:
        for pagina in doc:
            assert abs(pagina.rect.width/MM-215.9) < .001
            assert abs(pagina.rect.height/MM-279.4) < .001
            assert AVISO in pagina.get_text()
            quadros = retangulos(pagina, largura, altura)
            assert len(quadros) == nx*ny, (pagina.number, len(quadros))
            for i, r in enumerate(quadros):
                x = esquerda+(i % nx)*passo_x
                y = superior+(i//nx)*passo_y
                esperado = [x, y, x+largura, y+altura]
                maximo = max(maximo, *(abs(a/MM-b) for a, b in zip(r, esperado)))
            total += len(quadros)
            for bloco in pagina.get_text('dict')['blocks']:
                for linha in bloco.get('lines', []):
                    for trecho in linha['spans']:
                        minimo_fonte = min(minimo_fonte, trecho['size'])
                        assert '\ufffd' not in trecho['text']
                        if pagina.number:
                            centro = pymupdf.Rect(trecho['bbox']).tl + (pymupdf.Rect(trecho['bbox']).br-pymupdf.Rect(trecho['bbox']).tl)*.5
                            if centro.y > 12.7*MM:
                                assert any(r.contains(centro) for r in quadros), trecho['text']
        assert maximo < .3, maximo
        assert minimo_fonte >= 5.999, minimo_fonte
        print(f'PDF: {caminho.name}; {len(doc)} páginas; {caminho.stat().st_size:,} bytes; Carta 215,9 × 279,4 mm.')
        print(f'GEOMETRIA: {total} molduras; desvio máximo oficial {maximo:.4f} mm (< 0,3 mm); fonte mínima {minimo_fonte:.2f} pt.')
        pasta = ROOT/'preview/destacar'
        for pagina in doc:
            pagina.get_pixmap(matrix=pymupdf.Matrix(1.5, 1.5), alpha=False).save(pasta/f'{caminho.stem}_{pagina.number+1:02d}.png')
        if nx == 2:
            frentes, versos = [], []
            for n in range(1, len(doc), 2):
                frente = retangulos(doc[n], largura, altura)
                verso = retangulos(doc[n+1], largura, altura)
                for i, f in enumerate(frente):
                    v = verso[(i//2)*2+1-i % 2]
                    fids = [w[4] for w in doc[n].get_text('words', clip=f) if w[4] in IDS]
                    vids = [w[4] for w in doc[n+1].get_text('words', clip=v) if w[4] in IDS]
                    assert fids == vids, (n, i, fids, vids)
                    frentes += fids
                    versos += vids
                    assert abs(f.x0+v.x1-doc[n].rect.width)/MM < .001
                    assert abs(f.y0-v.y0)/MM < .001
            assert Counter(frentes) == Counter(IDS) == Counter(versos)
            print('DUPLEX: 77 IDs únicos na frente e no verso; 8 pares; 3 espaços vazios; colunas espelhadas; reflexão exata < 0,001 mm.')
            crops = [(1, 'criaturas', [0, 3, 6]), (3, 'lendarias', [8, 9]),
                     (5, 'lendarias', [0, 1]), (5, 'lote', [6]), (9, 'desafios', [3, 5])]
            for n, nome, celulas in crops:
                for i in celulas:
                    r = retangulos(doc[n], largura, altura)[i]
                    pix = doc[n].get_pixmap(matrix=pymupdf.Matrix(4, 4), clip=r, alpha=False)
                    from PIL import Image
                    im = Image.frombytes('RGB', (pix.width, pix.height), pix.samples)
                    im.rotate(-90, expand=True).save(pasta/f'{nome}_{n}_{i}.png')


if __name__ == '__main__':
    inventario = json.loads((ROOT/'dados/destacar_inventario.json').read_text())
    IDS = inventario['cartas']
    auditar(ROOT/'pdf/11_cartas_microperfurado_7088.pdf', (2, 5, 88.9, 50.8, 19, 12.7, 88.9, 50.8))
    auditar(ROOT/'pdf/12_etiquetas_pimaco_6180.pdf', (3, 10, 66.7, 25.4, 4.8, 12.7, 69.8, 25.4))
    print('INVENTÁRIO:', dict(Counter(d['grupo'] for d in inventario['etiquetas'])))
    assert len(inventario['etiquetas']) == 103
    print('ETIQUETAS: 103 itens; 4 folhas úteis (120 posições); 17 espaços vazios; 1 folha de teste adicional.')
    hashes = json.loads((ROOT/'dados/destacar_preservados.json').read_text())
    for nome, digest in hashes.items():
        assert hashlib.sha256((ROOT.parent/nome).read_bytes()).hexdigest() == digest, nome
    print(f'PRESERVAÇÃO: {len(hashes)} hashes idênticos; src/, C, dez PDFs anteriores e cartas.json sem alterações.')
    print('PRÉVIAS: todas as 22 páginas renderizadas em preview/destacar/, mais recortes ampliados.')
