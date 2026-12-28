/*
===========================================================================
RESOLVE 1.3.0 — gancho: a corda na tela

O servidor manda o gancho como uma entidade sem modelo (RS_HOOK_MARK). Aqui
saem a corda, da mão esquerda de quem lançou até a ponta, e a ponta.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"

static void RgHand( centity_t *own, vec3_t out ) {
	mdxaBone_t	m;
	int			bolt;
	vec3_t		angles;

	if ( own->currentState.number == cg.snap->ps.clientNum && !cg.renderingThirdPerson ) {
		VectorMA( cg.refdef.vieworg, 14.0f, cg.refdef.viewaxis[0], out );
		VectorMA( out, 9.0f, cg.refdef.viewaxis[1], out );
		VectorMA( out, -8.0f, cg.refdef.viewaxis[2], out );
		return;
	}
	bolt = own->ghoul2 ? trap->G2API_AddBolt( own->ghoul2, 0, "*l_hand" ) : -1;
	VectorSet( angles, 0, own->lerpAngles[YAW], 0 );
	if ( bolt >= 0 && trap->G2API_GetBoltMatrix( own->ghoul2, 0, bolt, &m, angles, own->lerpOrigin, cg.time, cgs.gameModels, own->modelScale ) ) {
		BG_GiveMeVectorFromMatrix( &m, ORIGIN, out );
		return;
	}
	VectorCopy( own->lerpOrigin, out );
	out[2] += 20.0f;
}

// devolve qtrue quando a entidade é um gancho (e já foi desenhada)
qboolean CG_RsGrapple( centity_t *cent ) {
	refEntity_t	rope, tip;
	centity_t	*own;
	int			num = cent->currentState.otherEntityNum2;

	if ( cent->currentState.eType != ET_GENERAL || cent->currentState.generic1 != RS_HOOK_MARK || cent->currentState.modelindex )
		return qfalse;
	if ( num < 0 || num >= MAX_CLIENTS )
		return qtrue;
	own = &cg_entities[num];
	if ( ( num != cg.snap->ps.clientNum && !own->currentValid ) || CG_RsUnseen( num ) )	// a corda sai da mão dele
		return qtrue;
	if ( num == cg.snap->ps.clientNum )
		own = &cg_entities[cg.snap->ps.clientNum];

	memset( &rope, 0, sizeof( rope ) );
	rope.reType = RT_LINE;
	rope.radius = 0.8f;
	rope.customShader = trap->R_RegisterShader( "gfx/rs/rope" );
	RgHand( own, rope.origin );
	VectorCopy( cent->lerpOrigin, rope.oldorigin );
	if ( DistanceSquared( rope.origin, rope.oldorigin ) < 48.0f * 48.0f )
		return qtrue;		// chegou: a mão já está na parede
	rope.shaderRGBA[0] = 150;
	rope.shaderRGBA[1] = 170;
	rope.shaderRGBA[2] = 185;
	rope.shaderRGBA[3] = 255;
	AxisCopy( axisDefault, rope.axis );
	trap->R_AddRefEntityToScene( &rope );

	memset( &tip, 0, sizeof( tip ) );
	tip.reType = RT_SPRITE;
	tip.radius = 5.0f;
	tip.customShader = trap->R_RegisterShader( "gfx/rs/hook_tip" );
	VectorCopy( cent->lerpOrigin, tip.origin );
	tip.shaderRGBA[0] = 63;
	tip.shaderRGBA[1] = 224;
	tip.shaderRGBA[2] = tip.shaderRGBA[3] = 255;
	trap->R_AddRefEntityToScene( &tip );
	return qtrue;
}

// +rs_grapple / -rs_grapple: repassa para o botão 14, como o +rs_block faz com o 12
void CG_RsGrappleDown_f( void ) {
	trap->SendConsoleCommand( va( "+button%i %s %s\n", RS_GRAPPLE_BUTTON_INDEX, CG_Argv( 1 ), CG_Argv( 2 ) ) );
}

void CG_RsGrappleUp_f( void ) {
	trap->SendConsoleCommand( va( "-button%i %s %s\n", RS_GRAPPLE_BUTTON_INDEX, CG_Argv( 1 ), CG_Argv( 2 ) ) );
}
