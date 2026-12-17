# CADENCE — histórico de versões

## 0.2.2-fase2 — 17/12/2026
Decisões do Bruno sobre a pesquisa MB2/Serenity.

- Contra-ataque: depois de um perfeito, o próximo golpe que acerta em até 600 ms tira +25% (`cad_counterWindow`, `cad_counterBonus`).
- Desarme: perfeito contra atacante com menos de 20 de stamina arranca o sabre (desarme do próprio JKA, 3 s para recuperar) (`cad_disarmStamina`).
- Guarda quebrada por golpe: tropeço curto (animações LS_H1 do JKA) (`cad_breakStumble`).
- Interrupção: golpe que acerta alguém no meio do próprio golpe cancela o golpe dele; dois golpes que se chocam se cancelam, sem trava de sabres (`cad_interrupt`). Especiais não são interrompidos.
- Guarda pesada: andando devagar ou parado, custos do bloqueio pela metade, normal até 3000 ms e ruim passando 25% do dano (`cad_heavyGuardCost`, `cad_heavyNormalMax`, `cad_heavyPoorDamage`). A janela do perfeito não muda.
- Mantidos: desequilíbrio no perfeito; especiais imbloqueáveis com custo 20 e abertura de 1 s, sem dano extra.

## 0.2.1-fase2 — 17/12/2026
Ajustes depois do primeiro teste da Fase 2.

- `cad_debug 1` agora avisa também anti-spam, guarda quebrada (e quando ela acaba), abertura de especial e finta, mesmo sem um golpe acertar. `cad_debug 2` mostra cada aperto do bloqueio e cada golpe com a stamina.
- Finta: janela de 200 ms para 600 ms (`cad_feintWindow`).
- Bloqueio perfeito: o atacante agora entra em desequilíbrio (animação de braço jogado para trás do JKA) antes do atraso de 400 ms. `cad_pbReaction 0` volta ao quique curto.
- Golpes especiais voltam a ser imbloqueáveis (`cad_specialsBlockable 0`), mas custam 20 de stamina (`cad_specialCost`) e deixam 1 s de abertura sem bloquear nem atacar (`cad_specialOpening`). Chutes não contam como especiais.

## 0.2.0-fase2 — 17/12/2026
Núcleo do bloqueio. O feedback ainda é só texto no console (`cad_debug 1`).

- Bloqueio automático do JKA desligado: sem segurar o bloqueio, ninguém bloqueia (jogador, bot ou NPC), nem tiros de blaster.
- Quatro resultados pelo tempo de guarda: perfeito (até 150 ms), normal (até 2000 ms), ruim (acima de 2000 ms, metade do dano) e sem bloqueio.
- Perfeito: defensor +20 de stamina; atacante −20, quica e só ataca de novo 400 ms depois.
- Stamina: regenera 3 a cada 1500 ms; entrar na guarda custa 5; cada golpe custa 3.
- Guarda quebrada: um bloqueio que zera a stamina falha e deixa 600 ms sem poder bloquear. Para voltar a bloquear, é preciso soltar e apertar de novo.
- Anti-spam: soltar e apertar em menos de 400 ms não dá perfeito.
- Só defende pela frente (arco de 180°, `cad_blockArc`).
- Finta: nos primeiros 200 ms de um golpe, a tecla de ligar/desligar o sabre cancela o ataque (`cad_feintWindow`, `cad_feintRecover`).
- Postura: parado e andando, o sabre ligado fica abaixado como desarmado; a pose de luta só aparece no ataque e na guarda, e segue 300 ms depois do golpe (`cad_idleStance`, `cad_idleMove`, `cad_readyHold`).
- Golpes especiais (estocada, kata, salto) podem ser bloqueados (`cad_specialsBlockable 1`).
- Novos testes fora do jogo: regra de bloqueio, pmove do mod quadro a quadro e efeitos no servidor.

## 0.1.0-fase1 — 16/12/2026
Fundação. O combate ainda é o do JKA original.

- Todas as cvars `cad_*` da especificação registradas, com valor padrão e descrição em português.
- Stamina guardada no jogador (`STAT_CAD_STAMINA`), cheia ao nascer. Ainda não é gasta nem aparece na tela.
- Botão de bloqueio `+cad_block` (envia o botão 12 do cliente). Ainda não bloqueia nada.
- Comando `/cad_info`: mostra a versão do cliente e do servidor e os valores atuais.
  `/cad_info tudo` mostra as descrições; `/cad_info <cvar>` mostra uma só.
- Arquivo `cadence_teclas.cfg` no pk3: `exec cadence_teclas` põe o bloqueio no botão direito.
- Testes fora do jogo para as listas de cvars, os limites de rede e o `/cad_info`.

## 0.0.0 — Fase 0
Build limpo do OpenJK (módulos game, cgame e ui) para Windows 64 bits e Linux 64 bits.
