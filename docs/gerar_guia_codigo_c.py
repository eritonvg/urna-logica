#!/usr/bin/env python3
"""Expande os marcadores uma vez; verifica e diagrama o Markdown editável.

python3 docs/gerar_guia_codigo_c.py --expandir
python3 docs/gerar_guia_codigo_c.py --verificar
python3 docs/gerar_guia_codigo_c.py

Dependências: reportlab, PyMuPDF; fontes DejaVu do sistema Linux.
Nunca escreve em src/. Citações são comparadas antes de gerar o PDF.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path
from xml.sax.saxutils import escape

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / 'docs'
MD = DOCS / 'guia_codigo_c.md'
ORDER = ['aleatorio', 'registro', 'ordenacao', 'pilha', 'fila', 'lista',
         'triagem', 'grafo', 'estado', 'avl', 'busca', 'relatorio',
         'pontuacao', 'jogo', 'main/tela', 'web_api']
TITLES = ['Sorteios reproduzíveis', 'Fichas e lotes', 'Três ordenações',
          'Pilha', 'Fila circular', 'Lista duplamente ligada', 'Central de triagem',
          'Grafo de Verídia', 'Estado completo', 'Árvore AVL', 'BFS e DFS',
          'Relatórios', 'Pontuação e traço', 'Jogo de console',
          'main e interface ASCII', 'Ponte WebAssembly']


def files(module):
    return ['main.c', 'tela.h'] if module == 'main/tela' else [module+'.h', module+'.c']


def mask(text):
    return re.sub(r'/\*[\s\S]*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                  lambda m: re.sub(r'[^\n]', ' ', m[0]), text)


def functions(path, bodies=False):
    raw = (ROOT/path).read_text()
    clean = mask(raw)
    pattern = r'^([\w][\w \t*]*?\b(\w+)\s*\(([^;{}]*)\))\s*([;{])'
    result = []
    for m in re.finditer(pattern, clean, re.M):
        if m[1].lstrip().startswith('typedef') or (bodies and m[4] != '{'):
            continue
        end = m.end()
        if m[4] == '{':
            depth = 1
            while depth:
                if clean[end] == '{':
                    depth += 1
                elif clean[end] == '}':
                    depth -= 1
                end += 1
        before = raw[:m.start()]
        comment = re.search(r'/\*([^*]*(?:\*(?!/)[^*]*)*)\*/\s*$', before)
        result.append(dict(name=m[2], start=m.start(), end=end,
                           signature=raw[m.start():m.end(1)],
                           params=raw[m.start(3):m.end(3)],
                           comment=re.sub(r'\s+', ' ', comment[1]).strip() if comment else '',
                           body=raw[m.start():end]))
    return result


def cite(path, start, end):
    lines = (ROOT/path).read_text().splitlines()
    assert 1 <= start <= end <= len(lines), f'Intervalo inválido: {path}:{start}-{end}'
    return (f'\n**Fonte literal: {path} · linhas {start}–{end}.**\n\n'
            f'<!-- fonte:{path}:{start}:{end} -->\n```c\n' +
            '\n'.join(lines[start-1:end]) + '\n```\n')


def offsets(path, start, end):
    raw = (ROOT/path).read_text()
    return cite(path, raw[:start].count('\n')+1, raw[:end].count('\n')+1)


def snippet(file, name):
    path = 'src/'+file
    f = next(f for f in functions(path, True) if f['name'] == name)
    return offsets(path, f['start'], f['end'])


FIELDS = json.loads((DOCS / "campos_guia_codigo_c.json").read_text())


def structures(module):
    out = ['\n## Estruturas: declaração e campos\n']
    total = 0
    for file in files(module):
        path = 'src/'+file
        raw = (ROOT/path).read_text()
        for m in re.finditer(r'(?:typedef\s+)?struct\s*(\w+)?\s*\{([^{}]*)\}\s*(\w+)?\s*;', mask(raw)):
            name = m[3] or m[1]
            out.append('### '+name+'\n')
            out.append(offsets(path, m.start(), m.end()))
            for declaration in m[2].split(';'):
                if not declaration.strip():
                    continue
                for part in declaration.split(','):
                    f = re.search(r'(\w+)\s*(?:\[[^]]*\]\s*)*$', part.strip())[1]
                    if name not in FIELDS or f not in FIELDS[name]:
                        raise ValueError(f'Campo sem explicação: {name}.{f}')
                    out.append(f'- **{f}:** {FIELDS[name][f]}\n')
            total += 1
    if not total:
        out.append('Não declara novas structs. Reutiliza os tipos dos módulos incluídos.\n')
    return '\n'.join(out)


PARAMS = {
    'h': 'hora (0..23)', 'm': 'minuto ou métricas, conforme o tipo mostrado',
    's': 'segundo/status ou stream, conforme o tipo mostrado',
    'g': 'gerador/mapa consultado ou modificado', 'semente': 'seed para reprodução',
    'limite': 'limite exclusivo do sorteio ou do rastro', 'seg': 'segundos desde meia-noite',
    'destino': 'buffer de saída ou índice do local de destino, conforme tipo',
    'texto': 'string de entrada', 'r': 'registro/resultado consultado', 'capacidade': 'vagas iniciais',
    'lote': 'lote consultado/modificado', 'id': 'identificador procurado', 'quantidade': 'itens a gerar',
    'arquivo': 'caminho do arquivo a abrir', 'saida': 'stream ou endereço de saída conforme tipo',
    'origem': 'lote-fonte emprestado', 'a': 'primeiro item ou árvore consultada',
    'b': 'segundo item', 'contexto': 'dados auxiliares fornecidos ao comparador/callback',
    'v': 'vetor emprestado ou índice do vértice, conforme tipo', 'n': 'quantidade usada',
    'bytes': 'sizeof de cada elemento', 'cmp': 'callback que devolve sinal da comparação',
    'ctx': 'contexto passado sem alteração ao comparador', 'algoritmo': '1 Bubble,2 Merge,3 Quick (4 todos somente na API)',
    'criterio': '1 zona,2 seção composta,3 horário composto,4 ID composto',
    'antes': 'vetor original preservado', 'depois': 'vetor a auditar', 'qtd': 'quantidade do vetor/caminho',
    'cap': 'capacidade de vetor/buffer em unidades do tipo', 'p': 'estrutura da operação (tipo na assinatura)',
    'valor': 'inteiro a inserir ou endereço para receber inteiro', 'indice': 'posição lógica, começando em zero',
    'f': 'fila consultada/modificada', 'l': 'lista consultada/modificada', 'pos': 'posição ou endereço para recebê-la',
    'visitar': 'callback chamado para cada inteiro', 'alvo': 'sequência desejada de evidências',
    't': 'triagem ou traço de saída conforme tipo', 'acao': 'enum AcaoTriagem ou endereço de saída',
    'item': 'evidência ou endereço para sugestão', 'buf': 'buffer opcional para mensagem',
    'frente': 'endereço opcional que recebe frente ou zero', 'topo': 'endereço opcional que recebe topo ou zero',
    'proxima': 'endereço opcional que recebe próximo alvo ou zero', 'inicio': 'triagem inicial emprestada',
    'letra': 'rótulo único do local', 'nome': 'nome legível', 'da': 'máscara de pistas dadas',
    'exige': 'máscara de pistas exigidas', 'grande': '0 cenário pequeno,1 grande',
    'e': 'estado copiado por valor', 'no': 'nó emprestado', 'log': 'FILE opcional emprestado, não fechado',
    'chave': 'chave da árvore', 'dado': 'inteiro associado à chave',
    'ja_existia': 'endereço opcional para flag de duplicata', 'metodo': 'enum BFS/DFS/DFS recursiva',
    'repeticoes': 'quantidade de medições (1..20 onde validado)', 'vertices': 'sequência de índices do caminho',
    'passo': 'endereço que recebe posição do erro (-1 no sucesso)', 'caminho': 'sequência de locais a auditar',
    'selos_anteriores': 'flag booleana dos quatro selos anteriores', 'caminho_arquivo': 'buffer para nome gravado',
    'fase': 'fase de 1 a 5; no Solver, 6 seleciona todas', 'ok': 'ação aceita ou recusada',
    'concluiu': 'flag de conclusão da fase', 'energia': 'energia final ou inicial conforme operação',
    'aposta': 'algoritmo escolhido, de 1 a 3', 'comparacoes': 'contadores dos três algoritmos',
    'medidos': 'flags das medições válidas', 'correto': 'resposta do quiz certa ou errada',
    'repetido': 'endereço opcional de aviso de estado já visitado', 'entrada': 'FILE de comandos emprestado',
    'seed': 'semente da geração web', 'movimento': 'opção de 1 a 5 da triagem',
    'resposta': 'seletor de resposta conforme função (igualdade ou rotação)',
    'numero': 'seletor numérico do nome didático', 'titulo': 'título emprestado da caixa',
    'selos': 'máscara das cinco conquistas', 'contagens': 'contadores de eventos de rotação',
}

EXTRA = {
    'main': 'Devolve jogo_executar(stdin,stdout); O(duração da sessão), sem alocação própria.',
    'pontuacao_iniciar': 'Zera toda a estrutura; p precisa ser válido. Sem retorno; O(1), pois tamanho é fixo.',
    'pontuacao_jogada': 'Registra tentativa e fixa nota na primeira conclusão. Sem retorno; NULL/fase inválida/já premiada são ignorados. O(1).',
    'pontuacao_corrida': 'Premia aposta pelo mínimo medido; empate vale. Sem retorno; ignora p NULL, corrida feita ou aposta não medida. Arrays c/medidos devem ser válidos. O(3).',
    'pontuacao_rotacao': 'Registra uma resposta e concede 50 pontos se estiver correta. Não devolve valor e ignora ponteiro NULL, pergunta já respondida ou limite de cinco respostas. Seu custo é O(1).',
    'prever_rotacao': 'Retorna -2 erro/NULL/memória, -1 nenhum giro,0 EE,1 DD,2 ED,3 DE; copia árvore sem alterar original. Tempo/espaço O(n).',
    'ordenar_com_traco': 'Devolve 1 em sucesso e 0 em erro de argumento ou da ordenação. Acima de 40 fichas, ordena sem capturar quadros. Para lotes pequenos, cada fotografia custa O(n), com limite de 802 fotos.',
    'web_f1_generate': 'Aceita de 10 a 1000000 fichas na configuração web. O intervalo de 0 a 9999 no comentário antigo do header está desatualizado. Devolve JSON com ok e message e recusa faixa inválida ou falha de alocação. Usa tempo e espaço O(n), além da serialização.',
    'web_rank_slot': 'Grava o valor na posição indicada, de 0 a 9. Ignora índice inválido e não devolve valor. Seu custo é O(1). O JavaScript precisa fornecer -1 para uma posição ausente.',
    'web_rank_position': 'Conta valores locais maiores ou iguais à pontuação atual e devolve uma posição de 0 a 10, depois dos empatados. O custo é O(10), sem inicialização automática.',
}


def api(module):
    out = ['\n## Catálogo público: assinatura, parâmetros e contrato\n',
           'Os contratos do header e da implementação são apresentados separadamente; '
           'se houver diferença, a implementação atual é explicitada. “Sem retorno” significa void; '
           'custos incluem a operação principal, e a API web acrescenta serialização.\n']
    if module == 'main/tela':
        entries = [('src/main.c', f) for f in functions('src/main.c', True)]
        entries += [('src/tela.h', f) for f in functions('src/tela.h', True)]
    else:
        entries = [('src/'+module+'.h', f) for f in functions('src/'+module+'.h')]
    impl = {f['name']: f for file in files(module) if file.endswith('.c')
            for f in functions('src/'+file, True)}
    for path, f in entries:
        name = f['name']
        out.append('### '+name+'\n')
        if path.endswith('.h') and module != 'main/tela':
            out.append(offsets(path, f['start'], f['end']-1))
        else:
            raw = (ROOT/path).read_text()
            out.append(offsets(path, f['start'], f['start']+len(f['signature'])-1))
        args = []
        for part in f['params'].split(','):
            if part.strip() in ('', 'void'):
                continue
            match = re.search(r'(\w+)\s*(?:\[[^]]*\]\s*)*$', part.strip())
            p = match[1]
            args.append(p+': '+PARAMS.get(p, 'dado da operação, com tipo e direção indicados no contrato'))
        out.append('**Parâmetros:** '+('; '.join(args) if args else 'nenhum')+'.\n')
        hc = f['comment']
        ic = impl.get(name, f)['comment']
        if hc:
            out.append('**Contrato do header:** '+hc+'\n')
        if ic and ic != hc:
            out.append('**Implementação:** '+ic+'\n')
        if name in EXTRA:
            out.append('**Retorno, recusas e custo:** '+EXTRA[name]+'\n')
        elif name.startswith('web_'):
            out.append('**Retorno e recusas:** a função devolve texto JSON emprestado, válido até a próxima chamada. '
                       'Os campos ok e message informam sucesso ou recusa. Não libere essa resposta com free. '
                       'Os testes de fase, acesso, opções e memória são feitos conforme a implementação. '
                       'O custo soma a operação do módulo à serialização da amostra de fichas, do grafo, '
                       'da árvore e do traço.\n')
        elif not hc and not ic:
            raise ValueError('API sem contrato: '+name)
    return normalize_explanation('\n'.join(out))


def technical_tokens():
    tokens = {'C99', 'c99', 'python3', 'uint64_t'}
    tokens.update(f'E{i}' for i in range(1, 7))
    tokens.update(f'V{i:02d}' for i in range(3))
    for path in (ROOT / 'src').iterdir():
        if path.suffix in ('.c', '.h'):
            tokens.update(f['name'] for f in functions(str(path.relative_to(ROOT)), True))
    return tokens


def normalize_explanation(source):
    allowed = technical_tokens()
    def word(m):
        token = m[0]
        if token in allowed:
            return token
        return re.sub(r'([A-Za-zÀ-ÿ])([0-9])', r'\1 \2', token)
    parts = re.split(r'(```[^\n]*\n[\s\S]*?```)', source)
    return ''.join(part if i % 2 else re.sub(r'\b\w*[A-Za-zÀ-ÿ][0-9]\w*', word, part)
                   for i, part in enumerate(parts))


def editorial(source):
    prose = re.sub(r'```[^\n]*\n[\s\S]*?```',
                   lambda m: '\n' * m[0].count('\n'), source)
    allowed = technical_tokens()
    matches = list(re.finditer(r'\b\w*[A-Za-zÀ-ÿ][0-9]\w*', prose))
    glued = [(prose[:m.start()].count('\n') + 1, m[0]) for m in matches if m[0] not in allowed]
    assert not glued, f'Palavras coladas fora de código: {glued}'
    checked = set()
    field_count = 0
    references = []
    for i, module in enumerate(ORDER):
        title = f'# {i+1:02d}. {TITLES[i]} — {module}\n'
        section = source.partition(title)[2].split('\n# ', 1)[0]
        expected = structures(module).strip()
        assert expected in section, f'Campos desatualizados ou fora de contexto: {module}'
        for match in re.finditer(r'^### (\w+)\n([\s\S]*?)(?=^### |\Z)', expected, re.M):
            name = match[1]
            declaration = re.search(r'```c\n([\s\S]*?)\n```', match[2])[1]
            checked.add(name)
            for field, description in FIELDS[name].items():
                field_count += 1
                field_declaration = next(line for line in declaration.split(';')
                                         if re.search(r'\b' + re.escape(field) + r'\b', line))
                for other in FIELDS:
                    if other != name and re.search(r'\b' + re.escape(other) + r'\b', description):
                        assert re.search(r'\b' + re.escape(other) + r'\b', field_declaration), (
                            f'Referência cruzada indevida: {name}.{field} menciona {other}')
                        references.append(f'{name}.{field} -> {other}')
    assert checked == set(FIELDS), 'Metadados de structs sem uso ou ausentes'
    return {'ocorrencias_letra_digito': len(matches), 'palavras_coladas': glued,
            'identificadores_tecnicos': sorted({m[0] for m in matches}),
            'structs': len(checked), 'campos': field_count,
            'referencias_cruzadas_justificadas': references, 'referencias_indevidas': 0}


def expand(source):
    def module(m):
        key = m[1]
        i = ORDER.index(key)
        return (f'# {i+1:02d}. {TITLES[i]} — {key}\n\n'
                f'**Arquivos cobertos:** '+', '.join('src/'+f for f in files(key))+'.\n'+structures(key))
    source = re.sub(r'^@@module (.+)$', module, source, flags=re.M)
    source = re.sub(r'^@@snippet (\S+) (\S+)$', lambda m: snippet(m[1], m[2]), source, flags=re.M)
    source = re.sub(r'^@@api (.+)$', lambda m: api(m[1]), source, flags=re.M)
    source = source.replace('@@build', cite('Makefile', 1, 27)+cite('build_web.sh', 29, 39))
    inventory = '\n'.join('- '+m+': '+', '.join('src/'+f for f in files(m)) for m in ORDER)
    return source.replace('@@inventory', inventory)


def verify(source, write=True):
    actual = sorted(str(p.relative_to(ROOT)) for p in (ROOT/'src').iterdir() if p.suffix in ('.h', '.c'))
    wanted = sorted('src/'+f for m in ORDER for f in files(m))
    missing = sorted(set(actual)-set(wanted))
    assert actual == wanted, (missing, set(wanted)-set(actual))
    assert '@@' not in re.sub(r'--expandir[^\n]*', '', source), 'Marcadores ainda presentes'
    pattern = r'<!-- fonte:([^:]+):(\d+):(\d+) -->\n```c\n([\s\S]*?)\n```'
    matches = list(re.finditer(pattern, source))
    assert matches, 'Nenhuma citação'
    for m in matches:
        lines = (ROOT/m[1]).read_text().splitlines()
        assert 1 <= int(m[2]) <= int(m[3]) <= len(lines), f'Intervalo inválido: {m[1]}:{m[2]}-{m[3]}'
        assert m[4] == '\n'.join(lines[int(m[2])-1:int(m[3])]), f'Divergência em {m[1]}:{m[2]}-{m[3]}'
    assert len(matches) == source.count('```c\n'), 'Código C sem marcador literal'
    covered = {m[1] for m in matches}
    assert not (set(actual)-covered), 'Arquivos sem trechos: '+str(set(actual)-covered)
    public = []
    for module in ORDER:
        if module == 'main/tela':
            public += [f['name'] for f in functions('src/tela.h', True)] + ['main']
        else:
            for f in functions('src/'+module+'.h'):
                public.append(f['name'])
    assert len(public) == len(set(public)), 'APIs duplicadas'
    for name in public:
        assert '\n### '+name+'\n' in source, 'API ausente: '+name
    quality = editorial(source)
    report = {
        'modulos': ORDER, 'arquivos': actual, 'faltantes': missing,
        'citacoes': len(matches), 'divergencias': 0, 'funcoes_publicas': len(public),
        'sha256': {p: hashlib.sha256((ROOT/p).read_bytes()).hexdigest() for p in actual},
        'editorial': quality,
    }
    if write:
        (DOCS/'verificacao_guia_codigo_c.json').write_text(json.dumps(report, ensure_ascii=False, indent=2)+'\n')
    for module in ORDER:
        print('COBERTURA: '+module+' -> '+', '.join('src/'+f for f in files(module)))
    print(f'COBERTURA: {len(ORDER)} módulos; {len(actual)}/{len(actual)} arquivos; 0 faltando.')
    print(f'TRECHOS: {len(matches)} citações literais; 0 divergências; todos os arquivos citados.')
    print(f'API: {len(public)} funções públicas/inline/main com entradas no catálogo; 0 faltando.')
    print(f'EDITORIAL: {quality["structs"]} structs; {quality["campos"]} campos específicos; 0 referências indevidas a outras structs.')
    print(f'BUSCA [letra][dígito] fora de blocos: {quality["ocorrencias_letra_digito"]} ocorrências; '
          'todas em identificadores técnicos reconhecidos; 0 palavras coladas.')
    print('IDENTIFICADORES PRESERVADOS: ' + ', '.join(quality['identificadores_tecnicos']))
    return report


def render(source):
    import pymupdf as fitz
    from reportlab.lib import colors
    from reportlab.lib.pagesizes import A4
    from reportlab.lib.styles import ParagraphStyle
    from reportlab.pdfbase import pdfmetrics
    from reportlab.pdfbase.ttfonts import TTFont
    from reportlab.platypus import (BaseDocTemplate, Frame, PageTemplate, Paragraph,
                                   Spacer, PageBreak, Preformatted)
    from reportlab.platypus.tableofcontents import TableOfContents

    font_dir = Path('/usr/share/fonts/truetype/dejavu')
    for name, filename in [('Guia','DejaVuSans.ttf'), ('GuiaBold','DejaVuSans-Bold.ttf'),
                           ('GuiaMono','DejaVuSansMono.ttf')]:
        pdfmetrics.registerFont(TTFont(name, str(font_dir/filename)))
    pdfmetrics.registerFontFamily('Guia', normal='Guia', bold='GuiaBold', italic='Guia', boldItalic='GuiaBold')
    wine, cream = colors.HexColor('#67192e'), colors.HexColor('#fbf5e9')
    styles = {
        'body': ParagraphStyle('body',fontName='Guia',fontSize=9.1,leading=14,spaceAfter=8),
        'h1': ParagraphStyle('h1',fontName='GuiaBold',fontSize=20,leading=26,textColor=wine,spaceAfter=18,keepWithNext=True),
        'h2': ParagraphStyle('h2',fontName='GuiaBold',fontSize=13,leading=18,textColor=wine,spaceBefore=12,spaceAfter=9,keepWithNext=True),
        'h3': ParagraphStyle('h3',fontName='GuiaBold',fontSize=10.5,leading=14,textColor=wine,spaceBefore=10,spaceAfter=6,keepWithNext=True),
        'source': ParagraphStyle('source',fontName='Guia',fontSize=7.5,leading=11,textColor=wine,spaceBefore=7,spaceAfter=5,keepWithNext=True),
        'code': ParagraphStyle('code',fontName='GuiaMono',fontSize=6.8,leading=9.4,spaceAfter=9,leftIndent=4),
    }
    width,height = A4
    def background(canvas, doc):
        canvas.setFillColor(cream); canvas.rect(0,0,width,height,fill=1,stroke=0)
        canvas.setFillColor(wine); canvas.rect(0,height-26,width,26,fill=1,stroke=0)
        canvas.setFillColor(colors.white); canvas.setFont('GuiaBold',8)
        canvas.drawString(43,height-17,'URNA LÓGICA  |  GUIA DO CÓDIGO C')
        canvas.setFillColor(wine); canvas.setFont('Guia',7.5)
        canvas.drawString(43,24,'IPT · material de estudo · fonte e contratos verificáveis')
        canvas.drawRightString(width-43,24,str(doc.page))
    class Guide(BaseDocTemplate):
        def afterFlowable(self, f):
            if isinstance(f, Paragraph) and f.style.name in ('h1','h2'):
                level = 0 if f.style.name == 'h1' else 1
                self.notify('TOCEntry',(level,f.getPlainText(),self.page))
    pdf = DOCS/'guia_codigo_c.pdf'
    doc = Guide(str(pdf),pagesize=A4,leftMargin=43,rightMargin=43,topMargin=48,bottomMargin=43,
                title='Guia do código C — Urna Lógica',author='Projeto Urna Lógica · assistência de IA')
    doc.addPageTemplates(PageTemplate('guia',[Frame(43,43,width-86,height-91,leftPadding=0,rightPadding=0,topPadding=0,bottomPadding=0)],onPage=background))
    story = []
    def paragraph(s, style='body'):
        s = escape(s)
        s = re.sub(r'\*\*(.+?)\*\*',r'<b>\1</b>',s)
        story.append(Paragraph(s,styles[style]))
    toc = TableOfContents()
    toc.levelStyles = [ParagraphStyle('toc0',fontName='GuiaBold',fontSize=9,leading=14,spaceBefore=7,textColor=wine),
                       ParagraphStyle('toc1',fontName='Guia',fontSize=8,leading=12,leftIndent=12)]
    lines = source.splitlines()
    i=0; headings=0
    while i<len(lines):
        line=lines[i]; i+=1
        if line.startswith('<!--') or not line.strip():
            continue
        if line.startswith('```'):
            code=[]
            while lines[i]!='```':
                code.append(lines[i]); i+=1
            i+=1
            longest=max(map(len,code),default=1)
            size=min(6.8, (width-100)/(max(longest,1)*0.603))
            if size<4.4:
                raise ValueError(f'Linha de código longa demais: {longest}')
            style=ParagraphStyle('snippet',parent=styles['code'],fontSize=size,leading=max(7.2,size*1.38))
            story.append(Preformatted('\n'.join(code),style))
        elif line.startswith('# '):
            if headings:
                story.append(PageBreak())
            headings+=1
            paragraph(line[2:],'h1')
        elif line.startswith('## '):
            paragraph(line[3:],'h2')
        elif line.startswith('### '):
            paragraph(line[4:],'h3')
        elif line.startswith('**Fonte literal:'):
            paragraph(line,'source')
        else:
            group=[line]
            while i<len(lines) and lines[i].strip() and not lines[i].startswith(('#','```','<!--','- ','**Fonte literal:')):
                group.append(lines[i]); i+=1
            paragraph(' '.join(group))
        if i<len(lines) and lines[i].startswith('@@'):
            raise ValueError('Fonte não expandido')
    # Índice completo com páginas reais, logo após a capa editorial de abertura.
    insert=1
    counts=json.loads((DOCS/'verificacao_guia_codigo_c.json').read_text())
    cover=[Spacer(1,82),
           Paragraph('Entender, explicar e defender o projeto',styles['h1']),
           Spacer(1,20),
           Paragraph('Um roteiro de estudo em português, com exemplos pequenos e o código real ao lado.',styles['body']),
           Spacer(1,25),
           Paragraph(f'{len(counts["modulos"])} módulos · {len(counts["arquivos"])} arquivos C e headers<br/>'
                     f'{counts["funcoes_publicas"]} funções públicas, inline e main<br/>'
                     f'{counts["citacoes"]} trechos literais com arquivo e linhas',styles['h2']),
           Spacer(1,35),
           Paragraph('Eriton Gonçalves<br/>IPT · Instituto de Pesquisas Tecnológicas',styles['body']),
           Spacer(1,25),
           Paragraph('Material preparado com assistência de IA. A leitura e a compreensão pelo aluno são indispensáveis. Verídia e seus dados são fictícios.',styles['body']),
           PageBreak(),Paragraph('Sumário',styles['h2']),toc,PageBreak()]
    story[insert:insert]=cover
    doc.multiBuild(story)
    preview=DOCS/'preview_guia'
    preview.mkdir(exist_ok=True)
    with fitz.open(pdf) as pages:
        invalid=0
        for n,page in enumerate(pages,1):
            assert abs(page.rect.width-width)<1 and abs(page.rect.height-height)<1
            for block in page.get_text('dict')['blocks']:
                if 'lines' not in block:
                    continue
                for ln in block['lines']:
                    for span in ln['spans']:
                        x0,y0,x1,y1=span['bbox']
                        assert x0>=39 and x1<=width-39 and y0>=3 and y1<=height-13,(n,span['text'],span['bbox'])
                        invalid+=span['text'].count('\ufffd')
            page.get_pixmap(matrix=fitz.Matrix(1.25,1.25),alpha=False).save(preview/f'pagina_{n:03d}.png')
        assert invalid==0
        pngs=list(preview.glob('pagina_*.png'))
        assert len(pngs)==len(pages), 'Prévias antigas ou faltantes: remover apenas as excedentes.'
        for start in range(0, len(pages), 24):
            with fitz.open() as contact:
                sheet = contact.new_page(width=800, height=1740)
                for cell, number in enumerate(range(start, min(start + 24, len(pages)))):
                    x, y = (cell % 4) * 200, (cell // 4) * 290
                    sheet.insert_text((x + 10, y + 16), f'Página {number + 1}', fontsize=11)
                    sheet.show_pdf_page(fitz.Rect(x + 10, y + 24, x + 190, y + 279), pages, number)
                sheet.get_pixmap(alpha=False).save(preview / f'contato_{start // 24 + 1:02d}.jpg')
        print(f'PDF: {len(pages)} páginas A4; {pdf.stat().st_size:,} bytes.')
        print(f'PREVIAS: {len(pngs)} PNGs em docs/preview_guia/; todas as páginas renderizadas.')
        print('PREFLIGHT: 0 caracteres inválidos; texto dentro das margens; 0 páginas fora de A4.')
        markers = ['índice físico do primeiro elemento da fila', 'Passo 1 — criar',
                   'Passo 7 — inserir 50', 'Como ler partition', 'Exemplo do Quick',
                   'Exemplo com 10, 20 e 30', 'Exemplo com 30, 10 e 20']
        for marker in markers:
            found = [str(i + 1) for i, page in enumerate(pages)
                     if marker in ' '.join(page.get_text().split())]
            assert found, f'Trecho não localizado no PDF: {marker}'
            print(f'PAGINAS: {marker} -> {", ".join(found)}')


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--expandir',action='store_true')
    p.add_argument('--verificar',action='store_true')
    args=p.parse_args()
    source=MD.read_text()
    if args.expandir:
        source=expand(source)
        MD.write_text(source)
    verify(source)
    if not args.verificar:
        render(source)


if __name__=='__main__':
    main()
