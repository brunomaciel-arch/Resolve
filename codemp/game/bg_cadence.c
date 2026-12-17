/*
===========================================================================
CADENCE — parte do mod que roda dentro do movimento do jogador (pmove).

Este código roda no servidor e, igualzinho, na previsão do cliente. Por
isso só mexe em ps.stats[] e em campos que já viajam pela rede, e só lê
os parâmetros de cadParams (que os dois lados conhecem).

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// CADENCE: arquivo novo do mod

#include "qcommon/q_shared.h"
#include "bg_public.h"
#include "bg_local.h"
#include "bg_cadence.h"

void PM_SetSaberMove( short newMove );
qboolean BG_SabersOff( playerState_t *ps );

static int CAD_Clamp( int v, int lo, int hi ) {
	if ( v < lo )
		return lo;
	if ( v > hi )
		return hi;
	return v;
}

// O jogador tem um sabre ligado na mão e pode usar a guarda?
static qboolean CAD_CanUseGuard( playerState_t *ps ) {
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

static void CAD_ReleaseGuard( playerState_t *ps ) {
	if ( ps->stats[STAT_CAD_GUARD] > 0 )
		ps->stats[STAT_CAD_GUARD] = -1;
}

/*
Finta: troca o golpe pela pose de prontidão. Os pontos de stamina do
golpe já foram gastos e não voltam.
*/
static void CAD_DoFeint( playerState_t *ps ) {
	ps->saberBlocked = BLOCKED_NONE;
	ps->torsoTimer = 0;
	if ( PM_InSaberAnim( ps->legsAnim ) )
		ps->legsTimer = 0;	// pernas paradas no golpe voltam a andar/ficar em pé

	PM_SetSaberMove( LS_READY );

	ps->weaponTime = CAD_Clamp( cadParams.cad_feintRecover, 0, CAD_STAT_MAXVALUE );
	ps->weaponstate = WEAPON_READY;
	ps->stats[STAT_CAD_SWING] = cadParams.cad_readyHold > 0 ? -CAD_Clamp( cadParams.cad_readyHold, 0, CAD_STAT_MAXVALUE ) : 0;
	ps->stats[STAT_CAD_FLAGS] |= CAD_FLAG_FEINTED;
}

/*
CAD_PmoveFrame

Chamado uma vez por comando do jogador, antes do código de armas.
Atualiza o tempo de guarda, o anti-spam, a guarda quebrada, o relógio do
golpe, a finta e o atraso pendente do bloqueio perfeito.
*/
void CAD_PmoveFrame( void ) {
	playerState_t	*ps = pm->ps;
	int				msec = pml.msec;
	int				*flags = &ps->stats[STAT_CAD_FLAGS];
	qboolean		blockBtn, feintBtn, blockPressed, feintPressed, canGuard;

	if ( !cadParams.cad_enable ) {
		ps->stats[STAT_CAD_GUARD] = 0;
		ps->stats[STAT_CAD_BREAK] = 0;
		ps->stats[STAT_CAD_SWING] = 0;
		*flags = 0;
		return;
	}

	if ( msec < 0 )
		msec = 0;

	// --- guarda quebrada (ou abertura de especial): conta para baixo
	if ( ps->stats[STAT_CAD_BREAK] > 0 ) {
		ps->stats[STAT_CAD_BREAK] = CAD_Clamp( ps->stats[STAT_CAD_BREAK] - msec, 0, CAD_STAT_MAXVALUE );
		if ( ps->stats[STAT_CAD_BREAK] == 0 )
			*flags &= ~CAD_FLAG_EXPOSED;
	}

	// --- abertura depois de um golpe especial: sem guarda e sem atacar
	if ( *flags & CAD_FLAG_OPENING ) {
		int opening = CAD_Clamp( cadParams.cad_specialOpening, 0, CAD_STAT_MAXVALUE );

		*flags &= ~CAD_FLAG_OPENING;
		if ( opening > 0 ) {
			if ( ps->stats[STAT_CAD_BREAK] < opening ) {
				ps->stats[STAT_CAD_BREAK] = opening;
				*flags |= CAD_FLAG_EXPOSED;
			}
			if ( ps->weaponTime < opening )
				ps->weaponTime = opening;
			CAD_ReleaseGuard( ps );
		}
	}

	// --- relógio do golpe
	if ( ps->stats[STAT_CAD_SWING] > 0 ) {
		if ( CAD_InSwingMove( ps->saberMove ) )
			ps->stats[STAT_CAD_SWING] = CAD_Clamp( ps->stats[STAT_CAD_SWING] + msec, 1, CAD_STAT_MAXVALUE );
		else	// golpe acabou: segura a postura pronta mais um pouco
			ps->stats[STAT_CAD_SWING] = cadParams.cad_readyHold > 0 ? -CAD_Clamp( cadParams.cad_readyHold, 1, CAD_STAT_MAXVALUE ) : 0;
	}
	else if ( ps->stats[STAT_CAD_SWING] < 0 ) {
		ps->stats[STAT_CAD_SWING] = CAD_Clamp( ps->stats[STAT_CAD_SWING] + msec, -CAD_STAT_MAXVALUE, 0 );
	}

	// --- botões (com memória do quadro anterior para achar o momento do aperto)
	blockBtn = ( pm->cmd.buttons & BUTTON_CAD_BLOCK ) ? qtrue : qfalse;
	feintBtn = ( pm->cmd.buttons & BUTTON_CAD_FEINT ) ? qtrue : qfalse;
	blockPressed = ( blockBtn && !( *flags & CAD_FLAG_BTN_BLOCK ) ) ? qtrue : qfalse;
	feintPressed = ( feintBtn && !( *flags & CAD_FLAG_BTN_FEINT ) ) ? qtrue : qfalse;
	*flags = blockBtn ? ( *flags | CAD_FLAG_BTN_BLOCK ) : ( *flags & ~CAD_FLAG_BTN_BLOCK );
	*flags = feintBtn ? ( *flags | CAD_FLAG_BTN_FEINT ) : ( *flags & ~CAD_FLAG_BTN_FEINT );

	canGuard = CAD_CanUseGuard( ps );

	// --- guarda pesada: andando devagar (tecla de andar) ou parado, no chão
	if ( ( ( pm->cmd.buttons & BUTTON_WALKING ) || ( !pm->cmd.forwardmove && !pm->cmd.rightmove ) )
		&& ps->groundEntityNum != ENTITYNUM_NONE )
		*flags |= CAD_FLAG_HEAVY;
	else
		*flags &= ~CAD_FLAG_HEAVY;

	// --- guarda
	if ( ps->stats[STAT_CAD_GUARD] > 0 ) {
		// soltou, perdeu o sabre, quebrou a guarda ou começou a atacar: a guarda cai
		if ( !blockBtn || !canGuard || ps->stats[STAT_CAD_BREAK] > 0 || ps->stats[STAT_CAD_SWING] > 0 )
			CAD_ReleaseGuard( ps );
		else
			ps->stats[STAT_CAD_GUARD] = CAD_Clamp( ps->stats[STAT_CAD_GUARD] + msec, 1, CAD_STAT_MAXVALUE );
	}
	else {
		// tempo desde que soltou (para o anti-spam)
		if ( ps->stats[STAT_CAD_GUARD] < 0 )
			ps->stats[STAT_CAD_GUARD] = CAD_Clamp( ps->stats[STAT_CAD_GUARD] - msec, -CAD_STAT_MAXVALUE, -1 );

		// a guarda só começa num aperto novo: segurar a tecla durante a
		// guarda quebrada ou durante o golpe não conta
		if ( blockPressed && canGuard
			&& ps->stats[STAT_CAD_BREAK] <= 0
			&& ps->stats[STAT_CAD_SWING] <= 0
			&& !BG_SaberInAttack( ps->saberMove ) )
		{
			if ( CAD_MsSinceRelease( ps ) < cadParams.cad_pbMashLock )
				*flags |= CAD_FLAG_MASHLOCK;
			else
				*flags &= ~CAD_FLAG_MASHLOCK;

			ps->stats[STAT_CAD_GUARD] = 1;
			CAD_AddStamina( ps, -CAD_ScaleCost( cadParams.cad_blockEnterCost, ( *flags & CAD_FLAG_HEAVY ) ? qtrue : qfalse ) );

			if ( ps->stats[STAT_CAD_BREAK] > 0 )	// o custo de entrar zerou a stamina
				CAD_ReleaseGuard( ps );
		}
	}

	// --- finta
	if ( feintPressed && CAD_CanFeint( ps ) )
		CAD_DoFeint( ps );

	// --- atraso do bloqueio perfeito: aplica depois que o rebote já começou
	if ( ( *flags & CAD_FLAG_STAGGER ) && ps->saberBlocked == BLOCKED_NONE ) {
		ps->weaponTime = CAD_Clamp( ps->weaponTime + cadParams.cad_pbStagger, 0, CAD_STAT_MAXVALUE );
		*flags &= ~CAD_FLAG_STAGGER;
	}
}

/*
CAD_OnSaberMove

Chamado por PM_SetSaberMove quando o movimento do sabre muda de verdade.
Um golpe novo gasta stamina e zera o relógio do golpe.
*/
void CAD_OnSaberMove( int oldMove, int newMove ) {
	playerState_t	*ps = pm->ps;
	qboolean		newSwing = qfalse;

	if ( !cadParams.cad_enable || oldMove == newMove )
		return;

	if ( PM_SaberInStart( newMove ) )
		newSwing = qtrue;					// saindo da prontidão para um golpe
	else if ( BG_SaberInAttack( newMove ) || BG_SaberInSpecial( newMove ) )
		newSwing = PM_SaberInStart( oldMove ) ? qfalse : qtrue;	// o início já pagou

	// um especial que termina deixa uma abertura (aplicada no próximo quadro,
	// depois que o código do sabre terminar de ajustar o weaponTime)
	if ( CAD_IsSpecialMove( oldMove ) && !CAD_IsSpecialMove( newMove ) && cadParams.cad_specialOpening > 0 )
		ps->stats[STAT_CAD_FLAGS] |= CAD_FLAG_OPENING;

	if ( !newSwing )
		return;

	ps->stats[STAT_CAD_SWING] = 1;
	CAD_ReleaseGuard( ps );
	CAD_AddStamina( ps, CAD_IsSpecialMove( newMove ) ? -cadParams.cad_specialCost : -cadParams.cad_attackCost );
}

/*
CAD_RelaxedLocomotion

Fora da guarda e do golpe, troca as animações de andar e correr com
sabre pelas de desarmado (cad_idleMove).
*/
int CAD_RelaxedLocomotion( int anim ) {
	if ( !cadParams.cad_idleMove || !CAD_SaberRelaxed( pm->ps ) )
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
qboolean CAD_UseRelaxedStance( void ) {
	return ( cadParams.cad_idleStance && CAD_SaberRelaxed( pm->ps ) ) ? qtrue : qfalse;
}
