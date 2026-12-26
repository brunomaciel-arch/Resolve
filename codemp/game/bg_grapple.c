/*
===========================================================================
RESOLVE 1.3.0 — gancho: a parte do movimento (servidor e previsão do cliente)

Enquanto o gancho está preso (RS_FLAG2_GRAPPLE), quem o lançou é puxado até
ps->lastHitLoc, sem gravidade. Perto do ponto ele freia, para chegar sem cair
nem bater, e fica pendurado enquanto a tecla estiver apertada.

A ideia vem do gancho do EternalJK (GPLv2, Weapon_HookThink e PM_GrappleMove,
da linhagem Quake 3 / JA+); o código aqui é próprio.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "qcommon/q_shared.h"
#include "bg_public.h"
#include "bg_local.h"
#include "bg_resolve.h"
#include "rs_public.h"

#define RS_HOOK_BRAKE		160.0f		// a partir desta distância, freia
#define RS_HOOK_HANG			24.0f		// daqui para dentro, parado
#define RS_HOOK_ACCEL		5200.0f		// unidades por segundo ao quadrado
#define RS_HOOK_JUMP			330.0f		// pulo ao soltar

qboolean RS_Grappling( const playerState_t *ps ) {
	return ( rsParams.rs_enable && ( ps->stats[STAT_RS_FLAGS2] & RS_FLAG2_GRAPPLE ) ) ? qtrue : qfalse;
}

// chegar a uma velocidade segura quando o puxão acaba perto de alguém ou no meio de um ataque
void RS_GrappleSlow( playerState_t *ps, float max ) {
	const float speed = VectorLength( ps->velocity );

	if ( speed > max && speed > 0.0f )
		VectorScale( ps->velocity, max / speed, ps->velocity );
}

/*
Chamado no lugar do andar/cair do JKA. Devolve qfalse se o gancho não está
preso (ou se soltou agora): o movimento segue como sempre.
*/
qboolean RS_GrappleMove( void ) {
	playerState_t	*ps = pm->ps;
	vec3_t			dir, want, delta;
	float			dist, speed, step, len;

	if ( !RS_Grappling( ps ) )
		return qfalse;

	if ( !( pm->cmd.buttons & BUTTON_RS_GRAPPLE ) || rsParams.rs_grapple <= 0 || ps->pm_type != PM_NORMAL || ps->m_iVehicleNum
		|| ps->stats[STAT_HEALTH] <= 0 || PM_InKnockDown( ps ) || ps->fd.forceGripCripple )
	{
		ps->stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_GRAPPLE;	// soltou: o embalo continua
		return qfalse;
	}
	if ( pm->cmd.buttons & ( BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_RS_BLOCK ) ) {
		ps->stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_GRAPPLE;	// atacar ou bloquear solta, sem levar a velocidade para o golpe
		RS_GrappleSlow( ps, 300.0f );
		return qfalse;
	}
	if ( pm->cmd.upmove > 0 && !( ps->pm_flags & PMF_JUMP_HELD ) ) {
		ps->stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_GRAPPLE;	// pular solta e dá um impulso, para subir na beirada
		ps->pm_flags |= PMF_JUMP_HELD;
		RS_GrappleSlow( ps, 500.0f );
		VectorMA( ps->velocity, 120.0f, pml.forward, ps->velocity );
		if ( ps->velocity[2] < RS_HOOK_JUMP )
			ps->velocity[2] = RS_HOOK_JUMP;
		pml.groundPlane = pml.walking = qfalse;
		ps->groundEntityNum = ENTITYNUM_NONE;
		return qfalse;
	}
	if ( pm->cmd.upmove <= 0 )
		ps->pm_flags &= ~PMF_JUMP_HELD;

	VectorSubtract( ps->lastHitLoc, ps->origin, dir );
	dist = VectorNormalize( dir );
	speed = rsParams.rs_grappleSpeed > 100 ? (float)rsParams.rs_grappleSpeed : 100.0f;
	if ( dist < RS_HOOK_BRAKE )
		speed *= dist / RS_HOOK_BRAKE;
	if ( dist < RS_HOOK_HANG )
		speed = 0.0f;
	VectorScale( dir, speed, want );

	// aproxima a velocidade da desejada; perto do fim, sem limite, para frear a tempo
	VectorSubtract( want, ps->velocity, delta );
	len = VectorLength( delta );
	step = RS_HOOK_ACCEL * pml.frametime;
	if ( len > step && dist >= RS_HOOK_BRAKE )
		VectorScale( delta, step / len, delta );
	VectorAdd( ps->velocity, delta, ps->velocity );

	if ( ps->velocity[2] > 0.0f || !pml.walking ) {
		ps->stats[STAT_RS_FLAGS2] |= RS_FLAG2_HOOKFLY;
		pml.groundPlane = pml.walking = qfalse;
		ps->groundEntityNum = ENTITYNUM_NONE;
	}
	PM_StepSlideMove( qfalse );
	return qtrue;
}

/*
Pose de voo (1.3.1). O gancho tira a pessoa do chão sem pulo, e o JKA só escolhe
a animação de quem está no ar na hora em que sai do chão: as pernas ficavam como
estavam, num passo ou de joelhos dobrados. Aqui valem as do salto da Força, de
braços abertos, puxado ou já solto, até tocar o chão ou fazer outra coisa.
Chamado no fim do quadro, por PM_Footsteps.
*/
void RS_GrappleFly( void ) {
	playerState_t	*ps = pm->ps;
	const qboolean	pulled = RS_Grappling( ps );

	if ( !( ps->stats[STAT_RS_FLAGS2] & RS_FLAG2_HOOKFLY ) )
		return;
	if ( ps->groundEntityNum != ENTITYNUM_NONE ) {
		// raspar no chão e seguir no embalo não acaba o voo: na beirada seguinte viria a pose encolhida
		// do JKA. Acaba quando a pessoa para ou pula
		if ( pm->cmd.upmove > 0
			|| ( ps->legsTimer <= 0 && ps->velocity[0] * ps->velocity[0] + ps->velocity[1] * ps->velocity[1] < 40.0f * 40.0f ) )
			ps->stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_HOOKFLY;
		return;
	}
	if ( pm->waterlevel > 1 || ps->pm_type != PM_NORMAL || ps->m_iVehicleNum || PM_InKnockDown( ps ) || ps->forceHandExtend == HANDEXTEND_CHOKE
		|| BG_InSpecialJump( ps->legsAnim ) || BG_FlippingAnim( ps->legsAnim ) || BG_InRoll( ps, ps->legsAnim ) || BG_KickingAnim( ps->legsAnim )
		|| BG_SaberInSpecial( ps->saberMove )
		|| ( !pulled && ps->legsAnim >= BOTH_FORCEJUMP1 && ps->legsAnim <= BOTH_FORCELANDRIGHT1 && ps->legsAnim != BOTH_FORCEINAIR1 && ps->velocity[2] > 0.0f ) )
	{
		if ( !pulled )
			ps->stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_HOOKFLY;	// outro movimento, com a animação dele
		return;
	}
	if ( ps->legsAnim != BOTH_FORCEINAIR1 )
		PM_SetAnim( SETANIM_LEGS, BOTH_FORCEINAIR1, SETANIM_FLAG_OVERRIDE );
	ps->inAirAnim = qtrue;	// ao tocar o chão, a animação de pouso
	ps->pm_flags &= ~PMF_BACKWARDS_JUMP;
	// sem golpe, guarda ou arma na mão, o tronco acompanha
	if ( !pulled && ps->torsoAnim != BOTH_FORCEINAIR1 && ps->weaponTime <= 0 && ps->forceHandExtend == HANDEXTEND_NONE
		&& ( ps->weapon == WP_MELEE || ( ps->weapon == WP_SABER && ( ps->saberMove == LS_READY || ps->saberMove == LS_NONE ) && !ps->saberBlocked
			&& ps->stats[STAT_RS_GUARD] <= 0 && ps->stats[STAT_RS_BREAK] <= 0 && !RS_PistolAiming( ps ) ) ) )
		PM_SetAnim( SETANIM_TORSO, BOTH_FORCEINAIR1, SETANIM_FLAG_OVERRIDE );
}

/*
Chamado no começo do código de armas: braço esquerdo estendido, segurando a
corda. Devolve qtrue enquanto o gancho puxa (nada de arma neste quadro).
*/
qboolean RS_GrappleWeapon( void ) {
	playerState_t *ps = pm->ps;

	if ( !RS_Grappling( ps ) )
		return qfalse;
	if ( ps->weaponTime > 0 ) {
		ps->weaponTime -= pml.msec;
		if ( ps->weaponTime < 0 )
			ps->weaponTime = 0;
	}
	if ( ps->weapon == WP_SABER && ps->saberMove != LS_READY )
		PM_SetSaberMove( LS_READY );
	if ( ps->torsoAnim != BOTH_FORCEGRIP_HOLD )
		PM_SetAnim( SETANIM_TORSO, BOTH_FORCEGRIP_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD );
	ps->torsoTimer = 100;
	ps->weaponstate = WEAPON_READY;
	return qtrue;
}
