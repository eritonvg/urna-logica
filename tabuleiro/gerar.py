#!/usr/bin/env python3
"""Publicação vetorial para impressão. Gabaritos são lidos do executável C.

Dependências: gcc, reportlab, pymupdf. Execute: python3 tabuleiro/gerar.py
Não modifica os módulos do jogo nem contém implementações dos algoritmos.
"""
import hashlib
import json
import re
import sys
import edicao2
import shutil
import subprocess
from pathlib import Path
from html import escape

import pymupdf
from reportlab.pdfgen import canvas
from reportlab.lib.colors import HexColor, Color, white
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import Paragraph
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.units import mm

ROOT = Path(__file__).resolve().parent
REPO = ROOT.parent
PDF = ROOT / 'pdf'
PREVIEW = ROOT / 'preview'
INK, WINE, RED, CREAM, LINE = map(HexColor, ['#3e1820', '#5a0f1a', '#c8102e', '#fff6f0', '#dcc8ce'])
COLORS = dict(Bubble='#9b5909', Merge='#245c83', Quick='#b11735', Triagem='#704381', AVL='#28624b', Sorte='#7e5b0c', Auditoria='#555c70', Inicio='#5a0f1a')
ROT = ['simples à direita (EE)', 'simples à esquerda (DD)', 'dupla esquerda-direita (ED)', 'dupla direita-esquerda (DE)']
OPS = {1:'Desenfileire e empilhe', 2:'Desempilhe para a saída', 3:'Desenfileire para a saída', 4:'Desempilhe e enfileire no fim'}
RUAS = {
    'Bubble':['Av. das Bolhas','Rua dos Vizinhos','Largo da Troca','Vila da Passada','Rua do Menor','Alameda Bolha'],
    'Merge':['Rua da Intercalação','Av. dos Pares','Praça dos Montinhos','Rua da Divisão','Alameda Estável','Largo da Junção'],
    'Quick':['Praça do Pivô','Rua da Partição','Av. do Capitão','Largo de Lomuto','Rua do Último','Alameda Quick'],
    'Triagem':['Travessa da Pilha','Rua da Fila','Praça das Pistas','Av. da Evidência','Largo do Topo','Rua da Saída'],
    'AVL':['Alameda AVL','Rua do Equilíbrio','Praça da Raiz','Av. dos Ramos','Rua do Giro','Largo da Árvore']}
LADOS = [
    ['Bubble','Sorte','Merge','Quick','Triagem','Auditoria','AVL','Bubble','Merge'],
    ['Quick','Triagem','AVL','Sorte','Bubble','Merge','Auditoria','Quick','Triagem'],
    ['AVL','Bubble','Sorte','Merge','Quick','Triagem','Auditoria','AVL','Bubble'],
    ['Merge','Quick','Triagem','Sorte','AVL','Bubble','Merge','Quick','Triagem']]


def nome_rua(d):
    if d['tipo']=='Sorte':return 'Urna da Sorte'
    return RUAS[d['tipo']][(int(d['id'][1:])-1)%len(RUAS[d['tipo']])]


def preparar_dados():
    """Injeta apenas observadores numa cópia do C; original também é linkado."""
    for p in [PDF, PREVIEW, ROOT/'build', ROOT/'dados', ROOT/'fontes']:
        p.mkdir(parents=True, exist_ok=True)
    fonte = (REPO/'src/ordenacao.c').read_text()
    codigo = fonte
    patches = [
        ('m->movimentos += 3;', 'm->movimentos += 3;\n    tab_troca(a,b);'),
        ('for (i = 0; i < n - 1; i++)\n        for', 'for (i = 0; i < n - 1; i++) {\n        for'),
        ('    free(tmp);\n    terminar(m, inicio);', '        tab_evento("passada",v,i,i,n-1,NULL,m);\n    }\n    free(tmp);\n    terminar(m, inicio);'),
        ('int q = p + (r - p) / 2;', 'int q = p + (r - p) / 2;\n        tab_evento("divisao",v,p,q,r,NULL,m);'),
        ('intercalar(v, aux, p, q, r, bytes, cmp, ctx, m);', 'intercalar(v, aux, p, q, r, bytes, cmp, ctx, m);\n        tab_evento("intercalacao",v,p,q,r,NULL,m);'),
        ('    return i + 1;', '    tab_evento("particao",v,p,i+1,r,pivo,m);\n    return i + 1;'),
    ]
    for antes, depois in patches:
        if antes not in codigo:
            raise RuntimeError('Fonte C mudou; revisar ponto de observação: '+antes)
        codigo = codigo.replace(antes, depois, 1)
    nomes = ['bubble_sort','merge_sort','quick_sort','comparar_registros','ordenar_registros','esta_ordenado','conferir_integridade']
    prefixo = '#include "instrumentacao.h"\n' + ''.join(f'#define {n} tab_{n}\n' for n in nomes)
    instrumentado = ROOT/'build/ordenacao_observada.c'
    instrumentado.write_text(prefixo+codigo)
    cmd = ['gcc','-Wall','-Wextra','-std=c99','-pedantic','-Isrc','-Itabuleiro',
           'tabuleiro/cartas.c','tabuleiro/build/ordenacao_observada.c','src/ordenacao.c',
           'src/registro.c','src/aleatorio.c','src/avl.c','src/fila.c','src/pilha.c',
           '-o','tabuleiro/build/cartas']
    print('COMPILAR:', ' '.join(cmd), flush=True)
    compilacao = subprocess.run(cmd, cwd=REPO, text=True, capture_output=True, check=True)
    if compilacao.stdout or compilacao.stderr:
        raise RuntimeError('A compilação deve ser silenciosa: '+compilacao.stdout+compilacao.stderr)
    print('GCC: compilação concluída, 0 avisos.', flush=True)
    for args in [[], [str(ROOT/'cartas.c'/'saida.json')]]:
        invalido = subprocess.run([str(ROOT/'build/cartas'), *args], text=True, capture_output=True)
        assert invalido.returncode == 2 and 'Uso: cartas saida.json' in invalido.stderr
    print('ENTRADAS INVALIDAS: sem argumento e destino inválido recusados (código 2).', flush=True)
    resultado = subprocess.run([str(ROOT/'build/cartas'), str(ROOT/'dados/cartas.json')], text=True, capture_output=True, check=True)
    print(resultado.stdout, end='', flush=True)
    dados = json.loads((ROOT/'dados/cartas.json').read_text())
    assert dados['falhas'] == 0 and dados['validadas'] == 69 and len(dados['cartas']) == 81
    (ROOT/'dados/proveniencia.json').write_text(json.dumps({
        'fonte':'src/ordenacao.c','sha256':hashlib.sha256(fonte.encode()).hexdigest(),
        'observacao':'Somente callbacks de passada, divisão, intercalação, partição e troca; comparação e movimentos idênticos ao original.',
        'comando':cmd,'validacao':resultado.stdout},ensure_ascii=False,indent=2)+'\n')
    assert len(dados['lotes']) == 15
    return dados


def fontes():
    for nome, arquivo in [('Texto','DejaVuSans.ttf'),('Forte','DejaVuSans-Bold.ttf'),('Titulo','DejaVuSerif-Bold.ttf')]:
        destino=ROOT/'fontes'/arquivo
        if not destino.exists():
            shutil.copyfile('/usr/share/fonts/truetype/dejavu/'+arquivo,destino)
        pdfmetrics.registerFont(TTFont(nome,str(destino)))
    if not (ROOT/'fontes/LICENCA-DejaVu.txt').exists():
        shutil.copyfile('/usr/share/doc/fonts-dejavu-core/copyright',ROOT/'fontes/LICENCA-DejaVu.txt')


def texto(c,x,y,s,size=10,font='Texto',color=INK):
    c.setFont(font,size); c.setFillColor(color); c.drawString(x*mm,y*mm,str(s))


def centro(c,x,y,s,size=10,font='Texto',color=INK):
    c.setFont(font,size); c.setFillColor(color); c.drawCentredString(x*mm,y*mm,str(s))


def caixa(c,x,y,w,h,fill=white,border=LINE,r=3):
    c.setFillColor(fill); c.setStrokeColor(border); c.setLineWidth(.6)
    c.roundRect(x*mm,y*mm,w*mm,h*mm,r*mm,fill=1,stroke=1)


def linha(c,x1,y1,x2,y2,color=LINE,width=1):
    c.setStrokeColor(color); c.setLineWidth(width); c.line(x1*mm,y1*mm,x2*mm,y2*mm)


def par(c,x,top,w,s,size=10,leading=None,color=INK,font='Texto',max_h=None):
    estilo=ParagraphStyle('p',fontName=font,fontSize=size,leading=leading or size*1.4,textColor=color,spaceAfter=0)
    p=Paragraph(s,estilo); _,h=p.wrap(w*mm,1000*mm)
    if max_h is not None and h>max_h*mm:
        raise ValueError(f'Texto excede caixa ({h/mm:.1f} > {max_h} mm): {s[:100]}')
    p.drawOn(c,x*mm,top*mm-h)
    return h/mm


def pagina(c,w,h,kicker,titulo,n=None):
    c.setFillColor(CREAM); c.rect(5*mm,5*mm,(w-10)*mm,(h-10)*mm,fill=1,stroke=0)
    c.setStrokeColor(WINE);c.setLineWidth(.7);c.rect(8*mm,18*mm,(w-16)*mm,(h-26)*mm,fill=0,stroke=1)
    c.setFillColor(WINE);c.rect(8*mm,(h-19)*mm,(w-16)*mm,11*mm,fill=1,stroke=0)
    texto(c,12,h-14,kicker.upper(),8,'Forte',white)
    texto(c,12,h-28,titulo,23,'Titulo',WINE)
    linha(c,12,14,w-12,14)
    texto(c,12,9,'IPT · Instituto de Pesquisas Tecnológicas',6.7,'Texto',WINE)
    if n is not None:
        c.setFont('Texto',6.7); c.drawRightString((w-12)*mm,9*mm,str(n))


def novo(nome,w=210,h=297):
    c=canvas.Canvas(str(PDF/nome),pagesize=(w*mm,h*mm),pageCompression=1)
    c.setTitle('Urna Lógica · '+nome[3:-4].replace('_',' ')); c.setAuthor('Urna Lógica · Trabalho acadêmico IPT')
    return c


def icone(c,tipo,x,y,t=7):
    """Ícones próprios, vetoriais; nenhuma marca gráfica externa."""
    cor=HexColor(COLORS[tipo]); c.setStrokeColor(cor); c.setFillColor(cor); c.setLineWidth(1.5)
    if tipo=='Bubble':
        for dx,dy,raio in [(-2,0,2),(2,2,1.5),(2,-2,1)]: c.circle((x+dx)*mm,(y+dy)*mm,raio*mm,stroke=1,fill=0)
    elif tipo in ['Merge','AVL']:
        linha(c,x,y+3,x-3,y-2,cor); linha(c,x,y+3,x+3,y-2,cor)
        for dx,dy in [(0,3),(-3,-2),(3,-2)]: c.circle((x+dx)*mm,(y+dy)*mm,1.3*mm,stroke=1,fill=1)
        if tipo=='Merge': linha(c,x-3,y-2,x,y-4,cor); linha(c,x+3,y-2,x,y-4,cor)
    elif tipo=='Quick':
        centro(c,x,y-2,'≤ | >',10,'Forte',cor)
    elif tipo=='Triagem':
        for i in range(3): c.rect((x-4+i*3)*mm,(y-3)*mm,2.4*mm,2.4*mm,fill=0)
        linha(c,x-4,y+2,x+4,y+2,cor)
    elif tipo=='Sorte': centro(c,x,y-3,'★',15,'Forte',cor)
    elif tipo=='Auditoria':
        c.circle(x*mm,y*mm,2.7*mm,stroke=1,fill=0); linha(c,x+2,y-2,x+5,y-5,cor,2)
    else: centro(c,x,y-2,'▶',13,'Forte',cor)


def vetor(v):
    return '[ '+' · '.join(str(x) for x in v)+' ]'


def nome_rotacao(r): return 'nenhuma' if r<0 else ROT[r]


def desafios(d):
    t=d['tipo']
    if t=='Bubble': return 'Compare vizinhos <b>da direita para a esquerda</b>. Troque só se o da direita for menor. Faça as 3 passadas. Diga os vetores, comparações e trocas.'
    if t=='Merge': return 'Divida ao meio até ficar com uma ficha por grupo. Intercale as duplas e depois os quatro. Mostre as divisões e conte comparações. No empate, escolha a ficha da esquerda.'
    if t=='Quick': return 'Use o <b>último elemento como pivô</b>. Varra da esquerda para a direita: valores ≤ pivô vão à esquerda. Ponha o pivô no lugar e repita nos grupos. Mostre partições e conte trocas.'
    if t=='Triagem': return '<br/>'.join(f'{i+1}. {OPS[o]}.' for i,o in enumerate(d['operacoes']))+'<br/><b>Diga a saída e o estado final.</b>'
    if t=='AVL': return 'Insira as chaves na ordem mostrada. A cada inserção, verifique se precisa de giro. <b>Qual rotação ocorreu? Qual a raiz e a árvore final?</b> Chave repetida não cria outro nó.'
    return escape(d['texto'])


def resposta(d):
    t=d['tipo']; linhas=[]
    if t in ['Bubble','Merge','Quick']:
        for e in d['eventos']:
            p,q,r=e['p'],e['q'],e['r']
            if e['tipo']=='passada': linhas.append(f'Passada {p+1}: {vetor(e["vetor"])}')
            elif e['tipo']=='divisao':
                linhas.append(f'Divida {vetor(e["vetor"][p:r+1])} em {vetor(e["vetor"][p:q+1])} e {vetor(e["vetor"][q+1:r+1])}.')
            elif e['tipo']=='intercalacao': linhas.append(f'Junte posições {p+1}–{r+1}: {vetor(e["vetor"][p:r+1])}.')
            else: linhas.append(f'Pivô {e["pivo"]} → posição {q+1}: {vetor(e["vetor"])}. Trocas acumuladas: {e["trocas"]}.')
        linhas += [f'Final: {vetor(d["final"])}',f'{d["comparacoes"]} comparações · {d["trocas"]} trocas · {d["movimentos"]} movimentos.']
        if t=='Quick': linhas.append(f'Inclui {d["auto_trocas"]} auto-trocas. Cópia do pivô não é troca. Quick não garante estabilidade.')
        else: linhas.append('Estável: fichas de mesmo valor mantêm a ordem das letras.')
    elif t=='Triagem':
        for i,p in enumerate(d['passos']):
            estado=lambda k:'['+' '.join(str(v) for v in p[k])+']'
            linhas.append(f'{i+1}. F {estado("fila")}  P {estado("pilha_base_topo")}  S {estado("saida")}')
        linhas.append('F = fila, frente à esquerda. P = pilha, base à esquerda e topo à direita. S = saída. Números representam evidências E1–E6.')
    elif t=='AVL':
        for p in d['insercoes']: linhas.append(f'Insira {p["chave"]}: '+('já existe, não duplica.' if p['repetida'] else nome_rotacao(p['rotacao'])+'.'))
        linhas.append('Árvore: '+arvore_texto(d['arvore'])+'.')
        linhas.append('Notação: raiz(esquerda; direita). O ponto significa vazio.')
    else: linhas=[d['texto'],'Resolva o efeito uma vez e devolva a carta ao fim do monte. Não concede selo.']
    return linhas


def arvore_texto(a):
    if a is None:return '·'
    if not a['esq'] and not a['dir']:return str(a['chave'])
    return f'{a["chave"]}({arvore_texto(a["esq"])}; {arvore_texto(a["dir"])})'


def mini_arvore(c,a,x,y,largura=35,nivel=0):
    if a is None:return
    for lado,dx in [('esq',-largura/2),('dir',largura/2)]:
        if a[lado]:
            linha(c,x,y,x+dx,y-15,HexColor(COLORS['AVL']))
            mini_arvore(c,a[lado],x+dx,y-15,largura/2,nivel+1)
    c.setFillColor(white); c.setStrokeColor(HexColor(COLORS['AVL'])); c.circle(x*mm,y*mm,4*mm,fill=1,stroke=1)
    centro(c,x,y-1.3,a['chave'],8,'Forte')


def desenho_tabuleiro(c):
    x0,y0,lado,canto=72,11,276,36
    passo=(lado-2*canto)/9
    c.setFillColor(CREAM);c.setStrokeColor(WINE);c.setLineWidth(1.8)
    c.rect(x0*mm,y0*mm,lado*mm,lado*mm,fill=1,stroke=1)
    if globals().get('ARTE_CIDADE'):
        c.drawImage(str(ARTE_CIDADE),(x0+canto)*mm,(y0+canto)*mm,(lado-2*canto)*mm,(lado-2*canto)*mm)
    usados={t:0 for t in RUAS}
    for l,tipos in enumerate(LADOS):
        for j,t in enumerate(tipos):
            c.saveState()
            if l==0:c.translate((x0+lado-canto-(j+1)*passo)*mm,y0*mm)
            elif l==1:c.translate(x0*mm,(y0+canto+(j+1)*passo)*mm);c.rotate(270)
            elif l==2:c.translate((x0+canto+(j+1)*passo)*mm,(y0+lado)*mm);c.rotate(180)
            else:c.translate((x0+lado)*mm,(y0+lado-canto-(j+1)*passo)*mm);c.rotate(90)
            cor=HexColor(COLORS[t]);c.setFillColor(white);c.setStrokeColor(WINE);c.setLineWidth(.7)
            c.rect(0,0,passo*mm,canto*mm,fill=1,stroke=1)
            c.setFillColor(cor);c.rect(0,30*mm,passo*mm,6*mm,fill=1,stroke=0)
            centro(c,passo/2,32,f'{l*10+j+1:02d} · '+t.upper(),5.5,'Forte',white)
            if t in RUAS:
                nome=RUAS[t][usados[t]%len(RUAS[t])];usados[t]+=1
                par(c,1.2,28,passo-2.4,escape(nome),6.6,7.8,max_h=10)
                icone(c,t,passo/2,13)
                centro(c,passo/2,3.3,('ARENA: ' if t in ['Bubble','Merge','Quick'] else 'Desafio: ')+t,5.4,'Forte',cor)
            else:
                centro(c,passo/2,24,'URNA DA SORTE' if t=='Sorte' else 'AUDITORIA',5.4,'Forte',cor)
                if t=='Sorte':centro(c,passo/2,11,'?',29,'Titulo',cor)
                else:icone(c,t,passo/2,15)
                centro(c,passo/2,3.3,'Compre 1 carta' if t=='Sorte' else 'Role outro dado',5.2,'Forte',cor)
            c.restoreState()
    cantos=[(x0+lado-canto,y0,'00','INÍCIO','passe aqui com 5 selos','Inicio'),
            (x0,y0,'10','AUDITORIA','só ao parar: role o dado','Auditoria'),
            (x0,y0+lado-canto,'20','PRAÇA DA URNA','descanso · nada acontece','Sorte'),
            (x0+lado-canto,y0+lado-canto,'30','VÁ PARA A','AUDITORIA · casa 10','Auditoria')]
    for x,y,n,t,sub,icone_tipo in cantos:
        c.setFillColor(HexColor('#f3dfe3'));c.setStrokeColor(WINE);c.setLineWidth(1)
        c.rect(x*mm,y*mm,canto*mm,canto*mm,fill=1,stroke=1)
        texto(c,x+2,y+31,n,6,'Forte');centro(c,x+18,y+25,t,8,'Forte',WINE)
        if n=='00':centro(c,x+18,y+11,'←',34,'Forte',RED)
        elif n=='30':centro(c,x+18,y+11,'↙',29,'Forte',RED)
        elif n=='20':
            caixa(c,x+12,y+11,12,9,white,WINE,1);linha(c,x+12,y+21,x+24,y+21,WINE,2)
            centro(c,x+18,y+13,'?',11,'Forte',RED)
        else:
            icone(c,icone_tipo,x+18,y+16)
            for dx in [10,14,18,22,26]:linha(c,x+dx,y+7,x+dx,y+11,WINE,.7)
        centro(c,x+18,y+3,sub,5.2,'Forte')
    for row in range(2):
        for i,t in enumerate(['Bubble','Merge','Quick'] if row==0 else ['Triagem','AVL','Sorte']):
            x=116+i*64;y=197 if row==0 else 70;cor=HexColor(COLORS[t])
            c.saveState();c.setDash(3,2);caixa(c,x,y,60,39,Color(1,1,1,alpha=.88),cor,0);c.restoreState()
            icone(c,t,x+30,y+24) if t!='Sorte' else centro(c,x+30,y+19,'?',24,'Titulo',cor)
            rotulo={'Bubble':'ALGORITMOS','Merge':'LOTES','Quick':'DESCARTES','Triagem':'TRIAGEM','AVL':'AVL','Sorte':'SORTE'}[t]
            centro(c,x+30,y+10,'MONTE '+rotulo,8,'Forte',cor)
            centro(c,x+30,y+4,'guia reduzida · organize por tipo',5.5)
    c.saveState();c.translate(210*mm,158*mm);c.rotate(14)
    caixa(c,-88,-11,176,25,WINE,WINE,0)
    centro(c,0,-3,'URNA LÓGICA',32,'Titulo',white);c.restoreState()
    caixa(c,155,121,110,9,CREAM,WINE,1);centro(c,210,124,'COFRE DE VERIFICAÇÃO',12,'Forte',WINE)
    caixa(c,115,47,190,20,CREAM,LINE,1)
    for i,t in enumerate(['Bubble','Merge','Quick','Triagem','AVL']):
        x=138+i*36;c.setStrokeColor(HexColor(COLORS[t]));c.setFillColor(white)
        c.circle(x*mm,58*mm,6.5*mm,stroke=1,fill=1);centro(c,x,56,t[0] if t!='Triagem' else 'T',8,'Forte',HexColor(COLORS[t]))
    centro(c,210,48,'5 selos diferentes → passe no INÍCIO → abra o cofre',6.4,'Forte')
    caixa(c,120,239,180,8,CREAM,LINE,1);centro(c,210,242,'VERÍDIA · 36 CASAS LATERAIS + 4 CANTOS · SENTIDO HORÁRIO',6.2,'Forte')


def tabuleiro():
    c=novo('01_tabuleiro_A3.pdf',420,297);desenho_tabuleiro(c)
    texto(c,10,267,'EDIÇÃO DE MESA',8,'Forte',RED)
    texto(c,10,254,'Verídia',18,'Titulo',WINE)
    par(c,10,241,52,'2 detetives<br/>1 dado<br/>5 descobertas',11,18)
    par(c,10,194,52,'<b>Duelo nas Arenas</b><br/>Casas Bubble, Merge e Quick: os dois tiram criaturas e ordenam o mesmo lote.<br/><br/>Menos comparações vence. Métricas reais do C!<br/><br/>Triagem e AVL: desafios individuais.',8.5,12)
    par(c,10,115,52,'<b>IPT</b><br/>Instituto de Pesquisas Tecnológicas<br/><br/>Trabalho acadêmico.<br/>Verídia é fictícia.<br/>Sem compra de ruas ou dinheiro.',8,12)
    par(c,358,265,51,'<b>GUIA DOS CANTOS</b><br/><br/><b>INÍCIO</b><br/>Passe com os 5 selos para vencer.<br/><br/><b>AUDITORIA</b><br/>1–3: perde o próximo turno.<br/>4–6: avança 2.<br/><br/><b>PRAÇA DA URNA</b><br/>Descanse; sem efeito.<br/><br/><b>VÁ PARA A AUDITORIA</b><br/>Vá direto à casa 10 e perca o próximo turno. Não passe pelo INÍCIO.',8,12)
    par(c,358,105,51,'<b>ENERGIA DE AUDITORIA</b><br/>Comece com 20 PV. Ao chegar a 0: vá à Auditoria, recupere 10 e perca o próximo turno.<br/><br/>Guias centrais reduzidas: montes podem ficar ao lado.<br/><br/>Selos são pessoais. Efeitos extras não ativam casas.',7.5,11)
    c.showPage(); c.save()
    # Cada recorte tem 220 mm e 20 mm de sobreposição, reduzido a 190 mm.
    origem=pymupdf.open(PDF/'01_tabuleiro_A3.pdf'); saida=pymupdf.open()
    for i,xx in enumerate([0,200]):
        p=saida.new_page(width=210*mm,height=297*mm)
        p.show_pdf_page(pymupdf.Rect(10*mm,25*mm,200*mm,(25+297*190/220)*mm),origem,0,
                        clip=pymupdf.Rect(xx*mm,0,(xx+220)*mm,297*mm))
    tmp=ROOT/'build/emenda.pdf'; saida.save(tmp); saida.close(); origem.close()
    overlay=novo('02_tabuleiro_2A4.pdf')
    for i in range(2):
        texto(overlay,10,287,f'FOLHA {i+1}/2 · '+('ESQUERDA' if i==0 else 'DIREITA'),10,'Forte',WINE)
        texto(overlay,10,18,'Imprima 100%. Sobreponha os losangos. Faixa comum: 17,3 mm.',7)
        texto(overlay,10,11,'Recorte a margem direita da folha 1; cole a faixa esquerda da folha 2 por baixo.',6.5)
        mx=10+(210-i*200)*190/220
        for yy in [24,282.5]: centro(overlay,mx,yy,'◆',7,'Forte',RED)
        overlay.showPage()
    overlay.save()
    base=pymupdf.open(tmp); over=pymupdf.open(PDF/'02_tabuleiro_2A4.pdf')
    for i in range(2):base[i].show_pdf_page(base[i].rect,over,i,overlay=True)
    over.close(); base.save(PDF/'02_tabuleiro_2A4.pdf'); base.close()


def card(c,d,x,y,verso=False):
    cor=HexColor(COLORS[d['tipo']]); caixa(c,x+1,y+1,61,86,white,WINE,0)
    c.setFillColor(cor);c.rect((x+3)*mm,(y+72)*mm,57*mm,13*mm,fill=1,stroke=0)
    texto(c,x+5,y+80,nome_rua(d),8.2,'Forte',white)
    texto(c,x+5,y+74,d['id']+' · '+d['tipo'].upper()+(' · GABARITO' if verso else ''),6.6,'Forte',white)
    if verso:
        conteudo='<br/>'.join(escape(t) for t in resposta(d))
        # O tamanho mínimo é verificado; nunca se corta texto silenciosamente.
        size=8.1
        while True:
            estilo=ParagraphStyle('c',fontName='Texto',fontSize=size,leading=size*1.22,textColor=INK)
            p=Paragraph(conteudo,estilo); _,h=p.wrap(53*mm,1000*mm)
            if h<=62*mm:break
            size-=.2
            if size<7:raise ValueError('Verso não cabe: '+d['id'])
        p.drawOn(c,(x+5)*mm,(y+69)*mm-h)
    else:
        top=y+67
        if d['tipo']=='Sorte':
            centro(c,x+31.5,y+50,'?',39,'Titulo',cor);top=y+39
        if 'entrada' in d:
            texto(c,x+5,top,'FRENTE DA FILA →' if d['tipo']=='Triagem' else 'COMECE ASSIM:',7,'Forte',cor)
            if d['tipo'] in ['AVL','Triagem']:v=[('E'+str(a)) if d['tipo']=='Triagem' else str(a) for a in d['entrada']]
            else:v=d['entrada']
            for i,a in enumerate(v):
                caixa(c,x+5+i*13.3,top-14,11.7,10,CREAM,LINE,1.7);centro(c,x+10.85+i*13.3,top-10.5,a,10,'Forte')
            top-=19
        par(c,x+5,top,53,desafios(d),8.6,11,max_h=top-y-9)
    linha(c,x+4,y+8,x+59,y+8,WINE,.5)
    texto(c,x+5,y+4,'IPT · Instituto de Pesquisas Tecnológicas',5.1,'Texto',WINE)


def folhas_cartas(cartas):
    duplex=novo('03_cartas_frente_verso.pdf'); frente=novo('04_cartas_so_frentes.pdf')
    for folha in range(9):
        lote=cartas[folha*9:folha*9+9]
        for c in [duplex,frente]:
            texto(c,10.5,287,f'FRENTE {folha+1}/9 · corte nas linhas · tamanho real 63 × 88 mm',6.5,'Forte')
            for j,d in enumerate(lote):card(c,d,10.5+(j%3)*63,16.5+(2-j//3)*88)
            marcas(c);c.showPage()
        texto(duplex,10.5,287,f'VERSO {folha+1}/9 · colunas espelhadas · virar na borda longa',6.5,'Forte')
        for j,d in enumerate(lote):card(duplex,d,10.5+(2-j%3)*63,16.5+(2-j//3)*88,True)
        marcas(duplex);duplex.showPage()
    duplex.save();frente.save()
    c=novo('05_gabarito_por_numero.pdf')
    for pag in range(14):
        pagina(c,210,297,'Professora e adversário · respostas calculadas em C','Central de conferência',f'{pag+1}/14')
        for j,d in enumerate(cartas[pag*6:pag*6+6]):
            x=12+(j%2)*95;y=22+(2-j//2)*77
            caixa(c,x,y,91,73,white,LINE)
            texto(c,x+4,y+66,d['id']+' · '+d['tipo'],11,'Forte',HexColor(COLORS[d['tipo']]))
            conteudo='<br/>'.join(escape(t) for t in resposta(d))
            par(c,x+4,y+61,83,conteudo,8.1,10.2,max_h=58)
        c.showPage()
    c.save()


def marcas(c):
    c.setStrokeColor(LINE);c.setLineWidth(.4);c.setDash(2,2)
    for x in [10.5,73.5,136.5,199.5]:c.line(x*mm,16.5*mm,x*mm,280.5*mm)
    for y in [16.5,104.5,192.5,280.5]:c.line(10.5*mm,y*mm,199.5*mm,y*mm)
    c.setDash()
    texto(c,10.5,8,'Teste uma folha antes do lote. Impressão em 100% / tamanho real; sem ajustar à página.',6)


def quatro(c,x,y,w=176,h=24,labels=None):
    for i in range(4):
        caixa(c,x+i*w/4,y,w/4-3,h,white,LINE,3)
        texto(c,x+3+i*w/4,y+h-5,str(i+1),7,'Forte',RED)
        if labels:centro(c,x+w/8-1.5+i*w/4,y+h/2-2,labels[i],14,'Forte')


def tapetes():
    c=novo('06_tapetes_dos_algoritmos.pdf')
    descricoes={
        'Bubble':('Bolhas que empurram o menor','Como cartas na mão: compare dois vizinhos. Nesta variante, caminhe do fim para o começo. O menor de cada rodada chega ao início da parte ainda bagunçada.'),
        'Merge':('Dividir para juntar','Como juntar dois montinhos de figurinhas já arrumados: escolha sempre a menor ficha da frente. No empate, escolha a da esquerda, preservando as letras.'),
        'Quick':('O pivô organiza a turma','Como um capitão separando a equipe: o pivô é a última ficha. As fichas menores ou iguais ficam à esquerda; as maiores ficam à direita. Depois faça o mesmo em cada grupo.'),
        'Triagem':('Fila do lanche e pilha de pratos','Fila: quem entra primeiro sai primeiro. Pilha: o último prato colocado é o primeiro a sair. Só tire da frente da fila ou do topo da pilha.'),
        'AVL':('Uma árvore que busca equilíbrio','Como uma árvore de brinquedo: números menores vão à esquerda; maiores, à direita. Se a diferença de alturas chegar a 2, faça o giro indicado. Chave repetida não ganha novo nó.')}
    for n,t in enumerate(['Bubble','Merge','Quick','Triagem','AVL']):
        pagina(c,210,297,t+' · tapete de investigação',descricoes[t][0],n+1)
        par(c,14,258,182,descricoes[t][1],11,max_h=35)
        if t=='Bubble':
            quatro(c,17,179);centro(c,105,211,'Compare vizinhos: 4 com 3 → 3 com 2 → 2 com 1',9,'Forte')
            for x in [57,102,147]:centro(c,x,170,'←',23,'Forte',HexColor(COLORS[t]))
            for i,s in enumerate(['Passada 1: 3 comparações; fixe a posição 1.','Passada 2: 2 comparações; fixe a posição 2.','Passada 3: 1 comparação; fixe a posição 3.']):
                texto(c,18,148-i*14,s,10)
            caixa(c,17,52,176,41,CREAM,LINE);par(c,23,85,164,'<b>Fale em voz alta</b><br/>“Comparo 7 com 3. O 3 é menor: troco as fichas.”<br/>Sempre são 6 comparações para quatro fichas, mesmo já ordenadas.',11,max_h=34)
        elif t=='Merge':
            ys=[213,178,143,108,73]
            for row,(qtde,tam) in enumerate([(1,4),(2,2),(4,1),(2,2),(1,4)]):
                yy=ys[row];larg=176/qtde
                for i in range(qtde):
                    x=17+i*larg;caixa(c,x,yy-19,larg-4,22,white,HexColor(COLORS[t]),2)
                    c.setStrokeColor(LINE)
                    for ficha in range(tam):
                        c.circle((x+(ficha+.5)*(larg-4)/tam)*mm,(yy-8)*mm,9.5*mm,stroke=1,fill=0)
                if row<4:centro(c,105,yy-27,'↓ dividir' if row<2 else '↓ intercalar',8,'Forte')
            texto(c,18,36,'A letra não muda o valor: 4A e 4C empatam; A fica antes de C.',9)
        elif t=='Quick':
            quatro(c,17,190)
            caixa(c,69,141,72,32,CREAM,HexColor(COLORS[t]));centro(c,105,161,'PIVÔ = ÚLTIMA FICHA',10,'Forte');centro(c,105,149,'reserve e aponte',9)
            for x,label in [(17,'≤ pivô'),(109,'> pivô')]:
                caixa(c,x,87,84,40,white,LINE);centro(c,x+42,112,label,18,'Forte',HexColor(COLORS[t]))
            par(c,18,74,174,'<b>Lomuto:</b> varra da esquerda para a direita. Cada valor ≤ pivô troca com a próxima vaga da zona esquerda. Ao final, troque o pivô com a primeira vaga da zona direita. Repita nos grupos.<br/>No C, trocar uma ficha com ela mesma também conta!',10,max_h=43)
        elif t=='Triagem':
            texto(c,17,216,'FRENTE → FILA → FIM',11,'Forte');quatro(c,17,181,h=25)
            texto(c,127,158,'TOPO DA PILHA ↓',10,'Forte')
            for i in range(4):caixa(c,136,56+i*22,43,20,white,HexColor(COLORS[t]),2)
            caixa(c,17,55,99,88,CREAM,LINE);texto(c,23,132,'SAÍDA',12,'Forte');par(c,23,123,84,'Coloque aqui as evidências na ordem em que saírem.<br/><br/>Enfileirar = entrar no fim.<br/>Desenfileirar = sair da frente.<br/>Empilhar = pôr no topo.<br/>Desempilhar = tirar do topo.',10,max_h=62)
        else:
            nos=[(105,197),(58,158),(152,158),(33,118),(82,118),(128,118),(177,118)]
            for p,a,b in [(0,1,2),(1,3,4),(2,5,6)]:
                for j in [a,b]:linha(c,*nos[p],*nos[j],LINE)
            for i,(x,y) in enumerate(nos):
                c.setFillColor(white);c.setStrokeColor(HexColor(COLORS[t]));c.circle(x*mm,y*mm,11*mm,stroke=1,fill=1)
                if i==0:centro(c,x,y-1,'RAIZ',8,'Forte')
            par(c,18,91,174,'<b>Guia dos giros</b><br/>EE: simples à direita. DD: simples à esquerda.<br/>ED: dupla esquerda-direita. DE: dupla direita-esquerda.<br/>Gire o nó mais próximo da chave inserida que ficou desequilibrado. Desenhe ou mova as fichas; não precisa girar o papel.',10,max_h=49)
        c.showPage()
    c.save()


def fichas():
    c=novo('07_fichas_e_evidencias.pdf')
    pagina(c,210,297,'Recorte · 4 cópias de cada número por jogador','Só quatro fichas por desafio',1)
    texto(c,12,254,'As quatro cópias permitem empates. Use só as quatro pedidas pela carta.',8)
    for jogador,cor in enumerate([WINE,HexColor('#245c83')]):
        for copia in range(4):
            for v in range(1,10):
                x=21+(v-1)*21;y=235-(jogador*4+copia)*27
                c.setFillColor(white);c.setStrokeColor(cor);c.setLineWidth(1)
                c.circle(x*mm,y*mm,9.5*mm,stroke=1,fill=1);centro(c,x,y-2,v,18,'Forte',cor)
                centro(c,x,y-7,'J'+str(jogador+1),5,'Forte',cor)
    texto(c,12,22,'Diâmetro: 19 mm. Cole em papelão fino antes de recortar, se quiser.',8)
    c.showPage();pagina(c,210,297,'Evidências e etiquetas de identidade','Cada ficha tem uma história',2)
    for jogador,cor in enumerate([WINE,HexColor('#245c83')]):
        for v in range(1,7):
            x=17+(v-1)*30;y=213-jogador*38
            caixa(c,x,y,26,29,white,cor);centro(c,x+13,y+13,'E'+str(v),16,'Forte',cor);centro(c,x+13,y+5,'JOGADOR '+str(jogador+1),5.8,'Forte',cor)
    par(c,17,158,176,'<b>Letras A, B, C e D</b><br/>Ponha estas etiquetas junto das quatro fichas, da esquerda para a direita, antes de começar. Mova número e letra juntos. Assim dá para ver se as fichas empatadas trocaram de ordem.',11,max_h=32)
    for j,cor in enumerate([WINE,HexColor('#245c83')]):
        for i,l in enumerate('ABCD'):
            caixa(c,28+i*42,91-j*25,29,20,white,cor);centro(c,42.5+i*42,98-j*25,l,18,'Forte',cor)
    par(c,17,48,176,'<b>Regra de ouro:</b> quatro fichas na mesa, nunca uma ficha extra para “ajudar”. No Quick, o lugar reservado ao pivô não cria um quinto número. Use papel de rascunho para contar comparações e trocas.',10,max_h=29)
    c.showPage();c.save()


def pecas_jogo():
    c=novo('08_peoes_selos_e_dado.pdf');pagina(c,210,297,'Recortar com ajuda de um adulto','Dois detetives, cinco descobertas',1)
    texto(c,12,256,'SELOS · recorte os círculos; cada jogador guarda seu conjunto.',9,'Forte')
    for j in range(2):
        for i,t in enumerate(['Bubble','Merge','Quick','Triagem','AVL']):
            x=29+i*38;y=232-j*36;cor=HexColor(COLORS[t]);c.setFillColor(white);c.setStrokeColor(cor);c.circle(x*mm,y*mm,13*mm,fill=1,stroke=1)
            icone(c,t,x,y+3);centro(c,x,y-5,t,7,'Forte',cor);centro(c,x,y-9,'J'+str(j+1),5,'Forte',cor)
    texto(c,12,170,'PEÕES DE DOBRAR · recorte o contorno e dobre nas linhas pontilhadas.',8,'Forte')
    for j,cor in enumerate([WINE,HexColor('#245c83')]):
        x=31+j*88;y=39;w=44
        caixa(c,x,y,w,115,white,cor,1)
        c.setDash(3,2)
        for yy in [y+15,y+57.5,y+100]:linha(c,x,yy,x+w,yy,cor,.6)
        c.setDash()
        centro(c,x+22,y+6,'COLE AS BASES',7,'Forte',cor)
        centro(c,x+22,y+105,'ABA DA BASE',7,'Forte',cor)
        for face,yy in enumerate([y+36.25,y+78.75]):
            c.saveState();c.translate((x+22)*mm,yy*mm)
            if face:c.rotate(180)
            centro(c,0,8,'◉',26,'Forte',cor);centro(c,0,-5,'DETETIVE '+str(j+1),9,'Forte',cor)
            c.restoreState()
    par(c,15,31,180,'Dobre ao meio para formar uma tenda. Dobre as abas para dentro e cole uma sobre a outra. Peças pequenas: não são indicadas para menores de 3 anos.',8,max_h=14)
    c.showPage();pagina(c,210,297,'Planificação · você também pode usar um dado comum','Monte seu dado de seis faces',2)
    par(c,15,257,180,'Recorte o contorno contínuo, vinque as linhas pontilhadas e cole as abas. O adulto pode ajudar. Cole sobre papel mais firme; espere secar antes de rolar.',11,max_h=28)
    # Rede clássica: coluna 1,2,6,5; braços 3 e 4 ao lado do 2.
    faces={(1,3):1,(1,2):2,(1,1):6,(1,0):5,(0,2):3,(2,2):4}
    lado=35;ox=52.5;oy=50
    # Abas só nas bordas livres, formando uma rede física de um cubo.
    for (col,row),v in faces.items():
        x,y=ox+col*lado,oy+row*lado
        c.setFillColor(CREAM);c.setStrokeColor(WINE);c.setLineWidth(.8);c.rect(x*mm,y*mm,lado*mm,lado*mm,fill=1,stroke=0)
        for dx,dy,pts in [(-1,0,[(x,y),(x-5,y+5),(x-5,y+lado-5),(x,y+lado)]),(1,0,[(x+lado,y),(x+lado+5,y+5),(x+lado+5,y+lado-5),(x+lado,y+lado)]),(0,-1,[(x,y),(x+5,y-5),(x+lado-5,y-5),(x+lado,y)]),(0,1,[(x,y+lado),(x+5,y+lado+5),(x+lado-5,y+lado+5),(x+lado,y+lado)])]:
            if (col+dx,row+dy) not in faces:
                # Abas de ambos os lados são opcionais; uma é colada, outra recortada.
                path=c.beginPath();path.moveTo(pts[0][0]*mm,pts[0][1]*mm)
                for px,py in pts[1:]:path.lineTo(px*mm,py*mm)
                path.close();c.setFillColor(HexColor('#f1dfe4'));c.drawPath(path,fill=1,stroke=0)
                for a,b in zip(pts,pts[1:]):linha(c,*a,*b,WINE,.8)
        c.setDash(2,2)
        for a,b in [((x,y),(x+lado,y)),((x,y+lado),(x+lado,y+lado)),((x,y),(x,y+lado)),((x+lado,y),(x+lado,y+lado))]:linha(c,*a,*b,WINE,.5)
        c.setDash();centro(c,x+lado/2,y+lado/2-4,v,29,'Forte',WINE)
    par(c,17,36,176,'Faces opostas: 1–6, 2–5 e 3–4. Se duas abas se encontrarem, recorte uma delas. Imprima esta página em 100%: cada face mede 35 × 35 mm.',9,max_h=18)
    c.showPage();c.save()


def bloco(c,y,titulo,corpo):
    texto(c,15,y,titulo,15,'Forte',WINE)
    h=par(c,15,y-6,180,corpo,10.6,15,max_h=y-23)
    return y-6-h-13


def exemplo(c,d,y):
    caixa(c,14, y-67,182,65,white,LINE)
    texto(c,19,y-10,'EXEMPLO REAL · '+d['id'],10,'Forte',HexColor(COLORS[d['tipo']]))
    texto(c,19,y-21,'Início',8,'Forte')
    final=d['passos'][-1]['saida'] if d['tipo']=='Triagem' else d['final']
    for x,valores in [(38,d['entrada']),(122,final)]:
        for i,v in enumerate(valores):
            caixa(c,x+i*13,y-24,12,9,CREAM,LINE,1)
            centro(c,x+i*13+6,y-21,'E'+str(v) if d['tipo']=='Triagem' else v,9,'Forte')
    centro(c,105,y-21,'→',14,'Forte');texto(c,179,y-21,'Fim',8,'Forte')
    linhas=resposta(d)
    if d['tipo']=='Merge':linhas=[x for x in linhas if x.startswith('Junte')]+[linhas[-2]]
    elif d['tipo']=='AVL':linhas=linhas[:3]+[linhas[-2]]
    elif d['tipo']=='Triagem':
        nomes={1:'fila→pilha',2:'pilha→saída',3:'fila→saída',4:'pilha→fila'}
        linhas=['Faça: '+', '.join(nomes[o] for o in d['operacoes'])+'.',linhas[0],linhas[1],linhas[-2],linhas[-1]]
    else:linhas=linhas[:3]+[linhas[-2]]
    par(c,19,y-28,172,'<br/>'.join(escape(s) for s in linhas),9,12,max_h=36)


def manual(cartas):
    d={x['id']:x for x in cartas};c=novo('09_manual_de_regras.pdf')
    pagina(c,210,297,'Manual · 2 jogadores · a partir de 12 anos','Urna Lógica • Missão Verídia',1)
    centro(c,105,231,'Você consegue explicar o seu caminho?',14,'Forte',RED)
    caixa(c,20,154,170,60,white,LINE,7)
    for i,t in enumerate(['Bubble','Merge','Quick','Triagem','AVL']):icone(c,t,43+i*31,190)
    centro(c,105,169,'Jogue o dado. Mexa só quatro fichas. Abra o cofre!',11,'Forte')
    y=bloco(c,135,'A história','As fichas de Verídia ficaram fora de ordem! Dois detetives percorrem a cidade, organizam pistas e explicam suas descobertas. O cofre só abre para quem aprende cinco maneiras de pensar.')
    bloco(c,y,'Sua missão','Conquiste os <b>cinco selos diferentes</b>: Bubble, Merge, Quick, Triagem e AVL. Depois passe ou pare no INÍCIO e entre no Cofre de Verificação. Quem fizer isso primeiro vence.<br/><br/><b>Verídia é fictícia.</b> Não usamos dados reais de eleição. Este é um jogo acadêmico sobre algoritmos, não uma simulação de votação.')
    c.showPage();pagina(c,210,297,'Antes da partida','Prepare a mesa de investigação',2)
    y=bloco(c,253,'Confira os componentes','1 tabuleiro A3 (ou 2 folhas A4 emendadas); 5 tapetes A4; 81 cartas: 15 Bubble, 15 Merge, 15 Quick, 12 Triagem, 12 AVL e 12 Sorte/Azar; fichas de 1 a 9 em duas cores, 4 cópias de cada; 12 evidências E1–E6; etiquetas A–D; 2 peões; 10 selos; 1 dado de montar. Um dado comum também serve. Separe papel e lápis.')
    y=bloco(c,y,'Como imprimir sem susto','Use <b>100% / tamanho real</b>, nunca “ajustar à página”. As cartas medem 63 × 88 mm, nove por folha A4. Faça primeiro uma folha de teste. O PDF duplex alterna frente e verso: imprima frente e verso, <b>virando na borda longa</b>; os versos já têm as colunas espelhadas. Confira B01 atrás de B01 antes de imprimir tudo.')
    y=bloco(c,y,'Sem impressora duplex?','Imprima apenas <b>04_cartas_so_frentes.pdf</b>. O adversário consulta <b>05_gabarito_por_numero.pdf</b> pelo código da carta. Não é preciso colar versos. Para emendar o tabuleiro, alinhe os losangos das duas A4, sobreponha a faixa comum e cole. As A4 formam uma versão um pouco menor que a A3.')
    bloco(c,y,'Monte os montes','Separe as cartas pelas seis cores, embaralhe cada monte e deixe as perguntas para cima. Os retângulos centrais são guias reduzidas; deixe os montes ao lado se necessário. Cada jogador põe o peão no INÍCIO e separa seus cinco selos; eles entram na coleção depois dos acertos. Quem tirar o maior número no dado começa; empate pede nova rolagem.')
    c.showPage();pagina(c,210,297,'A vez de cada detetive','Role, ande, explique!',3)
    y=bloco(c,253,'Um turno em quatro passos','<b>1.</b> Role um dado de seis faces e ande no sentido horário.<br/><b>2.</b> Em desafio, compre uma carta da cor da casa, não do nome da rua. O adversário lê a pergunta e guarda o verso para conferir. Nas demais casas, siga o efeito.<br/><b>3.</b> Pegue só as quatro fichas indicadas e use o tapete. Diga cada decisão: “Comparo 7 com 3; o 3 é menor, então troco”.<br/><b>4.</b> O adversário confere os passos no gabarito. Se acertar, receba um selo daquela cor. Depois é a vez do colega.')
    y=bloco(c,y,'O que vale acertar?','A ordem final sozinha não basta: execute os passos e responda o que a carta pede. Para Bubble, confira cada passada e os contadores. Para Merge, confira divisões e intercalações. Para Quick, pivôs e partições. Na Triagem, saída e estado final. Na AVL, giros e árvore. Vale se corrigir <b>antes</b> de dizer “terminei”. Depois de conferir, erro significa não ganhar selo neste turno; ninguém perde os selos já ganhos.')
    y=bloco(c,y,'E se eu já tiver aquela cor?','Faça a carta como treino, sem ganhar selo repetido. Cada jogador tem no máximo um selo de cada tipo. Devolva a carta ao fim do monte. Não há eliminação; ajude o colega a entender depois da conferência.')
    bloco(c,y,'As letras contam uma história','Nos desafios de ordenação, coloque etiquetas A, B, C e D nas fichas, da esquerda para a direita. Compare <b>apenas o número</b>. Uma ficha 4A vale o mesmo que 4C. As letras servem para perceber estabilidade, não para desempatar. Elas caminham junto com os números.')
    c.showPage();pagina(c,210,297,'Primeiras descobertas','Bubble e Merge: dois jeitos de arrumar',4)
    bloco(c,253,'Bubble Sort · bolhas vizinhas','Como arrumar cartas na mão: compare duas vizinhas e troque quando preciso. <b>Neste projeto, o laço vai da direita para a esquerda</b>. Na primeira passada, faça 3 comparações; na segunda, 2; na terceira, 1. Não pare antes: sempre são 6. Uma troca usa 3 movimentos no C, mas é uma única troca física.')
    exemplo(c,d['B01'],206)
    bloco(c,130,'Merge Sort · montinhos de figurinhas','Divida quatro em dois pares, depois em fichas soltas. Junte as duas primeiras, depois as duas últimas e finalmente os quatro. Compare só as fichas da frente dos montes. No empate, tire da esquerda: por isso o Merge é <b>estável</b>. Mover uma ficha que sobrou sem comparar não aumenta o contador de comparações.')
    exemplo(c,d['M04'],85)
    c.showPage();pagina(c,210,297,'O capitão da última posição','Quick Sort e o pivô',5)
    y=bloco(c,253,'Explique para quem tem 12 anos','O pivô é um capitão: ele separa quem vale menos ou igual de quem vale mais. Nesta variante, chamada <b>Lomuto</b>, o capitão é sempre a <b>última ficha</b> do grupo. A área do pivô no tapete é só uma marca, não uma quinta ficha.')
    y=bloco(c,y,'Um roteiro para suas mãos','Aponte o pivô. Varra o grupo da esquerda para a direita, sem comparar o pivô com ele mesmo. Quando o valor for ≤ pivô, troque com a próxima vaga da zona esquerda. Ao terminar, troque o pivô com a primeira vaga da zona direita. O pivô está pronto: repita o trabalho em cada grupo restante.')
    exemplo(c,d['Q04'],y)
    bloco(c,y-82,'Empates e contadores','Quick <b>não garante estabilidade</b>: em Q04, as duas fichas de valor 4 podem mudar de ordem. O código conta até trocas de uma ficha com ela mesma. Conte essas auto-trocas apontando a ficha. A cópia do pivô soma 1 movimento, mas não é troca. Os gabaritos mostram trocas e movimentos separadamente.')
    c.showPage();pagina(c,210,297,'Pistas que entram e saem','Triagem: fila e pilha',6)
    y=bloco(c,253,'Fila do lanche','Fila é “primeiro a entrar, primeiro a sair”. Enfileirar põe uma evidência <b>no fim</b>. Desenfileirar tira a evidência <b>da frente</b>. Leia a fila da esquerda para a direita. As cartas começam com exatamente quatro evidências; as demais ficam fora do desafio.')
    y=bloco(c,y,'Pilha de pratos','Pilha é “último a entrar, primeiro a sair”. Empilhar põe no topo; desempilhar tira do topo. Não tire do meio! Nos gabaritos, a pilha está escrita da <b>base para o topo</b>, da esquerda para a direita. Saída é uma área separada: não volta, a menos que uma operação mande.')
    exemplo(c,d['T01'],y)
    bloco(c,y-82,'Como conferir sem brigar','Leia as operações uma a uma. A cada linha, o gabarito mostra a fila, a pilha e a saída reais calculadas pelo C. Um par de colchetes vazio significa que não há evidências ali. Ao final, devem continuar existindo as mesmas quatro evidências, repartidas entre as três áreas.')
    c.showPage();pagina(c,210,297,'Uma árvore que se ajeita','AVL: equilíbrio não é sorte',7)
    y=bloco(c,253,'Menores à esquerda, maiores à direita','Coloque a primeira chave na raiz. Para inserir outra, compare e desça: menor à esquerda, maior à direita. Se a chave já existe, não crie outro nó. Folha tem altura 1; espaço vazio tem altura 0. A diferença de alturas de cada nó deve ficar entre −1 e +1.')
    y=bloco(c,y,'O que fazer quando entorta?','Quando a diferença chegar a 2, corrija o primeiro nó desequilibrado encontrado ao subir desde a chave nova. <b>EE:</b> simples à direita. <b>DD:</b> simples à esquerda. <b>ED:</b> dupla esquerda-direita. <b>DE:</b> dupla direita-esquerda. Pode não haver giro; explique isso também.')
    caixa(c,15,80,180,73,white,LINE);texto(c,21,142,'EXEMPLO A01 · insira 3, 2 e 1',11,'Forte')
    par(c,21,132,88,'A raiz 3 ficou pesada à esquerda. O C faz uma rotação simples à direita (EE). A nova raiz é 2, com 1 à esquerda e 3 à direita.',10,max_h=44)
    mini_arvore(c,d['A01']['arvore'],150,129,43)
    bloco(c,64,'Leia o gabarito como um desenho','A notação 2(1; 3) quer dizer raiz 2, filho esquerdo 1 e filho direito 3. O ponto “·” indica lugar vazio. O tapete tem espaços extras para visualizar a árvore antes do giro; use só as chaves que a carta pedir.')
    c.showPage();pagina(c,210,297,'Feche o caso · abra o cofre','Sorte, auditoria e vitória',8)
    y=bloco(c,253,'Urna da Sorte e Auditoria','<b>Urna da Sorte:</b> compre uma carta amarela e siga o efeito. Efeito para o próximo desafio ou turno só vale uma vez; anote e depois descarte. Avançar ou voltar por efeito <b>não ativa</b> a casa de chegada.<br/><b>Auditoria (casas laterais e canto 10):</b> ao parar, role outro dado. 1–3: perca o próximo turno. 4–6: avance 2 casas sem ativá-las. Marque a pausa virando o peão de lado. A página 9 explica os outros cantos.')
    y=bloco(c,y,'Como vencer','Com os cinco selos diferentes, continue andando. Quando <b>passar ou parar no INÍCIO</b>, entre no centro e abra o Cofre de Verificação. Não precisa tirar número exato. Movimentos extras também podem completar essa volta; andar para trás não dá vitória. O primeiro a entrar com os cinco selos vence. Sem os cinco, o INÍCIO é apenas uma casa de passagem.')
    y=bloco(c,y,'Variante rápida · cerca de 15–20 minutos','Escolham juntos <b>três cores diferentes</b> antes de começar. Os dois disputam essas mesmas cores. Casas das duas cores não escolhidas viram “escolha um desafio das três cores”. Ganhe os três selos escolhidos e passe ou pare no INÍCIO para vencer. Se acabarem 20 minutos, ganha quem tiver mais selos; empate vira vitória compartilhada.')
    bloco(c,y,'Da mesa para o EP','O mesmo projeto em C ordena registros, usa fila e pilha, equilibra uma Árvore AVL e confere resultados. Aqui reduzimos os exemplos a quatro fichas para enxergar cada passo. Os gabaritos deste kit vieram dos módulos C originais, com observadores para registrar estados; Python só diagramou os PDFs. O arquivo dados/cartas.json permite à professora conferir cada carta.<br/><br/><b>Conversa final:</b> qual método você achou mais fácil de explicar? O que mudou quando havia empates? Contar comparações é o mesmo que contar trocas?')
    c.showPage();pagina(c,210,297,'Mapa de Verídia · 36 casas laterais + 4 cantos','Conheça os quatro cantos',9)
    c.saveState();escala=148/276
    c.translate((31-72*escala)*mm,(102-11*escala)*mm);c.scale(escala,escala)
    desenho_tabuleiro(c);c.restoreState()
    bloco(c,89,'40 posições · siga os números 00–39','São <b>9 casas em cada lado (36) mais 4 cantos</b>. Ande no sentido horário, começando no canto inferior direito.<br/><b>00 · INÍCIO:</b> passar ou parar com 5 selos permite vencer.<br/><b>10 · AUDITORIA:</b> ao parar normalmente, role outro dado (regra da página 8). Só passar não tem efeito.<br/><b>20 · PRAÇA DA URNA:</b> descanso, sem bônus nem punição.<br/><b>30 · VÁ PARA A AUDITORIA:</b> vá direto à 10 e perca o próximo turno; não role outro dado nem passe pelo INÍCIO. Depois da pausa, jogue normalmente da 10.')
    c.showPage();c.save()


def verificar_pdfs():
    rel=[]
    for arquivo in sorted(PDF.glob('*.pdf')):
        doc=pymupdf.open(arquivo)
        doc[0].get_pixmap(matrix=pymupdf.Matrix(1.4,1.4),alpha=False).save(PREVIEW/(arquivo.stem+'.png'))
        if arquivo.name=='01_tabuleiro_A3.pdf':
            pix=doc[0].get_pixmap(matrix=pymupdf.Matrix(3,3),alpha=False)
            pix.save(PREVIEW/'01_tabuleiro_A3_alta.png')
            print(f'PREVIA A3 ALTA: {pix.width} × {pix.height} px',flush=True)
        # Revisa também as margens de segurança de todo o texto.
        for i,p in enumerate(doc):
            for bloco in p.get_text('blocks'):
                limites=pymupdf.Rect(bloco[:4])
                if arquivo.name=='02_tabuleiro_2A4.pdf':
                    recorte=pymupdf.Rect(10*mm,25*mm,200*mm,(25+297*190/220)*mm)
                    # O texto diagonal tem caixas maiores que a parte visível no recorte.
                    if limites.intersects(recorte):limites &= recorte
                if limites.x0<5*mm-.1 or limites.y0<5*mm-.1 or limites.x1>p.rect.width-5*mm+.1 or limites.y1>p.rect.height-5*mm+.1:
                    raise ValueError(f'Texto fora da margem segura: {arquivo.name}, página {i+1}, {bloco[:4]}')
        dims='; '.join(sorted({f'{p.rect.width/mm:.0f} × {p.rect.height/mm:.0f} mm' for p in doc}))
        s=f'{arquivo.name}: {len(doc)} páginas; {arquivo.stat().st_size:,} bytes; {dims}'
        print(s,flush=True);rel.append(s);doc.close()
    (ROOT/'dados/verificacao_pdfs.txt').write_text('\n'.join(rel)+'\n')
    extras=[('02_tabuleiro_2A4',1,'revisao_1'),('03_cartas_frente_verso',7,'revisao_2'),
            ('06_tapetes_dos_algoritmos',1,'revisao_3'),('09_manual_de_regras',7,'revisao_4'),
            ('03_cartas_frente_verso',16,'03_cartas_frente_verso_p17'),
            ('03_cartas_frente_verso',0,'03_cartas_frente_verso_p1'),
            ('09_manual_de_regras',8,'09_manual_de_regras_p9')]
    for nome,pagina,nome_png in extras:
        with pymupdf.open(PDF/(nome+'.pdf')) as doc:
            doc[pagina].get_pixmap(matrix=pymupdf.Matrix(1.8,1.8),alpha=False).save(PREVIEW/(nome_png+'.png'))
    with pymupdf.open(PDF/'03_cartas_frente_verso.pdf') as duplex, pymupdf.open(PDF/'04_cartas_so_frentes.pdf') as frentes:
        assert len(duplex)==18 and len(frentes)==9
        for folha in range(9):
            assert frentes[folha].get_text()==duplex[2*folha].get_text()
            lados=[]
            for p in [duplex[2*folha],duplex[2*folha+1]]:
                ids={w[4]:w[:4] for w in p.get_text('words') if re.fullmatch(r'[BMQTAS]\d{2}',w[4])}
                assert len(ids)==9;lados.append(ids)
            assert lados[0].keys()==lados[1].keys()
            for codigo,a in lados[0].items():
                b=lados[1][codigo]
                assert abs(a[0]+b[0]-157*mm)<.15 and abs(a[1]-b[1])<.15
    assert len(LADOS)==4 and all(len(lado)==9 for lado in LADOS)
    auditoria='PERCURSO: 36 casas laterais + 4 cantos = 40 posições.\nDUPLEX: 81 cartas; 9 pares de folhas; versos espelhados e alinhados (tolerância 0,15 pt).\nFRENTES: 9 páginas iguais às frentes do PDF duplex.\nPREVIAS: primeiras páginas de 9 PDFs, A3 em 3572 × 2526 px e páginas extras regeneradas.\n'
    (ROOT/'dados/auditoria_impressao.txt').write_text(auditoria)
    print(auditoria,end='',flush=True)


def main():
    dados=preparar_dados();fontes();edicao2.gerar(sys.modules[__name__],dados)


if __name__=='__main__':main()
