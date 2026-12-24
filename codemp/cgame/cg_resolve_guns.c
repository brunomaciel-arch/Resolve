/*
===========================================================================
RESOLVE 1.2.0 — armas de fogo, no lado do cliente

A regra (mirar para atirar, soco e chute sem mirar) é do pmove, em
bg_resolve.c. Aqui fica o que o jogador vê ao mirar:

  - zoom leve, com a sensibilidade do mouse acompanhando;
  - na terceira pessoa, a câmera chega perto e vai para o ombro;
  - na primeira pessoa, a arma fica baixa sem mirar, sobe na mira, dá a
    coronhada no soco e sai da tela quando está no coldre.

A mira própria de cada arma e a munição estão em cg_resolve_hud.c, e o
coldre em cg_resolve_holster.c. Tudo aqui é desenho: nada muda no servidor.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"

static struct {
	int		time;		// último quadro contado
	float	aim;		// 0 = arma baixa, 1 = na mira
	float	cam;		// o mesmo para a câmera, mais devagar: ela desliza, não salta
	float	open;		// 0 = tiro firme, 1 = correndo
	float	stow;		// 0 = na mão, 1 = no coldre (primeira pessoa)
	qboolean	pistol;	// 1.2.2: a mira (ou a saída dela) é da pistola na mão esquerda
} rsGun;

#define RS_GUN_AIM_TIME		130.0f	// ms de um lado ao outro
#define RS_GUN_CAM_TIME		300.0f
#define RS_GUN_CONVERGE		700.0f	// a esta distância o ponto mirado fica exatamente no centro da tela
#define RS_GUN_OPEN_TIME	110.0f
#define RS_GUN_STOW_TIME	260.0f
#define RS_GUN_DRAW_TIME	120.0f	// voltar do coldre é mais rápido: tem alguém atirando

static float RsStep( float v, float goal, float ms, float time ) {
	const float d = ms / time;

	if ( v < goal )
		return v + d > goal ? goal : v + d;
	return v - d < goal ? goal : v - d;
}

static float RsSmooth( float f ) {
	return f * f * ( 3.0f - 2.0f * f );
}

// Uma vez por quadro, antes da vista
void CG_RsGunFrame( void ) {
	const playerState_t	*ps = &cg.predictedPlayerState;
	const int			ms = cg.time - rsGun.time;
	const qboolean		alive = ( ps->stats[STAT_HEALTH] > 0 && ps->pm_type != PM_SPECTATOR ) ? qtrue : qfalse;
	const qboolean		pistol = ( alive && RS_PistolAiming( ps ) ) ? qtrue : qfalse;
	const float			aim = ( pistol || ( alive && RS_GunAiming( ps ) && !ps->zoomMode ) ) ? 1.0f : 0.0f;
	const float			open = ( ( pistol || ( alive && RS_GunRule( ps ) ) ) && !RS_GunSteady( ps ) ) ? 1.0f : 0.0f;
	const float			stow = ( alive && CG_RsGunStowed( ps->clientNum ) ) ? 1.0f : 0.0f;

	rsGun.time = cg.time;
	if ( pistol )
		rsGun.pistol = qtrue;
	else if ( aim > 0.0f || !alive || ( rsGun.aim <= 0.0f && rsGun.cam <= 0.0f ) )
		rsGun.pistol = qfalse;	// a câmera ainda desliza de volta pelo mesmo lado
	if ( ms == 0 )
		return;		// pausado
	if ( ms < 0 || ms > 1000 || !alive ) {	// mapa novo, morte, voltou de longe: sem deslizar
		rsGun.aim = rsGun.cam = aim;
		rsGun.open = open;
		rsGun.stow = stow;
		return;
	}
	rsGun.aim = RsStep( rsGun.aim, aim, (float)ms, RS_GUN_AIM_TIME );
	rsGun.cam = RsStep( rsGun.cam, aim, (float)ms, RS_GUN_CAM_TIME );
	rsGun.open = RsStep( rsGun.open, open, (float)ms, RS_GUN_OPEN_TIME );
	rsGun.stow = RsStep( rsGun.stow, stow, (float)ms, stow > 0.5f ? RS_GUN_STOW_TIME : RS_GUN_DRAW_TIME );
}

// A mira é da pistola na mão esquerda?
qboolean CG_RsPistolView( void ) {
	return rsGun.pistol;
}

float CG_RsGunAimFrac( void ) {
	return RsSmooth( rsGun.aim );
}

static float RsCamFrac( void ) {
	return rs_aimCam.integer ? RsSmooth( rsGun.cam ) : 0.0f;
}

float CG_RsGunOpenFrac( void ) {
	return RsSmooth( rsGun.open );
}

// Quanto da tela fica: 1 = sem zoom
static float RsZoom( void ) {
	return 1.0f + ( Com_Clamp( 0.4f, 1.0f, rs_gunZoom.value ) - 1.0f ) * CG_RsGunAimFrac();
}

// Zoom da mira. A luneta do Disruptor e o binóculo têm o deles.
float CG_RsGunFov( float fov ) {
	const float z = RsZoom();

	if ( z >= 1.0f || CG_RsPhotoActive() )
		return fov;
	return atanf( tanf( DEG2RAD( fov ) * 0.5f ) * z ) * 2.0f * 180.0f / M_PI;
}

float CG_RsGunSensitivity( void ) {
	return RsZoom();
}

// Terceira pessoa: mais perto e por cima do ombro direito. viewaxis[1] é a esquerda.
float CG_RsAimRange( float range ) {
	return range <= 0.0f ? range : range * ( 1.0f - 0.35f * RsCamFrac() );
}

/*
O ombro. O cg_thirdPersonHorzOffset do JKA entra na suavização da câmera e a
vira para o lado, e aí o ponto mirado foge do centro: na mira ele sai de cena
aos poucos (CG_RsAimSide), e o deslocamento daqui é aplicado depois de a
câmera estar pronta, só na posição (CG_RsAimShoulder).
*/
float CG_RsAimSide( float side ) {
	return side * ( 1.0f - RsCamFrac() );
}

float CG_RsAimShoulder( void ) {
	float	side = cg_thirdPersonHorzOffset.value > 0.0f ? 14.0f : -14.0f;	// quem joga com a câmera à esquerda continua nela

	if ( rsGun.pistol )
		side = rs_pistolCam.integer ? -14.0f : 14.0f;	// 1.2.2: no lado da pistola, senão o corpo a esconde

	return CG_RsCamSide( side ) * RsCamFrac();
}

// Na mira a câmera desce para perto da linha do tiro: menos diferença entre o que ela vê e o que a arma vê
float CG_RsAimHeight( float height ) {
	return height > 5.0f ? height + ( 5.0f - height ) * RsCamFrac() : height;
}

/*
De onde sai o tiro e para onde vai, pela mesma conta do servidor
(CalcMuzzlePoint e FireWeapon). qfalse = não está mirando com arma de fogo.
*/
static void RsShotLine( vec3_t start, vec3_t dir ) {
	const playerState_t	*ps = &cg.predictedPlayerState;
	vec3_t				right;

	if ( rsGun.pistol ) {	// 1.2.2
		RS_PistolLine( ps->origin, ps->viewheight, ps->viewangles, start, dir );
		return;
	}
	AngleVectors( ps->viewangles, dir, right, NULL );
	VectorCopy( ps->origin, start );
	start[2] += ps->viewheight;
	if ( ps->weapon > WP_NONE && ps->weapon < WP_NUM_WEAPONS && ps->weapon != WP_DISRUPTOR ) {	// o Disruptor atira dos olhos
		VectorMA( start, WP_MuzzlePoint[ps->weapon][0], dir, start );
		VectorMA( start, WP_MuzzlePoint[ps->weapon][1], right, start );
		start[2] += WP_MuzzlePoint[ps->weapon][2];
	}
}

qboolean CG_RsGunPath( vec3_t start, vec3_t dir ) {
	if ( !cg.snap || !( RS_GunAiming( &cg.predictedPlayerState ) || ( rsGun.pistol && RS_PistolAiming( &cg.predictedPlayerState ) ) ) )
		return qfalse;
	RsShotLine( start, dir );
	return qtrue;
}

/*
Câmera no ombro: ela olha para um ponto da linha do tiro, e não em paralelo a
ela. Assim a mira fica no centro da tela na distância de combate e só se
afasta um pouco dele muito perto ou muito longe. A mira é desenhada sempre no
ponto que o tiro acerta (CG_ScanForCrosshairEntity).
*/
void CG_RsAimView( const vec3_t org, vec3_t angles ) {
	const float	f = RsCamFrac();
	vec3_t		start, dir, want;
	int			i;

	if ( f <= 0.0f || !cg.snap || fabsf( AngleNormalize180( cg_thirdPersonAngle.value ) ) > 60.0f )	// câmera de lado ou de frente: é outro tipo de vista
		return;
	RsShotLine( start, dir );
	VectorMA( start, RS_GUN_CONVERGE, dir, start );
	VectorSubtract( start, org, dir );
	if ( VectorNormalize( dir ) < 1.0f )
		return;
	vectoangles( dir, want );
	for ( i = 0; i < 2; i++ )
		angles[i] += AngleNormalize180( want[i] - angles[i] ) * f;
}

// Mira fixa: ao soltar, ela volta ao centro deslizando, e não de uma vez
void CG_RsGunCrossSettle( float *x, float *y ) {
	static float offX, offY;

	if ( cg_dynamicCrosshair.integer )
		return;
	if ( RS_GunAiming( &cg.predictedPlayerState ) || RS_PistolAiming( &cg.predictedPlayerState ) ) {
		offX = *x;
		offY = *y;
	}
	else if ( rsGun.aim > 0.0f ) {
		*x += offX * CG_RsGunAimFrac();
		*y += offY * CG_RsGunAimFrac();
	}
}

/*
A arma na primeira pessoa. qfalse = não desenha (guardada no coldre).
*/
qboolean CG_RsGunViewmodel( const playerState_t *ps, vec3_t origin, vec3_t angles ) {
	const float	stow = RsSmooth( rsGun.stow );
	float		low;

	if ( !RS_IsFirearm( ps->weapon ) )
		return qtrue;
	if ( rsGun.stow >= 1.0f )
		return qfalse;

	low = RS_GunRule( ps ) ? 1.0f - CG_RsGunAimFrac() : 0.0f;
	VectorMA( origin, -1.6f * low - 13.0f * stow, cg.refdef.viewaxis[2], origin );
	VectorMA( origin, -0.8f * low, cg.refdef.viewaxis[0], origin );
	angles[PITCH] += 7.0f * low + 28.0f * stow;

	if ( RS_GunRule( ps ) ) {
		if ( ps->torsoAnim == BOTH_MELEE1 || ps->torsoAnim == BOTH_MELEE2 ) {	// coronhada
			const int	len = BG_AnimLength( cg_entities[ps->clientNum].localAnimIndex, (animNumber_t)ps->torsoAnim );
			const float	f = len > 0 ? Com_Clamp( 0.0f, 1.0f, 1.0f - (float)ps->torsoTimer / len ) : 1.0f;
			const float	hit = sinf( M_PI * sqrtf( f ) );	// vai depressa e volta devagar

			VectorMA( origin, 7.0f * hit, cg.refdef.viewaxis[0], origin );
			VectorMA( origin, 2.5f * hit, cg.refdef.viewaxis[2], origin );
			VectorMA( origin, 2.0f * hit, cg.refdef.viewaxis[1], origin );
			angles[YAW] += ( ps->torsoAnim == BOTH_MELEE1 ? 38.0f : 26.0f ) * hit;
			angles[ROLL] += ( ps->torsoAnim == BOTH_MELEE1 ? -30.0f : -55.0f ) * hit;
		}
		else {
			// na mira, a arma chega um pouco para o meio da tela
			VectorMA( origin, 1.2f * CG_RsGunAimFrac(), cg.refdef.viewaxis[1], origin );
		}
	}
	return qtrue;
}
