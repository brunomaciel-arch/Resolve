/*
===========================================================================
RESOLVE — regra do bloqueio por tempo de guarda (funções puras)

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "qcommon/q_shared.h"
#include "bg_public.h"
#include "rs_block.h"

int RS_ClampPercent( int v ) {
	if ( v < 0 )
		return 0;
	if ( v > 100 )
		return 100;
	return v;
}

static int RS_NonNegative( int v ) {
	return v > 0 ? v : 0;
}

rsBlockResult_t RS_ResolveBlock( int guardMs, qboolean mashLocked, const rsParams_t *p ) {
	if ( guardMs < 0 )
		return RS_BLOCK_NONE;

	if ( guardMs <= p->rs_pbWindow && !mashLocked )
		return RS_BLOCK_PERFECT;

	if ( guardMs <= p->rs_blockNormalMax || guardMs <= p->rs_pbWindow )
		return RS_BLOCK_NORMAL;	// o anti-spam rebaixa o perfeito para normal

	return RS_BLOCK_POOR;
}

rsBlockOutcome_t RS_BlockOutcome( rsBlockResult_t result, const rsParams_t *p ) {
	rsBlockOutcome_t o;

	memset( &o, 0, sizeof( o ) );
	o.result = result;
	o.damagePass = RS_PASS_ALL;

	switch ( result ) {
	case RS_BLOCK_PERFECT:
		o.damagePass = 0;
		o.defenderPosture = RS_NonNegative( p->rs_pbSelf );
		o.attackerPosture = RS_NonNegative( p->rs_pbAttacker );
		o.attackerStaggerMs = RS_NonNegative( p->rs_pbStagger );
		o.attackerBounce = qtrue;
		o.defenderParry = qtrue;
		break;

	case RS_BLOCK_NORMAL:
		o.damagePass = 0;
		o.defenderPosture = RS_NonNegative( p->rs_blockNormalPosture );
		o.attackerBounce = qtrue;
		o.defenderParry = qtrue;
		break;

	case RS_BLOCK_POOR:
		o.damagePass = RS_NonNegative( p->rs_blockPoorDamage < RS_PASS_ALL ? p->rs_blockPoorDamage : RS_PASS_ALL );
		o.defenderPosture = RS_NonNegative( p->rs_blockPoorPosture );
		o.defenderParry = qtrue;
		break;

	case RS_BLOCK_NONE:
	default:
		break;
	}

	return o;
}

int RS_PostureDecay( int msec, qboolean heavy, qboolean moving, int health, int maxHealth, const rsParams_t *p ) {
	int pct = 100;
	int lowHP = RS_ClampPercent( p->rs_postureDecayLowHP );
	int hpPct;

	if ( msec <= 0 || p->rs_postureDecay <= 0 )
		return 0;

	if ( heavy )
		pct = RS_NonNegative( p->rs_postureDecayHeavy );
	else if ( moving )
		pct = RS_NonNegative( p->rs_postureDecayMoving );

	// ferido, o Jedi demora mais para recuperar o controle (como no Sekiro)
	if ( maxHealth < 1 )
		maxHealth = 100;
	if ( health < 0 )
		health = 0;
	if ( health > maxHealth )
		health = maxHealth;
	hpPct = lowHP + ( ( 100 - lowHP ) * health ) / maxHealth;

	// pontos/s * ms * pct * hpPct / (100 * 100) = milésimos de ponto
	return (int)( ( (long long)p->rs_postureDecay * msec * pct * hpPct ) / 10000 );
}
