/*
===========================================================================
CADENCE — lista de cvars do servidor (regras de combate e bots)

Formato: CAD_CVAR( nome, valor padrão, flags, descrição em português )

Esta lista é a fonte única: ela é expandida em g_xcvar.h (registro das
cvars) e em cad_main.c (tabela do /cad_info com as descrições).

Flags usadas:
  CAD_RULE = CVAR_ARCHIVE|CVAR_SYSTEMINFO
             salva no config e é enviada aos clientes, para que a previsão
             de movimento e a HUD usem os mesmos números do servidor.
  CAD_BOT  = CVAR_ARCHIVE
             só o servidor precisa saber.
===========================================================================
*/

// CADENCE: sem include guard de propósito — este arquivo é expandido várias vezes.

#ifndef CAD_CVAR
	#error "defina CAD_CVAR antes de incluir cad_cvars.h"
#endif

#define CAD_RULE	(CVAR_ARCHIVE|CVAR_SYSTEMINFO)
#define CAD_BOT		(CVAR_ARCHIVE)

// --- Geral -------------------------------------------------------------------
CAD_CVAR( cad_version,				CAD_VERSION,	CVAR_ROM|CVAR_SERVERINFO,	"Versão do CADENCE carregada no servidor (somente leitura)" )
CAD_CVAR( cad_enable,				"1",			CAD_RULE,	"Liga (1) ou desliga (0) o combate do CADENCE. Com 0, o jogo volta ao bloqueio automático do JKA" )
CAD_CVAR( cad_debug,				"0",			CVAR_NONE,	"Console: 1 = resultado de cada golpe, anti-spam, guarda quebrada, finta; 2 = também cada aperto do bloqueio e cada golpe, com a stamina" )

// --- Bloqueio perfeito -------------------------------------------------------
CAD_CVAR( cad_pbWindow,				"150",			CAD_RULE,	"Janela do bloqueio perfeito, em ms: tempo de guarda até este valor conta como perfeito" )
CAD_CVAR( cad_pbGain,				"20",			CAD_RULE,	"Stamina que o defensor GANHA com um bloqueio perfeito" )
CAD_CVAR( cad_pbDrain,				"20",			CAD_RULE,	"Stamina que o ATACANTE perde quando o golpe dele é bloqueado no perfeito" )
CAD_CVAR( cad_pbStagger,			"400",			CAD_RULE,	"Atraso, em ms, para o atacante poder atacar de novo depois de levar um bloqueio perfeito" )
CAD_CVAR( cad_pbMashLock,			"400",			CAD_RULE,	"Anti-spam: se o bloqueio for solto e apertado de novo em menos destes ms, a nova pressão não pode dar perfeito" )
CAD_CVAR( cad_counterWindow,		"600",			CAD_RULE,	"Contra-ataque: depois de um bloqueio perfeito, por estes ms o próximo golpe de quem defendeu tira mais dano" )
CAD_CVAR( cad_counterBonus,			"25",			CAD_RULE,	"Contra-ataque: porcentagem de dano a mais no golpe dentro da janela" )
CAD_CVAR( cad_disarmStamina,		"20",			CAD_RULE,	"Desarme: um bloqueio perfeito contra quem tem menos que esta stamina arranca o sabre dele (0 = sem desarme)" )
CAD_CVAR( cad_pbReaction,			"1",			CAD_RULE,	"Reação de quem leva um bloqueio perfeito: 1 = desequilíbrio (braço jogado para trás, bem visível), 0 = quique curto do JKA" )

// --- Bloqueio normal e ruim --------------------------------------------------
CAD_CVAR( cad_blockNormalMax,		"2000",			CAD_RULE,	"Tempo de guarda máximo, em ms, para o bloqueio normal. Acima disso o bloqueio é ruim" )
CAD_CVAR( cad_blockNormalCost,		"15",			CAD_RULE,	"Stamina gasta pelo defensor num bloqueio normal" )
CAD_CVAR( cad_blockPoorDamage,		"50",			CAD_RULE,	"Porcentagem do dano que passa num bloqueio ruim (0 a 100)" )
CAD_CVAR( cad_blockPoorCost,		"40",			CAD_RULE,	"Stamina gasta pelo defensor num bloqueio ruim" )
CAD_CVAR( cad_blockEnterCost,		"5",			CAD_RULE,	"Stamina gasta toda vez que o jogador aperta a tecla de bloqueio" )
CAD_CVAR( cad_heavyGuardCost,		"50",			CAD_RULE,	"Guarda pesada (andando devagar ou parado na guarda): porcentagem dos custos de stamina do bloqueio que ainda é cobrada" )
CAD_CVAR( cad_heavyNormalMax,		"3000",			CAD_RULE,	"Guarda pesada: tempo de guarda máximo, em ms, para o bloqueio ainda ser normal (em vez de ruim)" )
CAD_CVAR( cad_heavyPoorDamage,		"25",			CAD_RULE,	"Guarda pesada: porcentagem do dano que passa num bloqueio ruim" )
CAD_CVAR( cad_blockArc,				"180",			CAD_RULE,	"Arco frontal, em graus, em que o bloqueio funciona. Golpes de fora dele (pelas costas) acertam sempre" )

// --- Stamina -----------------------------------------------------------------
CAD_CVAR( cad_staminaMax,			"100",			CAD_RULE,	"Stamina máxima. O jogador nasce com a barra cheia" )
CAD_CVAR( cad_staminaRegen,			"3",			CAD_RULE,	"Pontos de stamina recuperados a cada intervalo de regeneração" )
CAD_CVAR( cad_staminaRegenInterval,	"1500",			CAD_RULE,	"Intervalo da regeneração de stamina, em ms" )
CAD_CVAR( cad_attackCost,			"3",			CAD_RULE,	"Stamina gasta a cada golpe de sabre iniciado" )
CAD_CVAR( cad_guardBreakTime,		"600",			CAD_RULE,	"Guarda quebrada: com stamina zerada, o jogador fica estes ms sem poder bloquear" )
CAD_CVAR( cad_breakStumble,			"1",			CAD_RULE,	"Guarda quebrada por um golpe: o defensor tropeça (animação curta) (1 = ligado)" )
CAD_CVAR( cad_interrupt,			"1",			CAD_RULE,	"Interrupção: golpe que acerta alguém no meio do próprio golpe cancela o golpe dele, e dois golpes que se chocam se cancelam (1 = ligado)" )

// --- Especiais, finta e postura ---------------------------------------------
CAD_CVAR( cad_specialsBlockable,	"0",			CAD_RULE,	"Golpes especiais (estocada, kata, salto) podem ser bloqueados pela guarda (1) ou são imbloqueáveis como no JKA (0)" )
CAD_CVAR( cad_specialCost,			"20",			CAD_RULE,	"Stamina gasta para começar um golpe especial (estocada, kata, salto)" )
CAD_CVAR( cad_specialOpening,		"1000",			CAD_RULE,	"Abertura depois de um golpe especial: por estes ms quem golpeou não pode bloquear nem atacar" )
CAD_CVAR( cad_feintWindow,			"600",			CAD_RULE,	"Finta: até quantos ms depois do início do golpe a tecla de ligar o sabre ainda cancela o ataque" )
CAD_CVAR( cad_feintRecover,			"100",			CAD_RULE,	"Finta: tempo, em ms, até poder atacar de novo depois de cancelar um golpe" )
CAD_CVAR( cad_idleStance,			"1",			CAD_RULE,	"Parado com o sabre ligado, o personagem fica na pose de desarmado (1) ou na pose de prontidão do JKA (0)" )
CAD_CVAR( cad_idleMove,				"1",			CAD_RULE,	"Andando e correndo fora da guarda, usa os movimentos de desarmado (1) ou os de sabre do JKA (0)" )
CAD_CVAR( cad_readyHold,			"300",			CAD_RULE,	"Depois de um golpe, a pose de prontidão continua por estes ms antes de relaxar" )

// --- Bots --------------------------------------------------------------------
CAD_CVAR( cad_botSkill,				"2",			CAD_BOT,	"Dificuldade dos bots no bloqueio: 1 = Aprendiz, 2 = Cavaleiro, 3 = Mestre" )
CAD_CVAR( cad_botErrMean1,			"400",			CAD_BOT,	"Aprendiz: erro médio, em ms, no momento de apertar o bloqueio (positivo = cedo demais)" )
CAD_CVAR( cad_botErrVar1,			"300",			CAD_BOT,	"Aprendiz: variação do erro, em ms (mais ou menos)" )
CAD_CVAR( cad_botErrMean2,			"150",			CAD_BOT,	"Cavaleiro: erro médio, em ms, no momento de apertar o bloqueio" )
CAD_CVAR( cad_botErrVar2,			"150",			CAD_BOT,	"Cavaleiro: variação do erro, em ms" )
CAD_CVAR( cad_botErrMean3,			"60",			CAD_BOT,	"Mestre: erro médio, em ms, no momento de apertar o bloqueio" )
CAD_CVAR( cad_botErrVar3,			"70",			CAD_BOT,	"Mestre: variação do erro, em ms" )
CAD_CVAR( cad_botEarlyChance,		"5",			CAD_BOT,	"Em 1 a cada N golpes o bot segura o bloqueio cedo de propósito (0 = nunca)" )
CAD_CVAR( cad_botLowStamina,		"30",			CAD_BOT,	"Abaixo desta stamina o bot recua e ataca menos" )
CAD_CVAR( cad_botReactRange,		"128",			CAD_BOT,	"Distância, em unidades do jogo, em que o bot reage aos golpes do inimigo" )

#undef CAD_RULE
#undef CAD_BOT
