"""Diagrama o fonte Markdown e renderiza todas as páginas para revisão."""

from html import escape
from pathlib import Path
import re

import pymupdf
from reportlab.lib import colors
from reportlab.lib.enums import TA_LEFT
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.units import mm
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (
    PageBreak, Paragraph, SimpleDocTemplate, Spacer, Table, TableStyle,
)


HERE = Path(__file__).resolve().parent
SOURCE = HERE / "relatorio_uso_ia.md"
PDF = HERE / "relatorio_uso_ia.pdf"
PREVIEW = HERE / "preview_ia"
WINE = colors.HexColor("#701d38")
INK = colors.HexColor("#30262a")
CREAM = colors.HexColor("#fffaf1")


def inline(value):
    value = escape(value)
    value = re.sub(r"`([^`]+)`", r'<font name="DejaVu" size="9">\1</font>', value)
    return re.sub(r"\*\*([^*]+)\*\*", r"<b>\1</b>", value)


def verificar_redacao(markdown):
    if re.search(r'faca tudo|bIxinhos|avores|manial|TIRAE|apsentando|explicaso', markdown, re.I):
        raise ValueError('Pedido com erro de português no relatório revisado')
    for trecho in ['Como a IA foi usada', 'Por que escolhi ser o tester', 'Transparência',
                   'Materiais de apoio', 'Declaração do aluno', 'segundo o relato do aluno',
                   'Na **etapa 1**', 'Da **etapa 2 em diante**', 'WebAssembly',
                   'gabaritos do tabuleiro são calculados pelo próprio C',
                   'Atuei como **QA (testador)**',
                   'Estou validando manualmente os códigos em C, lendo os módulos e conferindo o funcionamento com a ajuda das explicações e do guia do código.',
                   'A validação manual está em andamento.',
                   'Os testes automatizados foram escritos e executados pela IA.']:
        if trecho not in markdown:
            raise ValueError('Declaração do aluno incompleta: '+trecho)


def verificar_paginas(quantidade):
    if not 3 <= quantidade <= 5:
        raise ValueError('O relatório curto deve conter de 3 a 5 páginas')


def main():
    fonts = HERE.parent / "tabuleiro" / "fontes"
    for name, filename in [
        ("DejaVu", "DejaVuSans.ttf"),
        ("DejaVu-Bold", "DejaVuSans-Bold.ttf"),
    ]:
        path = fonts / filename
        if not path.exists():
            path = Path("/usr/share/fonts/truetype/dejavu") / filename
        pdfmetrics.registerFont(TTFont(name, str(path)))
    pdfmetrics.registerFontFamily("DejaVu", normal="DejaVu", bold="DejaVu-Bold")
    base = ParagraphStyle(
        "body", fontName="DejaVu", fontSize=10.4, leading=15.1,
        textColor=INK, spaceAfter=9, alignment=TA_LEFT,
    )
    heading = ParagraphStyle(
        "heading", parent=base, fontName="DejaVu-Bold", fontSize=21,
        leading=26, textColor=WINE, spaceAfter=17,
    )
    subheading = ParagraphStyle(
        "subheading", parent=base, fontName="DejaVu-Bold", fontSize=12,
        leading=16, textColor=WINE, spaceBefore=9, spaceAfter=7,
    )
    cover = ParagraphStyle(
        "cover", parent=heading, fontSize=29, leading=37, spaceAfter=24,
    )
    quote = ParagraphStyle(
        "quote", parent=base, leftIndent=12, rightIndent=8,
        borderColor=colors.HexColor("#c49564"), borderWidth=0.6,
        borderPadding=10, spaceBefore=8, spaceAfter=16,
    )
    cell = ParagraphStyle("cell", parent=base, fontSize=9.1, leading=12.5, spaceAfter=0)
    cell_head = ParagraphStyle(
        "cell_head", parent=cell, fontName="DejaVu-Bold", textColor=colors.white,
    )
    bullet = ParagraphStyle("bullet", parent=base, leftIndent=11, firstLineIndent=-10)
    markdown = SOURCE.read_text(encoding="utf-8")
    verificar_redacao(markdown)
    pages = markdown.split("<!-- pagina -->")
    verificar_paginas(len(pages))
    usable_width = A4[0] - 38 * mm

    def frame(canvas, document):
        canvas.saveState()
        canvas.setFillColor(CREAM)
        canvas.rect(0, 0, *A4, fill=1, stroke=0)
        canvas.setFillColor(WINE)
        canvas.rect(0, A4[1] - 12 * mm, A4[0], 12 * mm, fill=1, stroke=0)
        canvas.setFillColor(colors.white)
        canvas.setFont("DejaVu-Bold", 8)
        canvas.drawString(19 * mm, A4[1] - 7.6 * mm, "URNA LÓGICA  /  TRANSPARÊNCIA ACADÊMICA")
        canvas.setStrokeColor(colors.HexColor("#dcc6b4"))
        canvas.line(19 * mm, 17 * mm, A4[0] - 19 * mm, 17 * mm)
        canvas.setFillColor(WINE)
        canvas.setFont("DejaVu", 7.2)
        canvas.drawString(19 * mm, 12 * mm, "IPT · Instituto de Pesquisas Tecnológicas")
        canvas.drawRightString(A4[0] - 19 * mm, 12 * mm, f"{document.page:02d} / {len(pages):02d}")
        canvas.restoreState()

    story = []
    for page_number, page in enumerate(pages):
        if page_number:
            story.append(PageBreak())
        else:
            story.append(Spacer(1, 8 * mm))
        lines = page.strip().splitlines()
        i = 0
        while i < len(lines):
            line = lines[i].strip()
            if not line:
                i += 1
                continue
            if line.startswith("|"):
                rows = []
                while i < len(lines) and lines[i].strip().startswith("|"):
                    values = [v.strip() for v in lines[i].strip().strip("|").split("|")]
                    if not all(re.fullmatch(r"[: -]+", v) for v in values):
                        rows.append(values)
                    i += 1
                data = [[Paragraph(inline(v), cell_head if j == 0 else cell) for v in row]
                        for j, row in enumerate(rows)]
                ratios = [0.30, 0.70] if len(rows[0]) == 2 else [0.30, 0.35, 0.35]
                if page_number == 5:
                    ratios = [0.45, 0.29, 0.26]
                if page_number == 4:
                    ratios = [0.17, 0.40, 0.43]
                table = Table(data, colWidths=[usable_width * r for r in ratios], hAlign="LEFT")
                table.setStyle(TableStyle([
                    ("BACKGROUND", (0, 0), (-1, 0), WINE),
                    ("ROWBACKGROUNDS", (0, 1), (-1, -1), [colors.white, colors.HexColor("#f6ecdf")]),
                    ("VALIGN", (0, 0), (-1, -1), "TOP"),
                    ("LEFTPADDING", (0, 0), (-1, -1), 8),
                    ("RIGHTPADDING", (0, 0), (-1, -1), 8),
                    ("TOPPADDING", (0, 0), (-1, -1), 4 if page_number == 5 else 7),
                    ("BOTTOMPADDING", (0, 0), (-1, -1), 4 if page_number == 5 else 7),
                    ("LINEBELOW", (0, 0), (-1, 0), 0.8, WINE),
                ]))
                story.extend([table, Spacer(1, 10)])
                continue
            if line.startswith("# "):
                style, value = (cover if page_number == 0 else heading), line[2:]
            elif line.startswith("## "):
                style, value = subheading, line[3:]
            elif line.startswith("> "):
                style, value = quote, line[2:]
            elif line.startswith("- "):
                style, value = bullet, "• " + line[2:]
            else:
                style, value = base, line
            story.append(Paragraph(inline(value), style))
            i += 1

    doc = SimpleDocTemplate(
        str(PDF), pagesize=A4, leftMargin=19 * mm, rightMargin=19 * mm,
        topMargin=23 * mm, bottomMargin=24 * mm,
        title="Relatório de Uso de IA Generativa — Urna Lógica",
        author="Devin (Cognition AI) — relatório solicitado por Eriton Gonçalves",
        subject="Atribuição de produção, evidências e limites da colaboração com IA",
    )
    doc.build(story, onFirstPage=frame, onLaterPages=frame)
    PREVIEW.mkdir(exist_ok=True)
    with pymupdf.open(PDF) as pdf:
        verificar_paginas(len(pdf))
        if len(pdf) != len(pages):
            raise ValueError(f"Paginação excedeu o fonte: {len(pdf)} páginas em vez de {len(pages)}")
        print(f"PDF: {PDF.name}; {len(pdf)} páginas; {PDF.stat().st_size:,} bytes")
        for index, page in enumerate(pdf):
            width, height = (dimension * 25.4 / 72 for dimension in page.rect[2:])
            if abs(width - 210) > 0.1 or abs(height - 297) > 0.1:
                raise ValueError("Página fora do padrão A4")
            if '\ufffd' in page.get_text():
                raise ValueError('Caractere inválido no PDF')
            path = PREVIEW / f"pagina_{index + 1:02d}.png"
            pix = page.get_pixmap(matrix=pymupdf.Matrix(1.5, 1.5), alpha=False)
            pix.save(path)
            print(f"Página {index + 1:02d}: {width:.1f} × {height:.1f} mm; {pix.width} × {pix.height} px; {path.name}")
        for path in PREVIEW.glob('pagina_*.png'):
            if re.fullmatch(r'pagina_\d{2}\.png', path.name) and int(path.stem.split('_')[1]) > len(pdf):
                path.unlink()
    print("PREFLIGHT: 3–5 páginas; todas A4; todas renderizadas com PyMuPDF.")
    print('EDITORIAL: narrativa segundo o aluno; validação manual em andamento; testes automatizados atribuídos à IA.')


if __name__ == "__main__":
    main()
