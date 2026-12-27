/*
===========================================================================
RESOLVE — parte do mod que roda dentro do movimento do jogador (pmove).

Este código roda no servidor e, igualzinho, na previsão do cliente. Por
isso só mexe em ps.stats[] e em campos que já viajam pela rede, e só lê
os parâmetros de rsParams (que os dois lados conhecem).

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "qcommon/q_shared.h"
#include "bg_public.h"
#include "bg_local.h"
#include "bg_resolve.h"

void PM_SetSaberMove( short newMove );
qboolean PM_CanDoKata( void );
qboolean BG_SabersOff( playerState_t *ps );
qboolean PM_SaberInParry( int move );
qboolean PM_SaberInBrokenParry( int move );

// RESOLVE 1.0.3: este quadro do pmove reduziu a corrida na guarda a andar
// (RS_FilterCmd marca; RS_PmoveFrame não dá a guarda pesada por isso)
static qboolean rsForcedWalk;

static int RS_Clamp( int v, int lo, int hi ) {
	if ( v < lo )
		return lo;
	if ( v > hi )
		return hi;
	return v;
}

// O jogador tem um sabre ligado na mão e pode usar a guarda?
static qboolean RS_CanUseGuard( playerState_t *ps ) {
	if ( ps->weapon != WP_SABER )
		return qfalse;
	if ( ps->stats[STAT_HEALTH] <= 0 )
		return qfalse;
	if ( ps->saberInFlight || !ps->saberEntityNum )
		return qfalse;
	if ( BG_SabersOff( ps ) )
		return qfalse;
	if ( ps->saberLockTime > pm->cmd.serverTime )
		return qfalse;
	if ( PM_InKnockDown( ps ) )
		return qfalse;	// caído não segura a guarda
	if ( ps->forceHandExtend != HANDEXTEND_NONE )
		return qfalse;	// mão ocupada com a Força ou um puxão
	return qtrue;
}

// 1.3.1: passado o empurrão, dá para andar (mais devagar) e tentar fugir do golpe decisivo
static qboolean RS_BreakCanMove( const playerState_t *ps ) {
	const int total = RS_Clamp( rsParams.rs_breakTime, 1, RS_STAT_MAXVALUE );

	return ( rsParams.rs_breakMove > 0 && total - ps->stats[STAT_RS_BREAK] >= rsParams.rs_breakMove ) ? qtrue : qfalse;
}

/*
Postura quebrada (rs_breakMode 0 e 1): o sabre é jogado para cima por cima
da cabeça e o jogador fica assim, aberto, até a quebra acabar. A animação
é a do próprio JKA; o cgame a desacelera para durar o tempo todo.
*/
static void RS_HoldBreakPose( playerState_t *ps ) {
	int		remaining = ps->stats[STAT_RS_BREAK];
	int		*flags = &ps->stats[STAT_RS_FLAGS];

	if ( remaining <= 0 || ps->stats[STAT_HEALTH] <= 0 )
		return;

	if ( !( *flags & RS_FLAG_BREAKPOSE ) ) {
		*flags |= RS_FLAG_BREAKPOSE;
		ps->saberBlocked = BLOCKED_NONE;
		ps->torsoTimer = 0;
		ps->legsTimer = 0;
		if ( ps->weapon == WP_SABER && !ps->saberInFlight && !BG_SabersOff( ps ) )
			PM_SetSaberMove( RS_BREAK_SABERMOVE );
		PM_SetAnim( SETANIM_BOTH, RS_BREAK_ANIM, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART );
	}

	// segura a pose e o braço até o fim
	if ( ps->torsoAnim == RS_BREAK_ANIM && ps->torsoTimer < remaining )
		ps->torsoTimer = remaining;
	if ( ps->legsAnim == RS_BREAK_ANIM ) {
		if ( RS_BreakCanMove( ps ) )	// 1.3.1: as pernas já podem correr
			ps->legsTimer = 0;
		else if ( ps->legsTimer < remaining )
			ps->legsTimer = remaining;
	}
	if ( ps->weaponTime < remaining )
		ps->weaponTime = remaining;
}

/*
RS_FilterCmd

Chamado em PmoveSingle antes do movimento. Com a postura quebrada (modos
0 e 1) o jogador não pula, não ataca e não usa a Força: fica aberto. Até
rs_breakMove também não anda; depois anda a rs_breakMoveSpeed %.
*/
/*
Ataque rápido (como no MB2 e no Serenity): na guarda, apertar o ataque não
golpeia; o golpe fica "carregado" e a guarda continua. Ao soltar o
bloqueio com o ataque ainda seguro, o golpe sai e a preparação dele
(LS_S_*) é cortada (rs_quickAttackCut). Custa rs_quickAttackPosture.
Soltar o ataque antes desarma sem custo.
*/
static void RS_QuickAttackCmd( playerState_t *ps ) {
	int			*flags = &ps->stats[STAT_RS_FLAGS];
	qboolean	blockBtn = ( pm->cmd.buttons & BUTTON_RS_BLOCK ) ? qtrue : qfalse;
	qboolean	attackBtn = ( pm->cmd.buttons & BUTTON_ATTACK ) ? qtrue : qfalse;

	*flags &= ~RS_FLAG_QUICKGO;	// o golpe não saiu no quadro passado: esquece

	if ( !rsParams.rs_quickAttack || ps->weapon != WP_SABER ) {
		*flags &= ~RS_FLAG_QUICKARMED;
		return;
	}

	if ( *flags & RS_FLAG_QUICKARMED ) {
		if ( !attackBtn ) {
			*flags &= ~RS_FLAG_QUICKARMED;			// soltou o ataque: desarma
		}
		else if ( blockBtn ) {
			if ( ps->stats[STAT_RS_GUARD] <= 0 )
				*flags &= ~RS_FLAG_QUICKARMED;		// a guarda caiu por outro motivo
			pm->cmd.buttons &= ~BUTTON_ATTACK;		// segura o golpe carregado
		}
		else {
			// soltou o bloqueio com o ataque seguro: o golpe sai agora
			*flags &= ~RS_FLAG_QUICKARMED;
			*flags |= RS_FLAG_QUICKGO;
			if ( rsParams.rs_quickAttackPosture > 0 )
				RS_AddPosture( ps, rsParams.rs_quickAttackPosture );
		}
		return;
	}

	// carregar: na guarda, com o bloqueio seguro, aperta o ataque
	if ( blockBtn && attackBtn && ps->stats[STAT_RS_GUARD] > 0 ) {
		*flags |= RS_FLAG_QUICKARMED;
		pm->cmd.buttons &= ~BUTTON_ATTACK;
	}
}

// Correndo no chão, o movimento cai para o de andar (guarda do sabre e, na 1.2.0, mira da arma de fogo)
static void RS_WalkCmd( playerState_t *ps ) {
	const int	fm = pm->cmd.forwardmove, rm = pm->cmd.rightmove;
	const int	big = abs( fm ) > abs( rm ) ? abs( fm ) : abs( rm );

	if ( ps->groundEntityNum == ENTITYNUM_NONE || ( pm->cmd.buttons & BUTTON_WALKING ) || big <= 64 )
		return;	// no ar não freia; pela tecla já está andando (no sabre, guarda pesada de verdade)
	pm->cmd.forwardmove = (signed char)( fm * 64 / big );
	pm->cmd.rightmove = (signed char)( rm * 64 / big );
	pm->cmd.buttons |= BUTTON_WALKING;	// animação e velocidade de andar
	ps->stats[STAT_RS_FLAGS2] |= RS_FLAG2_GUARDWALK;
	rsForcedWalk = qtrue;
}

/*
Guarda e movimento (1.0.3):
- Swingblock (rs_swingBlock, como no MB2): com o bloqueio seguro no meio do
  próprio golpe, no chão, o golpe não encadeia o próximo (para encadear,
  solta o bloqueio um instante). A guarda sobe sozinha no fim (RS_PmoveFrame).
- Correndo com a guarda erguida (rs_guardWalk), o movimento cai para o de
  andar. A guarda pesada continua pedindo a tecla de andar (ou ficar parado).
*/
static void RS_GuardMoveCmd( playerState_t *ps ) {
	qboolean	blockBtn = ( pm->cmd.buttons & BUTTON_RS_BLOCK ) ? qtrue : qfalse;
	qboolean	onGround = ( ps->groundEntityNum != ENTITYNUM_NONE ) ? qtrue : qfalse;

	if ( rsParams.rs_swingBlock && blockBtn && onGround && ps->weapon == WP_SABER && ps->stats[STAT_RS_SWING] > 0 )
		pm->cmd.buttons &= ~BUTTON_ATTACK;

	if ( rsParams.rs_guardWalk && blockBtn && ps->stats[STAT_RS_GUARD] > 0 )
		RS_WalkCmd( ps );
}


/*
Guardar o sabre de verdade (rs_fists, 1.1.0): o cliente pede "mãos vazias"
(WP_MELEE) na escolha de arma, e a troca é a mesma de qualquer outra arma.
Quem tem sabre não carrega "mãos vazias" no JKA; elas só entram na lista
enquanto o sabre está guardado, para não aparecerem na roda do mouse.
*/
static void RS_FistsCmd( playerState_t *ps ) {
	const int fists = 1 << WP_MELEE;

	if ( ps->clientNum >= MAX_CLIENTS || !( ps->stats[STAT_WEAPONS] & ( 1 << WP_SABER ) ) )
		return;
	if ( pm->gametype == GT_SIEGE || pm->gametype == GT_JEDIMASTER )
		return;	// nestes modos a lista de armas é da classe ou do papel

	if ( pm->cmd.weapon == WP_MELEE && ps->weapon == WP_SABER ) {
		if ( rsParams.rs_enable && rsParams.rs_fists && ps->stats[STAT_HEALTH] > 0
			&& !ps->saberInFlight && ps->saberEntityNum && !ps->duelInProgress && !ps->m_iVehicleNum
			&& ps->saberLockTime <= pm->cmd.serverTime && !RS_PostureBroken( ps ) )
			ps->stats[STAT_WEAPONS] |= fists;
		else if ( ps->weaponstate != WEAPON_DROPPING )
			ps->stats[STAT_WEAPONS] &= ~fists;
	}
	else if ( pm->cmd.weapon != WP_MELEE && ps->weapon != WP_MELEE )
		ps->stats[STAT_WEAPONS] &= ~fists;
}

/*
Chute com as mãos livres (rs_fistsKick, 1.1.1). O chute é o do bastão do JKA
(mesmas animações, dano e empurrão, G_KickSomeMofos); só jogadores, e não no
Siege, onde o soco é da classe.
*/
qboolean RS_FistsKick( void ) {
	return ( rsParams.rs_enable && rsParams.rs_fistsKick && pm->ps->weapon == WP_MELEE
		&& pm->ps->clientNum < MAX_CLIENTS && pm->gametype != GT_SIEGE ) ? qtrue : qfalse;
}

int RS_GunTorsoAnim( const playerState_t *ps ) {
	if ( !RS_GunRule( ps ) || RS_GunAiming( ps ) )
		return WeaponReadyAnim[ps->weapon];
	return ( ps->weapon == WP_BRYAR_PISTOL || ps->weapon == WP_BRYAR_OLD ) ? TORSO_WEAPONIDLE2 : TORSO_WEAPONIDLE3;
}

/*
Chute na tecla própria (rs_kick, 1.3.2). Vale com o sabre em qualquer estilo
(PM_RsSaberKick, bg_saber.c), com as mãos livres e com a arma de fogo na mão. A
espera (rs_kickWait) é uma só para todos, e o chute que erra também a gasta.
*/
qboolean RS_KickWanted( void ) {
	const playerState_t *ps = pm->ps;

	return ( ( pm->cmd.buttons & BUTTON_RS_KICK ) && RS_KickRule( ps ) && !RS_KickWaitMs( ps, pm->cmd.serverTime )
		&& ps->stats[STAT_HEALTH] > 0 && ps->stats[STAT_RS_BREAK] <= 0 && !ps->m_iVehicleNum && !ps->emplacedIndex
		&& ps->forceHandExtend == HANDEXTEND_NONE && ps->saberLockTime <= pm->cmd.serverTime ) ? qtrue : qfalse;
}

/*
O pé do chute do JKA alcança uns 50 entre os dois; o sabre, 60 a 75. Sem este
passo, o chute depois de um perfeito passaria no vazio. Só enquanto a perna sobe.
*/
#define RS_KICK_STEP_MS		300

void RS_KickStepCmd( void ) {
	const playerState_t	*ps = pm->ps;
	const int			step = RS_Clamp( rsParams.rs_kickStep, 0, 127 );
	int					forward = 0, right = 0;

	if ( !step || !RS_KickRule( ps ) || !RS_MemoGet( ps, RS_MEMO_KICKON ) || ps->groundEntityNum == ENTITYNUM_NONE )
		return;
	switch ( ps->legsAnim ) {
	case BOTH_A7_KICK_F:	forward = step; break;
	case BOTH_A7_KICK_B:	forward = -step; break;
	case BOTH_A7_KICK_R:	right = step; break;
	case BOTH_A7_KICK_L:	right = -step; break;
	default:				return;
	}
	if ( PM_AnimLength( 0, (animNumber_t)ps->legsAnim ) - ps->legsTimer >= RS_KICK_STEP_MS )
		return;
	pm->cmd.forwardmove = (signed char)forward;
	pm->cmd.rightmove = (signed char)right;
}

// com a tecla própria, o ataque alternativo do bastão arremessa, como nos outros estilos
qboolean RS_StaffThrows( const playerState_t *ps ) {
	return RS_KickRule( ps );
}

/*
Armas de fogo (1.2.0): decide, antes do tiro, se o quadro é de mira. Mirando,
os botões seguem para o jogo. Sem mirar, saem do comando e viram soco ou chute
(feitos no PM_Weapon, que tem os tempos da arma).
*/
static void RS_GunCmd( playerState_t *ps ) {
	int				*flags2 = &ps->stats[STAT_RS_FLAGS2];
	const int		fire = pm->cmd.buttons & ( BUTTON_ATTACK | BUTTON_ALT_ATTACK );
	const qboolean	charging = ( ps->weaponstate == WEAPON_CHARGING || ps->weaponstate == WEAPON_CHARGING_ALT ) ? qtrue : qfalse;

	*flags2 &= ~( RS_FLAG2_GUNPUNCH | RS_FLAG2_GUNKICK );
	if ( !RS_GunRule( ps ) ) {
		*flags2 &= ~( RS_FLAG2_GUNAIM | RS_FLAG2_GUNHELD );
		return;
	}

	if ( !charging && RS_KickWanted() ) {	// 1.3.2: a tecla de chute vale mesmo na mira
		*flags2 = ( *flags2 & ~RS_FLAG2_GUNAIM ) | RS_FLAG2_GUNKICK;
		pm->cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ALT_ATTACK );
		return;
	}

	// soltar a mira no meio de um tiro carregado não o desperdiça: vale até o tiro sair
	if ( ( pm->cmd.buttons & BUTTON_RS_BLOCK ) || ( charging && ( *flags2 & RS_FLAG2_GUNAIM ) ) ) {
		*flags2 |= RS_FLAG2_GUNAIM;
		*flags2 = fire ? ( *flags2 | RS_FLAG2_GUNHELD ) : ( *flags2 & ~RS_FLAG2_GUNHELD );
		if ( rsParams.rs_gunWalk )	// mirar freia como a guarda do sabre
			RS_WalkCmd( ps );
		return;
	}
	*flags2 &= ~RS_FLAG2_GUNAIM;

	if ( ps->weapon == WP_DISRUPTOR && ps->zoomMode == 1 ) {	// a luneta sai junto com a mira
		ps->zoomMode = 0;
		ps->zoomTime = ps->commandTime;
		ps->zoomLocked = qfalse;
		ps->zoomLockTime = 0;
		PM_AddEvent( EV_DISRUPTOR_ZOOMSOUND );
	}
	if ( !fire )
		*flags2 &= ~RS_FLAG2_GUNHELD;
	else if ( !( *flags2 & RS_FLAG2_GUNHELD ) )
		*flags2 |= ( fire & BUTTON_ALT_ATTACK ) ? RS_FLAG2_GUNKICK : RS_FLAG2_GUNPUNCH;
	pm->cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ALT_ATTACK );
}

/*
Sabre e pistola (1.2.2): o ataque alternativo seguro puxa a pistola e mira. O
bloqueio tem prioridade: apertado na mira, a pistola sai e a guarda sobe no
mesmo quadro. A mira espera o golpe acabar, e soltar a mira com o ataque
apertado não vira golpe. Neste estilo o alternativo é só a mira: não sai o
especial de Tavion ou Desann, nem junto do ataque primário (1.3.1). Em duelo
privado a pistola fica guardada e o especial vale (decisão do Bruno).
*/
#define RS_PISTOL_DRAW		150		// ms da mão no coldre até poder atirar

static qboolean RS_PistolCanAim( playerState_t *ps ) {
	if ( ps->saberInFlight || !ps->saberEntityNum || ps->saberLockTime > pm->cmd.serverTime )
		return qfalse;
	if ( ps->stats[STAT_RS_BREAK] > 0 || ps->stats[STAT_RS_SWING] > 0 || RS_InSwingMove( ps->saberMove ) || ps->saberBlocked )
		return qfalse;
	if ( ps->forceHandExtend != HANDEXTEND_NONE || ps->fd.forceGripCripple || PM_InKnockDown( ps ) || BG_InRoll( ps, ps->legsAnim ) )
		return qfalse;
	if ( BG_InSpecialJump( ps->legsAnim ) || BG_FlippingAnim( ps->legsAnim ) || BG_KickingAnim( ps->legsAnim ) )
		return qfalse;	// mortal, corrida na parede: as mãos estão ocupadas
	return ( ps->brokenLimbs & ( 1 << BROKENLIMB_LARM ) ) ? qfalse : qtrue;
}

static void RS_PistolStop( playerState_t *ps ) {
	if ( !( ps->stats[STAT_RS_FLAGS2] & RS_FLAG2_PISTOLAIM ) )
		return;
	ps->stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_PISTOLAIM;
	if ( ps->weapon == WP_SABER && ( ps->torsoAnim == RS_PISTOL_ANIM1 || ps->torsoAnim == RS_PISTOL_ANIM2 ) )
		ps->torsoTimer = 0;	// o tronco volta ao sabre já neste quadro
	if ( ps->weapon == WP_SABER )
		ps->weaponTime = 0;	// o ritmo da pistola não segura a guarda nem o golpe
}

static void RS_PistolCmd( playerState_t *ps ) {
	int				*flags2 = &ps->stats[STAT_RS_FLAGS2];
	const qboolean	attack = ( pm->cmd.buttons & BUTTON_ATTACK ) ? qtrue : qfalse;
	const qboolean	alt = ( pm->cmd.buttons & BUTTON_ALT_ATTACK ) ? qtrue : qfalse;
	const qboolean	block = ( ( pm->cmd.buttons & BUTTON_RS_BLOCK ) || RS_KickWanted() ) ? qtrue : qfalse;	// 1.3.2: o chute também tira a mira

	if ( !RS_PistolForm( ps ) || ps->weapon != WP_SABER ) {
		RS_PistolStop( ps );
		*flags2 &= ~RS_FLAG2_PISTOLHELD;
		return;	// em duelo privado a pistola fica guardada: o alternativo e o especial são os do sabre
	}

	if ( *flags2 & RS_FLAG2_PISTOLAIM ) {
		if ( !alt || block || !RS_PistolCanAim( ps ) ) {
			RS_PistolStop( ps );
			if ( attack )
				*flags2 |= RS_FLAG2_PISTOLHELD;
		}
	}
	else if ( alt && !block && ps->stats[STAT_RS_GUARD] <= 0 && ps->weaponTime <= 0 && RS_PistolCanAim( ps ) ) {
		*flags2 |= RS_FLAG2_PISTOLAIM;
		*flags2 &= ~RS_FLAG2_PISTOLHELD;
		ps->weaponTime = RS_PISTOL_DRAW;
	}

	if ( *flags2 & RS_FLAG2_PISTOLAIM ) {
		if ( rsParams.rs_gunWalk )	// mirar freia como na 1.2.0
			RS_WalkCmd( ps );
		pm->cmd.buttons &= ~BUTTON_ALT_ATTACK;
		return;
	}
	if ( !attack )
		*flags2 &= ~RS_FLAG2_PISTOLHELD;
	else if ( *flags2 & RS_FLAG2_PISTOLHELD )
		pm->cmd.buttons &= ~BUTTON_ATTACK;
	// o alternativo é só a mira: nem arremesso, nem especial. Seguro com o ataque, não
	// deixa começar outro golpe: o atual termina e a pistola sobe
	if ( alt )
		pm->cmd.buttons &= ~( ( block || ( ps->brokenLimbs & ( 1 << BROKENLIMB_LARM ) ) ) ? BUTTON_ALT_ATTACK : ( BUTTON_ALT_ATTACK | BUTTON_ATTACK ) );
}

/*
Chamado no lugar do código do sabre (PM_WeaponLightsaber) enquanto a pistola
está na mão: pose, ritmo e tiro. O tiro sai no servidor pelo evento EV_RS_PISTOL.
*/
qboolean RS_PistolWeapon( void ) {
	playerState_t	*ps = pm->ps;
	const int		anim = ( ps->stats[STAT_RS_FLAGS2] & RS_FLAG2_PISTOLPOSE2 ) ? RS_PISTOL_ANIM2 : RS_PISTOL_ANIM1;

	if ( !RS_PistolAiming( ps ) )
		return qfalse;

	if ( ps->weaponTime > 0 ) {
		ps->weaponTime -= pml.msec;
		if ( ps->weaponTime < 0 )
			ps->weaponTime = 0;
	}
	if ( ps->saberMove != LS_READY )
		PM_SetSaberMove( LS_READY );
	ps->weaponstate = WEAPON_READY;
	if ( ps->torsoAnim != anim )
		PM_SetAnim( SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD );
	if ( ps->torsoAnim == anim )
		ps->torsoTimer = 200;	// segura a pose; o cgame a congela no quadro certo

	if ( ( pm->cmd.buttons & BUTTON_ATTACK ) && ps->weaponTime <= 0 ) {
		PM_AddEvent( EV_RS_PISTOL );
		ps->weaponTime = weaponData[WP_BRYAR_PISTOL].fireTime * 100 / RS_Clamp( rsParams.rs_pistolRate, 50, 400 );	// 1.3.0
	}
	return qtrue;
}

void RS_FilterCmd( void ) {
	playerState_t *ps = pm->ps;

	rsForcedWalk = qfalse;
	ps->stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_GUARDWALK;
	RS_FistsCmd( ps );
	if ( RS_FistsKick() && RS_KickWanted() )	// 1.3.2: mãos livres: a tecla de chute é o alternativo
		pm->cmd.buttons = ( pm->cmd.buttons & ~BUTTON_ATTACK ) | BUTTON_ALT_ATTACK;
	RS_GunCmd( ps );
	RS_PistolCmd( ps );
	if ( !rsParams.rs_enable )
		return;

	// 1.3.0: preparação do duelo: nada de atacar, bloquear ou usar a Força até começar
	if ( RS_DuelPreparing( ps, pm->cmd.serverTime ) )
		pm->cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCEPOWER | BUTTON_FORCEGRIP
			| BUTTON_FORCE_LIGHTNING | BUTTON_FORCE_DRAIN | BUTTON_USE | BUTTON_RS_BLOCK | BUTTON_RS_FEINT | BUTTON_RS_GRAPPLE | BUTTON_RS_KICK );

	if ( !RS_PostureBroken( ps ) || rsParams.rs_breakMode == RS_BREAK_KNOCKDOWN ) {
		if ( !RS_PostureBroken( ps ) ) {
			RS_GuardMoveCmd( ps );
			RS_QuickAttackCmd( ps );
		}
		else
			ps->stats[STAT_RS_FLAGS] &= ~( RS_FLAG_QUICKARMED | RS_FLAG_QUICKGO );
		return;
	}

	ps->stats[STAT_RS_FLAGS] &= ~( RS_FLAG_QUICKARMED | RS_FLAG_QUICKGO );
	if ( RS_BreakCanMove( ps ) ) {
		const int pct = RS_Clamp( rsParams.rs_breakMoveSpeed, 10, 100 );

		pm->cmd.forwardmove = (signed char)( pm->cmd.forwardmove * pct / 100 );
		pm->cmd.rightmove = (signed char)( pm->cmd.rightmove * pct / 100 );
		pm->cmd.upmove = 0;		// nem pular nem rolar
	}
	else {
		pm->cmd.forwardmove = 0;
		pm->cmd.rightmove = 0;
		if ( pm->cmd.upmove > 0 )
			pm->cmd.upmove = 0;
	}
	pm->cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCEPOWER | BUTTON_FORCEGRIP
		| BUTTON_FORCE_LIGHTNING | BUTTON_FORCE_DRAIN | BUTTON_USE | BUTTON_RS_KICK );
}

static void RS_ReleaseGuard( playerState_t *ps ) {
	if ( ps->stats[STAT_RS_GUARD] > 0 )
		ps->stats[STAT_RS_GUARD] = -1;
	RS_SetHeld( ps, 0 );	// 1.3.2: quem golpeou, chutou ou perdeu a guarda não tem tempo a continuar
}

/*
Finta: troca o golpe pela pose de prontidão. O que o golpe já tiver
custado de Postura (só os especiais custam) não volta. 1.3.2: a finta também
custa (4, 8, 12, 16...), e pode quebrar a Postura de quem abusa dela.
*/
static void RS_DoFeint( playerState_t *ps ) {
	int cost;

	ps->saberBlocked = BLOCKED_NONE;
	ps->torsoTimer = 0;
	if ( PM_InSaberAnim( ps->legsAnim ) )
		ps->legsTimer = 0;	// pernas paradas no golpe voltam a andar/ficar em pé

	PM_SetSaberMove( LS_READY );

	ps->weaponTime = RS_Clamp( rsParams.rs_feintRecover, 0, RS_STAT_MAXVALUE );
	ps->weaponstate = WEAPON_READY;
	ps->stats[STAT_RS_SWING] = rsParams.rs_readyHold > 0 ? -RS_Clamp( rsParams.rs_readyHold, 0, RS_STAT_MAXVALUE ) : 0;
	ps->stats[STAT_RS_FLAGS] |= RS_FLAG_FEINTED;
	cost = RS_FeintCost( ps );
	RS_FeintNote( ps, pm->cmd.serverTime );
	RS_AddPosture( ps, cost );
}

/*
RS_PmoveFrame

Chamado uma vez por comando do jogador, antes do código de armas.
Atualiza o tempo de guarda, o anti-spam, a guarda quebrada, o relógio do
golpe, a finta e o atraso pendente do bloqueio perfeito.
*/
void RS_PmoveFrame( void ) {
	playerState_t	*ps = pm->ps;
	int				msec = pml.msec;
	int				*flags = &ps->stats[STAT_RS_FLAGS];
	int				*flags2 = &ps->stats[STAT_RS_FLAGS2];
	qboolean		blockBtn, feintBtn, blockPressed, feintPressed, canGuard, onGround, autoGuard, offBalance, moving;

	if ( !rsParams.rs_enable ) {
		ps->stats[STAT_RS_GUARD] = 0;
		ps->stats[STAT_RS_BREAK] = 0;
		ps->stats[STAT_RS_SWING] = 0;
		*flags = 0;
		*flags2 = 0;
		RS_MemoClear( ps );
		return;
	}

	if ( msec < 0 )
		msec = 0;
	RS_MemoExpire( ps, pm->cmd.serverTime );

	// --- postura quebrada (ou abertura de especial): conta para baixo
	if ( ps->stats[STAT_RS_BREAK] > 0 ) {
		ps->stats[STAT_RS_BREAK] = RS_Clamp( ps->stats[STAT_RS_BREAK] - msec, 0, RS_STAT_MAXVALUE );
		if ( ps->stats[STAT_RS_BREAK] == 0 ) {
			if ( *flags & RS_FLAG_BROKEN )
				ps->stats[STAT_RS_POSTURE] = RS_PostureMax() * RS_Clamp( rsParams.rs_breakPosture, 0, 100 ) / 100;	// 1.3.2: não zera mais (a queda: RS_ClientThink)
			*flags &= ~( RS_FLAG_EXPOSED | RS_FLAG_BROKEN | RS_FLAG_DECISIVE | RS_FLAG_BREAKPOSE );
		}
	}

	// --- ataque rápido com rs_quickAttackCut > 0: corta a preparação do golpe que acabou de começar
	if ( *flags & RS_FLAG_QUICKCUT ) {
		*flags &= ~RS_FLAG_QUICKCUT;
		if ( PM_SaberInStart( ps->saberMove ) && rsParams.rs_quickAttackCut > 0 ) {
			int cut = RS_Clamp( rsParams.rs_quickAttackCut, 0, 100 );
			ps->weaponTime = ( ps->weaponTime * cut ) / 100;
			ps->torsoTimer = ( ps->torsoTimer * cut ) / 100;
		}
	}

	// --- postura quebrada: pose aberta (sabre jogado para cima), parado até acabar
	if ( RS_PostureBroken( ps ) && rsParams.rs_breakMode != RS_BREAK_KNOCKDOWN )
		RS_HoldBreakPose( ps );

	// --- abertura depois de um golpe especial: sem guarda e sem atacar
	if ( *flags & RS_FLAG_OPENING ) {
		int opening = RS_Clamp( rsParams.rs_specialOpening, 0, RS_STAT_MAXVALUE );

		*flags &= ~RS_FLAG_OPENING;
		if ( opening > 0 && !( *flags & RS_FLAG_BROKEN ) ) {
			if ( ps->stats[STAT_RS_BREAK] < opening ) {
				ps->stats[STAT_RS_BREAK] = opening;
				*flags |= RS_FLAG_EXPOSED;
			}
			if ( ps->weaponTime < opening )
				ps->weaponTime = opening;
			RS_ReleaseGuard( ps );
		}
	}

	// --- relógio do golpe
	if ( ps->stats[STAT_RS_SWING] > 0 ) {
		if ( RS_InSwingMove( ps->saberMove ) )
			ps->stats[STAT_RS_SWING] = RS_Clamp( ps->stats[STAT_RS_SWING] + msec, 1, RS_STAT_MAXVALUE );
		else	// golpe acabou: segura a postura pronta mais um pouco
			ps->stats[STAT_RS_SWING] = rsParams.rs_readyHold > 0 ? -RS_Clamp( rsParams.rs_readyHold, 1, RS_STAT_MAXVALUE ) : 0;
	}
	else if ( ps->stats[STAT_RS_SWING] < 0 ) {
		ps->stats[STAT_RS_SWING] = RS_Clamp( ps->stats[STAT_RS_SWING] + msec, -RS_STAT_MAXVALUE, 0 );
	}

	// --- botões (com memória do quadro anterior para achar o momento do aperto)
	blockBtn = ( pm->cmd.buttons & BUTTON_RS_BLOCK ) ? qtrue : qfalse;
	feintBtn = ( pm->cmd.buttons & BUTTON_RS_FEINT ) ? qtrue : qfalse;
	blockPressed = ( blockBtn && !( *flags & RS_FLAG_BTN_BLOCK ) ) ? qtrue : qfalse;
	feintPressed = ( feintBtn && !( *flags & RS_FLAG_BTN_FEINT ) ) ? qtrue : qfalse;
	*flags = blockBtn ? ( *flags | RS_FLAG_BTN_BLOCK ) : ( *flags & ~RS_FLAG_BTN_BLOCK );
	*flags = feintBtn ? ( *flags | RS_FLAG_BTN_FEINT ) : ( *flags & ~RS_FLAG_BTN_FEINT );

	canGuard = RS_CanUseGuard( ps );
	onGround = ( ps->groundEntityNum != ENTITYNUM_NONE ) ? qtrue : qfalse;

	// --- guarda pesada: andando com a tecla de andar, no chão. A corrida reduzida a andar
	// pela guarda (rs_guardWalk) não conta. 1.3.2: parado também não (rs_heavyStill 1 = conta).
	moving = ( pm->cmd.forwardmove || pm->cmd.rightmove ) ? qtrue : qfalse;
	if ( onGround && ( moving ? ( ( pm->cmd.buttons & BUTTON_WALKING ) && !rsForcedWalk ) : rsParams.rs_heavyStill ) )
		*flags |= RS_FLAG_HEAVY;
	else
		*flags &= ~RS_FLAG_HEAVY;

	// --- swingblock (rs_swingBlock): bloqueio seguro durante o próprio golpe,
	// no chão. Fica marcado até a guarda subir; soltar a tecla, sair do chão,
	// quebrar a postura ou perder o sabre desfaz.
	if ( !rsParams.rs_swingBlock || !blockBtn || !onGround || !canGuard || ps->stats[STAT_RS_BREAK] > 0 )
		*flags2 &= ~RS_FLAG2_SWINGBLOCK;
	else if ( ps->stats[STAT_RS_SWING] > 0 )
		*flags2 |= RS_FLAG2_SWINGBLOCK;

	// a guarda sobe sozinha no fim do golpe, mas não no desequilíbrio de quem levou um perfeito
	autoGuard = ( ( *flags2 & RS_FLAG2_SWINGBLOCK ) && !( *flags & RS_FLAG_STAGGER )
		&& !PM_SaberInBrokenParry( ps->saberMove ) ) ? qtrue : qfalse;

	// 1.3.0: braço jogado para trás por um perfeito: sem guarda. Quem aperta o bloqueio
	// aqui e continua segurando ergue a guarda quando o braço volta, sem direito a perfeito.
	offBalance = RS_OffBalance( ps );
	if ( !blockBtn || !canGuard || ps->stats[STAT_RS_BREAK] > 0 )
		*flags2 &= ~RS_FLAG2_GUARDWAIT;
	else if ( offBalance && blockPressed )
		*flags2 |= RS_FLAG2_GUARDWAIT;
	// --- guarda
	if ( ps->stats[STAT_RS_GUARD] > 0 ) {
		// soltou, perdeu o sabre, quebrou a guarda ou começou a atacar: a guarda cai
		if ( !blockBtn || !canGuard || offBalance || ps->stats[STAT_RS_BREAK] > 0 || ps->stats[STAT_RS_SWING] > 0 ) {
			const int held = ( !blockBtn && canGuard && !offBalance && ps->stats[STAT_RS_BREAK] <= 0 && ps->stats[STAT_RS_SWING] <= 0 ) ? RS_GuardMs( ps ) : 0;

			RS_ReleaseGuard( ps );
			// 1.3.2: soltou uma guarda que não defendeu nada: reapertar logo continua daqui
			if ( rsParams.rs_guardResume && !RS_MemoGet( ps, RS_MEMO_DEFENDED ) )
				RS_SetHeld( ps, held );
			// soltou o bloqueio no meio de uma aparada: pode atacar na hora (contra-ataque)
			if ( !blockBtn && ps->stats[STAT_RS_BREAK] <= 0 && PM_SaberInParry( ps->saberMove )
				&& !( *flags & RS_FLAG_STAGGER ) && ps->weaponTime > 0 )
				ps->weaponTime = 0;
		}
		else
			ps->stats[STAT_RS_GUARD] = RS_Clamp( ps->stats[STAT_RS_GUARD] + msec, 1, RS_STAT_MAXVALUE );
	}
	else {
		// tempo desde que soltou (para o anti-spam)
		if ( ps->stats[STAT_RS_GUARD] < 0 )
			ps->stats[STAT_RS_GUARD] = RS_Clamp( ps->stats[STAT_RS_GUARD] - msec, -RS_STAT_MAXVALUE, -1 );

		// a guarda só começa num aperto novo: segurar a tecla durante a
		// guarda quebrada não conta. Durante o golpe conta (swingblock):
		// a guarda sobe assim que o golpe acaba.
		if ( ( blockPressed || autoGuard || ( *flags2 & RS_FLAG2_GUARDWAIT ) ) && canGuard && !offBalance
			&& ps->stats[STAT_RS_BREAK] <= 0
			&& ps->stats[STAT_RS_SWING] <= 0
			&& !BG_SaberInAttack( ps->saberMove ) )
		{
			int resume = 0;

			// anti-spam. 1.3.2: pune só a guarda vazia; quem defendeu um golpe reaperta livre
			if ( *flags2 & RS_FLAG2_GUARDWAIT )
				*flags |= RS_FLAG_MASHLOCK;
			else if ( RS_MsSinceRelease( ps ) < rsParams.rs_pbMashLock && !( rsParams.rs_guardFree && RS_MemoGet( ps, RS_MEMO_DEFENDED ) ) ) {
				*flags |= RS_FLAG_MASHLOCK;
				resume = rsParams.rs_guardResume ? RS_HeldMs( ps ) : 0;
			}
			else
				*flags &= ~RS_FLAG_MASHLOCK;

			ps->stats[STAT_RS_GUARD] = 1 + resume;
			RS_SetHeld( ps, 0 );
			RS_MemoSet( ps, RS_MEMO_DEFENDED, 0 );
			*flags2 &= ~( RS_FLAG2_SWINGBLOCK | RS_FLAG2_GUARDWAIT );
			if ( RS_AddPosture( ps, RS_ScaleCost( rsParams.rs_guardEnterPosture, ( *flags & RS_FLAG_HEAVY ) ? qtrue : qfalse ) ) )
				RS_ReleaseGuard( ps );	// entrar na guarda encheu a postura e ela quebrou
		}
	}

	// --- finta
	if ( feintPressed && RS_CanFeint( ps ) )
		RS_DoFeint( ps );

	// --- atraso do bloqueio perfeito: aplica depois que o rebote já começou
	if ( ( *flags & RS_FLAG_STAGGER ) && ps->saberBlocked == BLOCKED_NONE ) {
		// 1.3.0: a animação do braço para trás dura de 0,2 a 1,1 s conforme o estilo e a direção
		// do golpe (dois sabres: sempre 0,45 s). Com rs_pbOpenTime, o tempo é o mesmo para todos.
		if ( rsParams.rs_pbOpenTime > 0 && PM_SaberInBrokenParry( ps->saberMove ) ) {
			ps->weaponTime = RS_Clamp( rsParams.rs_pbOpenTime, 1, RS_STAT_MAXVALUE );
			ps->torsoTimer = ps->weaponTime;	// a pose dura o mesmo tempo (o cgame estica a animação)
		}
		else
			ps->weaponTime = RS_Clamp( ps->weaponTime + rsParams.rs_pbStagger, 0, RS_STAT_MAXVALUE );
		*flags &= ~RS_FLAG_STAGGER;
	}
}

/*
RS_OnSaberMove

Chamado por PM_SetSaberMove quando o movimento do sabre muda de verdade.
Um golpe novo zera o relógio do golpe. Golpes comuns não enchem a postura
(rs_attackPosture 0); especiais enchem rs_specialPosture.
*/
void RS_OnSaberMove( int oldMove, int newMove ) {
	playerState_t	*ps = pm->ps;
	qboolean		newSwing = qfalse;

	if ( !rsParams.rs_enable || oldMove == newMove )
		return;

	if ( PM_SaberInStart( newMove ) )
		newSwing = qtrue;					// saindo da prontidão para um golpe
	else if ( BG_SaberInAttack( newMove ) || BG_SaberInSpecial( newMove ) )
		newSwing = PM_SaberInStart( oldMove ) ? qfalse : qtrue;	// o início já pagou

	// um especial que termina deixa uma abertura (aplicada no próximo quadro,
	// depois que o código do sabre terminar de ajustar o weaponTime)
	if ( RS_IsSpecialMove( oldMove ) && !RS_IsSpecialMove( newMove ) && rsParams.rs_specialOpening > 0 && !RS_FreeSpecial( oldMove ) )
		ps->stats[STAT_RS_FLAGS] |= RS_FLAG_OPENING;

	if ( !newSwing )
		return;

	ps->stats[STAT_RS_SWING] = 1;
	RS_MemoSet( ps, RS_MEMO_CHAINED, PM_SaberInStart( newMove ) ? 0 : 1 );	// 1.3.2
	RS_ReleaseGuard( ps );
	if ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_QUICKGO ) {	// é o ataque rápido: o próximo quadro corta a preparação
		ps->stats[STAT_RS_FLAGS] &= ~RS_FLAG_QUICKGO;
		ps->stats[STAT_RS_FLAGS] |= RS_FLAG_QUICKCUT;
	}
	RS_AddPosture( ps, !RS_IsSpecialMove( newMove ) ? rsParams.rs_attackPosture : RS_FreeSpecial( newMove ) ? 0 : rsParams.rs_specialPosture );
}

/*
RS_RemapSaberMove

Chamado no começo de PM_SetSaberMove. No ataque rápido com
rs_quickAttackCut 0, a preparação do golpe (LS_S_*) é trocada pelo
próprio golpe (o chain_attack dela): o sabre sai da guarda direto no
swing, na mesma direção, sem o "pulo" de uma preparação cortada.
*/
short RS_RemapSaberMove( short newMove ) {
	int next;

	if ( !rsParams.rs_enable || rsParams.rs_quickAttackCut > 0 )
		return newMove;
	if ( !( pm->ps->stats[STAT_RS_FLAGS] & RS_FLAG_QUICKGO ) || !PM_SaberInStart( newMove ) )
		return newMove;

	next = saberMoveData[newMove].chain_attack;
	if ( next <= LS_NONE || next >= LS_MOVE_MAX || !BG_SaberInAttack( next ) )
		return newMove;
	return (short)next;
}

/*
RS_RelaxedLocomotion

Fora da guarda e do golpe, troca as animações de andar e correr com
sabre pelas de desarmado (rs_idleMove).
*/
int RS_RelaxedLocomotion( int anim ) {
	if ( !rsParams.rs_idleMove || !RS_SaberRelaxed( pm->ps ) )
		return anim;

	switch ( anim ) {
	case BOTH_RUN2:
	case BOTH_RUN_STAFF:
	case BOTH_RUN_DUAL:
		return BOTH_RUN1;
	case BOTH_RUNBACK2:
	case BOTH_RUNBACK_STAFF:
	case BOTH_RUNBACK_DUAL:
		return BOTH_RUNBACK1;
	case BOTH_WALK2:
	case BOTH_WALK_STAFF:
	case BOTH_WALK_DUAL:
		return BOTH_WALK1;
	case BOTH_WALKBACK2:
	case BOTH_WALKBACK_STAFF:
	case BOTH_WALKBACK_DUAL:
		return BOTH_WALKBACK1;
	default:
		return anim;
	}
}

// Pose parada: BOTH_STAND1 (desarmado) quando o sabre está relaxado.
qboolean RS_UseRelaxedStance( void ) {
	return ( rsParams.rs_idleStance && RS_SaberRelaxed( pm->ps ) ) ? qtrue : qfalse;
}

/*
RS_ComboDone

1.1.0: o combo acabou? No JKA, Desann, Tavion, dois sabres e bastão encadeiam golpes sem fim, e
o Rápido quase. Aqui cada um tem um limite; passou dele, o sabre volta à prontidão antes de poder
golpear de novo, como já acontece no Médio e no Forte.
*/
int RS_ComboMax( int style ) {
	if ( !rsParams.rs_enable )
		return 0;
	switch ( style ) {
	case SS_FAST:	return rsParams.rs_comboFast;
	case SS_TAVION:	return rsParams.rs_comboTavion;
	case SS_DESANN:	return rsParams.rs_comboDesann;
	case SS_DUAL:	return rsParams.rs_comboDual;
	case SS_STAFF:	return rsParams.rs_comboStaff;
	default:		return 0;	// Médio e Forte já têm limite no JKA
	}
}

qboolean RS_ComboDone( const playerState_t *ps ) {
	int max = RS_ComboMax( ps->fd.saberAnimLevel );

	return ( max > 0 && ps->saberAttackChainCount >= max ) ? qtrue : qfalse;
}
