# Resolve — cvar reference

> Generated from `codemp/game/rs_cvars.h` and `codemp/cgame/rs_cg_cvars.h` by
> `resolve-assets/github/gen_cvar_docs.py`. Descriptions are the ones the game prints
> with `/rs_info` (Portuguese). Do not edit by hand.

**Server rules** are archived and sent to every client through the system info, so a
server sets them for everyone (in your own game they change at once). **Client** cvars
are personal options saved in each player's config.

In game: `/rs_info` lists the current values, `/rs_info tudo` explains every one and
`/rs_info <cvar>` explains just one. The Resolve menu (F7) has presets for the rules.

## Server rules

### General

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_public` | (empty) | Janela do perfeito (ms) e nível dos bots, para a lista de servidores (somente leitura) |
| `rs_enable` | `1` | Liga (1) ou desliga (0) o combate do Resolve. Com 0, o jogo volta ao bloqueio automático do JKA |
| `rs_debug` | `0` | Console: 1 = resultado de cada golpe, anti-spam, postura quebrada, finta; 2 = também cada aperto do bloqueio e cada golpe, com a postura |

### Perfect block

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_pbWindow` | `150` | Janela do bloqueio perfeito, em ms: tempo de guarda até este valor conta como perfeito |
| `rs_pbSelf` | `3` | Postura que o DEFENSOR ganha num bloqueio perfeito (quase nada) |
| `rs_pbAttacker` | `20` | Postura que o ATACANTE ganha quando o golpe dele é bloqueado no perfeito |
| `rs_pbStagger` | `400` | Atraso, em ms, para o atacante poder atacar de novo depois de levar um bloqueio perfeito |
| `rs_pbOpen` | `1` | Quem leva um bloqueio perfeito não consegue bloquear enquanto o braço está jogado para trás: é a hora do contra-ataque (0 = consegue) |
| `rs_pbOpenTime` | `1200` | Tempo, em ms, que o braço fica jogado para trás depois de levar um perfeito, igual para um sabre, dois sabres e bastão (0 = depende da animação do estilo) |
| `rs_pbMashLock` | `400` | Anti-spam: se o bloqueio for solto e apertado de novo em menos destes ms, a nova pressão não pode dar perfeito |
| `rs_guardResume` | `1` | Reapertar o bloqueio dentro de rs_pbMashLock continua o tempo de guarda de onde parou, se ela não defendeu nada (0 = começa do zero, só sem o perfeito) |
| `rs_guardFree` | `1` | Quem defendeu um golpe de sabre, no perfeito ou no normal, pode soltar e reapertar na hora, com tempo novo e direito ao perfeito (0 = a trava vale sempre) |
| `rs_counterWindow` | `600` | Contra-ataque: depois de um bloqueio perfeito, por estes ms o próximo golpe de quem defendeu tira mais dano |
| `rs_counterBonus` | `25` | Contra-ataque: porcentagem de dano a mais no golpe dentro da janela |
| `rs_disarmPosture` | `80` | Desarme: um bloqueio perfeito contra quem está com a postura acima deste valor arranca o sabre dele (0 = sem desarme) |
| `rs_pbReaction` | `1` | Reação de quem leva um bloqueio perfeito: 1 = desequilíbrio (braço jogado para trás, bem visível), 0 = quique curto do JKA |

### Normal and poor block, guard

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_blockNormalMax` | `2000` | Tempo de guarda máximo, em ms, para o bloqueio normal. Acima disso o bloqueio é ruim |
| `rs_blockNormalPosture` | `15` | Postura que o defensor ganha num bloqueio normal |
| `rs_blockPoorDamage` | `25` | Porcentagem do dano que passa num bloqueio ruim (0 a 100, aceita décimos) |
| `rs_blockPoorPosture` | `40` | Postura que o defensor ganha num bloqueio ruim |
| `rs_guardEnterPosture` | `0` | Postura que o jogador ganha toda vez que aperta a tecla de bloqueio (0 = de graça) |
| `rs_heavyGuardPosture` | `50` | Guarda pesada (andando com a tecla de andar): porcentagem da postura dos bloqueios que ainda é cobrada |
| `rs_heavyNormalMax` | `3000` | Guarda pesada: tempo de guarda máximo, em ms, para o bloqueio ainda ser normal (em vez de ruim) |
| `rs_heavyPoorDamage` | `12.5` | Guarda pesada: porcentagem do dano que passa num bloqueio ruim (aceita décimos) |
| `rs_heavyStill` | `0` | Guarda pesada também parado (1), ou só andando com a tecla de andar (0). Parado, a Postura continua caindo mais rápido |
| `rs_repeatDrop` | `20` | Golpes seguidos na mesma direção: % a menos de Postura no defensor a cada repetição (20 = 15, 12, 9, 6). 0 = desligado |
| `rs_repeatMin` | `40` | Golpes seguidos na mesma direção: o mínimo, em % da Postura normal |
| `rs_repeatReset` | `3000` | Golpes seguidos na mesma direção: ms sem golpear para voltar ao normal (mudar a direção também volta) |
| `rs_swingBlock` | `1` | Swingblock (MB2): bloqueio seguro no próprio golpe ergue a guarda quando ele acaba e segura chutes e socos. Não vale no ar (1 = ligado) |
| `rs_meleeBlockPosture` | `5` | Postura que a guarda (ou o swingblock) ganha ao segurar um chute ou soco; metade na guarda pesada |
| `rs_guardWalk` | `1` | Correndo com a guarda erguida, o personagem passa a andar. Só a tecla de andar (ou ficar parado) dá a guarda pesada (1 = ligado) |
| `rs_fists` | `1` | Segurar a tecla do sabre guarda o cabo de verdade e deixa as mãos livres: ataque dá socos, ataque alternativo chuta, tocar a tecla ou bloquear saca o sabre (1 = ligado) |
| `rs_fistsKick` | `1` | Com as mãos livres, o ataque alternativo chuta para o lado em que você anda (parado, para a frente); o ataque comum continua soco (0 = soco nos dois, como no JKA) |
| `rs_gunAim` | `1` | Armas de fogo só atiram na mira (bloqueio seguro). Sem mirar, ataque é soco e alternativo é chute (0 = como no JKA) |
| `rs_gunWalk` | `1` | Correndo com a arma de fogo na mira, o personagem passa a andar, como na guarda do sabre (0 = pode correr mirando) |
| `rs_pistolRule` | `1` | Estilo Saber & Blaster Pistol: golpes de Desann ou Tavion e pistola na mão esquerda. Não vale em duelo privado, Siege e Jedi Master (0 = desligado) |
| `rs_pistolRate` | `130` | Saber & Blaster Pistol: cadência da pistola, em % da pistola comum (130 = um tiro a cada 615 ms em vez de 800) |
| `rs_pistolSpeed` | `130` | Saber & Blaster Pistol: velocidade do tiro, em % da pistola comum (130 = 2080 unidades por segundo em vez de 1600) |
| `rs_gunRunSpread` | `3` | Dispersão a mais, em graus, ao atirar no ar ou ainda correndo (parado ou andando não muda; 0 = nenhuma) |
| `rs_lightningBlock` | `3` | Defesa de sabre que segura o Relâmpago da Força na guarda erguida ou no swingblock, de frente, sem dano nenhum (0 = nunca, como no JKA) |
| `rs_lightningForce` | `10` | Pontos de Força por segundo que defender o Relâmpago gasta. Sem Força, ele passa (0 = de graça) |
| `rs_shotPosture` | `20` | Defender tiros: Postura cobrada, em % do dano do tiro (ruim, perfeito e pesada mudam como nos golpes). Em 1 s, nunca mais que um golpe (0 = de graça) |
| `rs_gunPerfectMult` | `150` | Dano, em %, do tiro devolvido pelo sabre com a guarda na janela do perfeito (100 = igual ao tiro comum) |
| `rs_gunPerfectAim` | `1` | Tiro devolvido no perfeito vai para a mira de quem defendeu: todos com Defesa de sabre 3, um por guarda com 1 ou 2 (0 = rumo do JKA) |
| `rs_gunPerfectMax` | `300` | Limite, em % do dano original, para o tiro devolvido no perfeito várias vezes |
| `rs_blockArc` | `240` | Arco frontal, em graus, em que o bloqueio funciona. Golpes de fora dele (pelas costas) acertam sempre |
| `rs_autoParry` | `1` | Na guarda, o sabre segue sozinho o golpe do adversário que está chegando, antes do contato (1 = ligado) |
| `rs_autoParryRange` | `160` | Distância, em unidades do jogo, em que a guarda começa a seguir o golpe do adversário |
| `rs_clashPosture` | `10` | Choque de golpes: postura que cada um dos dois ganha quando as lâminas se chocam golpeando |
| `rs_quickAttack` | `1` | Ataque rápido: segure o bloqueio e o ataque juntos; ao soltar o bloqueio (com o ataque ainda seguro) o golpe sai com a preparação cortada (1 = ligado) |
| `rs_quickAttackPosture` | `10` | Postura que o ataque rápido custa a quem usa |
| `rs_quickAttackCut` | `0` | Ataque rápido: 0 = pula a preparação e sai direto no golpe; 1 a 100 = porcentagem da preparação que sobra (60 = corta 40%) |
| `rs_interrupt` | `1` | Interrupção: golpe que acerta alguém no meio do próprio golpe cancela o golpe dele, e dois golpes que se chocam se cancelam (1 = ligado) |

### Posture

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_postureMax` | `100` | Postura máxima. O jogador nasce com 0; ao chegar no máximo, a postura quebra |
| `rs_attackPosture` | `0` | Postura que um golpe comum dá a quem golpeia (0 = de graça) |
| `rs_postureDecay` | `5` | Pontos de postura que caem por segundo, com vida cheia e sem correr nem atacar |
| `rs_postureDelay` | `3000` | Depois de ganhar postura, quantos ms até ela começar a cair |
| `rs_postureDecayHeavy` | `150` | Porcentagem da queda na guarda pesada (andando devagar ou parado). 150 = cai 50% mais rápido |
| `rs_postureDecayMoving` | `50` | Porcentagem da queda correndo ou atacando. 50 = cai a metade |
| `rs_postureDecayLowHP` | `30` | Porcentagem da queda quando a vida está quase no fim (sobe até 100% com a vida cheia) |
| `rs_breakTime` | `1500` | Postura quebrada: por estes ms o jogador fica aberto, sem bloquear nem atacar (a postura com que ele sai: rs_breakPosture) |
| `rs_breakPosture` | `100` | Postura, em % da barra, com que se sai da quebra. Quando ela começa a cair: rs_breakDelay (0 = zera, como até a 1.3.1) |
| `rs_breakDelay` | `1000` | Depois do fim da quebra, quantos ms até a Postura começar a cair, mesmo golpeando. Ser atacado trava a queda por rs_postureDelay |
| `rs_breakDecay` | `15` | Pontos de Postura que caem por segundo depois de uma quebra, até a barra esvaziar (0 = igual ao normal) |
| `rs_breakDecayFull` | `1` | A queda depois de uma quebra é sempre a de rs_breakDecay: vida baixa e corrida não a atrasam (0 = atrasam, como na queda comum) |
| `rs_breakDecaySwing` | `50` | Porcentagem dessa queda enquanto se golpeia: 50 = metade, 100 = golpear não atrasa |
| `rs_breakBlocked` | `1` | Depois de uma quebra, ter o próprio golpe defendido também trava a queda por rs_postureDelay |
| `rs_pbSafe` | `1` | Um bloqueio perfeito, de golpe ou de tiro, nunca quebra a Postura de quem o faz: é a saída de quem está com a barra cheia (0 = pode quebrar) |
| `rs_breakPush` | `200` | Postura quebrada: empurrão, em unidades por segundo, para o lado aonde ia o golpe (0 = nenhum; não vale no modo da queda) |
| `rs_breakMove` | `600` | Postura quebrada: ms até poder andar de novo, para tentar fugir do golpe decisivo (0 = fica parado até o fim) |
| `rs_breakMoveSpeed` | `70` | Postura quebrada: velocidade ao fugir, em % da normal |
| `rs_breakMode` | `0` | Postura quebrada: 0 = sabre jogado para cima, braços abertos; 1 = desarmado (o sabre voa) e aberto; 2 = queda do JKA |
| `rs_breakDamageBonus` | `50` | Golpe decisivo: porcentagem de dano a mais no primeiro golpe que acerta quem está com a postura quebrada |
| `rs_forceKnockPosture` | `80` | Força: Empurrão e Puxão só derrubam quem está com a postura neste valor ou acima; abaixo, o alvo só é empurrado (0 = como no JKA) |

### Specials, feint and stance

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_specialsBlockable` | `0` | Golpes especiais (estocada, kata, salto) podem ser bloqueados pela guarda (1) ou são imbloqueáveis como no JKA (0) |
| `rs_specialPosture` | `20` | Postura que quem usa um golpe especial (estocada, kata, salto) ganha |
| `rs_specialOpening` | `1000` | Abertura depois de um golpe especial: por estes ms quem golpeou não pode bloquear nem atacar |
| `rs_stabFree` | `1` | Golpe em quem está caído (para a frente e ataque, perto dele): não custa Postura nem deixa abertura (0 = como os outros especiais) |
| `rs_feintLimit` | `85` | Finta: até que parte do golpe dá para cancelar, em % do tempo que a lâmina leva para chegar em cada estilo (0 = sem finta) |
| `rs_feintPosture` | `4` | Finta: Postura que a primeira custa; cada uma seguida custa mais isto (4, 8, 12, 16). 0 = de graça |
| `rs_feintReset` | `3000` | Finta: ms sem fintar para o custo voltar ao da primeira |
| `rs_feintBonus` | `5` | Postura a mais no defensor, no primeiro golpe depois de uma finta (não vale contra o perfeito) |
| `rs_feintBonusTime` | `1000` | Por quantos ms depois da finta o golpe seguinte ainda ganha rs_feintBonus |
| `rs_feintRecover` | `100` | Finta: tempo, em ms, até poder atacar de novo depois de cancelar um golpe |
| `rs_idleStance` | `1` | Parado com o sabre ligado, o personagem fica na pose de desarmado (1) ou na pose de prontidão do JKA (0) |
| `rs_idleMove` | `1` | Andando e correndo fora da guarda, usa os movimentos de desarmado (1) ou os de sabre do JKA (0) |
| `rs_readyHold` | `300` | Depois de um golpe, a pose de prontidão continua por estes ms antes de relaxar |

### Chute (1.3.2)

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_kick` | `1` | Chute na tecla própria (+rs_kick) em todos os estilos; o ataque alternativo do bastão passa a arremessar (0 = como no JKA: só o bastão chuta, no alternativo) |
| `rs_kickWait` | `5000` | Chute: espera, em ms, até o próximo, mesmo errando; vale também com as mãos livres e com a arma de fogo (0 = sem espera) |
| `rs_kickPosture` | `5` | Chute: Postura em quem é acertado sem guarda |
| `rs_kickPerfect` | `15` | Chute: Postura em quem acabou de levar um bloqueio perfeito (e cai) |
| `rs_kickPush` | `40` | Chute: empurrão, em unidades por segundo, em quem não cai |
| `rs_kickStep` | `110` | Chute: passo na direção dele enquanto a perna sobe, para alcançar de onde o sabre alcança (0 = parado, como no JKA; 64 = andando; até 127) |
| `rs_kickRoll` | `400` | Quem cai por um chute pode sair rolando depois destes ms (outras quedas: 700) |
| `rs_throwOneBlade` | `1` | Sabre com mais de uma lâmina arremessado: só uma causa dano no voo, como o sabre comum (0 = todas) |

### Camera and Photo mode (1.0.4)

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_camMaxRange` | `300` | Câmera em 3ª pessoa: distância máxima, em unidades do jogo, que este servidor permite (cg_thirdPersonRange acima disso é cortado) |
| `rs_camMaxSide` | `64` | Câmera de ombro: deslocamento lateral máximo (cg_thirdPersonHorzOffset), em unidades do jogo |
| `rs_photoOnline` | `1` | Photo mode em servidor de outra pessoa: 1 = liberado, sem congelar a tela; 0 = desligado (no próprio jogo e em demos é sempre liberado) |
| `rs_photoMaxRange` | `160` | Photo mode em servidor de outra pessoa: distância máxima, em unidades do jogo, entre a câmera livre e o jogador |

### Death: dismemberment and push (1.0.4)

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_dismember` | `2` | Desmembramento em mortes por sabre: 0 = desligado, 1 = só braços, mãos e pernas, 2 = tudo, com cabeça e tronco (no lugar de g_dismember) |
| `rs_dismemberChance` | `100` | Chance, em %, de uma morte por sabre cortar alguma parte (o golpe decisivo sempre corta) |
| `rs_deathPush` | `160` | Empurrão no corpo de quem morre por sabre, em unidades por segundo, na direção do golpe (0 = como no JKA; golpe decisivo empurra 50% mais) |

### Duelos (1.3.0)

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_duelIsolate` | `1` | Duelo privado isolado: a dupla fica numa camada só dela do mapa. Os outros veem e atravessam, sem atrapalhar (0 = como no JKA) |
| `rs_arena` | `1` | Dimensão Arena: outra camada do mesmo mapa, só para quem entrar nela com /rs_dim. FFA e Team FFA (0 = desligada) |
| `rs_arenaCalm` | `5000` | Arena: ms sem lutar com outro jogador para poder trocar de dimensão (0 = a qualquer hora) |
| `rs_arenaBots` | `1` | Arena: 1 = os bots só trocam de dimensão quando alguém os leva (/rs_dim arena 3 leva os 3 mais perto); 2 = também seguem quem fica sozinho; 0 = ninguém os leva |
| `rs_duelHeal` | `1` | Duelo privado: na contagem, a vida dos dois sobe até ficar cheia; o duelo começa igual para ambos (0 = com a vida que cada um tinha, como no JKA) |
| `rs_duelCalm` | `5000` | Só dá para desafiar ou aceitar um duelo depois destes ms sem bater nem apanhar (0 = a qualquer momento) |
| `rs_duelDistance` | `1024` | Distância, em unidades do jogo, que cancela o duelo privado; cada um volta com a vida de antes (0 = nunca cancela) |
| `rs_duelBots` | `1` | Bots aceitam duelo privado quando você os desafia, mesmo no meio da luta com eles (0 = só com o sabre apagado, como no JKA) |

### Gancho (1.3.0)

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_grapple` | `1` | Gancho para atravessar o mapa: 0 = desligado, 1 = ligado fora dos duelos, 2 = também nos duelos |
| `rs_grappleRange` | `3000` | Gancho: alcance, em unidades do jogo |
| `rs_grappleSpeed` | `1100` | Gancho: velocidade do puxão, em unidades por segundo (correndo são 250) |
| `rs_grappleCalm` | `3000` | O gancho só sai depois destes ms sem bater nem apanhar, para não virar fuga (0 = a qualquer momento) |

### Bots

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_botSkill` | `0` | Dificuldade dos bots: 1 = Aprendiz, 2 = Cavaleiro, 3 = Mestre, 4 = Grão-Mestre, 0 = segue o nível do /addbot (1-2, 3, 4, 5) |
| `rs_botErrMean1` | `400` | Aprendiz: erro médio, em ms, no momento de apertar o bloqueio (positivo = cedo demais) |
| `rs_botErrVar1` | `300` | Aprendiz: variação do erro, em ms (mais ou menos) |
| `rs_botErrMean2` | `150` | Cavaleiro: erro médio, em ms, no momento de apertar o bloqueio |
| `rs_botErrVar2` | `150` | Cavaleiro: variação do erro, em ms |
| `rs_botErrMean3` | `60` | Mestre: erro médio, em ms, no momento de apertar o bloqueio |
| `rs_botErrVar3` | `70` | Mestre: variação do erro, em ms |
| `rs_botErrMean4` | `25` | Grão-Mestre: erro médio, em ms, no momento de apertar o bloqueio |
| `rs_botErrVar4` | `35` | Grão-Mestre: variação do erro, em ms |
| `rs_botEarlyChance` | `5` | Bloqueio cedo de propósito (para o jogador punir): Aprendiz em 1 a cada N golpes, Cavaleiro 1 a cada 2N, Mestre 1 a cada 3N, Grão-Mestre nunca (0 = nunca) |
| `rs_botHighPosture` | `70` | Acima desta postura o bot recua e ataca menos |
| `rs_botDuel` | `1` | Bots lutam como duelistas: guardam distância, investem nas aberturas e fintam (1); 0 = movimento e ataque do bot do JKA, só com o bloqueio do Resolve |
| `rs_botSpacing` | `112` | Distância, em unidades do jogo, que o bot guarda do adversário entre uma investida e outra (fora do alcance do sabre) |
| `rs_botFeint` | `1` | Bots usam a finta: para conseguir defender e quando o adversário ergue a guarda cedo (1 = ligado) |
| `rs_botShots` | `1` | Bots e NPCs com sabre defendem tiros, conforme o nível: o Aprendiz deixa a Postura quebrar, os outros param antes (0 = não defendem) |
| `rs_botReactRange` | `128` | Distância, em unidades do jogo, em que o bot reage aos golpes do inimigo |

### Estilos de luta (1.1.0)

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_allStyles` | `1` | Com um sabre, todos podem usar qualquer estilo, com Desann e Tavion, no conjunto escolhido no menu do sabre (1 = ligado; 0 = como no JKA) |
| `rs_comboFast` | `5` | Golpes seguidos, no máximo, no estilo Rápido; depois o combo termina (0 = como no JKA) |
| `rs_comboTavion` | `5` | Golpes seguidos, no máximo, no estilo Tavion (0 = sem limite, como no JKA) |
| `rs_comboDesann` | `4` | Golpes seguidos, no máximo, no estilo Desann (0 = sem limite, como no JKA) |
| `rs_comboDual` | `5` | Golpes seguidos, no máximo, com dois sabres (0 = sem limite, como no JKA) |
| `rs_comboStaff` | `5` | Golpes seguidos, no máximo, com o bastão (0 = sem limite, como no JKA) |

### Servidor (1.3.4)

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_infoPublic` | `0` | Jogadores podem ver as regras do servidor, no F7, no /rs_info e na lista de servidores (0 = só admins veem; editar é sempre só do dono) |
| `rs_needMod` | `2` | Quem entra sem esta versão do Resolve: 0 = joga assim mesmo, 1 = só assiste, 2 = com outra versão só assiste, sem o Resolve não entra, 3 = não entra |
| `rs_welcome` | (empty) | Mensagem de boas-vindas, na tela de quem entra (vazia = nenhuma) |
| `rs_chatSpam` | `5` | Antispam do chat: quantas mensagens cabem em 8 segundos; passou disso, espera cada vez maior (0 = desligado) |
| `rs_idleSpec` | `0` | Minutos sem mexer em nada até ir para espectador (0 = nunca) |
| `rs_banIpHours` | `24` | Banimentos valem também pelo endereço de IP por estas horas; depois, só pelo identificador do jogo, porque provedores dão o mesmo IP a várias pessoas (0 = enquanto durar o banimento) |
| `rs_rotation` | `1` | Troca de mapa pela lista de rs_rotation.txt, conforme o número de jogadores (0 = a do JKA, por nextmap) |
| `rs_reports` | `1` | Jogadores podem denunciar com /rs_report; vai para quem administra e para o registro (0 = desligado) |
| `rs_codeDays` | `7` | Dias que um convite ou código de conta vale, se ninguém o usar (0 = até ser usado ou cancelado) |
| `rs_restartHour` | `-1` | Hora do dia (0 a 23) em que o servidor dedicado fecha, quando não há ninguém, para o script do kit reabrir; só faz sentido com ele, que a define (-1 = nunca) |
| `rs_lang` | `pt` | Idioma dos avisos de administração na janela do servidor: pt ou en |

## Client (HUD, camera, saber and death effects)

| Cvar | Default | Descrição (pt-BR) |
|---|---|---|
| `rs_hudStyle` | `1` | Postura na HUD: 1 = no canto, em cima da vida; 2 = no centro, embaixo |
| `rs_kickHint` | `0` | De uso interno: 1 = já avisou uma vez que o chute tem tecla própria |
| `rs_hudRing` | `1` | Anel de guarda em volta da mira enquanto o bloqueio está pressionado (1 = ligado) |
| `rs_hudPosture` | `1` | Barra de Postura (1 = ligada) |
| `rs_hudX` | `0` | Desloca o canto esquerdo da HUD (vida, escudo e Força) na horizontal, em pixels da tela virtual 640x480 |
| `rs_hudY` | `0` | Desloca a HUD de baixo (os cantos e a Postura) na vertical, em pixels da tela virtual 640x480 |
| `rs_hudEnemy` | `1` | Barra de Postura pequena sobre a cabeça dos adversários (1 = ligada) |
| `rs_hudText` | `1` | Etiqueta de resultado abaixo da mira (PERFEITO, BLOQUEIO, RUIM) (1 = ligada) |
| `rs_hudTextTime` | `600` | Tempo, em ms, que a etiqueta de resultado fica na tela |
| `rs_hudFlash` | `1` | Flash no bloqueio perfeito e na postura quebrada: 0 = desligado, 1 = na borda da tela, 2 = na mira |
| `rs_crosshair` | (empty) | Mira: nome de uma imagem de gfx/crosshairs ou caminho sem extensão. Vazio = a do Resolve (cg_drawCrosshair 1) ou uma do jogo (2 a 9). Escolha no F7, Mira |
| `rs_crosshairColor` | `0` | Cor da mira: 0 = pelo alvo, 1 = a sua, 2 = a sua, e pelo alvo quando há alguém na mira |
| `rs_crosshairR` | `63` | Vermelho da sua cor de mira (0 a 255) |
| `rs_crosshairG` | `224` | Verde da sua cor de mira (0 a 255) |
| `rs_crosshairB` | `255` | Azul da sua cor de mira (0 a 255) |
| `rs_crosshairAlpha` | `1` | Opacidade da mira (0.05 a 1) |
| `rs_crosshairAttack` | `1` | Mostra a mira durante o golpe de sabre (0 = esconde) |
| `rs_hudVehicle` | `1` | Veículo na HUD: 1 = o modelo 3D do próprio jogo, ao vivo; 2 = desenho do Resolve (speeder e nave); 0 = só as barras |
| `rs_hudLead` | `1` | Num veículo com arma: losango à frente do alvo em movimento, onde o tiro acerta (0 desliga) |
| `rs_hudTiming` | `0` | Modo treino: mostra o tempo exato de cada bloqueio e o histórico dos últimos 10 (1 = ligado) |
| `rs_hudTimingHold` | `8` | Modo treino: segundos que o histórico de bloqueios fica na tela depois do último (0 = sempre) |
| `rs_hudColorblind` | `0` | Modo daltônico: troca cores por padrões (tracejado, cheio, duplo) (1 = ligado) |
| `rs_hudChatScale` | `1.0` | Tamanho do texto do chat (1.0 = normal; 1.5 = 50% maior) |
| `rs_hudScale` | `1.0` | Tamanho de todos os elementos da HUD do Resolve (1.0 = normal) |
| `rs_shake` | `1` | Tremor da câmera ao defender: cresce com a Postura e é maior no perfeito e na quebra (0 = desligado, 0.5 = leve, 1 = normal, 1.5 = forte) |
| `rs_critSound` | `1` | Postura crítica (a partir de 80): zumbido instável do sabre e uma batida grave que acelera (1 = ligado) |
| `rs_critBar` | `1` | Postura crítica (a partir de 80): a barra de Postura treme (1 = ligado) |
| `rs_perfectRing` | `1` | Depois de um perfeito, um anel se fecha na mira enquanto vale o dano a mais do contra-ataque (1 = ligado) |
| `rs_perfectBlade` | `1` | A lâmina de quem fez o perfeito fica branca por um instante (1 = ligado; não vale na lâmina do JKA, rs_trail 1) |
| `rs_perfectTone` | `1` | Um tom que sobe a cada perfeito seguido (1 = ligado) |
| `rs_contact` | `1` | Ao defender, as lâminas se encostam, o golpe para por um instante e a faísca sai do cruzamento (1 = ligado, 0 = como antes). O tempo da guarda não muda |
| `rs_contactStop` | `1` | Quanto o golpe defendido para na tela (0 = não para, 1 = normal, 2 = o dobro). Só a animação; o tempo da guarda é o mesmo |
| `rs_contactBody` | `1` | Tranco do corpo quando as lâminas se chocam (0 = nenhum, 1 = normal, 2 = o dobro) |
| `rs_contactDebug` | `0` | Para testes: 1 = distância entre as lâminas no console; 2 = e foto de lado; 3 = o mesmo sem corrigir; 4 = só a câmera de lado |
| `rs_profile` | (empty) | Números do seu perfil, guardados neste computador (kills, duelos, perfeitos...). Veja em Personagem, Perfil; não edite à mão |
| `rs_duelView` | `0` | Duelos dos outros: 0 = aparecem, 1 = translúcidos, 2 = escondidos (com os sons). Você sempre os atravessa, sem atrapalhar |
| `rs_duelGlow` | `1` | Brilho em volta de você e do adversário no seu duelo privado (1 = como no JKA; 0 = sem brilho) |
| `rs_hudDuel` | `1` | Aviso de troca de dimensão, placar do duelo e tempo que falta para desafiar (1 = ligado) |
| `rs_msgEnter` | (empty) | Mensagem que você manda no chat ao entrar no servidor (vazio = nenhuma) |
| `rs_msgDuelStart` | (empty) | Mensagem que você manda no chat ao começar um duelo; {nome} vira o nome do adversário (vazio = nenhuma) |
| `rs_msgDuelWin` | (empty) | Mensagem que você manda no chat ao vencer um duelo; {nome} vira o nome do adversário (vazio = nenhuma) |
| `rs_msgDuelLose` | (empty) | Mensagem que você manda no chat ao perder um duelo; {nome} vira o nome do adversário (vazio = nenhuma) |
| `rs_msgDuelTo` | `0` | Quem lê as suas mensagens de duelo: 0 = todos, 1 = só o adversário |
| `rs_photoFormat` | `0` | Photo mode: formato das fotos (0 = JPG qualidade 95, com a correção de brilho da tela; 1 = PNG sem perda) |
| `rs_photoRange` | `2000` | Photo mode no próprio jogo e em demos: distância máxima da câmera até o jogador, em unidades (0 = sem limite) |
| `rs_photoSpeed` | `220` | Photo mode: velocidade da câmera livre, em unidades por segundo (Shift = 3x, Ctrl = 1/4) |
| `rs_photoFilter` | `0` | Photo mode: filtro de cor (0 nenhum, 1 quente, 2 frio, 3 sépia, 4 noir, 5 Sith, 6 Jedi, 7 vívido) |
| `rs_photoVignette` | `0` | Photo mode: força da vinheta, de 0 a 100 |
| `rs_photoGrain` | `0` | Photo mode: grão de filme (0 desligado, 1 leve, 2 forte) |
| `rs_photoBars` | `0` | Photo mode: faixas de cinema (0 nenhuma, 1 2.39:1, 2 1.85:1, 3 4:3, 4 1:1, 5 vertical 9:16) |
| `rs_photoGuide` | `0` | Photo mode: guia de composição, só na tela (0 nenhum, 1 terços, 2 proporção áurea, 3 centro) |
| `rs_photoMark` | `0` | Photo mode: marca RESOLVE no canto da foto e do vídeo (1 = ligada) |
| `rs_photoVideoTime` | `6` | Photo mode: duração do vídeo que segue o caminho de câmera, em segundos (2 a 60) |
| `rs_photoVideoFps` | `30` | Photo mode: quadros por segundo do vídeo gravado (10 a 60); avançar um quadro na demo anda um destes |
| `rs_photoSmooth` | `50` | Photo mode: suavização da câmera livre em vídeo e com a cena tocando, de 0 a 100 (0 = segue o mouse na hora) |
| `rs_trail` | `2` | Sabre: 3 = rastro preciso, curto e nítido (como SFX Sabers); 2 = rastro do Resolve; 1 = lâmina e rastro originais do JKA; 0 = lâmina do Resolve sem rastro |
| `rs_trailTime` | `18` | Duração do rastro do Resolve, em ms (8 a 60; igual em qualquer taxa de quadros) |
| `rs_trailTimeSharp` | `10` | Duração do rastro preciso (rs_trail 3), em ms (3 a 40; igual em qualquer taxa de quadros) |
| `rs_bladeGlow` | `1.0` | Tamanho do brilho em volta da lâmina do Resolve (0.2 a 3.0) |
| `rs_bladeCore` | `1.0` | Grossura do núcleo branco da lâmina do Resolve (0.3 a 3.0) |
| `rs_saberLights` | `8` | Quantos sabres, os mais próximos, iluminam o cenário ao mesmo tempo: com muitos, é o que mais pesa no FPS (0 = todos) |
| `rs_ragdoll` | `1` | Corpo solto (ragdoll) na morte de personagens humanos, empurrado pelo golpe (1 = ligado) |
| `rs_ragdollPush` | `1.0` | Força do empurrão do golpe no corpo solto (0 = nenhuma, 1.0 = normal, até 3.0) |
| `rs_dismemberView` | `2` | Desmembramento que você vê: 0 = nada, 1 = só braços, mãos e pernas, 2 = tudo; o servidor decide se há corte (rs_dismember) |
| `rs_rgb1` | (empty) | Cor livre da lâmina do sabre 1, em RRGGBB (exemplo: 00FFC8); vazio = cor normal |
| `rs_rgb2` | (empty) | Cor livre da lâmina do sabre 2, em RRGGBB; vazio = cor normal |
| `rs_clang` | `en` | Idioma do menu, para o servidor responder nele (somente leitura) |
| `rs_styleMain` | `0` | Estilos de luta com um sabre: 0 = Rápido, Médio e Forte; 4 = Desann e mais um; 5 = Tavion e mais um; 6 = Saber & Blaster Pistol (alternativo seguro mira, ataque atira) |
| `rs_stylePair` | `2` | O estilo que acompanha Desann ou Tavion: 1 = Rápido, 2 = Médio, 3 = Forte |
| `rs_holster` | `1` | Sabre guardado à mostra quando você está com outra arma: cintura, um de cada lado com dois sabres, costas com o bastão (1 = ligado) |
| `rs_holsterAuto` | `3` | Segundos com a lâmina apagada até o cabo ir sozinho da mão para o coldre. Atacar ou acender traz de volta na hora (0 = fica na mão) |
| `rs_gunHolster` | `8` | Segundos sem mirar nem atirar até a arma de fogo ir sozinha para o coldre (pistola na perna, as outras nas costas). Mirar traz de volta na hora (0 = fica na mão) |
| `rs_gunZoom` | `0.8` | Zoom ao mirar com arma de fogo: quanto da vista fica (0.4 = zoom forte, 0.8 = leve, 1 = sem zoom) |
| `rs_aimCam` | `1` | Mirando em terceira pessoa, a câmera chega perto e vai para o ombro direito (0 = fica onde está) |
| `rs_pistolStyle` | `5` | Golpes do estilo Saber & Blaster Pistol (rs_styleMain 6): 4 = Desann, 5 = Tavion |
| `rs_pistolPose` | `1` | Pose da mira com a pistola, vista por todos: 1 = sabre recolhido atrás (raios da Força), 2 = sabre baixo ao lado (provocação) |
| `rs_pistolCam` | `0` | Ombro da câmera ao mirar com a pistola na mão esquerda: 0 = esquerdo, 1 = direito |
| `rs_pistolDebug` | `0` | Escreve no console a distância do cano da pistola à linha do tiro (para testes) |
| `rs_aimReticle` | `1` | Mira própria de cada arma de fogo em volta do ponto: abre no ar ou correndo e mostra a carga do tiro especial (0 = só o ponto) |
| `rs_aimDim` | `0.35` | Opacidade do ponto da mira com a arma baixa, sem mirar (1 = igual à da mira erguida) |
| `rs_holsterHold` | `400` | Segurar a tecla do sabre por estes ms guarda o cabo de verdade e deixa as mãos livres (0 = desligado, a tecla só liga e apaga) |
| `rs_holsterStaff` | `0` | Onde fica o bastão guardado: 0 = nas costas, 1 = na cintura |
