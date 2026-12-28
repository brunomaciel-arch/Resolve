/*
===========================================================================
RESOLVE — lista de cvars do servidor (regras de combate e bots)

Formato: RS_CVAR( nome, valor padrão, flags, descrição em português )

Esta lista é a fonte única: ela é expandida em g_xcvar.h (registro das
cvars) e em rs_main.c (tabela do /rs_info com as descrições).

Flags usadas:
  RS_RULE = salva no config e enviada aos clientes (RS_WIRE), para que a
            previsão de movimento e a HUD usem os números do servidor.
            Até a 1.3.3 ia na configstring de sistema, com nome e tudo;
            desde a 1.3.4 vai só o número, em CS_RS_RULES (rs_shared.c).
  RS_SRV  = regra que só o servidor precisa saber: não viaja.
  RS_BOT  = bots e o resto: também não viaja.
  RS_HOST = como o servidor funciona, e não regra de combate: os presets não mexem.
  CVAR_NODEFAULT: valor igual ao padrão não é salvo, para um padrão novo
            chegar a quem já jogou (ver rs_saved.h).
===========================================================================
*/

// RESOLVE: sem include guard de propósito — este arquivo é expandido várias vezes.

#ifndef RS_CVAR
	#error "defina RS_CVAR antes de incluir rs_cvars.h"
#endif

#define RS_RULE	(CVAR_ARCHIVE|CVAR_NODEFAULT|RS_WIRE)
#define RS_SRV	(CVAR_ARCHIVE|CVAR_NODEFAULT)
#define RS_BOT	(CVAR_ARCHIVE|CVAR_NODEFAULT)
#define RS_HOST	(CVAR_ARCHIVE|CVAR_NODEFAULT)

// --- Geral -------------------------------------------------------------------
RS_CVAR( rs_version,				RS_VERSION,	CVAR_ROM|CVAR_SERVERINFO,	"Versão do Resolve carregada no servidor (somente leitura)" )
RS_CVAR( rs_public,				"",			CVAR_ROM|CVAR_SERVERINFO,	"Janela do perfeito (ms) e nível dos bots, para a lista de servidores (somente leitura)" )
RS_CVAR( rs_enable,				"1",		RS_RULE,	"Liga (1) ou desliga (0) o combate do Resolve. Com 0, o jogo volta ao bloqueio automático do JKA" )
RS_CVAR( rs_debug,				"0",		CVAR_NONE,	"Console: 1 = resultado de cada golpe, anti-spam, postura quebrada, finta; 2 = também cada aperto do bloqueio e cada golpe, com a postura" )

// --- Bloqueio perfeito -------------------------------------------------------
RS_CVAR( rs_pbWindow,				"150",		RS_RULE,	"Janela do bloqueio perfeito, em ms: tempo de guarda até este valor conta como perfeito" )
RS_CVAR( rs_pbSelf,				"3",		RS_RULE,	"Postura que o DEFENSOR ganha num bloqueio perfeito (quase nada)" )
RS_CVAR( rs_pbAttacker,			"20",		RS_RULE,	"Postura que o ATACANTE ganha quando o golpe dele é bloqueado no perfeito" )
RS_CVAR( rs_pbStagger,			"400",		RS_RULE,	"Atraso, em ms, para o atacante poder atacar de novo depois de levar um bloqueio perfeito" )
RS_CVAR( rs_pbOpen,				"1",		RS_RULE,	"Quem leva um bloqueio perfeito não consegue bloquear enquanto o braço está jogado para trás: é a hora do contra-ataque (0 = consegue)" )
RS_CVAR( rs_pbOpenTime,			"1200",		RS_RULE,	"Tempo, em ms, que o braço fica jogado para trás depois de levar um perfeito, igual para um sabre, dois sabres e bastão (0 = depende da animação do estilo)" )
RS_CVAR( rs_pbMashLock,			"400",		RS_RULE,	"Anti-spam: se o bloqueio for solto e apertado de novo em menos destes ms, a nova pressão não pode dar perfeito" )
RS_CVAR( rs_guardResume,			"1",		RS_RULE,	"Reapertar o bloqueio dentro de rs_pbMashLock continua o tempo de guarda de onde parou, se ela não defendeu nada (0 = começa do zero, só sem o perfeito)" )
RS_CVAR( rs_guardFree,			"1",		RS_RULE,	"Quem defendeu um golpe de sabre, no perfeito ou no normal, pode soltar e reapertar na hora, com tempo novo e direito ao perfeito (0 = a trava vale sempre)" )
RS_CVAR( rs_counterWindow,		"600",		RS_RULE,	"Contra-ataque: depois de um bloqueio perfeito, por estes ms o próximo golpe de quem defendeu tira mais dano" )
RS_CVAR( rs_counterBonus,			"25",		RS_SRV,	"Contra-ataque: porcentagem de dano a mais no golpe dentro da janela" )
RS_CVAR( rs_disarmPosture,		"80",		RS_SRV,	"Desarme: um bloqueio perfeito contra quem está com a postura acima deste valor arranca o sabre dele (0 = sem desarme)" )
RS_CVAR( rs_pbReaction,			"1",		RS_SRV,	"Reação de quem leva um bloqueio perfeito: 1 = desequilíbrio (braço jogado para trás, bem visível), 0 = quique curto do JKA" )

// --- Bloqueio normal e ruim --------------------------------------------------
RS_CVAR( rs_blockNormalMax,		"2000",		RS_RULE,	"Tempo de guarda máximo, em ms, para o bloqueio normal. Acima disso o bloqueio é ruim" )
RS_CVAR( rs_blockNormalPosture,	"15",		RS_RULE,	"Postura que o defensor ganha num bloqueio normal" )
RS_CVAR( rs_blockPoorDamage,		"25",		RS_RULE,	"Porcentagem do dano que passa num bloqueio ruim (0 a 100, aceita décimos)" )
RS_CVAR( rs_blockPoorPosture,		"40",		RS_RULE,	"Postura que o defensor ganha num bloqueio ruim" )
RS_CVAR( rs_guardEnterPosture,	"0",		RS_RULE,	"Postura que o jogador ganha toda vez que aperta a tecla de bloqueio (0 = de graça)" )
RS_CVAR( rs_heavyGuardPosture,	"50",		RS_RULE,	"Guarda pesada (andando com a tecla de andar): porcentagem da postura dos bloqueios que ainda é cobrada" )
RS_CVAR( rs_heavyNormalMax,		"3000",		RS_RULE,	"Guarda pesada: tempo de guarda máximo, em ms, para o bloqueio ainda ser normal (em vez de ruim)" )
RS_CVAR( rs_heavyPoorDamage,		"12.5",		RS_RULE,	"Guarda pesada: porcentagem do dano que passa num bloqueio ruim (aceita décimos)" )
RS_CVAR( rs_heavyStill,			"0",		RS_RULE,	"Guarda pesada também parado (1), ou só andando com a tecla de andar (0). Parado, a Postura continua caindo mais rápido" )
RS_CVAR( rs_repeatDrop,			"20",		RS_SRV,	"Golpes seguidos na mesma direção: % a menos de Postura no defensor a cada repetição (20 = 15, 12, 9, 6). 0 = desligado" )
RS_CVAR( rs_repeatMin,			"40",		RS_SRV,	"Golpes seguidos na mesma direção: o mínimo, em % da Postura normal" )
RS_CVAR( rs_repeatReset,			"3000",		RS_SRV,	"Golpes seguidos na mesma direção: ms sem golpear para voltar ao normal (mudar a direção também volta)" )
RS_CVAR( rs_swingBlock,			"1",		RS_RULE,	"Swingblock (MB2): bloqueio seguro no próprio golpe ergue a guarda quando ele acaba e segura chutes e socos. Não vale no ar (1 = ligado)" )
RS_CVAR( rs_meleeBlockPosture,	"5",		RS_SRV,	"Postura que a guarda (ou o swingblock) ganha ao segurar um chute ou soco; metade na guarda pesada" )
RS_CVAR( rs_guardWalk,			"1",		RS_RULE,	"Correndo com a guarda erguida, o personagem passa a andar. Só a tecla de andar (ou ficar parado) dá a guarda pesada (1 = ligado)" )
RS_CVAR( rs_fists,				"1",		RS_RULE,	"Segurar a tecla do sabre guarda o cabo de verdade e deixa as mãos livres: ataque dá socos, ataque alternativo chuta, tocar a tecla ou bloquear saca o sabre (1 = ligado)" )
RS_CVAR( rs_fistsKick,			"1",		RS_RULE,	"Com as mãos livres, o ataque alternativo chuta para o lado em que você anda (parado, para a frente); o ataque comum continua soco (0 = soco nos dois, como no JKA)" )
RS_CVAR( rs_gunAim,				"1",		RS_RULE,	"Armas de fogo só atiram na mira (bloqueio seguro). Sem mirar, ataque é soco e alternativo é chute (0 = como no JKA)" )
RS_CVAR( rs_gunWalk,				"1",		RS_RULE,	"Correndo com a arma de fogo na mira, o personagem passa a andar, como na guarda do sabre (0 = pode correr mirando)" )
RS_CVAR( rs_pistolRule,			"1",		RS_RULE,	"Estilo Saber & Blaster Pistol: golpes de Desann ou Tavion e pistola na mão esquerda. Não vale em duelo privado, Siege e Jedi Master (0 = desligado)" )
RS_CVAR( rs_pistolRate,			"130",		RS_RULE,	"Saber & Blaster Pistol: cadência da pistola, em % da pistola comum (130 = um tiro a cada 615 ms em vez de 800)" )
RS_CVAR( rs_pistolSpeed,			"130",		RS_SRV,	"Saber & Blaster Pistol: velocidade do tiro, em % da pistola comum (130 = 2080 unidades por segundo em vez de 1600)" )
RS_CVAR( rs_gunRunSpread,		"3",		RS_RULE,	"Dispersão a mais, em graus, ao atirar no ar ou ainda correndo (parado ou andando não muda; 0 = nenhuma)" )
RS_CVAR( rs_lightningBlock,		"3",		RS_SRV,	"Defesa de sabre que segura o Relâmpago da Força na guarda erguida ou no swingblock, de frente, sem dano nenhum (0 = nunca, como no JKA)" )
RS_CVAR( rs_lightningForce,		"10",		RS_SRV,	"Pontos de Força por segundo que defender o Relâmpago gasta. Sem Força, ele passa (0 = de graça)" )
RS_CVAR( rs_shotPosture,			"20",		RS_SRV,	"Defender tiros: Postura cobrada, em % do dano do tiro (ruim, perfeito e pesada mudam como nos golpes). Em 1 s, nunca mais que um golpe (0 = de graça)" )
RS_CVAR( rs_gunPerfectMult,		"150",		RS_SRV,	"Dano, em %, do tiro devolvido pelo sabre com a guarda na janela do perfeito (100 = igual ao tiro comum)" )
RS_CVAR( rs_gunPerfectAim,		"1",		RS_SRV,	"Tiro devolvido no perfeito vai para a mira de quem defendeu: todos com Defesa de sabre 3, um por guarda com 1 ou 2 (0 = rumo do JKA)" )
RS_CVAR( rs_gunPerfectMax,		"300",		RS_SRV,	"Limite, em % do dano original, para o tiro devolvido no perfeito várias vezes" )
RS_CVAR( rs_blockArc,				"240",		RS_SRV,	"Arco frontal, em graus, em que o bloqueio funciona. Golpes de fora dele (pelas costas) acertam sempre" )
RS_CVAR( rs_autoParry,			"1",		RS_SRV,	"Na guarda, o sabre segue sozinho o golpe do adversário que está chegando, antes do contato (1 = ligado)" )
RS_CVAR( rs_autoParryRange,		"160",		RS_SRV,	"Distância, em unidades do jogo, em que a guarda começa a seguir o golpe do adversário" )
RS_CVAR( rs_clashPosture,		"10",		RS_SRV,	"Choque de golpes: postura que cada um dos dois ganha quando as lâminas se chocam golpeando" )
RS_CVAR( rs_quickAttack,			"1",		RS_RULE,	"Ataque rápido: segure o bloqueio e o ataque juntos; ao soltar o bloqueio (com o ataque ainda seguro) o golpe sai com a preparação cortada (1 = ligado)" )
RS_CVAR( rs_quickAttackPosture,	"10",		RS_RULE,	"Postura que o ataque rápido custa a quem usa" )
RS_CVAR( rs_quickAttackCut,		"0",		RS_RULE,	"Ataque rápido: 0 = pula a preparação e sai direto no golpe; 1 a 100 = porcentagem da preparação que sobra (60 = corta 40%)" )
RS_CVAR( rs_interrupt,			"1",		RS_SRV,	"Interrupção: golpe que acerta alguém no meio do próprio golpe cancela o golpe dele, e dois golpes que se chocam se cancelam (1 = ligado)" )

// --- Postura -----------------------------------------------------------------
RS_CVAR( rs_postureMax,			"100",		RS_RULE,	"Postura máxima. O jogador nasce com 0; ao chegar no máximo, a postura quebra" )
RS_CVAR( rs_attackPosture,		"0",		RS_RULE,	"Postura que um golpe comum dá a quem golpeia (0 = de graça)" )
RS_CVAR( rs_postureDecay,			"5",		RS_RULE,	"Pontos de postura que caem por segundo, com vida cheia e sem correr nem atacar" )
RS_CVAR( rs_postureDelay,			"3000",		RS_RULE,	"Depois de ganhar postura, quantos ms até ela começar a cair" )
RS_CVAR( rs_postureDecayHeavy,	"150",		RS_RULE,	"Porcentagem da queda na guarda pesada (andando devagar ou parado). 150 = cai 50% mais rápido" )
RS_CVAR( rs_postureDecayMoving,	"50",		RS_RULE,	"Porcentagem da queda correndo ou atacando. 50 = cai a metade" )
RS_CVAR( rs_postureDecayLowHP,	"30",		RS_RULE,	"Porcentagem da queda quando a vida está quase no fim (sobe até 100% com a vida cheia)" )
RS_CVAR( rs_breakTime,			"1500",		RS_RULE,	"Postura quebrada: por estes ms o jogador fica aberto, sem bloquear nem atacar (a postura com que ele sai: rs_breakPosture)" )
RS_CVAR( rs_breakPosture,			"100",		RS_RULE,	"Postura, em % da barra, com que se sai da quebra. Quando ela começa a cair: rs_breakDelay (0 = zera, como até a 1.3.1)" )
RS_CVAR( rs_breakDelay,			"1000",		RS_RULE,	"Depois do fim da quebra, quantos ms até a Postura começar a cair, mesmo golpeando. Ser atacado trava a queda por rs_postureDelay" )
RS_CVAR( rs_breakDecay,			"15",		RS_SRV,	"Pontos de Postura que caem por segundo depois de uma quebra, até a barra esvaziar (0 = igual ao normal)" )
RS_CVAR( rs_breakDecayFull,		"1",		RS_SRV,	"A queda depois de uma quebra é sempre a de rs_breakDecay: vida baixa e corrida não a atrasam (0 = atrasam, como na queda comum)" )
RS_CVAR( rs_breakDecaySwing,		"50",		RS_SRV,	"Porcentagem dessa queda enquanto se golpeia: 50 = metade, 100 = golpear não atrasa" )
RS_CVAR( rs_breakBlocked,			"1",		RS_SRV,	"Depois de uma quebra, ter o próprio golpe defendido também trava a queda por rs_postureDelay" )
RS_CVAR( rs_pbSafe,				"1",		RS_SRV,	"Um bloqueio perfeito, de golpe ou de tiro, nunca quebra a Postura de quem o faz: é a saída de quem está com a barra cheia (0 = pode quebrar)" )
RS_CVAR( rs_breakPush,			"200",		RS_SRV,	"Postura quebrada: empurrão, em unidades por segundo, para o lado aonde ia o golpe (0 = nenhum; não vale no modo da queda)" )
RS_CVAR( rs_breakMove,			"600",		RS_RULE,	"Postura quebrada: ms até poder andar de novo, para tentar fugir do golpe decisivo (0 = fica parado até o fim)" )
RS_CVAR( rs_breakMoveSpeed,		"70",		RS_RULE,	"Postura quebrada: velocidade ao fugir, em % da normal" )
RS_CVAR( rs_breakMode,			"0",		RS_RULE,	"Postura quebrada: 0 = sabre jogado para cima, braços abertos; 1 = desarmado (o sabre voa) e aberto; 2 = queda do JKA" )
RS_CVAR( rs_breakDamageBonus,		"50",		RS_SRV,	"Golpe decisivo: porcentagem de dano a mais no primeiro golpe que acerta quem está com a postura quebrada" )
RS_CVAR( rs_forceKnockPosture,	"80",		RS_RULE,	"Força: Empurrão e Puxão só derrubam quem está com a postura neste valor ou acima; abaixo, o alvo só é empurrado (0 = como no JKA)" )

// --- Especiais, finta e pose -------------------------------------------------
RS_CVAR( rs_specialsBlockable,	"0",		RS_SRV,	"Golpes especiais (estocada, kata, salto) podem ser bloqueados pela guarda (1) ou são imbloqueáveis como no JKA (0)" )
RS_CVAR( rs_specialPosture,		"20",		RS_RULE,	"Postura que quem usa um golpe especial (estocada, kata, salto) ganha" )
RS_CVAR( rs_specialOpening,		"1000",		RS_RULE,	"Abertura depois de um golpe especial: por estes ms quem golpeou não pode bloquear nem atacar" )
RS_CVAR( rs_stabFree,			"1",		RS_RULE,	"Golpe em quem está caído (para a frente e ataque, perto dele): não custa Postura nem deixa abertura (0 = como os outros especiais)" )
RS_CVAR( rs_feintLimit,			"85",		RS_RULE,	"Finta: até que parte do golpe dá para cancelar, em % do tempo que a lâmina leva para chegar em cada estilo (0 = sem finta)" )
RS_CVAR( rs_feintPosture,			"4",		RS_RULE,	"Finta: Postura que a primeira custa; cada uma seguida custa mais isto (4, 8, 12, 16). 0 = de graça" )
RS_CVAR( rs_feintReset,			"3000",		RS_RULE,	"Finta: ms sem fintar para o custo voltar ao da primeira" )
RS_CVAR( rs_feintBonus,			"5",		RS_SRV,	"Postura a mais no defensor, no primeiro golpe depois de uma finta (não vale contra o perfeito)" )
RS_CVAR( rs_feintBonusTime,		"1000",		RS_SRV,	"Por quantos ms depois da finta o golpe seguinte ainda ganha rs_feintBonus" )
RS_CVAR( rs_feintRecover,			"100",		RS_RULE,	"Finta: tempo, em ms, até poder atacar de novo depois de cancelar um golpe" )
RS_CVAR( rs_idleStance,			"1",		RS_RULE,	"Parado com o sabre ligado, o personagem fica na pose de desarmado (1) ou na pose de prontidão do JKA (0)" )
RS_CVAR( rs_idleMove,				"1",		RS_RULE,	"Andando e correndo fora da guarda, usa os movimentos de desarmado (1) ou os de sabre do JKA (0)" )
RS_CVAR( rs_readyHold,			"300",		RS_RULE,	"Depois de um golpe, a pose de prontidão continua por estes ms antes de relaxar" )

// --- Chute (1.3.2) --------------------------------------------------------------
RS_CVAR( rs_kick,				"1",		RS_RULE,	"Chute na tecla própria (+rs_kick) em todos os estilos; o ataque alternativo do bastão passa a arremessar (0 = como no JKA: só o bastão chuta, no alternativo)" )
RS_CVAR( rs_kickWait,				"5000",		RS_RULE,	"Chute: espera, em ms, até o próximo, mesmo errando; vale também com as mãos livres e com a arma de fogo (0 = sem espera)" )
RS_CVAR( rs_kickPosture,			"5",		RS_SRV,	"Chute: Postura em quem é acertado sem guarda" )
RS_CVAR( rs_kickPerfect,			"15",		RS_SRV,	"Chute: Postura em quem acabou de levar um bloqueio perfeito (e cai)" )
RS_CVAR( rs_kickPush,				"40",		RS_SRV,	"Chute: empurrão, em unidades por segundo, em quem não cai" )
RS_CVAR( rs_kickStep,				"110",		RS_RULE,	"Chute: passo na direção dele enquanto a perna sobe, para alcançar de onde o sabre alcança (0 = parado, como no JKA; 64 = andando; até 127)" )
RS_CVAR( rs_kickRoll,				"400",		RS_SRV,	"Quem cai por um chute pode sair rolando depois destes ms (outras quedas: 700)" )
RS_CVAR( rs_throwOneBlade,		"1",		RS_SRV,	"Sabre com mais de uma lâmina arremessado: só uma causa dano no voo, como o sabre comum (0 = todas)" )

// --- Câmera e Photo mode (1.0.4) ------------------------------------------------
RS_CVAR( rs_camMaxRange,			"300",		RS_RULE,	"Câmera em 3ª pessoa: distância máxima, em unidades do jogo, que este servidor permite (cg_thirdPersonRange acima disso é cortado)" )
RS_CVAR( rs_camMaxSide,			"64",		RS_RULE,	"Câmera de ombro: deslocamento lateral máximo (cg_thirdPersonHorzOffset), em unidades do jogo" )
RS_CVAR( rs_photoOnline,			"1",		RS_RULE,	"Photo mode em servidor de outra pessoa: 1 = liberado, sem congelar a tela; 0 = desligado (no próprio jogo e em demos é sempre liberado)" )
RS_CVAR( rs_photoMaxRange,		"160",		RS_RULE,	"Photo mode em servidor de outra pessoa: distância máxima, em unidades do jogo, entre a câmera livre e o jogador" )

// --- Morte (1.0.4) ----------------------------------------------------------------
RS_CVAR( rs_dismember,			"2",		RS_BOT,		"Desmembramento em mortes por sabre: 0 = desligado, 1 = só braços, mãos e pernas, 2 = tudo, com cabeça e tronco (no lugar de g_dismember)" )
RS_CVAR( rs_dismemberChance,		"100",		RS_BOT,		"Chance, em %, de uma morte por sabre cortar alguma parte (o golpe decisivo sempre corta)" )
RS_CVAR( rs_deathPush,			"160",		RS_BOT,		"Empurrão no corpo de quem morre por sabre, em unidades por segundo, na direção do golpe (0 = como no JKA; golpe decisivo empurra 50% mais)" )

// --- Duelos (1.3.0) ------------------------------------------------------------
RS_CVAR( rs_duelIsolate,			"1",		RS_RULE,	"Duelo privado isolado: a dupla fica numa camada só dela do mapa. Os outros veem e atravessam, sem atrapalhar (0 = como no JKA)" )
RS_CVAR( rs_arena,				"1",		RS_RULE,	"Dimensão Arena: outra camada do mesmo mapa, só para quem entrar nela com /rs_dim. FFA e Team FFA (0 = desligada)" )
RS_CVAR( rs_arenaCalm,			"5000",		RS_SRV,	"Arena: ms sem lutar com outro jogador para poder trocar de dimensão (0 = a qualquer hora)" )
RS_CVAR( rs_arenaBots,			"1",		RS_SRV,	"Arena: 1 = os bots só trocam de dimensão quando alguém os leva (/rs_dim arena 3 leva os 3 mais perto); 2 = também seguem quem fica sozinho; 0 = ninguém os leva" )
RS_CVAR( rs_duelHeal,				"1",		RS_SRV,	"Duelo privado: na contagem, a vida dos dois sobe até ficar cheia; o duelo começa igual para ambos (0 = com a vida que cada um tinha, como no JKA)" )
RS_CVAR( rs_duelCalm,				"5000",		RS_SRV,	"Só dá para desafiar ou aceitar um duelo depois destes ms sem bater nem apanhar (0 = a qualquer momento)" )
RS_CVAR( rs_duelDistance,			"1024",		RS_RULE,	"Distância, em unidades do jogo, que cancela o duelo privado; cada um volta com a vida de antes (0 = nunca cancela)" )
RS_CVAR( rs_duelBots,				"1",		RS_BOT,		"Bots aceitam duelo privado quando você os desafia, mesmo no meio da luta com eles (0 = só com o sabre apagado, como no JKA)" )

// --- Gancho (1.3.0) --------------------------------------------------------------
RS_CVAR( rs_grapple,				"1",		RS_RULE,	"Gancho para atravessar o mapa: 0 = desligado, 1 = ligado fora dos duelos, 2 = também nos duelos" )
RS_CVAR( rs_grappleRange,			"3000",		RS_SRV,	"Gancho: alcance, em unidades do jogo" )
RS_CVAR( rs_grappleSpeed,			"1100",		RS_RULE,	"Gancho: velocidade do puxão, em unidades por segundo (correndo são 250)" )
RS_CVAR( rs_grappleCalm,			"3000",		RS_SRV,	"O gancho só sai depois destes ms sem bater nem apanhar, para não virar fuga (0 = a qualquer momento)" )

// --- Bots --------------------------------------------------------------------
RS_CVAR( rs_botSkill,				"0",		RS_BOT,		"Dificuldade dos bots: 1 = Aprendiz, 2 = Cavaleiro, 3 = Mestre, 4 = Grão-Mestre, 0 = segue o nível do /addbot (1-2, 3, 4, 5)" )
RS_CVAR( rs_botErrMean1,			"400",		RS_BOT,		"Aprendiz: erro médio, em ms, no momento de apertar o bloqueio (positivo = cedo demais)" )
RS_CVAR( rs_botErrVar1,			"300",		RS_BOT,		"Aprendiz: variação do erro, em ms (mais ou menos)" )
RS_CVAR( rs_botErrMean2,			"150",		RS_BOT,		"Cavaleiro: erro médio, em ms, no momento de apertar o bloqueio" )
RS_CVAR( rs_botErrVar2,			"150",		RS_BOT,		"Cavaleiro: variação do erro, em ms" )
RS_CVAR( rs_botErrMean3,			"60",		RS_BOT,		"Mestre: erro médio, em ms, no momento de apertar o bloqueio" )
RS_CVAR( rs_botErrVar3,			"70",		RS_BOT,		"Mestre: variação do erro, em ms" )
RS_CVAR( rs_botErrMean4,			"25",		RS_BOT,		"Grão-Mestre: erro médio, em ms, no momento de apertar o bloqueio" )
RS_CVAR( rs_botErrVar4,			"35",		RS_BOT,		"Grão-Mestre: variação do erro, em ms" )
RS_CVAR( rs_botEarlyChance,		"5",		RS_BOT,		"Bloqueio cedo de propósito (para o jogador punir): Aprendiz em 1 a cada N golpes, Cavaleiro 1 a cada 2N, Mestre 1 a cada 3N, Grão-Mestre nunca (0 = nunca)" )
RS_CVAR( rs_botHighPosture,		"70",		RS_BOT,		"Acima desta postura o bot recua e ataca menos" )
RS_CVAR( rs_botDuel,				"1",		RS_BOT,		"Bots lutam como duelistas: guardam distância, investem nas aberturas e fintam (1); 0 = movimento e ataque do bot do JKA, só com o bloqueio do Resolve" )
RS_CVAR( rs_botSpacing,			"112",		RS_BOT,		"Distância, em unidades do jogo, que o bot guarda do adversário entre uma investida e outra (fora do alcance do sabre)" )
RS_CVAR( rs_botFeint,				"1",		RS_BOT,		"Bots usam a finta: para conseguir defender e quando o adversário ergue a guarda cedo (1 = ligado)" )
RS_CVAR( rs_botShots,				"1",		RS_BOT,		"Bots e NPCs com sabre defendem tiros, conforme o nível: o Aprendiz deixa a Postura quebrar, os outros param antes (0 = não defendem)" )
RS_CVAR( rs_botReactRange,		"128",		RS_BOT,		"Distância, em unidades do jogo, em que o bot reage aos golpes do inimigo" )

// --- Estilos de luta (1.1.0) ---------------------------------------------------
RS_CVAR( rs_allStyles,			"1",		RS_RULE,	"Com um sabre, todos podem usar qualquer estilo, com Desann e Tavion, no conjunto escolhido no menu do sabre (1 = ligado; 0 = como no JKA)" )
RS_CVAR( rs_comboFast,			"5",		RS_RULE,	"Golpes seguidos, no máximo, no estilo Rápido; depois o combo termina (0 = como no JKA)" )
RS_CVAR( rs_comboTavion,			"5",		RS_RULE,	"Golpes seguidos, no máximo, no estilo Tavion (0 = sem limite, como no JKA)" )
RS_CVAR( rs_comboDesann,			"4",		RS_RULE,	"Golpes seguidos, no máximo, no estilo Desann (0 = sem limite, como no JKA)" )
RS_CVAR( rs_comboDual,			"5",		RS_RULE,	"Golpes seguidos, no máximo, com dois sabres (0 = sem limite, como no JKA)" )
RS_CVAR( rs_comboStaff,			"5",		RS_RULE,	"Golpes seguidos, no máximo, com o bastão (0 = sem limite, como no JKA)" )

// --- Servidor (1.3.4) -----------------------------------------------------------
RS_CVAR( rs_infoPublic,			"0",		RS_HOST,	"Jogadores podem ver as regras do servidor, no F7, no /rs_info e na lista de servidores (0 = só admins veem; editar é sempre só do dono)" )
RS_CVAR( rs_needMod,				"2",		RS_HOST,	"Quem entra sem esta versão do Resolve: 0 = joga assim mesmo, 1 = só assiste, 2 = com outra versão só assiste, sem o Resolve não entra, 3 = não entra" )
RS_CVAR( rs_welcome,				"",			RS_HOST,	"Mensagem de boas-vindas, na tela de quem entra (vazia = nenhuma)" )
RS_CVAR( rs_chatSpam,				"5",		RS_HOST,	"Antispam do chat: quantas mensagens cabem em 8 segundos; passou disso, espera cada vez maior (0 = desligado)" )
RS_CVAR( rs_idleSpec,				"0",		RS_HOST,	"Minutos sem mexer em nada até ir para espectador (0 = nunca)" )
RS_CVAR( rs_banIpHours,			"24",		RS_HOST,	"Banimentos valem também pelo endereço de IP por estas horas; depois, só pelo identificador do jogo, porque provedores dão o mesmo IP a várias pessoas (0 = enquanto durar o banimento)" )
RS_CVAR( rs_rotation,				"1",		RS_HOST,	"Troca de mapa pela lista de rs_rotation.txt, conforme o número de jogadores (0 = a do JKA, por nextmap)" )
RS_CVAR( rs_reports,				"1",		RS_HOST,	"Jogadores podem denunciar com /rs_report; vai para quem administra e para o registro (0 = desligado)" )
RS_CVAR( rs_codeDays,				"7",		RS_HOST,	"Dias que um convite ou código de conta vale, se ninguém o usar (0 = até ser usado ou cancelado)" )
RS_CVAR( rs_restartHour,		"-1",		CVAR_NODEFAULT,	"Hora do dia (0 a 23) em que o servidor dedicado fecha, quando não há ninguém, para o script do kit reabrir; só faz sentido com ele, que a define (-1 = nunca)" )
RS_CVAR( rs_lang,					"pt",		CVAR_ARCHIVE|CVAR_NODEFAULT,	"Idioma dos avisos de administração na janela do servidor: pt ou en" )

#undef RS_RULE
#undef RS_SRV
#undef RS_HOST
#undef RS_BOT
