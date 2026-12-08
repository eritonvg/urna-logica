# Urna Lógica — roteiro narrado

## 00:00:00,000 · URNA LÓGICA

Bem-vindo a Verídia! Dois detetives usam fichas, criaturas e raciocínio para aprender algoritmos. Vamos conhecer a mesa e jogar um duelo completo!

## 00:00:09,708 · Cinco descobertas abrem o Cofre

Reúna os cinco selos: Bubble, Merge, Quick, Triagem e AVL. Depois, passe pelo Início para abrir o Cofre. Não precisa tirar o número exato.

## 00:00:19,416 · Abra a caixa de Verídia

Estas são imagens reais do kit: tabuleiro de quarenta posições, criaturas, quatro lendárias e lotes. O brilho colorido das lendárias é simulado para impressão comum.

## 00:00:30,084 · Fichas, tapetes e energia

Temos tapetes, números em duas cores, etiquetas, evidências e peões. Use o dado de montar ou um comum. Este marcador de zero a vinte acompanha sua Energia de Auditoria.

## 00:00:41,424 · Prepare sua investigação

Embaralhe os cinco montes separadamente. Cada jogador escolhe uma cor, começa no Início, com vinte PV e sem selos. Para dois algoritmos iguais, use duas cópias do tapete.

## 00:00:52,932 · Role, avance e resolva a casa

Role o dado. No exemplo, saiu três: avance três casas. Só a chegada ativa o desafio. Casas Bubble, Merge e Quick são Arenas para os dois jogadores.

## 00:01:03,528 · Cada casa ensina uma ideia

Triagem e AVL são desafios individuais: o adversário lê e confere. Acertou, recebe o selo. Errou, sem selo e sem dano. Na Sorte, cumpra o efeito da carta.

## 00:01:14,964 · Conheça os quatro cantos

Praça da Urna: descanso. Auditoria: role novamente. Um a três, perde o próximo turno; quatro a seis, avança duas casas sem ativar. Vá para a Auditoria envia à casa dez e dá uma pausa.

## 00:01:27,744 · Energia continua entre duelos

PV não reiniciam. O valor da criatura é teto, não cura: abaixe se estiver acima. Ao zerar, vá à Auditoria, recupere dez PV e perca o próximo turno.

## 00:01:38,364 · Ana × Beto: revelem suas criaturas

Ana tirou Merge; Beto, Bolhinha. Montem o lote: sete A, três B, nove C, um D. Cada um usa quatro fichas no próprio tapete. A letra acompanha o número.

## 00:01:49,344 · Antes de ordenar: ajuste os PV

Ana ajusta seus 20 PV ao teto de 16. Beto mantém 20. Os estados e contadores desta demonstração vieram do código C.

## 00:01:58,572 · Ana organiza com Merge

Ana divide em dois pares: sete e três; nove e um. Dividir não compara valores. O contador está em zero.

## 00:02:06,552 · Ana organiza com Merge

Ela divide o par esquerdo em fichas sozinhas. Ainda não comparou valores: continua em zero.

## 00:02:12,852 · Ana organiza com Merge

Intercale: três vem antes de sete. O par fica três B, sete A. Primeira comparação!

## 00:02:19,224 · Ana organiza com Merge

Agora divide o par direito: nove C e um D. O contador permanece em uma comparação.

## 00:02:25,572 · Ana organiza com Merge

Intercalando o par direito, um vem antes de nove. Agora são duas comparações acumuladas.

## 00:02:32,136 · Ana organiza com Merge

Junte os pares, escolhendo a menor frente. Resultado: um D, três B, sete A, nove C. Total: 5 comparações.

## 00:02:41,052 · Beto ordena com a Bolhinha

No Bubble, compare vizinhos do fim para o começo. Troque se o da direita for menor. Acompanhe o estado após cada passada.

## 00:02:48,840 · Beto segue as passadas do C

Na primeira passada, o um chega ao começo. Fica um D, sete A, três B, nove C. Foram três comparações.

## 00:02:56,580 · Beto segue as passadas do C

Na segunda passada, três fica antes de sete. Já está ordenado, mas não terminou! São cinco comparações acumuladas.

## 00:03:05,016 · Beto segue as passadas do C

A terceira passada não muda as posições, mas compara novamente. Esta versão não tem parada antecipada. Total: 6 comparações.

## 00:03:14,220 · Ana vence este duelo!

Ambos acertaram. Ana fez 5; Beto, 6 comparações. Ana ganha selo Merge. Beto perde 1 PV, ficando com 19, e a Bolhinha avança uma casa sem ativar. Ana permanece com 16.

## 00:03:27,624 · Correto primeiro, comparações depois

Um errou? O outro vence. Contagens iguais e ambos corretos: empate, sem dano nem selo. Bubble pode empatar com Quick em seis a seis. Ambos erraram: um PV perdido para cada um.

## 00:03:39,948 · Triagem: fila do lanche e pilha de pratos

Carta T zero um: evidências um, dois, três e quatro na fila. Fila tira o primeiro; pilha tira o último colocado. Siga os estados do C.

## 00:03:50,088 · Primeiro: da fila para a pilha

Desenfileire e empilhe a um, depois a dois. A dois ficou no topo. A fila ficou com três e quatro.

## 00:03:57,228 · Depois: escolha a saída certa

Desempilhe a dois para a saída. Depois desenfileire a três para a saída. A um ainda está na pilha.

## 00:04:04,104 · Confira o resultado da Triagem

Desempilhe a um e desenfileire a quatro. Saída: dois, três, um, quatro. Fila e pilha vazias. Acertou? Selo Triagem!

## 00:04:13,860 · AVL: uma árvore que se equilibra

Carta A zero três: insira três, um, dois. Menores à esquerda; maiores à direita. Surge um cotovelo. O C indica rotação esquerda-direita: ED.

## 00:04:24,888 · ED · primeiro giro à esquerda

Primeiro, gire só o ramo esquerdo para a esquerda. Dois sobe; um fica à esquerda dele. São fotografias da rotação real do C.

## 00:04:33,636 · ED · depois giro à direita

Depois, gire a árvore inteira para a direita. Raiz dois, um à esquerda, três à direita. Ficou equilibrada! Acertar dá selo AVL.

## 00:04:43,320 · As quatro lendárias

Baleia anula a perda de PV, não a derrota. Dragão vencedor avança duas casas. Raposa vencedora escolhe outra cor de selo. Cervo troca o selo de uma missão individual correta por qualquer cor.

## 00:04:55,980 · Ajuda que não altera o cálculo

Guarde um suporte e compre até sair criatura. Torre protege PV; Fileira dá turno extra sem encadear; Arvorinha cura três até vinte, antes do teto. Poderes não alteram comparações.

## 00:05:08,592 · Cinco selos? Volte ao Início!

Conseguiu os cinco selos? Volte ao Início para abrir o Cofre. Na variante rápida, escolham três cores como meta. O relógio nunca substitui as comparações do C.

## 00:05:19,428 · Aprender é explicar seus passos

Explique o que compara e por que troca. Verídia é fictícia, sem dados eleitorais reais. Trabalho acadêmico do IPT, Instituto de Pesquisas Tecnológicas. Boa investigação!
