/*
===========================================================================
RESOLVE 1.2.2 — sabre e pistola, no lado do cliente

A regra e o tiro são do pmove e do servidor (bg_resolve.c, g_weapon.c): o tiro
sai de um ponto fixo, na direção do olhar. Aqui o corpo acompanha:

  - o tronco fica numa pose do próprio JKA, parada num quadro (a escolha é do
    jogador, rs_pistolPose, e todos a veem);
  - o antebraço esquerdo, com a mão e os dedos na pegada que o jogo usa, gira
    até o cano apontar para onde o tiro vai, e o ombro leva o cotovelo até o
    cano ficar em cima da linha do tiro. Vale em qualquer ângulo do olhar,
    andando, agachado e em personagens de outros tamanhos;
  - a pistola é desenhada na mão, e fora da mira na coxa esquerda.

Por que o antebraço, e não o pulso: no esqueleto do JKA a mão, os dedos e a
marca que segura a arma são todos filhos do antebraço. Girar só a mão
deixaria os dedos e a arma para trás.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"
#include "ghoul2/G2.h"

extern qboolean BG_CrouchAnim( int anim );

typedef float rsMat_t[3][3];	// [linha][coluna]; a coluna é o eixo

typedef struct rsPistol_s {
	void		*g2;		// ghoul2 dos ossos abaixo
	int			boneArm, boneForearm;
	qboolean	bent;		// os giros estão postos no esqueleto
	float		frac;		// 0 = no coldre, 1 = na mira
	int			time;		// último quadro contado
	int			shotTime;
	int			drawTime;	// quadro em que a pistola foi posta na mão
	vec3_t		origin, axis[3], muzzle;	// no mundo: empunhadura, cano/esquerda/alto, boca
	float		error;		// distância do cano à linha do tiro (rs_debug)
} rsPistol_t;

static rsPistol_t rsPistol[MAX_CLIENTS];

#define RS_PISTOL_UP_TIME	150.0f	// o mesmo RS_PISTOL_DRAW do pmove: erguida quando já pode atirar
#define RS_PISTOL_DOWN_TIME	130.0f
#define RS_PISTOL_GRAB		0.35f	// até aqui a mão ainda está indo ao coldre
#define RS_PISTOL_KICK		90.0f	// ms do coice

void CG_RsPistolState( const centity_t *cent, qboolean *form, qboolean *aiming, qboolean *pose2 ) {
	*form = *aiming = *pose2 = qfalse;
	if ( cent->currentState.eType != ET_PLAYER || cent->currentState.number >= MAX_CLIENTS || !rsParams.rs_enable )
		return;
	RS_UnpackPistol( &cent->currentState, form, aiming, pose2 );
}

// Está na mão agora? (o coldre fica vazio)
qboolean CG_RsPistolInHand( int entityNum ) {
	return ( entityNum >= 0 && entityNum < MAX_CLIENTS && rsPistol[entityNum].frac >= RS_PISTOL_GRAB ) ? qtrue : qfalse;
}

/*
A pose é um quadro só de uma animação do jogo. Chamado quando o tronco troca de
animação (CG_SetLerpFrameAnimation).
*/
void CG_RsPistolFreeze( const centity_t *cent, int newAnimation, const animation_t *anim, int *firstFrame, int *lastFrame, int *flags, float *speed ) {
	qboolean	form, aiming, pose2;
	int			frame;

	CG_RsPistolState( cent, &form, &aiming, &pose2 );
	if ( !aiming || newAnimation != ( pose2 ? RS_PISTOL_ANIM2 : RS_PISTOL_ANIM1 ) )
		return;
	frame = pose2 ? RS_PISTOL_FRAME2 : RS_PISTOL_FRAME1;
	if ( frame >= anim->numFrames )
		frame = anim->numFrames - 1;
	*firstFrame = anim->firstFrame + frame;
	*lastFrame = *firstFrame + 1;
	*flags = BONE_ANIM_OVERRIDE_FREEZE | ( *flags & BONE_ANIM_BLEND );
	*speed = 1.0f;
}

/*
===========================================================================
Contas
===========================================================================
*/

static void RsMul( const rsMat_t a, const rsMat_t b, rsMat_t out ) {
	int i, k;

	for ( i = 0; i < 3; i++ )
		for ( k = 0; k < 3; k++ )
			out[i][k] = a[i][0] * b[0][k] + a[i][1] * b[1][k] + a[i][2] * b[2][k];
}

static void RsMulT( const rsMat_t a, const rsMat_t b, rsMat_t out ) {	// a * b transposta
	int i, k;

	for ( i = 0; i < 3; i++ )
		for ( k = 0; k < 3; k++ )
			out[i][k] = a[i][0] * b[k][0] + a[i][1] * b[k][1] + a[i][2] * b[k][2];
}

static void RsTurn( const rsMat_t m, const vec3_t v, vec3_t out ) {
	int i;

	for ( i = 0; i < 3; i++ )
		out[i] = m[i][0] * v[0] + m[i][1] * v[1] + m[i][2] * v[2];
}

static void RsColumns( const vec3_t x, const vec3_t y, const vec3_t z, rsMat_t out ) {
	int i;

	for ( i = 0; i < 3; i++ ) {
		out[i][0] = x[i];
		out[i][1] = y[i];
		out[i][2] = z[i];
	}
}

// O menor giro que leva "from" a "to" (os dois de tamanho 1)
static void RsArc( const vec3_t from, const vec3_t to, rsMat_t out ) {
	const float	c = DotProduct( from, to );
	vec3_t		v;
	float		k;

	CrossProduct( from, to, v );
	k = c > -0.999f ? 1.0f / ( 1.0f + c ) : 0.0f;
	out[0][0] = c + k * v[0] * v[0];		out[0][1] = k * v[0] * v[1] - v[2];	out[0][2] = k * v[0] * v[2] + v[1];
	out[1][0] = k * v[0] * v[1] + v[2];	out[1][1] = c + k * v[1] * v[1];		out[1][2] = k * v[1] * v[2] - v[0];
	out[2][0] = k * v[0] * v[2] - v[1];	out[2][1] = k * v[1] * v[2] + v[0];	out[2][2] = c + k * v[2] * v[2];
}

// Entre dois giros, sem deformar
static void RsBetween( const rsMat_t a, const rsMat_t b, float f, rsMat_t out ) {
	vec3_t	x, y, z;
	int		i;

	for ( i = 0; i < 3; i++ ) {
		x[i] = a[i][0] + ( b[i][0] - a[i][0] ) * f;
		y[i] = a[i][1] + ( b[i][1] - a[i][1] ) * f;
	}
	if ( VectorNormalize( x ) < 0.05f ) {
		memcpy( out, b, sizeof( rsMat_t ) );
		return;
	}
	VectorMA( y, -DotProduct( x, y ), x, y );
	if ( VectorNormalize( y ) < 0.05f ) {
		memcpy( out, b, sizeof( rsMat_t ) );
		return;
	}
	CrossProduct( x, y, z );
	RsColumns( x, y, z, out );
}

/*
Fixa a direção de um osso, em relação ao corpo todo e não ao osso de cima
(BONE_ANGLES_REPLACE). O +180 que o motor soma com POSITIVE_Y sai aqui.
*/
static void RsBoneSet( void *g2, const char *bone, const rsMat_t m ) {
	vec3_t angles;

	angles[YAW] = RAD2DEG( atan2f( m[1][0], m[0][0] ) );
	angles[PITCH] = RAD2DEG( asinf( Com_Clamp( -1.0f, 1.0f, -m[2][0] ) ) ) - 180.0f;
	angles[ROLL] = RAD2DEG( atan2f( m[2][1], m[2][2] ) );
	trap->G2API_SetBoneAngles( g2, 0, bone, angles, BONE_ANGLES_REPLACE, POSITIVE_Z, POSITIVE_Y, POSITIVE_X, NULL, 0, cg.time );
}

static void RsBoneFree( void *g2, const char *bone ) {
	trap->G2API_SetBoneAngles( g2, 0, bone, vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, NULL, 0, cg.time );
}

// Onde o osso (ou a marca) está, no espaço do corpo. O G2API_GetBoltMatrix devolve
// os dois primeiros eixos trocados (é o que o código do jogo espera): aqui eles voltam.
static qboolean RsBoneGet( const centity_t *cent, int bolt, vec3_t org, rsMat_t m ) {
	mdxaBone_t	b;
	vec3_t		scale;
	int			i;

	VectorCopy( cent->modelScale, scale );
	if ( bolt < 0 || !trap->G2API_GetBoltMatrix( cent->ghoul2, 0, bolt, &b, vec3_origin, vec3_origin, cg.time, cgs.gameModels, scale ) )
		return qfalse;
	for ( i = 0; i < 3; i++ ) {
		org[i] = b.matrix[i][3];
		m[i][0] = b.matrix[i][1];
		m[i][1] = -b.matrix[i][0];
		m[i][2] = b.matrix[i][2];
	}
	return qtrue;
}

static void RsToBody( const matrix3_t axis, const vec3_t in, vec3_t out ) {
	int i;

	for ( i = 0; i < 3; i++ )
		out[i] = DotProduct( in, axis[i] );
}

static void RsToWorld( const matrix3_t axis, const vec3_t in, vec3_t out ) {
	int i;

	for ( i = 0; i < 3; i++ )
		out[i] = in[0] * axis[0][i] + in[1] * axis[1][i] + in[2] * axis[2][i];
}

/*
===========================================================================
O braço
===========================================================================
*/

static void RsUnbend( rsPistol_t *p, void *g2 ) {
	if ( p->bent && g2 && g2 == p->g2 ) {
		// o motor só esquece um osso sem nenhuma marca: primeiro a animação e os giros saem
		trap->G2API_SetBoneAnim( g2, 0, "lradius", 0, 1, 0, 1.0f, cg.time, -1, 0 );
		trap->G2API_SetBoneAngles( g2, 0, "lhumerus", vec3_origin, 0, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, NULL, 0, cg.time );
		trap->G2API_SetBoneAngles( g2, 0, "lradius", vec3_origin, 0, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, NULL, 0, cg.time );
		trap->G2API_RemoveBone( g2, "lhumerus", 0 );
		trap->G2API_RemoveBone( g2, "lradius", 0 );
	}
	p->bent = qfalse;
}

/*
Um quadro do braço. "start" e "dir" são a linha do tiro no espaço do corpo.

O antebraço inteiro gira para o cano ficar paralelo a "dir". Falta a posição:
o cotovelo só pode estar na esfera em volta do ombro (o braço não estica), e o
cano só fica na linha se o cotovelo estiver numa reta paralela a ela. O ponto é
onde a reta corta a esfera, do lado da frente.
*/
static qboolean RsBend( rsPistol_t *p, centity_t *cent, const clientInfo_t *ci, const vec3_t start, const vec3_t dir, const vec3_t point, float f, const matrix3_t body ) {
	void		*g2 = cent->ghoul2;
	vec3_t		shoulder, elbow, grip, up, side, v, q, want, from, to, handle;
	rsMat_t		mArm, mFore, mGun, aim, turnFore, turnArm, setArm, setFore, m, gun;
	float		len, b, d;
	int			i;

	// a pose sem os giros do quadro anterior
	RsBoneFree( g2, "lhumerus" );
	RsBoneFree( g2, "lradius" );
	if ( !RsBoneGet( cent, p->boneArm, shoulder, mArm ) || !RsBoneGet( cent, p->boneForearm, elbow, mFore ) || !RsBoneGet( cent, ci->bolt_lhand, grip, mGun ) )
		return qfalse;

	// na marca da mão o cano é -Y e o alto da arma é +Z
	VectorSet( up, 0.0f, 0.0f, 1.0f );
	VectorMA( up, -DotProduct( up, dir ), dir, up );
	if ( VectorNormalize( up ) < 0.01f )
		return qfalse;	// olhando reto para cima ou para baixo
	VectorScale( dir, -1.0f, v );
	CrossProduct( v, up, side );
	RsColumns( side, v, up, aim );
	RsMulT( aim, mGun, turnFore );

	// do cotovelo ao eixo do cano: braço da pose girado, mais a altura do cano na arma
	VectorSubtract( grip, elbow, from );
	RsTurn( turnFore, from, v );
	VectorMA( v, point[2], up, v );
	VectorMA( v, point[1], side, v );	// "side" é a esquerda da arma
	VectorSubtract( elbow, shoulder, from );
	len = VectorNormalize( from );
	if ( len < 0.5f )
		return qfalse;
	for ( i = 0; i < 3; i++ )
		q[i] = start[i] - v[i] - shoulder[i];
	b = DotProduct( q, dir );
	d = b * b - ( DotProduct( q, q ) - len * len );
	VectorMA( q, -b + ( d > 0.0f ? sqrtf( d ) : 0.0f ), dir, to );
	if ( VectorNormalize( to ) < 0.01f )
		return qfalse;	// d < 0: fora de alcance, o braço vai o mais perto que dá
	RsArc( from, to, turnArm );

	RsMul( turnArm, mArm, m );
	RsBetween( mArm, m, f, setArm );
	RsMul( turnFore, mFore, m );
	RsBetween( mFore, m, f, setFore );
	RsBoneSet( g2, "lhumerus", setArm );
	RsBoneSet( g2, "lradius", setFore );

	// onde a mão foi parar
	RsMulT( setArm, mArm, m );
	VectorScale( from, len, from );
	RsTurn( m, from, want );
	VectorAdd( want, shoulder, want );
	RsMulT( setFore, mFore, m );
	VectorSubtract( grip, elbow, v );
	RsTurn( m, v, handle );
	VectorAdd( handle, want, handle );
	RsMul( m, mGun, gun );

	RsToWorld( body, handle, p->origin );
	VectorAdd( p->origin, cent->lerpOrigin, p->origin );
	VectorSet( v, -gun[0][1], -gun[1][1], -gun[2][1] );	// cano
	RsToWorld( body, v, p->axis[0] );
	VectorSet( v, gun[0][2], gun[1][2], gun[2][2] );		// alto
	RsToWorld( body, v, p->axis[2] );
	CrossProduct( p->axis[2], p->axis[0], p->axis[1] );
	VectorMA( p->origin, point[0], p->axis[0], p->muzzle );
	VectorMA( p->muzzle, point[1], p->axis[1], p->muzzle );
	VectorMA( p->muzzle, point[2], p->axis[2], p->muzzle );

	if ( rs_pistolDebug.integer ) {	// confere no esqueleto pronto, e não na conta
		vec3_t	at, o;
		rsMat_t	r;
		if ( RsBoneGet( cent, ci->bolt_lhand, o, r ) ) {
			for ( i = 0; i < 3; i++ )
				at[i] = o[i] - r[i][1] * point[0] + r[i][0] * point[1] + r[i][2] * point[2] - start[i];
			VectorMA( at, -DotProduct( at, dir ), dir, at );
			VectorSet( v, -r[0][1], -r[1][1], -r[2][1] );
			p->error = VectorLength( at );
			if ( f >= 1.0f && cent->currentState.number == cg.predictedPlayerState.clientNum && cg.time - p->shotTime > RS_PISTOL_KICK )
				trap->Print( "pistola: olhar %.0f cano a %.2f da linha, %.2f graus%s\n", cg.predictedPlayerState.viewangles[PITCH], p->error,
					RAD2DEG( acosf( Com_Clamp( -1.0f, 1.0f, DotProduct( v, dir ) ) ) ), d < 0.0f ? " (fora de alcance)" : "" );
		}
	}
	return qtrue;
}

/*
Depois das animações e dos ângulos do corpo, antes de qualquer coisa ler as
mãos (CG_Player).
*/
void CG_RsPistolArm( centity_t *cent, clientInfo_t *ci ) {
	rsPistol_t		*p;
	qboolean		form, aiming, pose2, local;
	int				ms;
	float			f, view;
	vec3_t			start, dir, s, d, angles, point;
	matrix3_t		body;
	const animation_t	*grip;

	if ( cent->currentState.eType != ET_PLAYER || cent->currentState.number >= MAX_CLIENTS )
		return;
	p = &rsPistol[cent->currentState.number];
	CG_RsPistolState( cent, &form, &aiming, &pose2 );
	local = ( cent->currentState.number == cg.predictedPlayerState.clientNum && rs_pistolDebug.integer != 2 ) ? qtrue : qfalse;	// 2 = como os outros veem
	if ( !cent->ghoul2 || ( cent->currentState.eFlags & EF_DEAD ) || cent->isRagging || cent->ikStatus || cent->localAnimIndex > 1 )
		aiming = form = qfalse;

	ms = cg.time - p->time;
	p->time = cg.time;
	if ( ms < 0 || ms > 1000 || !form )
		p->frac = aiming ? 1.0f : 0.0f;		// apareceu agora, voltou no tempo, morreu: sem deslizar
	else if ( aiming )
		p->frac = p->frac + ms / RS_PISTOL_UP_TIME > 1.0f ? 1.0f : p->frac + ms / RS_PISTOL_UP_TIME;
	else
		p->frac = p->frac - ms / RS_PISTOL_DOWN_TIME < 0.0f ? 0.0f : p->frac - ms / RS_PISTOL_DOWN_TIME;

	if ( p->frac <= 0.0f || !cent->ghoul2 ) {
		RsUnbend( p, cent->ghoul2 );
		return;
	}

	if ( p->g2 != cent->ghoul2 ) {
		p->g2 = cent->ghoul2;
		p->bent = qfalse;
		p->boneArm = trap->G2API_AddBolt( cent->ghoul2, 0, "lhumerus" );
		p->boneForearm = trap->G2API_AddBolt( cent->ghoul2, 0, "lradius" );
	}
	if ( !p->bent ) {	// mão esquerda na pegada de pistola: o espelho da direita
		grip = &bgAllAnims[cent->localAnimIndex].anims[BOTH_STAND6];
		trap->G2API_SetBoneAnim( cent->ghoul2, 0, "lradius", grip->firstFrame, grip->firstFrame + 1, BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND, 1.0f, cg.time, -1, 80 );
		p->bent = qtrue;
	}

	// a linha do tiro, no espaço do corpo
	if ( local ) {
		view = cg.predictedPlayerState.viewheight;
		VectorCopy( cg.predictedPlayerState.viewangles, angles );
	}
	else {
		view = BG_CrouchAnim( cent->currentState.legsAnim ) ? CROUCH_VIEWHEIGHT : DEFAULT_VIEWHEIGHT;
		VectorCopy( cent->lerpAngles, angles );
	}
	if ( cg.time - p->shotTime >= 0 && cg.time - p->shotTime < RS_PISTOL_KICK )	// coice: depois do tiro, volta à linha
		angles[PITCH] -= 5.0f * ( 1.0f - ( cg.time - p->shotTime ) / RS_PISTOL_KICK );
	RS_PistolLine( cent->lerpOrigin, view, angles, start, dir );
	VectorSubtract( start, cent->lerpOrigin, start );
	AnglesToAxis( cent->turAngles, body );
	RsToBody( body, start, s );
	RsToBody( body, dir, d );

	CG_RsPistolPoint( point );
	f = p->frac * p->frac * ( 3.0f - 2.0f * p->frac );
	if ( !RsBend( p, cent, ci, s, d, point, f, body ) )
		RsUnbend( p, cent->ghoul2 );
	else
		p->drawTime = cg.time;
}

/*
A pistola, depois do corpo: na mão ou no coldre.
*/
void CG_RsPistolDraw( centity_t *cent, clientInfo_t *ci, const refEntity_t *body ) {
	const rsPistol_t *p;

	if ( cent->currentState.number >= MAX_CLIENTS || ( body->renderfx & RF_THIRD_PERSON ) )
		return;
	p = &rsPistol[cent->currentState.number];
	if ( p->frac >= RS_PISTOL_GRAB && p->drawTime == cg.time )
		CG_RsDrawPistolAt( p->origin, p->axis[0], p->axis[2], cent->modelScale[0] ? cent->modelScale[0] : 1.0f, body );
	if ( cg.time - p->shotTime >= 0 && cg.time - p->shotTime < 50 )
		trap->R_AddLightToScene( p->muzzle, 200, cg_weapons[WP_BRYAR_PISTOL].flashDlightColor[0], cg_weapons[WP_BRYAR_PISTOL].flashDlightColor[1], cg_weapons[WP_BRYAR_PISTOL].flashDlightColor[2] );
}

// EV_RS_PISTOL: clarão na boca do cano e o som da pistola
void CG_RsPistolFire( centity_t *cent ) {
	const int			num = cent->currentState.number;
	const weaponInfo_t	*wi = &cg_weapons[WP_BRYAR_PISTOL];
	rsPistol_t			*p;

	if ( num < 0 || num >= MAX_CLIENTS )
		return;
	p = &rsPistol[num];
	CG_RegisterWeapon( WP_BRYAR_PISTOL );
	if ( wi->flashSound[0] )
		trap->S_StartSound( NULL, num, CHAN_WEAPON, wi->flashSound[0] );
	if ( p->frac > 0.0f && cg.time - p->drawTime < 200 && wi->muzzleEffect )
		trap->FX_PlayEffectID( wi->muzzleEffect, p->muzzle, p->axis[0], -1, -1, qfalse );
	p->shotTime = cg.time;
}

void CG_RsPistolReset( void ) {
	memset( rsPistol, 0, sizeof( rsPistol ) );
}
