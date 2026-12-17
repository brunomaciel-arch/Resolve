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

rsBlockResult_t RS_ResolveBlock( int guardMs, int stamina, qboolean mashLocked, const rsParams_t *p ) {
	rsBlockResult_t	result;
	int					cost;

	if ( guardMs < 0 )
		return RS_BLOCK_NONE;

	if ( stamina <= 0 )
		return RS_BLOCK_BROKEN;

	if ( guardMs <= p->rs_pbWindow && !mashLocked )
		result = RS_BLOCK_PERFECT;
	else if ( guardMs <= p->rs_blockNormalMax || guardMs <= p->rs_pbWindow )
		result = RS_BLOCK_NORMAL;	// o anti-spam rebaixa o perfeito para normal
	else
		result = RS_BLOCK_POOR;

	// um bloqueio que zera a stamina não segura o golpe
	cost = 0;
	if ( result == RS_BLOCK_NORMAL )
		cost = p->rs_blockNormalCost;
	else if ( result == RS_BLOCK_POOR )
		cost = p->rs_blockPoorCost;

	if ( cost > 0 && stamina - cost <= 0 )
		result = RS_BLOCK_BROKEN;

	return result;
}

rsBlockOutcome_t RS_BlockOutcome( rsBlockResult_t result, const rsParams_t *p ) {
	rsBlockOutcome_t o;

	memset( &o, 0, sizeof( o ) );
	o.result = result;
	o.damagePercent = 100;

	switch ( result ) {
	case RS_BLOCK_PERFECT:
		o.damagePercent = 0;
		o.defenderStamina = p->rs_pbGain;
		o.attackerStamina = -p->rs_pbDrain;
		o.attackerStaggerMs = p->rs_pbStagger > 0 ? p->rs_pbStagger : 0;
		o.attackerBounce = qtrue;
		o.defenderParry = qtrue;
		break;

	case RS_BLOCK_NORMAL:
		o.damagePercent = 0;
		o.defenderStamina = -p->rs_blockNormalCost;
		o.attackerBounce = qtrue;
		o.defenderParry = qtrue;
		break;

	case RS_BLOCK_POOR:
		o.damagePercent = RS_ClampPercent( p->rs_blockPoorDamage );
		o.defenderStamina = -p->rs_blockPoorCost;
		o.defenderParry = qtrue;
		break;

	case RS_BLOCK_BROKEN:
		o.damagePercent = 100;
		o.defenderStamina = -RS_STAT_MAXVALUE;	// zera
		o.guardBreak = qtrue;
		break;

	case RS_BLOCK_NONE:
	default:
		break;
	}

	return o;
}
