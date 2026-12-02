/* Apresentacao apenas: notas, quadros, previsao e vitoria chegam do C. */
let animacaoAtual = 0, velocidade = 30, contextoSom;
const memoriaLocal = {
  ler(chave, padrao) { try { return JSON.parse(localStorage.getItem(chave)) ?? padrao; } catch { return padrao; } },
  gravar(chave, valor) { try { localStorage.setItem(chave, JSON.stringify(valor)); return true; } catch { return false; } }
};
let silencioso = memoriaLocal.ler('urna-silencio', true);
const nomesGiros = ['Nenhuma rotação','Simples à direita (EE)','Simples à esquerda (DD)','Dupla esquerda-direita (ED)','Dupla direita-esquerda (DE)'];
const criteriosEstrelas = ['', 'Ordem completa na primeira tentativa: 3 estrelas. Até 2 recusas: 2; mais: 1.', 'Conclua em 7 movimentos sem recusa: 3 estrelas. Sem recusa e mais movimentos, ou até 2 recusas: 2; mais: 1. Desfazer também conta.', 'Chegue com pelo menos 3 de energia sem recusa: 3 estrelas. Energia menor ou até 2 recusas: 2; mais: 1.', 'Responda e termine sem erro: 3 estrelas. Até 2 recusas: 2; mais: 1.', 'Audite com os quatro selos e sem recusa: 3 estrelas. Até 2 recusas: 2; mais: 1. Bônus final: 100 pontos.'];

// Falta de armazenamento ou audio nao impede jogar offline.
function tocarSom(ok) {
  if (silencioso) return;
  try {
    const Audio = window.AudioContext || window.webkitAudioContext;
    if (!Audio) return;
    contextoSom ||= new Audio();
    contextoSom.resume().catch(()=>{});
    const oscilador = contextoSom.createOscillator(), ganho = contextoSom.createGain();
    oscilador.frequency.value = ok ? 660 : 180;
    ganho.gain.setValueAtTime(.045, contextoSom.currentTime);
    ganho.gain.exponentialRampToValueAtTime(.001, contextoSom.currentTime+.12);
    oscilador.connect(ganho); ganho.connect(contextoSom.destination);
    oscilador.start(); oscilador.stop(contextoSom.currentTime+.13);
  } catch { /* Audio indisponivel: a partida continua. */ }
}

// Coordenadas do DOM sao usadas somente para interpolar desenhos reais.
function posicoes() {
  const mapa = new Map();
  document.querySelectorAll('[data-peca]').forEach(e=>mapa.set(e.dataset.peca,e.getBoundingClientRect()));
  return mapa;
}
function moverDesenhos(antes) {
  if (matchMedia('(prefers-reduced-motion: reduce)').matches || !velocidade) return;
  document.querySelectorAll('[data-peca]').forEach(e=>{
    const a = antes.get(e.dataset.peca), b = e.getBoundingClientRect();
    const escala=e instanceof SVGElement ? e.parentElement.getScreenCTM() : null;
    if (a) e.animate([{translate:`${(a.x-b.x)/(escala?.a||1)}px ${(a.y-b.y)/(escala?.d||1)}px`},{translate:'0px 0px'}],{duration:velocidade*8,easing:'ease-out'});
  });
}

function desenharQuadro(t,i) {
  $('traco-quadro').innerHTML=t.quadros[i].map(id=>`<span class="trace-card ${t.comparados[i].includes(id)?'comparing':''}" data-peca="traco-${id}">VR-${String(id).padStart(4,'0')}</span>`).join('');
}

// Reproduz a ordem fotografada pelo comparador C, sem comparar ou ordenar em JS.
async function reproduzirTraco() {
  const codigo = ++animacaoAtual, t = estado.diversao.traco;
  if (!t.quadros.length || !velocidade || matchMedia('(prefers-reduced-motion: reduce)').matches) return;
  for (let i=0; i<t.quadros.length && codigo===animacaoAtual; i++) {
    const alvo = $('traco-quadro'); if (!alvo) break;
    const antes = posicoes();
    desenharQuadro(t,i);
    $('traco-passo').textContent = `Fotografia ${i+1} de ${t.quadros.length} · ordem real do C`;
    moverDesenhos(antes);
    await new Promise(resolve=>setTimeout(resolve,velocidade));
  }
}

function painelDiversao(n) {
  const p = estado.diversao, nota = p.fases[n-1];
  return painel('Sua investigação vale estrelas','Pontos, estrelas e medalhas calculados exclusivamente no C.',`<div class="score-total">${p.total} pontos <span>${nota ? '★'.repeat(nota.estrelas)+'☆'.repeat(3-nota.estrelas) : ''}</span></div><p>${criteriosEstrelas[n] || 'O Solver demonstra, sem pontuar.'}</p><p class="tiny-note">Cada selo fixa sua nota: 100 + 100 por estrela. Reiniciar a fase não apaga erros nem permite acumular pontos. Recomeçar toda a investigação zera a sessão.</p><div class="actions"><button id="som" class="secondary">${silencioso?'Ativar som':'Silenciar'}</button><label>Velocidade<select id="velocidade"><option value="120" ${velocidade===120?'selected':''}>Devagar</option><option value="30" ${velocidade===30?'selected':''}>Rápida</option><option value="0" ${!velocidade?'selected':''}>Sem animações</option></select></label><button id="pular-animacao" class="secondary">Pular animação</button></div><div class="medals">${['Sem erros','Mestre da AVL','Corredor','Detetive completo'].map((m,i)=>`<span class="pill ${p.medalhas&(1<<i)?'medal-earned':''}">${p.medalhas&(1<<i)?'🏅':'○'} ${m}</span>`).join('')}</div><p class="tiny-note">Sem erros: cinco selos sem recusa. Mestre da AVL: quatro previsões certas. Corredor: aposta certa. Detetive completo: cinco selos.</p>`);
}
function painelCorrida() {
  const p=estado.diversao, f=estado.jogo.fase1;
  return painel('Corrida dos algoritmos','Aposte antes de correr! Vence o menor número de comparações; empates aceitam qualquer vencedor.',`<p>Cada algoritmo permitido recebe uma cópia do mesmo lote. As barras e os tempos acima são os resultados reais do C. Uma aposta por investigação; acerto vale 150 pontos.</p><div class="actions">${[1,2,3].map((a,i)=>`<button class="secondary" data-api="web_race" data-args="[${a}]" ${p.corrida || a===1&&!f.bubblePermitido?'disabled':''}>Apostar em ${['Bubble Sort','Merge Sort','Quick Sort'][i]}</button>`).join('')}</div>${p.corrida?`<p>Resultado C: ${p.corrida===1?'aposta certa, +150 pontos!':'sem bônus desta vez.'} Vencedor: ${['Bubble Sort','Merge Sort','Quick Sort'][p.vencedor-1]}.</p>`:''}<p class="tiny-note">Acima de 20.000, só Merge e Quick disputam, sempre na ordem completa.</p>${f.n<=40?'<h3>Passos reais da ordenação</h3><p class="tiny-note">Fotografias antes de cada comparação e ao final; movimento das fichas vem das cópias/trocas reais. Em comparar os três, mostramos o último método. O relógio inclui a captura.</p><p id="traco-passo" aria-live="off">Escolha um método para ver os passos.</p><div id="traco-quadro" class="trace-board"></div>':'<p class="hint">Para animar fichas, gere de 10 a 40. Lotes maiores não gravam traço.</p>'}`);
}
function painelQuiz() {
  const q=estado.diversao.quiz;
  return painel('Adivinhe a rotação','Veja a árvore antes. O C testa uma cópia com avl_inserir para prever o giro.',`<p>Cinco perguntas por investigação; cada acerto vale 50 pontos. Quatro acertos dão a medalha Mestre da AVL.</p><div class="actions">${botao('Novo desafio de rotação','web_rotation_start',[],'secondary')}</div>${q.chave?`<h3>${q.respondido?'Inserção realizada':'Qual giro ao inserir '+q.chave+'?'}</h3>${desenhoArvore(q.arvore,'quiz')}${q.respondido?`<p>Resposta calculada no C: <b>${nomesGiros[q.resposta+1]}</b>.</p>`:`<div class="actions">${nomesGiros.map((g,i)=>botao(g,'web_rotation_answer',[i],'secondary')).join('')}</div>`}`:''}<p>${q.acertos} acertos em ${q.rodadas} respostas.</p>`);
}
function lerRanking() {
  const lista=memoriaLocal.ler('urna-ranking',[]);
  return Array.isArray(lista)?lista.slice(0,10).filter(r=>r&&typeof r.nome==='string'&&Number.isInteger(r.pontos)&&r.pontos>=0):[];
}
function painelRanking() {
  return painel('Mural local de detetives','Top 10 só neste navegador. Não há envio de nomes ou dados.',`<label>Seu nome (opcional)<input id="nome-ranking" maxlength="24" placeholder="Detetive de Verídia"></label><div class="actions"><button id="salvar-ranking" class="primary">Guardar pontuação</button><button id="limpar-ranking" class="secondary">Limpar ranking</button></div><ol>${lerRanking().map(r=>`<li>${esc(r.nome)} — ${r.pontos} pontos</li>`).join('')}</ol><p id="ranking-aviso" role="status"></p>`);
}
function eventosDiversao() {
  $('som').onclick=()=>{silencioso=!silencioso;memoriaLocal.gravar('urna-silencio',silencioso);$('som').textContent=silencioso?'Ativar som':'Silenciar';tocarSom(true);};
  document.documentElement.style.setProperty('--duracao-animacao',`${velocidade*8}ms`);
  document.documentElement.toggleAttribute('data-sem-animacao',!velocidade);
  $('velocidade').onchange=()=>{velocidade=Number($('velocidade').value);animacaoAtual++;document.documentElement.style.setProperty('--duracao-animacao',`${velocidade*8}ms`);document.documentElement.toggleAttribute('data-sem-animacao',!velocidade);document.getAnimations().forEach(a=>{if(a.effect.getTiming().iterations!==Infinity)a.finish();});};
  $('pular-animacao').onclick=()=>{animacaoAtual++;document.getAnimations().forEach(a=>{if(a.effect.getTiming().iterations!==Infinity)a.finish();});if($('traco-passo')) {const t=estado.diversao.traco;if(t.quadros.length)desenharQuadro(t,t.quadros.length-1);$('traco-passo').textContent='Animação pulada. Resultado final já conferido pelo C.';}};
  if($('salvar-ranking')) {
    $('salvar-ranking').onclick=()=>{
      const lista=lerRanking();
      for(let i=0;i<10;i++) Module.ccall('web_rank_slot',null,['number','number'],[i,lista[i]?.pontos??-1]);
      const posicao=Module.ccall('web_rank_position','number',[],[]);
      lista.splice(posicao,0,{nome:$('nome-ranking').value.trim()||'Detetive de Verídia',pontos:estado.diversao.total});
      const ok=memoriaLocal.gravar('urna-ranking',lista.slice(0,10));renderizar();
      $('ranking-aviso').textContent=ok?'Pontuação guardada neste navegador.':'Armazenamento indisponível neste navegador.';
    };
    $('limpar-ranking').onclick=()=>{memoriaLocal.gravar('urna-ranking',[]);renderizar();};
  }
}
