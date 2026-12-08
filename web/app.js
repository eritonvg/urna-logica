/* Interface de desenho: todas as decisoes, validacoes, estruturas,
   algoritmos, caminhos e selos vem de web_api.c. JavaScript so organiza
   a tela e envia escolhas. Nao ha respostas nem solucoes calculadas aqui. */
'use strict';
let estado, fase = 1, modoSolver = false, ajuda = true;
const $ = id => document.getElementById(id);
const esc = valor => String(valor).replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const numero = n => Number(n).toLocaleString('pt-BR');
const tempo = n => n < 0 ? 'indisponível' : n === 0 ? 'menos de 0,1 ms (rápido demais para o relógio do navegador)' : `${Number(n).toLocaleString('pt-BR', {maximumFractionDigits: 6})} ms`;
const metodos = ['Busca em Largura (BFS)', 'Busca em Profundidade (DFS) iterativa', 'Busca em Profundidade (DFS) recursiva'];
const rotacoes = ['Rotação simples à direita', 'Rotação simples à esquerda', 'Rotação dupla esquerda-direita', 'Rotação dupla direita-esquerda'];
const fases = [null,
  {nome:'Arquivo Embaralhado',titulo:'Cada ficha no seu lugar.',resumo:'Organize as fichas de Verídia e descubra como três jeitos de ordenar fazem o mesmo trabalho.',historia:'As fichas da investigação ficaram misturadas. Você vai arrumar uma cópia e conferir se nenhuma sumiu.',aprender:'Como arrumar cartas: Bubble Sort compara vizinhos; Merge Sort divide e junta; Quick Sort separa por um pivô.',desenho:'[3] [1] [2] → [1] [2] [3]',objetivo:'Ordene por zona, seção, horário e identificador. Só a ordem completa vale o selo.',como:'1. Gere um lote. 2. Escolha a ordem. 3. Clique no nome de um método e leia a auditoria.',aprendeu:'Ordenar é seguir uma regra de comparação. O mesmo lote pode dar trabalhos diferentes para cada método. Auditar confere a ordem e se todas as fichas continuam lá.'},
  {nome:'Central de Triagem',titulo:'Uma evidência de cada vez.',resumo:'Use a esteira, a caixa e o colar para colocar as evidências na ordem certa. Você não precisa digitar códigos.',historia:'A central recebeu seis evidências. Só quatro formam o colar da investigação: E2, E4, E1 e E6.',aprender:'Fila é como a do lanche: sai pela frente. Pilha é como pratos: sai o de cima. Lista é como um colar.',desenho:'FILA → LISTA ← PILHA',objetivo:'Monte E2 → E4 → E1 → E6 na lista. A lixeira só recebe evidências fora do alvo.',como:'1. Veja a próxima que falta. 2. Escolha um movimento. O C seleciona a frente ou o topo. 3. Desfaça se precisar.',aprendeu:'Fila tira pela frente; pilha tira pelo topo. Uma lista guarda a ordem de chegada. Você usou essas regras para montar a cadeia de custódia.'},
  {nome:'Mapa das Conexões',titulo:'Encontre as chaves do caminho.',resumo:'Explore um labirinto de arquivos. Cada passo gasta energia, e algumas portas precisam de pistas.',historia:'A prova final está em F. A pista SEQUÊNCIA fica em E; a pista AUTENTICAÇÃO fica em D.',aprender:'O mapa é um grafo: lugares são pontos e caminhos são ligações. Um estado junta lugar, pistas e energia.',desenho:'lugar + pistas + energia',objetivo:'Chegue a F com AUTENTICAÇÃO antes de acabar a energia. Só D e F têm portas.',como:'1. Escolha um destino vizinho. 2. Leia se a porta está livre. 3. Pegue pistas e acompanhe sua energia.',aprendeu:'Um grafo liga lugares. Estar no mesmo lugar com outra chave ou energia é uma situação diferente. As portas e os passos precisam respeitar as regras.'},
  {nome:'Cofre dos Estados',titulo:'Parecidos não são iguais.',resumo:'Compare duas fichas e experimente uma árvore que se equilibra sozinha para guardar números.',historia:'Duas pessoas chegaram ao mesmo arquivo. Será que elas têm as mesmas pistas e a mesma energia?',aprender:'Uma chave numérica identifica o estado completo. A Árvore AVL é uma coleção de figurinhas que evita ficar torta.',desenho:'     20\n   10  30',objetivo:'Responda às duas perguntas, explore a Árvore AVL e escolha terminar para ganhar o selo.',como:'1. Compare as fichas. 2. Responda iguais ou diferentes. 3. Insira 10, 20 e 30 no laboratório e veja o giro.',aprendeu:'Lugar, pistas e energia formam um estado. Estados iguais têm a mesma chave. A Árvore AVL gira para manter o equilíbrio e facilitar as buscas.'},
  {nome:'Auditoria Final',titulo:'Confira. Compare. Abra o cofre.',resumo:'Reúna suas provas, confira a trilha e veja como as buscas trabalharam. Os quatro selos anteriores são necessários.',historia:'A investigação chegou ao fim. Antes de abrir o cofre, é preciso conferir se tudo respeitou as regras.',aprender:'Auditar é conferir a lição antes de entregar. As buscas exploram situações usando fila, pilha e chamadas de função.',desenho:'4 selos + trilha válida → cofre',objetivo:'Confira a trilha da fase 3 e reúna os quatro selos anteriores para ganhar o quinto.',como:'1. Execute a auditoria. 2. Leia o resultado. 3. Compare as buscas nos mapas pequeno e grande.',aprendeu:'Uma resposta só vale quando respeita as regras. Você comparou algoritmos, conferiu a trilha e reuniu as cinco provas de uma investigação consistente.'}
];

// Icones SVG locais: nenhum recurso externo e nenhuma regra de jogo.
function cadeado(n, aberto) {
  return `<svg class="lock ${aberto ? 'open' : ''}" viewBox="0 0 34 44" role="img" aria-label="Cadeado ${n}: ${aberto ? 'aberto' : 'fechado'}"><path class="shackle" d="${aberto ? 'M10 20V11a7 7 0 0 1 14 0' : 'M10 20V13a7 7 0 0 1 14 0v7'}"/><rect class="body" x="4" y="19" width="26" height="22" rx="5"/><text x="17" y="34" text-anchor="middle">${n}</text></svg>`;
}
function urnaArte(aberto = false) {
  return `<svg viewBox="0 0 180 135" fill="none" aria-hidden="true"><circle cx="96" cy="68" r="61" fill="#eedce0"/><path d="M34 51l31-19h65l24 19v64H34z" fill="#e3c6cc" stroke="#966a73" stroke-width="1.5"/><path d="M34 51h120M65 32v19" stroke="#966a73" stroke-width="1.5"/><rect x="45" y="64" width="56" height="33" rx="3" fill="#faeff1" stroke="#b99098"/><path d="m60 79 8 8 18-18" stroke="#794751" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/><rect x="112" y="65" width="29" height="40" rx="3" fill="#faeff1"/>${[0,1,2].map(y => [0,1,2].map(x => `<rect x="${116+x*8}" y="${70+y*8}" width="4" height="4" rx="1" fill="#9d727b"/>`).join('')).join('')}<path d="m85 39 21-23 21 18-16 18" fill="#fcf8e9" stroke="#966a73" stroke-width="1.5"/><path d="m101 32 4 4 8-9" stroke="#e0995b" stroke-width="2"/><circle cx="150" cy="29" r="13" fill="#ebad77"/><path d="m144 29 4 4 8-9" stroke="#5a522d" stroke-width="2"/>${aberto ? '<path d="m15 95-5-4m20 32-3 7m133-40 9-3" stroke="#dc9a5d" stroke-width="3"/>' : ''}</svg>`;
}
function painel(titulo, subtitulo, conteudo, extra = '') {
  return `<section class="panel"><div class="panel-heading"><div><h2>${titulo}</h2>${subtitulo ? `<p class="sub">${subtitulo}</p>` : ''}</div>${extra}</div>${conteudo}</section>`;
}
function botao(texto, acao, args = [], classe = 'primary', id = '') {
  return `<button ${id ? `id="${id}"` : ''} class="${classe}" data-api="${acao}" data-args="${esc(JSON.stringify(args))}">${texto}</button>`;
}
function instrucoes(n) {
  const f = fases[n];
  return `<div class="heading-row"><h2>Seu guia para esta fase</h2><button class="help-toggle" id="ajuda" aria-expanded="${ajuda}">${ajuda ? '− Recolher guia' : '+ Ajuda · rever como jogar'}</button></div><section class="brief" ${ajuda ? '' : 'hidden'} aria-label="Como jogar a fase ${n}">${[['A HISTÓRIA',f.historia],['O QUE VAI APRENDER',f.aprender],['O QUE PRECISA FAZER',f.objetivo],['COMO JOGAR',f.como]].map(([titulo, texto],i) => `<article><div class="step-label"><b>0${i+1}</b> ${titulo}</div><p>${texto}</p>${i === 1 ? `<code style="white-space:pre-wrap">${f.desenho}</code>` : ''}</article>`).join('')}</section>`;
}
function cartas(registros, total) {
  if (!registros.length) return '<div class="empty">Este lote está vazio. Você pode gerar novas fichas acima.</div>';
  return `<div class="batch">${registros.slice(0,24).map(r => `<article class="record"><span class="record-id">${esc(r.id)}</span><p>Zona <b>${r.zona}</b></p><p>Seção <b>${r.secao}</b></p><p>Horário <b>${esc(r.hora)}</b></p><small>Opção ${r.opcao} · ${esc(r.status)}</small></article>`).join('')}</div><p class="tiny-note">Mostrando ${registros.length} de ${numero(total)} fichas. O C ordena e audita o lote inteiro.</p>`;
}
function fase1(g, solver) {
  const f = g.fase1;
  const medidas = f.metricas.filter(m => m.medido);
  const maximo = Math.max(1,...medidas.map(m => m.comparacoes));
  const controles = solver ? '' : `<form id="gerar-lote" class="control-grid"><label>Semente<input id="semente" type="number" min="0" max="4294967295" value="${f.seed}" required></label><label>Quantidade de fichas (10 a 1.000.000)<input id="quantidade" type="number" min="10" max="1000000" step="1" value="${f.n}" required></label><label class="quantity-slider">Deslize para escolher (escala logarítmica)<input id="quantidade-slider" type="range" min="0" max="1000" value="${Math.round(Math.log10(f.n/10)*200)}" aria-valuetext="${numero(f.n)} fichas"></label><div class="actions quantity-presets">${[10,100,1000,10000,100000,1000000].map(n=>`<button type="button" class="secondary" data-quantidade="${n}">${numero(n)}</button>`).join('')}</div><button class="secondary" type="submit">Gerar e embaralhar lote</button>${botao('Embaralhar de novo','web_f1_shuffle',[],'secondary')}</form><label>Qual ordem você quer?<select id="criterio"><option value="1" ${f.criterio===1?'selected':''}>1 · Só zona</option><option value="2" ${f.criterio===2?'selected':''}>2 · Zona e seção</option><option value="3" ${f.criterio===3?'selected':''}>3 · Zona, seção e horário</option><option value="4" ${f.criterio===4?'selected':''}>4 · Zona, seção, horário e identificador — vale o selo</option></select></label><div class="actions" style="margin-top:15px">${[1,2,3,4].map((a,i) => `<button class="${a===4?'secondary':'primary'}" data-ordenar="${a}" ${(a===1&&!f.bubblePermitido)||(a===3&&!f.bubblePermitido&&f.criterio<4)?'disabled':''}>${['Bubble Sort','Merge Sort','Quick Sort','Comparar os três'][i]}</button>`).join('')}</div>${!f.bubblePermitido?'<p class="hint">Acima de 20.000 fichas, Bubble Sort fica bloqueado: faria cerca de N²/2 comparações e travaria o navegador. Comparar os três usa Merge e Quick no critério 4; nos critérios 1–3, usa só Merge, pois muitos empates tornam Quick Sort quadrático. Escolha a ordem completa para comparar Merge e Quick.</p>':''}<p class="tiny-note">Bubble Sort: compara vizinhos (costuma ser lento). Merge Sort: divide e junta. Quick Sort: escolhe um pivô para separar grupos. Cada método recebe uma cópia do mesmo lote.</p><div class="separator"></div>`;
  const grafico = medidas.length ? medidas.map(m => `<div class="chart-row"><div class="chart-title"><b>${esc(m.nome)}</b><span>${numero(m.comparacoes)} comparações</span></div><div class="chart-track"><span style="width:${Math.max(1,m.comparacoes/maximo*100)}%"></span></div><small>${numero(m.movimentos)} trocas/movimentos · tempo: ${tempo(m.tempo)}<br>Auditoria de ordem completa e integridade: <b>${m.auditado ? 'aprovada' : 'não aprovada'}</b></small></div>`).join('') : '<div class="empty">Escolha um método. Aqui você verá quanto trabalho ele fez.</div>';
  return painel('Sua bancada de fichas','Todos os dados são fictícios. A mesma semente gera o mesmo lote.',`${controles}<div class="heading-row"><h2>Antes · fichas embaralhadas</h2><span class="pill">${numero(f.n)} fichas</span></div>${cartas(f.antes,f.n)}`)+`<div class="two-columns">${painel('Depois · cópia ordenada',f.ultimo ? `Método: ${esc(f.metricas[f.ultimo-1].nome)}. O lote original foi preservado.` : 'A cópia aparece aqui depois da ordenação.',f.ultimo ? cartas(f.depois,f.n) : '<div class="empty">Embaralhado → ordenado<br>Você escolhe o caminho.</div>')}${painel('Quanto trabalho deu?','Barras: comparações. Menor barra = menos comparações, não necessariamente menos tempo.',grafico+'<p class="tiny-note">Uma troca pode contar como três movimentos. Tempo em milissegundos: uma pequena parte de um segundo.</p>')}</div>`;
}
function evidencia(n, fantasma = false) { return `<span ${n&&!fantasma?`data-peca="evidencia-${n}"`:''} class="evidence ${fantasma ? 'ghost' : ''}">${n ? `E${n}` : '?'}</span>`; }
function fase2(g, solver) {
  const f = g.fase2, [fila,pilha,lista,lixeira] = f.areas;
  const itens = a => a.map(n => evidencia(n)).join('');
  const estruturas = `<div class="structure-grid"><section class="structure"><div class="structure-heading">FILA · A ESTEIRA <small>Só sai pela frente →</small></div><div class="beads belt">${itens(fila) || '<span class="tiny-note">Fila vazia</span>'}</div></section><section class="structure"><div class="structure-heading">PILHA · A CAIXA <small>Topo em cima · 3 vagas</small></div><div class="stack">${itens(pilha) || '<span class="empty-text">Caixa vazia</span>'}</div></section><section class="structure custody"><div class="structure-heading">LISTA · SEU COLAR <small>Alvo: ${f.alvo.map(n=>'E'+n).join(' → ')}</small></div><div class="beads">${f.alvo.map((n,i) => `${i ? '<span class="arrow">→</span>' : ''}${i<lista.length ? evidencia(lista[i]) : evidencia(0,true)}`).join('')}</div></section><section class="structure trash"><div class="structure-heading">LIXEIRA <small>Só o que não é do alvo</small></div><div class="beads">${itens(lixeira) || '<span class="tiny-note">Nenhuma evidência descartada</span>'}</div></section></div><div class="triage-status"><span>Falta agora <b>${f.proxima ? 'E'+f.proxima : 'nada ✓'}</b></span><span>Frente da fila <b>${f.frente ? 'E'+f.frente : 'vazia'}</b></span><span>Topo da pilha <b>${f.topo ? 'E'+f.topo : 'vazia'}</b></span></div><div class="hint"><b>Dica do C:</b> ${esc(f.dica)}</div>`;
  const controles = solver ? '' : `<div class="move-grid">${[['FILA → LISTA','Só se for a próxima do alvo.',f.frente],['FILA → PILHA','Guarde para depois; precisa de vaga.',f.frente],['PILHA → LISTA','Só se o topo for a próxima do alvo.',f.topo],['FILA → LIXEIRA','Só se a evidência não faz parte do alvo.',f.frente]].map(([nome,regra,item],i) => botao(`<span>${i+1}</span><div>${nome}<small>${item ? 'Move E'+item : i===2 ? 'Pilha vazia' : 'Fila vazia'} · ${regra}</small></div>`,'web_f2_move',[i+1],'move',`movimento-${i+1}`)).join('')}</div><div class="actions" style="margin-top:13px">${botao('5 · Desfazer última jogada','web_f2_move',[5],'secondary')}${botao('Reiniciar só a triagem','web_f2_reset',[],'text-button')}</div>`;
  let replay = '';
  if (solver) {
    const s = estado.solver;
    replay = painel('O caminho encontrado pela busca','A sequência foi calculada pela Busca em Largura em C, não escrita na página.',`<div class="metric-cards"><div class="metric-card"><b>${s.total}</b><span>movimentos na menor sequência</span></div><div class="metric-card"><b>${s.expandidos}</b><span>situações examinadas</span></div><div class="metric-card"><b>${s.podados}</b><span>repetidas ignoradas</span></div></div><p class="tiny-note">${s.gerados} situações geradas · tempo: ${tempo(s.tempo)}.</p><ol class="replay-list">${s.acoes.map((a,i) => `<li class="${i<s.passo?'done':''}">${esc(a.nome)} (E${a.item})${i<s.passo?' ✓':''}</li>`).join('')}</ol>`);
  }
  return painel('A mesa de triagem','A frente e o topo são escolhidos automaticamente. As regras são conferidas pelo C.',estruturas+controles,'<span class="pill">FILA → LISTA ← PILHA</span>')+replay;
}
function caminhoTexto(caminho, vertices) { return caminho.map(id => esc(vertices[id]?.letra ?? id)).join(' → '); }
function mapaSVG(f) {
  // Coordenadas sao apenas o desenho. Arestas, portas e trilha vem do C.
  const pontos = [[65,55],[255,55],[65,155],[255,155],[65,255],[445,155],[65,355],[445,355]];
  const pos = i => pontos[i];
  const linha = (a,b,classe) => `<line class="road ${classe}" x1="${pos(a)[0]}" y1="${pos(a)[1]}" x2="${pos(b)[0]}" y2="${pos(b)[1]}"/>`;
  return `<svg class="map" viewBox="0 0 520 410" role="group" aria-label="Mapa de Verídia: clique em uma sala para tentar entrar">${f.arestas.map(([a,b]) => linha(a,b,'')).join('')}${f.caminho.slice(1).map((v,i) => linha(f.caminho[i],v,'path')).join('')}${f.vertices.map(v => {const [x,y]=pos(v.id), atual=v.id===f.estado.local;return `<g class="sala" data-mapa="${v.id}" role="button" tabindex="0" aria-label="Ir para ${esc(v.nome)}" transform="translate(${x} ${y})"><circle class="map-node ${atual?'current':''}" r="22"/><text class="node-label ${atual?'current-label':''}" y="5">${esc(v.letra)}</text><text class="node-name" y="37">${esc(v.nome)}</text>${v.oferece ? `<text class="key-label" y="-32">◆ ${v.oferece===1?'SEQUÊNCIA':'AUTENTICAÇÃO'}</text>` : ''}${v.exige ? `<rect class="door ${v.trancado?'':'door-open'}" x="21" y="-6" width="13" height="16" rx="3"/><text x="27.5" y="5" font-size="10" text-anchor="middle" fill="#5d4f31">${v.trancado?'×':'✓'}</text>` : ''}${atual ? '<text data-peca="personagem" class="personagem" x="-8" y="-13">🕵️</text>' : ''}</g>`;}).join('')}</svg>`;
}
function tabelaBuscas(g, cenario = null) {
  const grupos = cenario === null ? [0,1] : [cenario];
  if (!g.fase5.buscas[0][0]) return '<div class="empty">Execute a auditoria ou o Solver para ver as buscas em ação.</div>';
  return `<div class="report-table-wrap"><table><thead><tr><th>Cenário / método</th><th>Examinadas</th><th>Criadas</th><th>Ignoradas</th><th>Movimentos</th><th>Energia</th><th>Tempo</th></tr></thead><tbody>${grupos.map(c => g.fase5.buscas[c].map((m,i) => `<tr class="${i===0?'bfs':''}"><td>${c?'Grande':'Pequeno'} · ${metodos[i]}</td><td>${numero(m.expandidos)}</td><td>${numero(m.gerados)}</td><td>${numero(m.podados)}</td><td>${m.encontrou ? m.movimentos : 'sem solução'}</td><td>${m.energia}</td><td>${tempo(m.tempo)}</td></tr>`).join('')).join('')}</tbody></table></div><p class="tiny-note">Examinadas = situações conferidas. Criadas inclui repetidas. Ignoradas = já estavam na Árvore AVL. As três buscas chamam a mesma regra de movimento. Tempo varia por execução.</p>`;
}
function fase3(g, solver) {
  const f = g.fase3, e = f.estado;
  const destinos = solver ? '<p class="tiny-note">O caminho laranja foi encontrado pela Busca em Largura (BFS) e reaplicado com a regra do modo manual.</p>' : f.destinos.map((d,i) => botao(`<span class="letter">${esc(f.vertices[d.id].letra)}</span><span><b>${i+1} · ${esc(f.vertices[d.id].nome)}</b><small>${esc(d.situacao)}</small></span>`,'web_f3_move',[d.id],`destination ${d.permitido?'':'blocked'}`)).join('');
  return `<div class="two-columns">${painel('Seu mapa de Verídia','As ligações são lidas diretamente do grafo em C.',mapaSVG(f)+'<div class="legend"><span><i></i>Você está aqui</span><span><i class="key"></i>◆ Pista</span><span><i class="door-key"></i>× Porta fechada / ✓ aberta</span><span><i class="path"></i>Sua trilha</span></div>')}${painel('Para onde vamos agora?',`Você está em ${esc(f.vertices[e.local].letra)} · ${esc(f.vertices[e.local].nome)}.`,`<div class="map-info"><span>Energia: <b>${e.energia} de 8</b></span><span class="energy" aria-label="${e.energia} de 8 de energia">${Array.from({length:8},(_,i)=>`<span class="${i<e.energia?'filled':''}"></span>`).join('')}</span></div><p class="tiny-note">Suas pistas: <b>${esc(e.nomesPistas)}</b>. Cada passo gasta 1 de energia.</p><div class="separator"></div>${destinos}${solver?'':botao('Reiniciar só o mapa','web_f3_reset',[],'secondary')}<div class="separator"></div><h2>Trilha registrada pelo C</h2><p class="path-text">${caminhoTexto(f.caminho,f.vertices)}</p>${f.objetivo?'<p class="tiny-note">✓ Destino alcançado com AUTENTICAÇÃO.</p>':''}`)}</div>${solver?painel('Três maneiras de explorar','Busca em Largura usa fila. Busca em Profundidade usa pilha ou chamadas recursivas.',tabelaBuscas(g)):''}`;
}
function desenhoArvore(raiz, prefixo = 'arvore') {
  if (!raiz) return '<div class="empty">Sua árvore está vazia. Experimente inserir 10, depois 20 e 30.</div>';
  const nos = [], linhas = [];
  let ordem = 0, profundidade = 0;
  function posicionar(no, nivel) {
    if (!no) return null;
    const esquerda = posicionar(no.esq,nivel+1);
    const ponto = {no, x:45+ordem++*90, y:38+nivel*75};
    profundidade = Math.max(profundidade,nivel);
    nos.push(ponto);
    const direita = posicionar(no.dir,nivel+1);
    for (const filho of [esquerda,direita]) if(filho) linhas.push(`<line x1="${ponto.x}" y1="${ponto.y}" x2="${filho.x}" y2="${filho.y}"/>`);
    return ponto;
  }
  posicionar(raiz,0);
  const largura = Math.max(450,ordem*90), altura = 90+profundidade*75;
  return `<div class="tree-wrap"><svg class="tree" viewBox="0 0 ${largura} ${altura}" style="min-width:${Math.min(largura,1800)}px;max-height:480px" role="img" aria-label="Árvore AVL, raiz em cima, números menores à esquerda e maiores à direita">${linhas.join('')}${nos.map(({no,x,y})=>`<g data-peca="${prefixo}-${no.chave}" transform="translate(${x} ${y})"><circle r="23"/><text y="4" style="font-size:${String(no.chave).length>6?'8':'11'}px">${no.chave}</text><text class="tree-detail" y="37">altura ${no.altura} · equilíbrio ${no.equilibrio}</text></g>`).join('')}</svg></div>`;
}
function fase4(g, solver) {
  const f = g.fase4;
  const fichas = `<div class="state-cards">${[f.esquerda,f.direita].map((e,i) => `<article class="state-card"><h3>FICHA DA ${i?'DIREITA':'ESQUERDA'}</h3><span class="state-place">${esc(g.fase3.vertices[e.local].letra)}</span><dl><dt>Pistas</dt><dd>${esc(e.nomesPistas)}</dd><dt>Energia</dt><dd>${e.energia}</dd></dl><div class="state-code"><small>CHAVE DO ESTADO</small>${e.chave}</div><code>${esc(e.calculo)}</code></article>`).join('')}</div><p class="tiny-note">A conta usa: pistas × 100 + energia; depois × 100 + número do lugar. C vale 2. Pistas: 0 = nenhuma; 1 = SEQUÊNCIA; 2 = AUTENTICAÇÃO; 3 = ambas.</p>`;
  const pergunta = !solver && f.pergunta<2 ? `<div class="question"><b>${f.pergunta===1?'Agora as duas trilhas terminaram em C com SEQUÊNCIA e energia 5. Compare só o final.':'Compare lugar, pistas e energia. Os estados são iguais ou diferentes?'}</b><div class="actions" style="margin-top:13px">${botao('1 · São iguais','web_f4_answer',[1],'primary','resposta-iguais')}${botao('2 · São diferentes','web_f4_answer',[2],'secondary','resposta-diferentes')}</div></div>` : '<p class="tiny-note">✓ Compare o estado completo, não só o lugar ou o caminho que veio antes.</p>';
  const laboratorio = solver || f.pergunta>=2;
  return painel('Duas fichas, duas situações?','A chave é calculada pela função chave_estado do C.',fichas+pergunta)+(laboratorio ? painel('Laboratório da Árvore AVL','Raiz em cima. Números menores à esquerda, maiores à direita. Os giros são feitos no C.',`${solver?'':`<form id="laboratorio" class="control-grid"><label>Número da figurinha<input id="numero-arvore" type="number" min="-99999999" max="99999999" value="10" required></label><button type="submit" class="primary">Colocar na árvore</button><button type="button" id="buscar-arvore" class="secondary">Procurar número</button></form>`}${f.rotacao?`<div class="hint">${esc(f.rotacao)}</div>`:''}${desenhoArvore(f.arvore)}<div class="rotation-grid">${rotacoes.map((r,i)=>`<div>${r}<b>${f.rotacoes[i]}</b></div>`).join('')}</div><p class="tiny-note">Altura: ${f.altura} níveis. Equilíbrio = altura da esquerda menos altura da direita. Verificação C da árvore: ${f.valida?'aprovada':'não aprovada'}.</p>${solver?'':`<div class="actions" style="margin-top:17px">${botao('Terminar e ganhar o selo 4','web_f4_finish')}${botao('Reiniciar fichas e árvore','web_f4_reset',[],'text-button')}</div>`}`) : `<div class="actions" style="margin-bottom:17px">${botao('Reiniciar as duas perguntas','web_f4_reset',[],'text-button')}</div>`);
}
function celebracao(ilustrativa = false) {
  return `<section class="celebration">${urnaArte(true)}<div><span class="eyebrow" style="color:#dfbdc4">${ilustrativa?'DEMONSTRAÇÃO · SEM CONQUISTAS MANUAIS':'INVESTIGAÇÃO CONCLUÍDA'}</span><h2>O cofre está aberto!</h2><p>${ilustrativa?'Trilha consistente calculada pelo C. Este cofre é ilustrativo: seus selos manuais não mudaram.':'Cinco selos. Uma trilha consistente. Você conferiu cada etapa e desvendou o enigma de Verídia.'}</p><div class="locks">${[1,2,3,4,5].map(n=>cadeado(n,true)).join('')}</div></div></section>`;
}
function fase5(g, solver) {
  const f = g.fase5;
  const b = f.buscas[1][0];
  return `${f.consistente&&f.comparativo?celebracao(solver):''}${painel('A conferência final','A auditoria usa a sua última trilha do mapa. A regra do selo 5 é conferida em C.',`<div class="actions">${[1,2,3,4].map(n=>`<span class="pill">${solver ? 'Prova automática' : 'Selo'} ${n} ${solver?'✓':g.selos&(1<<(n-1))?'✓':'pendente'}</span>`).join('')}</div><p class="path-text">${caminhoTexto(g.fase3.caminho,g.fase3.vertices)}</p><p class="tiny-note">O C confere cada porta, a energia de cada passo e o destino. Sem os quatro selos anteriores, a partida manual não recebe o quinto.</p>${solver?'':`<div class="actions" style="margin-top:17px">${botao('Executar auditoria e comparar buscas','web_f5_run',[],'primary','auditar')}</div>`}${b?`<div class="metric-cards"><div class="metric-card"><b>${b.movimentos}</b><span>movimentos na solução da Busca em Largura</span></div><div class="metric-card"><b>${b.expandidos}</b><span>situações examinadas pela Busca em Largura</span></div><div class="metric-card"><b>${b.energia}</b><span>pontos de energia usados</span></div></div>`:''}`)}${painel('Como cada busca trabalhou','Dois cenários, três métodos. Mesmas regras para todos.',tabelaBuscas(g)+(f.relatorio?`<details><summary>Ler o relatório completo gerado em C</summary><p class="tiny-note">Inclui também os mapas gerados de 20 e 40 lugares. O Merge Sort original ordena os resultados pelo número de situações examinadas.</p><pre>${esc(f.relatorio)}</pre></details>`:''))}`;
}
const desenhistas = [null,fase1,fase2,fase3,fase4,fase5];

// Toda chamada recebe JSON copiado de um buffer estatico do C.
let ocupado = false;
async function chamar(nome, argumentos = []) {
  if (ocupado) return;
  animacaoAtual++;
  const desenhosAnteriores = posicoes();
  const controlesAnteriores = [];
  const demorado = ['web_race','web_f5_run','web_f1_generate','web_f1_shuffle','web_f1_sort','web_solver_start','web_solver_next'].includes(nome);
  if (demorado) {
    ocupado = true;
    const aviso = document.createElement('div');
    aviso.className = 'notice busy'; aviso.setAttribute('role','status');
    aviso.textContent = nome === 'web_f1_generate' ? 'Gerando e embaralhando... aguarde.' : 'Ordenando... aguarde. O C está trabalhando; não feche esta página.';
    $('app').prepend(aviso); $('app').setAttribute('aria-busy','true');
    document.querySelectorAll('button,input,select').forEach(el=>{controlesAnteriores.push([el,el.disabled]);el.disabled=true;});
    await new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)));
  }
  try {
    const retorno = Module.ccall(nome,'string',argumentos.map(()=> 'number'),argumentos);
    const novo = JSON.parse(retorno);
    if (!novo.jogo) { mostrarFalha(novo.message || 'O C não retornou uma partida.'); return; }
    estado = novo;
    renderizar();
    moverDesenhos(desenhosAnteriores);
    if(nome!=='web_init'&&nome!=='web_state') tocarSom(novo.ok);
    if(novo.ok && ['web_f1_sort','web_race'].includes(nome)) reproduzirTraco();
  } catch (erro) { mostrarFalha(`Não consegui conversar com o código C: ${erro.message}`); }
  finally { ocupado = false; $('app').removeAttribute('aria-busy'); controlesAnteriores.forEach(([el,desabilitado])=>{if(el.isConnected) el.disabled=desabilitado;}); }
}
function mostrarFalha(mensagem) {
  $('loading').hidden = true;
  $('app').hidden = false;
  const div = document.createElement('div');
  div.className = 'notice error'; div.setAttribute('role','alert'); div.textContent = mensagem;
  $('app').prepend(div);
}
function abrirFase(n) { fase = n; modoSolver = false; ajuda = true; renderizar(); window.scrollTo(0,0); }
function abrirSolver() { modoSolver = true; ajuda = true; renderizar(); window.scrollTo(0,0); }
function renderizar() {
  const selos = estado.jogo.selos;
  $('loading').hidden = true; $('app').hidden = false;
  $('fases').innerHTML = fases.slice(1).map((f,i)=>`<button class="nav-item ${!modoSolver&&fase===i+1?'active':''}" data-fase="${i+1}" ${estado.podeJogar[i]?'':'disabled'} ${!modoSolver&&fase===i+1?'aria-current="step"':''}><span class="number">0${i+1}</span><span class="nav-text">${f.nome}<small>${['Ordenar e conferir','Organizar evidências','Explorar e reunir pistas','Comparar e guardar estados','Reunir todas as provas'][i]}</small></span><span class="tick">${selos&(1<<i)?'✓':estado.podeJogar[i]?'':'·'}</span></button>`).join('');
  $('abrir-solver').classList.toggle('active',modoSolver);
  $('cofre').innerHTML = `<div class="locks">${[1,2,3,4,5].map(n=>cadeado(n,!!(selos&(1<<(n-1))))).join('')}</div>`;
  const ganhos = [0,1,2,3,4].filter(i=>selos&(1<<i)).length;
  $('progresso').textContent = estado.aberto ? '5 de 5 selos · Cofre aberto!' : `${ganhos} de 5 selos · Cada desafio abre um cadeado.`;
  $('barra-progresso').style.width = `${ganhos*20}%`;
  const n = modoSolver ? estado.solver.fase : fase;
  const g = modoSolver ? estado.solver.jogo : estado.jogo;
  const f = fases[n];
  $('local-pagina').textContent = modoSolver ? 'Modo Solver' : `Fase ${fase} · ${f.nome}`;
  const hero = `<section class="hero"><div><span class="eyebrow">${modoSolver?'MODO SOLVER · OBSERVE PARA APRENDER':`FASE 0${n} · ${f.nome.toUpperCase()}`}</span><h1>${f?f.titulo:'O computador mostra como faz.'}</h1><p>${f?f.resumo:'Escolha uma fase. Os algoritmos originais em C calculam e explicam a solução — sem dar selos.'}</p>${!modoSolver&&n===1?'<p class="ipt-intro">Trabalho acadêmico do IPT · Aprenda estruturas de dados e algoritmos jogando.</p>':''}</div><div class="hero-art">${urnaArte(estado.aberto)}</div></section>`;
  const aviso = `<div class="notice ${estado.ok?'':'error'}" role="status" aria-live="polite"><strong>${estado.ok?'✓':'!'}</strong><span>${esc(estado.message)}</span></div>`;
  const opcoesSolver = `<section class="solver-toolbar"><p><b>Demonstração, não atalho:</b> a memória do Solver é separada. Nenhuma ação aqui concede selos ou muda sua trilha manual.</p><div class="solver-buttons">${[1,2,3,4,5,6].map(i=>botao(i===6?'Resolver todas em sequência':`Fase ${i} · ${fases[i].nome}`,'web_solver_start',[i],'secondary')).join('')}</div></section>`;
  let conteudo = '';
  if (!n) conteudo = `<div class="solver-home">${[1,2,3,4,5,6].map(i=>botao(`<span class="badge-number">${i===6?'✧':'0'+i}</span><b>${i===6?'As cinco fases':fases[i].nome}</b><small>${i===6?'Percorra as demonstrações em sequência. Você avança no seu ritmo.':fases[i].aprender}</small>`,'web_solver_start',[i],'secondary')).join('')}</div>`;
  else {
    let proximo = '';
    if (modoSolver) {
      const s = estado.solver, replay = n===2&&s.passo<s.total;
      proximo = `<div class="solver-next"><div><p><b>Demonstrando a fase ${n}</b>${n===2?` · Passo ${s.passo} de ${s.total}`:''}</p><small>Fila, pilha, Árvore AVL e algoritmos próprios do projeto C.</small></div>${replay||s.todas&&n<5?botao(replay?'Próximo passo do replay':'Próxima fase da demonstração','web_solver_next',[],'primary','solver-proximo'):'<span class="pill">Demonstração concluída · sem selos</span>'}</div>`;
    }
    const aprendido = !modoSolver && (selos&(1<<(n-1))) ? `<section class="learned"><div><strong>✓ SELO ${n} CONQUISTADO · VOCÊ APRENDEU</strong><p>${f.aprendeu}</p></div>${n<5?`<button class="primary" data-fase="${n+1}">Ir para a fase ${n+1} →</button>`:''}</section>` : '';
    conteudo = instrucoes(n)+proximo+aviso+desenhistas[n](g,modoSolver)+aprendido;
  }
  $('app').innerHTML = hero+painelDiversao(modoSolver?0:n)+(modoSolver?opcoesSolver:'')+conteudo+(!modoSolver&&n===1?painelCorrida():'')+(!modoSolver&&n===4?painelQuiz():'')+(!modoSolver&&n===5?painelRanking():'');
  associarEventos();
  eventosDiversao();
}
function associarEventos() {
  document.querySelectorAll('[data-fase]').forEach(b=>b.onclick=()=>abrirFase(Number(b.dataset.fase)));
  document.querySelectorAll('[data-api]').forEach(b=>b.onclick=e=>{e.preventDefault();chamar(b.dataset.api,JSON.parse(b.dataset.args));});
  document.querySelectorAll('svg [data-api]').forEach(b=>b.onkeydown=e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();b.onclick(e);}});
  document.querySelectorAll('[data-mapa]').forEach(b=>{
    b.onclick=()=>{if(!modoSolver) chamar('web_f3_move',[Number(b.dataset.mapa)]);};
    b.onkeydown=e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();b.onclick();}};
    b.setAttribute('aria-disabled',String(modoSolver));
  });
  if($('ajuda')) $('ajuda').onclick=()=>{ajuda=!ajuda;renderizar();};
  document.querySelectorAll('[data-ordenar]').forEach(b=>b.onclick=()=>chamar('web_f1_sort',[Number(b.dataset.ordenar),Number($('criterio').value)]));
  if($('gerar-lote')) {
    const quantidade = $('quantidade'), slider = $('quantidade-slider');
    const sincronizar = n => { quantidade.value=n; slider.value=Math.round(Math.log10(n/10)*200); slider.setAttribute('aria-valuetext',numero(n)+' fichas'); };
    quantidade.oninput=()=>{if(quantidade.validity.valid) { slider.value=Math.round(Math.log10(Number(quantidade.value)/10)*200); slider.setAttribute('aria-valuetext',numero(quantidade.value)+' fichas'); }};
    slider.oninput=()=>sincronizar(Math.round(10*Math.pow(10,Number(slider.value)/200)));
    document.querySelectorAll('[data-quantidade]').forEach(b=>b.onclick=()=>sincronizar(Number(b.dataset.quantidade)));
    $('criterio').onchange=()=>{document.querySelector('[data-ordenar="3"]').disabled=!estado.jogo.fase1.bubblePermitido&&$('criterio').value!=='4';};
    $('gerar-lote').onsubmit=e=>{e.preventDefault();chamar('web_f1_generate',[Number($('semente').value),Number(quantidade.value)]);};
  }
  if($('laboratorio')) {
    $('laboratorio').onsubmit=e=>{e.preventDefault();chamar('web_f4_insert',[Number($('numero-arvore').value)]);};
    $('buscar-arvore').onclick=()=>{if($('laboratorio').reportValidity()) chamar('web_f4_find',[Number($('numero-arvore').value)]);};
  }
}
function iniciar() {
  $('abrir-curadoria').disabled=false;
  $('abrir-curadoria').onclick=()=>{
    $('curadoria-texto').textContent=Module.ccall('web_curadoria','string',[],[]);
    $('curadoria-ia').showModal();
    $('curadoria-ia').scrollTop=0;
  };
  $('reiniciar-tudo').disabled=false;
  $('reiniciar-tudo').onclick=()=>$('confirmar-reset').showModal();
  $('confirmar-reset').onclose=()=>{if($('confirmar-reset').returnValue==='reiniciar'){fase=1;modoSolver=false;ajuda=true;chamar('web_init');}};
  $('abrir-solver').onclick=abrirSolver;
  document.querySelector('.brand').onclick=e=>{e.preventDefault();if(estado)abrirFase(1);};
  chamar('web_init');
}
var Module = {onRuntimeInitialized:iniciar,onAbort:motivo=>mostrarFalha(`O WebAssembly não conseguiu iniciar: ${motivo}. Use um navegador recente e abra o HTML completo da pasta dist.`)};
