/*
===========================================================================
CADENCE — regra do bloqueio por tempo de guarda (funções puras)

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// CADENCE: arquivo novo do mod

#include "qcommon/q_shared.h"
#include "bg_public.h"
#include "cad_block.h"

int CAD_ClampPercent( int v ) {
	if ( v < 0 )
		return 0;
	if ( v > 100 )
		return 100;
	return v;
}

cadBlockResult_t CAD_ResolveBlock( int guardMs, int stamina, qboolean mashLocked, const cadParams_t *p ) {
	cadBlockResult_t	result;
	int					cost;

	if ( guardMs < 0 )
		return CAD_BLOCK_NONE;

	if ( stamina <= 0 )
		return CAD_BLOCK_BROKEN;

	if ( guardMs <= p->cad_pbWindow && !mashLocked )
		result = CAD_BLOCK_PERFECT;
	else if ( guardMs <= p->cad_blockNormalMax || guardMs <= p->cad_pbWindow )
		result = CAD_BLOCK_NORMAL;	// o anti-spam rebaixa o perfeito para normal
	else
		result = CAD_BLOCK_POOR;

	// um bloqueio que zera a stamina não segura o golpe
	cost = 0;
	if ( result == CAD_BLOCK_NORMAL )
		cost = p->cad_blockNormalCost;
	else if ( result == CAD_BLOCK_POOR )
		cost = p->cad_blockPoorCost;

	if ( cost > 0 && stamina - cost <= 0 )
		result = CAD_BLOCK_BROKEN;

	return result;
}

cadBlockOutcome_t CAD_BlockOutcome( cadBlockResult_t result, const cadParams_t *p ) {
	cadBlockOutcome_t o;

	memset( &o, 0, sizeof( o ) );
	o.result = result;
	o.damagePercent = 100;

	switch ( result ) {
	case CAD_BLOCK_PERFECT:
		o.damagePercent = 0;
		o.defenderStamina = p->cad_pbGain;
		o.attackerStamina = -p->cad_pbDrain;
		o.attackerStaggerMs = p->cad_pbStagger > 0 ? p->cad_pbStagger : 0;
		o.attackerBounce = qtrue;
		o.defenderParry = qtrue;
		break;

	case CAD_BLOCK_NORMAL:
		o.damagePercent = 0;
		o.defenderStamina = -p->cad_blockNormalCost;
		o.attackerBounce = qtrue;
		o.defenderParry = qtrue;
		break;

	case CAD_BLOCK_POOR:
		o.damagePercent = CAD_ClampPercent( p->cad_blockPoorDamage );
		o.defenderStamina = -p->cad_blockPoorCost;
		o.defenderParry = qtrue;
		break;

	case CAD_BLOCK_BROKEN:
		o.damagePercent = 100;
		o.defenderStamina = -CAD_STAT_MAXVALUE;	// zera
		o.guardBreak = qtrue;
		break;

	case CAD_BLOCK_NONE:
	default:
		break;
	}

	return o;
}
