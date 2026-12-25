/*
===========================================================================
RESOLVE 1.3.0 — gancho: a parte do servidor

Tecla +rs_grapple (botão 14) segura: lança o gancho na mira; ele prende na
parede ou em alguém e puxa (bg_grapple.c). Soltar a tecla solta o gancho.

Para não virar fuga nem investida:
  - só sai depois de rs_grappleCalm sem lutar;
  - atacar, bloquear ou apanhar solta;
  - preso em alguém, solta sozinho ao chegar perto, já devagar;
  - fora dos duelos (privados e do modo Duelo), a não ser com rs_grapple 2;
  - quem leva a bandeira não usa.

O gancho é uma entidade sem modelo: o cliente desenha a corda
(cg_resolve_grapple.c). A ideia vem do EternalJK (GPLv2); o código é próprio.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "g_local.h"
#include "rs_main.h"

qboolean PM_InKnockDown( playerState_t *ps );

#define RS_HOOK_FLY			3200.0f		// velocidade do gancho no ar
#define RS_HOOK_DELAY		400			// ms entre um lançamento e outro
#define RS_HOOK_ARRIVE		110.0f		// preso em alguém: solta a esta distância

void RS_GrappleDrop( gentity_t *ent ) {
	gentity_t *hook;

	if ( !ent || !ent->client )
		return;
	ent->client->ps.stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_GRAPPLE;
	hook = ent->client->rsHook;
	ent->client->rsHook = NULL;
	if ( hook && hook->inuse && hook->parent == ent )
		G_FreeEntity( hook );
}

// quem está com as mãos livres para lançar (ou continuar pendurado)
static qboolean RS_GrappleCan( const gentity_t *ent ) {
	const playerState_t *ps = &ent->client->ps;

	if ( !rsParams.rs_enable || rsParams.rs_grapple <= 0 )
		return qfalse;
	if ( ent->health <= 0 || ps->pm_type != PM_NORMAL || ent->client->sess.sessionTeam == TEAM_SPECTATOR || ent->client->tempSpectate >= level.time )
		return qfalse;
	if ( ps->duelInProgress && rsParams.rs_grapple < 2 )
		return qfalse;
	if ( ( level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL ) && rsParams.rs_grapple < 2 )
		return qfalse;
	if ( ps->powerups[PW_REDFLAG] || ps->powerups[PW_BLUEFLAG] || ps->powerups[PW_NEUTRALFLAG] )
		return qfalse;		// quem leva a bandeira vai a pé
	if ( RS_DuelPreparing( ps, level.time ) )
		return qfalse;
	if ( ps->m_iVehicleNum || ps->emplacedIndex || ent->client->jetPackOn || ps->fd.forceGripCripple || PM_InKnockDown( (playerState_t *)ps ) )
		return qfalse;
	if ( ps->saberInFlight || ps->saberLockTime > level.time )
		return qfalse;
	return qtrue;
}

static void RS_HookAttach( gentity_t *hook, const vec3_t at ) {
	gentity_t	*ent = hook->parent;
	vec3_t		p;

	VectorCopy( at, p );
	SnapVector( p );
	G_SetOrigin( hook, p );		// parado: o cliente não extrapola
	if ( hook->enemy )
		hook->s.pos.trType = TR_INTERPOLATE;	// a ponta acompanha o jogador sem pular
	VectorCopy( p, ent->client->ps.lastHitLoc );
	trap->LinkEntity( (sharedEntity_t *)hook );
}

static void RS_HookThink( gentity_t *hook ) {
	gentity_t	*ent = hook->parent;
	trace_t		tr;
	vec3_t		pos, d;

	if ( !ent || !ent->inuse || !ent->client || ent->client->rsHook != hook ) {
		G_FreeEntity( hook );
		return;
	}
	if ( !RS_GrappleCan( ent ) ) {
		RS_GrappleDrop( ent );
		return;
	}
	hook->nextthink = level.time + 1;

	// --- preso
	if ( hook->count ) {
		gentity_t *who = hook->enemy;

		if ( !( ent->client->ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GRAPPLE ) ) {
			RS_GrappleDrop( ent );	// o movimento soltou (tecla, ataque, pulo)
			return;
		}
		if ( !who )
			return;
		if ( !who->inuse || !who->client || who->health <= 0 || !RS_SameDim( ent, who ) ) {
			RS_GrappleDrop( ent );
			return;
		}
		VectorSubtract( who->client->ps.origin, ent->client->ps.origin, d );
		if ( VectorLength( d ) < RS_HOOK_ARRIVE ) {
			RS_GrappleDrop( ent );
			RS_GrappleSlow( &ent->client->ps, 200.0f );
			return;
		}
		RS_HookAttach( hook, who->client->ps.origin );
		return;
	}

	// --- no ar: o caminho desde o quadro anterior
	BG_EvaluateTrajectory( &hook->s.pos, level.time, pos );
	trap->Trace( &tr, hook->r.currentOrigin, NULL, NULL, pos, ent->s.number, MASK_SOLID | CONTENTS_BODY | CONTENTS_TERRAIN, qfalse, 0, 0 );
	VectorCopy( tr.endpos, hook->r.currentOrigin );
	if ( tr.fraction < 1.0f || tr.startsolid ) {
		gentity_t *hit = &g_entities[tr.entityNum];

		if ( tr.startsolid || ( tr.surfaceFlags & ( SURF_NOIMPACT | SURF_SKY ) ) ) {
			RS_GrappleDrop( ent );
			return;
		}
		hook->count = 1;
		hook->enemy = ( hit->client && hit->health > 0 ) ? hit : NULL;
		ent->client->ps.stats[STAT_RS_FLAGS2] |= RS_FLAG2_GRAPPLE;
		ent->client->rsHookFall = qtrue;
		RS_HookAttach( hook, hook->enemy ? hit->client->ps.origin : tr.endpos );
		G_PlayEffect( EFFECT_SPARKS, tr.endpos, tr.plane.normal );
		G_Sound( hook, CHAN_AUTO, G_SoundIndex( "sound/weapons/saber/saberhitwall1" ) );
		return;
	}
	if ( level.time >= hook->genericValue1 ) {
		RS_GrappleDrop( ent );	// não alcançou nada
		return;
	}
	trap->LinkEntity( (sharedEntity_t *)hook );
}

static void RS_GrappleFire( gentity_t *ent ) {
	gentity_t	*hook;
	vec3_t		fwd, right, start;
	const int	range = rsParams.rs_grappleRange > 200 ? rsParams.rs_grappleRange : 200;

	AngleVectors( ent->client->ps.viewangles, fwd, right, NULL );
	VectorCopy( ent->client->ps.origin, start );
	start[2] += ent->client->ps.viewheight;

	hook = G_Spawn();
	hook->classname = "rs_hook";
	hook->parent = ent;
	hook->r.ownerNum = ent->s.number;
	hook->r.svFlags = SVF_BROADCAST;		// quem vê o lançador vê a corda, mesmo sem ver a ponta
	hook->s.eType = ET_GENERAL;
	hook->s.generic1 = RS_HOOK_MARK;
	hook->s.otherEntityNum2 = ent->s.number;
	hook->s.pos.trType = TR_LINEAR;
	hook->s.pos.trTime = level.time;
	VectorCopy( start, hook->s.pos.trBase );
	SnapVector( hook->s.pos.trBase );
	VectorScale( fwd, RS_HOOK_FLY, hook->s.pos.trDelta );
	SnapVector( hook->s.pos.trDelta );
	VectorCopy( start, hook->r.currentOrigin );
	hook->genericValue1 = level.time + (int)( range * 1000.0f / RS_HOOK_FLY );
	hook->think = RS_HookThink;
	hook->nextthink = level.time + 1;
	trap->LinkEntity( (sharedEntity_t *)hook );

	ent->client->rsHook = hook;
	ent->client->rsHookNext = level.time + RS_HOOK_DELAY;
	G_Sound( ent, CHAN_AUTO, G_SoundIndex( "sound/weapons/melee/swing2.wav" ) );
	G_SetAnim( ent, &ent->client->pers.cmd, SETANIM_TORSO, BOTH_FORCEPUSH, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0 );
}

// fim de cada comando do jogador
void RS_GrappleClientThink( gentity_t *ent ) {
	playerState_t	*ps = &ent->client->ps;
	const qboolean	held = ( ent->client->pers.cmd.buttons & BUTTON_RS_GRAPPLE ) ? qtrue : qfalse;
	const qboolean	pressed = ( held && !ent->client->rsHookHeld ) ? qtrue : qfalse;
	int				left;

	ent->client->rsHookHeld = held;

	// chegou ao chão devagar: daqui em diante, queda machuca como sempre
	if ( ent->client->rsHookFall && !( ps->stats[STAT_RS_FLAGS2] & RS_FLAG2_GRAPPLE ) && ps->groundEntityNum != ENTITYNUM_NONE ) {
		if ( !ent->client->rsHookLand )
			ent->client->rsHookLand = level.time + 200;
		else if ( level.time > ent->client->rsHookLand )
			ent->client->rsHookFall = qfalse;
	}
	else
		ent->client->rsHookLand = 0;

	if ( ent->client->rsHook ) {
		if ( !held )
			RS_GrappleDrop( ent );
		return;
	}
	ps->stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_GRAPPLE;
	if ( !pressed || level.time < ent->client->rsHookNext || !RS_GrappleCan( ent ) )
		return;
	if ( ps->weaponTime > 0 || ps->stats[STAT_RS_BREAK] > 0 || ps->stats[STAT_RS_SWING] > 0 || RS_IsGuarding( ps ) || ps->forceHandExtend != HANDEXTEND_NONE )
		return;		// mãos ocupadas

	left = ( rsParams.rs_grappleCalm > 0 && ent->client->rsLastFight ) ? ent->client->rsLastFight + rsParams.rs_grappleCalm - level.time : 0;
	if ( left > 0 ) {
		if ( ent->client->rsCalmNotice <= level.time ) {
			ent->client->rsCalmNotice = level.time + 500;
			trap->SendServerCommand( ent - g_entities, va( "rsd hook %d", left ) );
		}
		return;
	}
	RS_GrappleFire( ent );
}
