<p align="center">
  <img src="docs/images/banner.png" alt="Resolve: combate de sabre por tempo para o Jedi Academy" width="100%">
</p>

<p align="center">
  <b>Combate de sabre por tempo para o multiplayer de <i>Star Wars Jedi Knight: Jedi Academy</i>.</b><br>
  Erga a guarda na hora certa, quebre a postura do adversário, acerte o golpe decisivo.
</p>

<p align="center">
  <a href="#instalação"><img alt="Versão 1.3.4" src="https://img.shields.io/badge/versão-1.3.4-3FE0FF?style=flat-square"></a>
  <a href="https://github.com/brunomaciel-arch/Resolve/actions/workflows/build.yml"><img alt="Build" src="https://github.com/brunomaciel-arch/Resolve/actions/workflows/build.yml/badge.svg"></a>
  <a href="LICENSE.txt"><img alt="Licença: GPLv2" src="https://img.shields.io/badge/licença-GPLv2-FFB020?style=flat-square"></a>
  <a href="https://github.com/JACoders/OpenJK"><img alt="Feito sobre o OpenJK" src="https://img.shields.io/badge/feito%20sobre-OpenJK-F2F6FA?style=flat-square"></a>
  <img alt="Windows e Linux, 64 bits" src="https://img.shields.io/badge/plataforma-Windows%20%7C%20Linux%20(64%20bits)-8899AA?style=flat-square">
  <img alt="Inglês e português" src="https://img.shields.io/badge/idioma-EN%20%7C%20PT--BR-8899AA?style=flat-square">
</p>

<p align="center">
  <a href="README.md">English</a> ·
  <a href="#instalação">Instalação</a> ·
  <a href="#como-se-joga">Como se joga</a> ·
  <a href="docs/CVARS.md">Opções</a> ·
  <a href="docs/BUILDING.md">Compilar</a> ·
  <a href="resolve-assets/docs/CHANGELOG.md">Histórico</a>
</p>

<p align="center">
  <img src="docs/images/duel.webp" alt="Um duelo filmado no Photo mode: lâminas cruzadas, faíscas e contra-ataque com o planeta ao fundo" width="100%">
</p>
<p align="center"><sub>Filmado com o Photo mode (F8). Enquadramento, câmera lenta e cor feitos na edição.</sub></p>

---

O **Resolve** troca o bloqueio automático do sabre do Jedi Academy pelo **bloqueio por tempo**.
Segure o bloqueio logo antes do golpe e a defesa é perfeita; segure tempo demais e a guarda
enfraquece. A stamina dá lugar à **Postura**, no espírito de *Sekiro*: só a barra de quem defende
enche, e a barra cheia quebra a guarda. Bots e NPCs com sabre seguem as mesmas regras, o
sabre tem lâmina, rastro e cores RGB novos, e toda a
interface (menus, telas de carregamento, placar e HUD) é nova, em português e inglês.

O Resolve é um mod sobre o [OpenJK](https://github.com/JACoders/OpenJK). Ele só mexe nos módulos
`game`, `cgame` e `ui`; o motor continua o mesmo, e o mod roda igual no
[EternalJK](https://github.com/JediofFreedom/JoF_EJK).

## Imagens

<table>
  <tr>
    <td><img src="docs/images/menu_main.jpg" alt="Menu principal"></td>
    <td><img src="docs/images/menu_resolve.jpg" alt="Opções do Resolve: presets de regras e dificuldade dos bots"></td>
  </tr>
  <tr>
    <td align="center"><sub>Menu principal</sub></td>
    <td align="center"><sub>Presets de regras e dificuldade dos bots (F7)</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/menu_loading.jpg" alt="Tela de carregamento do mapa"></td>
    <td><img src="docs/images/menu_scoreboard.jpg" alt="Placar"></td>
  </tr>
  <tr>
    <td align="center"><sub>Carregamento do mapa</sub></td>
    <td align="center"><sub>Placar</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/menu_servers.jpg" alt="Lista de servidores"></td>
    <td><img src="docs/images/menu_saber.jpg" alt="Personalização do sabre"></td>
  </tr>
  <tr>
    <td align="center"><sub>Servidores</sub></td>
    <td align="center"><sub>Personagem: sabre, com cristais kyber, estilos e rastro</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/menu_ingame.jpg" alt="Menu dentro do jogo, sobre a partida"></td>
    <td><img src="docs/images/menu_profile.jpg" alt="Aba Perfil com o personagem e os números"></td>
  </tr>
  <tr>
    <td align="center"><sub>Menu dentro do jogo</sub></td>
    <td align="center"><sub>Personagem: perfil</sub></td>
  </tr>
</table>

<p align="center"><img src="docs/images/hud.jpg" alt="A HUD num bloqueio perfeito" width="100%"></p>

<sub>Desenhadas fora do jogo pelo próprio código do mod (os mesmos programas dos testes), sobre fotos tiradas no jogo. No jogo, o menu
principal mostra as fotos dos mapas, e os menus de Personagem, o seu personagem e o seu sabre em 3D.</sub>

## Como se joga

<p align="center">
  <img src="docs/images/trailer.gif" alt="Jogo: bloqueios perfeitos, um ataque aparado e choques de sabre contra um bot Desann" width="100%">
</p>
<p align="center"><sub>Gravado no jogo contra um bot Desann. Cor, câmera lenta e profundidade de campo feitas na edição.</sub></p>

<p align="center"><img src="docs/images/hero_perfect.jpg" alt="Um bloqueio perfeito: 27 ms de guarda, guarda pesada, +20 de postura para quem atacou" width="100%"></p>

<p align="center"><img src="docs/images/timing.png" alt="Janelas do bloqueio por tempo" width="100%"></p>

- **Bloqueio por tempo.** Segure o bloqueio (botão direito com as teclas recomendadas). O sabre segue
  o golpe sozinho: a mira não importa, só o tempo. Tudo o que vem pela frente ou pelos lados (240°)
  pode ser defendido; golpes pelas costas sempre acertam.
- **Perfeito** (até 150 ms de guarda): sem dano, sua postura sobe só +3 e a de quem atacou sobe +20,
  com 0,4 s de desequilíbrio. **Bloqueio** (até 2 s): sem dano, +15 de postura. **Ruim** (mais de
  2 s): 25% do dano passa, +40 de postura. Soltar e apertar de novo em menos de 0,4 s sem
  ter defendido nada não renova a guarda: o tempo dela continua, sem perfeito. Quem defendeu um golpe de sabre pode reapertar
  na hora, com a guarda nova e direito ao perfeito.
- **Postura.** Defender enche a sua barra; atacar é de graça. Ela volta a cair 3 s depois do último
  ganho, 5 pontos por segundo.
- **Postura quebrada.** Barra cheia deixa você aberto por 1,5 s: sem bloquear nem atacar, e o próximo
  golpe é **decisivo** (+50% de dano). O golpe joga você para o lado aonde ia, e 0,6 s depois já dá para
  andar e tentar fugir dele. A barra **continua cheia** depois: 1 s após a quebra ela começa a cair, 15 pontos por
  segundo, mesmo correndo ou ferido. Golpear deixa a queda pela metade. Se atacarem você, ou defenderem o seu golpe, ela trava no valor em que estava até passarem 3 s
  sem outro ataque. Com a barra cheia, qualquer ganho quebra de novo, menos o bloqueio perfeito, que nunca quebra quem o faz.
- **A guarda tem peso.** A vista treme um pouco a cada defesa, mais conforme a sua Postura enche. A partir de 80, o
  seu sabre zumbe instável, uma batida grave acelera e a barra treme. Depois de um perfeito, a lâmina fica branca, um anel se
  fecha enquanto o seu contra-ataque causa dano a mais, e cada um seguido soa uma nota mais alto. Tudo opcional em
  **F7 › Guarda e Postura**.
- **Guarda pesada.** Andando com a tecla de andar na guarda, os bloqueios custam metade, o
  normal vai até 3 s e o ruim deixa passar só 12,5% do dano. Correndo com a guarda erguida o personagem passa a
  andar, mas sem a guarda pesada.
- **Swingblock** (como no *Movie Battles II*). Segure o bloqueio durante o seu golpe e a guarda sobe
  assim que ele acaba. Nesse tempo, chutes e socos pela frente não entram. No ar não vale.
- **Ataque rápido.** Na guarda, segure também o ataque e solte o bloqueio: o golpe sai sem a
  preparação (custa 10 de postura).
- **Contra-ataque e desarme.** Depois de um perfeito, o próximo golpe em 0,6 s tira 25% a mais, e o outro não
  consegue erguer a guarda enquanto o braço está jogado para trás (1,2 s, com qualquer número de sabres); um
  perfeito contra quem está acima de 80 de postura arranca o sabre da mão dele.
- **Finta.** Durante o golpe, até pouco antes de a lâmina chegar (85% dele), a tecla do sabre cancela o ataque. Cada finta seguida custa mais da
  sua Postura (4, 8, 12, 16...), e o primeiro golpe depois dela pressiona um pouco mais quem defende.
- **Varie os golpes.** Golpes seguidos na mesma direção pressionam cada vez menos: 15, 12, 9, 6. Mudar a direção volta a 15.
- **Chute, com tecla própria, em todos os estilos.** Depois do seu perfeito, é uma escolha: golpear tira mais vida; chutar
  soma +15 de Postura e derruba. Também derruba quem está na abertura de um especial ou com 80 de Postura ou mais; nos
  outros, +5 e um empurrão leve. São 5 s entre chutes, mesmo errando, e quem cai pode sair rolando depois de 0,4 s.
- **Especiais** (estocada, kata, ataques saltando) passam pela guarda, mas custam 20 de postura a
  quem usa e o deixam aberto por 1 s. O golpe em quem está caído (para a frente e ataque) é de
  graça. **Chutes** são segurados pela guarda.
- **A Força** não desliga sabres, e o Empurrão só derruba quem está com a postura em 80 ou mais.
- **Defesa de sabre 3 segura o Relâmpago da Força**: de frente, com a guarda erguida ou no swingblock, ele não causa dano.
  Gasta 10 pontos de Força por segundo; sem Força, ele passa.

<table>
  <tr>
    <td><img src="docs/images/menu_combat.jpg" alt="Aba Combate do menu F7"></td>
    <td><img src="docs/images/menu_guard.jpg" alt="Aba Guarda e Postura do menu F7"></td>
  </tr>
</table>

### Estilos de luta

Com um sabre, escolha o seu conjunto em **Personagem › Sabre**: o clássico (Rápido, Médio e Forte),
**Desann + 1**, **Tavion + 1** ou **Saber & Blaster Pistol**. A tecla de estilo passa só pelos estilos do conjunto, e
`/rs_style tavion` vai direto a um deles.

Nenhum combo é sem fim: o Rápido, o Tavion, os dois sabres e o bastão param em 5 golpes, e o Desann em
4. O servidor pode mudar (`rs_combo*`) ou voltar à regra do jogo original (`rs_allStyles 0`).

### Saber & Blaster Pistol

Um estilo próprio, para um sabre: os golpes do Desann ou do Tavion, à sua escolha, com uma DL-44 na mão esquerda. A
pistola fica na coxa esquerda até você mirar.

<p align="center"><img src="docs/images/pistol.webp" alt="Tiros com a mão esquerda contra um bot que os defende com dois sabres" width="100%"></p>

- **Segure o ataque alternativo** para puxar e mirar; o ataque atira. Soltou, ela volta ao coldre. No meio de um golpe, ela
  espera o golpe acabar.
- **Mais rápida que a pistola comum**: atira 30% mais vezes, e o tiro viaja 30% mais rápido.
- **O bloqueio** desfaz a mira e ergue a guarda na hora, com a janela do perfeito inteira.
- **O cano acompanha a linha real do tiro**, e a mira marca onde ele acerta.
- **Duas poses de mira**, que todos veem, e a câmera em qualquer um dos ombros, em **F7 › Saber & Blaster Pistol**.

<table>
  <tr>
    <td><img src="docs/images/photo_pistol.jpg" alt="O tiro sai da pistola na mão esquerda, com o sabre recolhido"></td>
    <td><img src="docs/images/menu_pistol.jpg" alt="Aba Saber &amp; Blaster Pistol do menu F7"></td>
  </tr>
</table>

Neste estilo o ataque alternativo é só a mira: sem arremesso do sabre. O especial dos dois botões, de Desann e Tavion, só sai em duelo privado, onde a pistola fica no coldre. A pistola não vale em duelo privado, Siege nem Jedi Master, e os bots não usam. O servidor
desliga com `rs_pistolRule 0`.

### Coldre

Fora da mão, o sabre fica à mostra: no cinto, um de cada lado com dois sabres, ou nas costas (ou atrás da
cintura) com o bastão. O cabo acompanha o corpo no ragdoll. São três jeitos de guardar:

- **Pegar outra arma.**
- **Sozinho**: 3 segundos depois de apagar a lâmina. Atacar ou acender traz de volta na hora.
- **Segurar a tecla do sabre** (`1`): mãos livres. O ataque dá socos e o ataque alternativo chuta
  para o lado em que você anda; um toque no `1` ou o bloqueio saca, já aceso.

O toque no `1` continua ligando e apagando a lâmina e, durante o golpe, continua sendo a finta. Opções em
**F7 › Efeitos**.

### Mira

**F7 › Mira** tem as miras do jogo, 16 novas e as que você instalar, com tamanho, opacidade e cor RGB própria. Mods de
mira em `.pk3` vão em `base` ou `resolve` e aparecem sozinhos. Para usar uma imagem sua, ponha um PNG ou TGA (com
transparência, 64x64 ou 128x128) em `GameData/resolve/gfx/crosshairs`. O flash do bloqueio perfeito pode ficar na
borda da tela, na mira, ou desligado.

### Armas de fogo

Segure o bloqueio (botão direito) para **mirar**. Na mira, o ataque atira e o ataque alternativo é o tiro especial de cada
arma. Sem mirar, a arma fica abaixada: o ataque dá um soco e o alternativo chuta. Mirar faz o personagem andar, como na guarda
do sabre.

- **Zoom leve**, câmera por cima do ombro em terceira pessoa e uma **mira própria para cada arma**. Ela abre no ar,
  ou antes de você frear, até onde o tiro pode ir (3 graus), e mostra a carga dos tiros segurados. Parado ou andando, o tiro
  sai como no JKA.
- **Tiro devolvido no perfeito**: com a guarda erguida há menos de 150 ms, o tiro volta com 50% a mais de dano. Com
  **Defesa de sabre 3, todos vão para a sua mira**. Com 1 e 2, só o primeiro de cada guarda. Fora dessa janela, ele vai para
  onde o Jedi Academy manda.
- **Defender tiros custa Postura**: um quinto do dano deles, quase o triplo disso com a guarda no vermelho, e metade na
  guarda pesada. Um segundo de tiros nunca custa mais que um golpe de sabre.
- **Coldre sozinho**: 8 segundos sem mirar nem atirar e a pistola vai para a perna, as outras armas para as costas. Mirar
  traz de volta na hora.
- **HUD**: nome, munição em segmentos e uma tira de troca de armas, poderes e itens no estilo do Resolve.

<p align="center"><img src="docs/images/menu_guns.jpg" alt="Aba Armas de fogo do menu F7" width="80%"></p>

Granadas, minas, armas fixas e veículos continuam como no JKA. Bots miram e atiram pela mesma regra. Opções em
**F7 › Armas de fogo**; o servidor desliga a regra com `rs_gunAim 0`.

### Duelos privados

O duelo privado acontece numa **dimensão própria**: o mesmo mapa, só para os dois que aceitaram. Corpos, lâminas, tiros,
Força e sons dos outros não entram, e vários duelos acontecem ao mesmo tempo. Desafie com o sabre na mão, como no Jedi
Academy; só dá para desafiar ou aceitar depois de **5 segundos sem lutar**.

<p align="center"><img src="docs/images/duel_dimension.webp" alt="Um duelo privado na sua própria dimensão: um sabre branco contra dois" width="100%"></p>

- **De fora**, você vê os duelistas e passa por eles, então dá para assistir de perto sem atrapalhar. Também dá para
  deixá-los translúcidos ou escondê-los, com os sons.
- **Os dois começam com a vida cheia**: ela sobe durante a contagem, e ninguém se machuca até o duelo começar
  (`rs_duelHeal`).
- **Quem vence** volta com a vida e a Força cheias, o escudo de antes do duelo e a Postura zerada. Um duelo cancelado
  (longe demais, ou alguém saiu) devolve aos dois a vida e o escudo de antes.
- **Bots aceitam**, mesmo no meio da luta com eles.
- A tela mostra a troca de dimensão, para que cada uma serve e o seu **placar** contra aquele adversário.
- **O brilho** em volta de vocês dois durante o duelo pode ser desligado.
- **Mensagens automáticas no chat** ao entrar no servidor e ao começar, vencer ou perder um duelo. `{nome}` vira o nome
  do adversário. Vêm vazias.

<p align="center"><img src="docs/images/menu_duels.jpg" alt="Aba Duelos do menu F7" width="80%"></p>

Tudo fica na **aba Duelos** do menu F7, ou no console: `/rs_duelView 0-2`, `/rs_msg vencer Boa luta, {nome}!`.
Servidor: `/rs_duelIsolate`, `/rs_duelHeal`, `/rs_duelCalm`, `/rs_duelDistance`.

### Arena

Uma terceira dimensão, para um grupo: o mesmo mapa, só com **quem entrou nela**. A Principal não vê, não ouve e não acerta, e
`/rs_dim` leva e traz. FFA e Team FFA.

- **Com bots**: eles ficam onde estão até você os levar. `/rs_dim arena 3` leva os três mais perto, e `/rs_dim principal 32`
  traz todos de volta.
- **Não serve de fuga**: são 5 segundos sem lutar com outro jogador (`rs_arenaCalm`).
- Um duelo começado na Arena termina na Arena. Os NPCs ficam na Principal.

Também em **F7 › Arena**, e dá para pôr numa tecla. Servidor: `/rs_arena`, `/rs_arenaCalm`, `/rs_arenaBots`.

### Perfil

**Personagem › Perfil** mostra os seus números: kills, duelos vencidos do total, perfeitos e melhor sequência; depois mortes,
kills por morte, golpes decisivos, tiros devolvidos que acertaram, melhor sequência de duelos e duelos vencidos sem perder
vida. Dá para ver tudo, só pessoas ou só bots. Kills e duelos também aparecem no menu principal, ao lado do seu nome.

Eles ficam guardados no seu computador e só você vê. **Zerar números** apaga.

### Gancho

Segure `G` para lançar um gancho onde você mira: parede, beirada ou jogador, até 3000 unidades de distância. Ele puxa você
bem mais rápido que a corrida, freia na chegada e deixa você pendurado enquanto segurar a tecla.

<p align="center"><img src="docs/images/photo_grapple.jpg" alt="Voando para dentro de um salão depois de soltar o gancho" width="100%"></p>

- Solte no meio do caminho para manter o embalo, ou pule para subir na beirada. Pousar depois dele não machuca.
- Preso em um jogador, ele solta sozinho a poucos passos, já devagar.
- Precisa de **3 segundos sem lutar**, solta quando você ataca, bloqueia ou apanha, e não funciona em duelos nem com a
  bandeira: serve para chegar à luta, não para fugir dela.

Servidor: `/rs_grapple 0-2` (2 = também nos duelos), `/rs_grappleRange`, `/rs_grappleSpeed`, `/rs_grappleCalm`.

### Teclas

| Ação | Tecla recomendada |
|---|---|
| Bloquear com o sabre / mirar com a arma (segurar) | Botão direito do mouse |
| Ataque alternativo (arremesso, até do bastão) / tiro especial / mirar com a pistola no Saber & Blaster Pistol (segurar) | Botão da rodinha |
| Chute | `X`, se estiver livre |
| Finta / ligar e desligar o sabre / guardar (segurar) | `1` |
| Estilo do sabre | `L` |
| Andar (guarda pesada) | `Shift` |
| Gancho (segurar) | `G` |
| Menu do Resolve | `F7` |
| Photo mode | `F8` |

Aplique uma vez em **Configurações › Teclas › RESOLVE › Usar teclas recomendadas**.

### Bots

<p align="center"><img src="docs/images/hero_clash.jpg" alt="Lâminas travadas contra o Desann" width="100%"></p>

Bots e NPCs com sabre também bloqueiam por tempo, com um erro de propósito que depende do nível:
**Aprendiz**, **Cavaleiro**, **Mestre** e **Grão-Mestre** (`/addbot <nome> 5`). Os bots lutam como
duelistas: guardam distância, entram quando você se abre, fintam quando você ergue a guarda cedo,
percebem as suas fintas nos níveis altos e usam o swingblock para voltar à guarda. O nível segue o do
`/addbot`, ou fica fixo com `/rs_botSkill 1-4`.

Eles também defendem tiros, e os tiros também custam a Postura deles. O Aprendiz insiste até a guarda quebrar. Os
outros param antes e desviam até a Postura baixar (`/rs_botShots 0` desliga). Com a Postura alta, recuam contornando as
paredes, e lutam quando não há saída. Contra o Relâmpago da Força, erguem a guarda ou saem da frente.

### Sabre: visual, rastro e cor

<table>
  <tr>
    <td><img src="docs/images/menu_saber_rgb.jpg" alt="Menu do sabre com dois sabres, cada um com sua cor RGB"></td>
    <td><img src="docs/images/menu_effects.jpg" alt="Aba Efeitos: lâmina, rastro, desmembramento, ragdoll e coldre"></td>
  </tr>
  <tr>
    <td align="center"><sub>Cor RGB própria para cada sabre</sub></td>
    <td align="center"><sub>F7 › Efeitos</sub></td>
  </tr>
</table>

<p align="center"><img src="docs/images/trail.jpg" alt="Os dois rastros do sabre, Resolve e Preciso (Precise), em azul e numa cor RGB" width="100%"></p>
<p align="center"><sub>Os dois rastros no mesmo golpe (Precise = Preciso), desenhados fora do jogo pelo próprio código do mod.</sub></p>

Núcleo branco, brilho colorido e um leque claro com a borda acesa em cada golpe, no estilo da família
SFX Sabers. O rastro dura um tempo fixo, então fica igual a 60 ou a 250 FPS, e só o golpe risca a tela.

- **Rastro** (**Personagem › Sabre** ou **F7 › Efeitos**): **Resolve**, um leque largo e suave (18 ms);
  **Preciso**, curto e nítido em todas as bordas, a própria lâmina esticada pelo golpe (10 ms);
  **Clássico**, a lâmina e o rastro originais do JKA; ou nenhum. A duração tem barra própria.
- **Cor**: cada cor é um cristal kyber, e o multicolorido abre as **barras de RGB para a sua própria cor
  de lâmina**, uma para cada sabre, que os outros jogadores também veem. Jogos de equipe continuam em
  vermelho e azul.
- **Console**: `/rs_trail 0-3`, `/rs_rgb1 00FFC8`, `/rs_rgb2`, `/rs_bladeGlow`, `/rs_bladeCore`.

### Ragdoll e desmembramento

O corpo fica solto e é jogado pelo golpe que matou, mais forte no golpe decisivo (só no esqueleto humano,
e ninguém esbarra no corpo). Mortes por sabre podem cortar membros, cabeça ou tronco, com o corte
brilhando até esfriar, sem sangue. Os dois vêm ligados; **F7 › Efeitos** tem as opções, e o servidor tem
`rs_dismember`, `rs_dismemberChance` e `rs_deathPush`.

### Câmera e Photo mode

<table>
  <tr>
    <td><img src="docs/images/photo_guard.jpg" alt="Sabre branco contra um vermelho, visto de baixo"></td>
    <td><img src="docs/images/photo_block.jpg" alt="A lâmina vermelha parada pela guarda"></td>
  </tr>
  <tr>
    <td><img src="docs/images/photo_parry.jpg" alt="Um ataque em corrida segurado pelo sabre branco"></td>
    <td><img src="docs/images/photo_window.jpg" alt="O mesmo duelo por trás, diante da janela"></td>
  </tr>
  <tr>
    <td><img src="docs/images/photo_duel_white.jpg" alt="Sabres laranja, roxo e branco num duelo privado"></td>
    <td><img src="docs/images/photo_duel_close.jpg" alt="A lâmina branca segurando dois sabres"></td>
  </tr>
  <tr>
    <td><img src="docs/images/photo_pistol_far.jpg" alt="Tiro de pistola atravessando o pátio"></td>
    <td><img src="docs/images/photo_holdout.jpg" alt="Lâmina branca recolhida diante do templo"></td>
  </tr>
</table>
<p align="center"><sub>Feitas com o Photo mode, com um leve ajuste de cor.</sub></p>

**Esc › Câmera** abre um painel ao lado, com o jogo à vista: distância, altura, ombro, ângulo,
inclinação, campo de visão e suavidade, com os presets Padrão, Ombro, Cinemática e Duelo
(`/rs_cam ombro`). O servidor limita distância e ombro (`rs_camMaxRange`, `rs_camMaxSide`).

O **Photo mode** (`F8` ou `/rs_photo`) esconde a interface e solta a câmera: voe pela cena ou gire em
volta de qualquer personagem, troque a lente e a inclinação, use filtros de cor, vinheta, grão de
filme, faixas de cinema e luzes de estúdio, esconda personagens, guarde enquadramentos e tire fotos
limpas em JPG ou PNG. O tempo é seu: a cena entra pausada em demos e contra bots, `P`
toca e pausa, `.` e `,` avançam e voltam um quadro na demo e `Z`/`X` mudam a velocidade, de 1/8 a 4
vezes. `V` grava um vídeo a partir do quadro na tela, `P` pausa a gravação e `V` termina num AVI só, com a
câmera livre e suave ou por um caminho de pontos. Em servidor de outra pessoa o jogo continua, a câmera
fica perto de você e o servidor pode desligar o modo (`rs_photoOnline 0`).

### Servidor

<table>
  <tr>
    <td><img src="docs/images/menu_server.jpg" alt="Menu Servidor: jogadores e o que a administração pode fazer"></td>
    <td><img src="docs/images/menu_server_accounts.jpg" alt="Menu Servidor: contas da administração"></td>
  </tr>
</table>

**Esc › Servidor** tem tudo para cuidar de um servidor de dentro do jogo, e cada botão também é um comando (`/rs_admin` lista todos).

- **Contas por convite**, em três níveis. Moderadores avisam, silenciam, congelam, expulsam e proíbem alguém de duelar. Admins também
  banem, trocam o mapa, põem bots e ficam invencíveis ou invisíveis para quem não administra. Donos também editam as regras do combate e cuidam das contas. A senha nunca viaja nem fica guardada.
- **Punições** com prazo e motivo, que resistem a troca de mapa, reinício e nome novo.
- **Outra versão do Resolve só assiste**, e quem não tem o mod não entra (`rs_needMod`).
- **As regras ficam com a administração**, a não ser que ela decida mostrar (`rs_infoPublic`).
- **Jogadores** podem chamar a administração (`/rs_report`) e esconder alguém só para si (`/rs_ignore`).
- Antispam do chat, boas-vindas, ausentes para espectador e rotação de mapas por número de jogadores.

**O seu servidor 24 horas:** a pasta `server` do zip o instala num VPS Linux com um script só, ou o abre no seu PC. Ele se reabre se
cair, guarda uma cópia das contas e dos ajustes por dia e se atualiza com um comando. Guia:
[LEIAME_SERVIDOR.txt](resolve-assets/server/LEIAME_SERVIDOR.txt).

## Instalação

**Requisitos**

- *Star Wars Jedi Knight: Jedi Academy* (Steam, GOG ou CD).
- O [OpenJK](https://github.com/JACoders/OpenJK/releases) ou o
  [EternalJK](https://github.com/JediofFreedom/JoF_EJK/releases), **64 bits**, de uma versão recente. Os
  de 32 bits não carregam o mod.
- Online, o servidor e todos os jogadores precisam do Resolve. OpenJK e EternalJK jogam juntos.

**Windows**

1. Baixe o `RESOLVE-1.3.4.zip` na página de [Releases](../../releases).
2. Extraia o OpenJK (ou o EternalJK) na pasta `GameData` do jogo (Steam: botão direito no jogo › Gerenciar › Procurar
   arquivos locais).
3. Copie a pasta `resolve` e o `Resolve.exe` para a `GameData`.
4. Abra o jogo pelo **Resolve.exe**. Com o OpenJK e o EternalJK na mesma pasta, ele pergunta qual usar
   (segure Shift ao abrir para trocar). Sem ele: `openjk.x86_64.exe +set fs_game resolve` ou
   `eternaljk.x86_64.exe +set fs_game resolve +set fs_globalcfg 0`.
5. Na primeira vez: **Configurações › Teclas › RESOLVE › Usar teclas recomendadas**.

**Linux:** a pasta `resolve` ao lado da pasta `base` do OpenJK, e o jogo aberto com
`openjk.x86_64 +set fs_game resolve` (no EternalJK, também `+set fs_globalcfg 0`).

No EternalJK vale só o motor dele: os menus, a HUD e os recursos próprios do EternalJK não aparecem
dentro do Resolve.

O zip também traz o `LEIAME.txt` / `README.txt` com todas as opções e comandos.

## Opções

- **F7** (ou `/rs_menu`) abre o menu do Resolve: presets de regras (Treino, Padrão, Hardcore), HUD,
  bots e teclas.
- Cada regra é uma cvar do servidor (`rs_*`). `/rs_info` mostra os valores e explica cada uma; no servidor dos outros, só se a
  administração deixar. A lista completa está em [docs/CVARS.md](docs/CVARS.md).
- **`GameData\resolve\resolve.cfg`** (Windows, abrindo pelo **Resolve.exe**) guarda teclas, vídeo, som e opções do mod num
  arquivo só, igual no OpenJK e no EternalJK. O Resolve.exe o entrega ao motor antes de a janela abrir e traz as suas
  mudanças de volta quando você sai. Edite com o jogo fechado, ou copie para outro PC. Ao atualizar, copie os arquivos novos
  por cima, sem apagar a pasta. Sem o Resolve.exe, cada motor usa só o arquivo dele.
- `/rs_debug 1` mostra no console o resultado de cada bloqueio (2 mostra também as decisões dos bots).
- `/rs_enable 0` desliga o mod e traz de volta o combate original do Jedi Academy.

## Compilar

```sh
sh resolve-assets/build.sh
```

Configura e compila os módulos para Linux e Windows (MinGW), roda os testes e gera
`dist/RESOLVE-<versão>.zip`. Detalhes e requisitos em [docs/BUILDING.md](docs/BUILDING.md).

## Organização do repositório

| Caminho | O que tem |
|---|---|
| `codemp/game/rs_*`, `bg_resolve.c` | Regras do combate, postura, bots (servidor e movimento compartilhado) |
| `codemp/cgame/cg_resolve_*` | HUD, tela de carregamento, placar, Photo mode, lâmina e rastro do sabre, ragdoll, coldre, armas de fogo |
| `codemp/ui/rs_draw.c` | Desenho comum da HUD e dos menus |
| `codemp/ui/ui_rs_paint.c`, `ui_rs.c`, `ui_resolve.c` | Menus, idiomas e comandos |
| `codemp/game/rs_admin.c`, `codemp/cgame/cg_resolve_admin.c`, `codemp/ui/ui_rs_server.c` | Administração do servidor |
| `resolve-assets/server/` | Kit do servidor dedicado |
| `resolve-assets/` | Geradores de menus, fontes e arte, conteúdo do `pk3`, documentos, lançador e pacote |
| `tests/resolve/` | Testes e geradores de prévias que rodam fora do jogo |
| `docs/` | Referência das cvars, guia de compilação, imagens e documentos originais do OpenJK |

Toda mudança em arquivos do OpenJK está marcada com um comentário `RESOLVE:`.

## Próximos passos

- **1.3:** servidores. Os duelos privados isolados, a Arena e a administração já estão aqui; depois, mais tipos de lâmina e emotes.
- **1.4:** singleplayer. Primeiro o combate do Resolve na campanha, depois inimigos e chefes, armas de fogo e efeitos, e
  por último os menus próprios e o Photo mode.

## Créditos

- **Bruno "Peregrino" Maciel** · SDG: criação, direção e testes.
- O [OpenJK](https://github.com/JACoders/OpenJK) e seus colaboradores; a Raven Software, por liberar o
  código do Jedi Academy sob a GPLv2.
- Fontes sob a SIL Open Font License 1.1: [Rajdhani](https://fonts.google.com/specimen/Rajdhani)
  (Indian Type Foundry), [Inter](https://rsms.me/inter/) (The Inter Project Authors) e
  [JetBrains Mono](https://www.jetbrains.com/lp/mono/) (JetBrains).
- Inspirado em *Sekiro: Shadows Die Twice* (postura), *Movie Battles II* (swingblock) e na família de mods
  SFX Sabers (visual do sabre). O coldre partiu da ideia do
  [EternalJK do Jedi of Freedom](https://github.com/JediofFreedom/JoF_EJK) (lumaya e JoFKypdurron), assim como os
  duelos em dimensão própria e o gancho, que o JA+ e o EternalJK já tinham.

## Licença

O código do Resolve é distribuído sob a **GNU General Public License v2**, como o OpenJK e o código do
Jedi Academy ([LICENSE.txt](LICENSE.txt)). As fontes mantêm a licença delas (SIL OFL 1.1, em
`resolve-assets/fonts/src`).

*Star Wars* e *Jedi Academy* são marcas dos seus donos. O Resolve é um projeto de fã, sem fins
comerciais, sem ligação nem aprovação da Lucasfilm, Disney, Activision ou Raven Software.
