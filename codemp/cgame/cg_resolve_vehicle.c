/*
===========================================================================
RESOLVE 1.3.3 — HUD dos veículos

  - Speeder e montaria: você continua exposto, então a sua vida fica no canto da
    esquerda e o veículo vai para a direita.
  - Nave e andador: no lugar da sua vida, casco, escudo e, nas naves, o dano de
    cada lado.
  - Velocidade no centro, na mesma barra em lâminas da Postura, com o turbo.
  - Radar, alvo, trava, ponto de antecipação e alarme de míssil com direção.

O desenho do veículo é o próprio modelo do jogo, ao vivo (rs_hudVehicle 1): o
mesmo ghoul2 que está no mapa, com as mesmas peças arrancadas e a mesma
animação, numa cena à parte. Como cada modelo tem um tamanho, o
enquadramento é medido no próprio modelo, com raios, uma vez por mapa.
rs_hudVehicle 2 usa os desenhos de speeder e nave do Resolve.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"
#include "game/bg_vehicles.h"
#include "ghoul2/G2.h"
#include "ui/rs_draw.h"
#include "ui/rs_icons.h"

#define VH_L( pt, en )	( CG_RsPT() ? ( pt ) : ( en ) )

qboolean CG_WorldCoordToScreenCoordFloat( vec3_t worldCoord, float *x, float *y );
float CG_RadiusForCent( centity_t *cent );		// cg_players.c

extern int cg_vehicleAmmoWarning, cg_vehicleAmmoWarningTime;

typedef enum { SIDE_FRONT, SIDE_RIGHT, SIDE_BACK, SIDE_LEFT, SIDE_NUM } vhSide_t;	// sentido do relógio, a partir da frente

static struct {
	int		vehicle;			// em qual estou, para zerar o que segue
	float	hullGhost, speed;
	int		lastHull, hitTime, lastTime;
	qboolean linked;
	// o míssil mais perto que vem para mim, achado pelo radar
	int		missileTime;
	float	missileDist, missileAngle;
} vh;

static Vehicle_t *VH_Mine( centity_t **cent ) {
	const int num = cg.predictedPlayerState.m_iVehicleNum;

	if ( num <= 0 || num >= ENTITYNUM_WORLD || !cg_entities[num].m_pVehicle || !cg_entities[num].m_pVehicle->m_pVehicleInfo )
		return NULL;
	if ( cent )
		*cent = &cg_entities[num];
	return cg_entities[num].m_pVehicle;
}

static void VH_View( rsdAlign_t ax, rsdAlign_t ay ) {
	RSD_Screen( cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, qfalse );
	RSD_View( ax, ay, Com_Clamp( 0.25f, 4.0f, rs_hudScale.value ), 0.0f, 0.0f );
}

// 12 345
static const char *VH_Number( int n ) {
	static char	buf[4][16];
	static int	at;
	char		*b = buf[at++ & 3];

	if ( n >= 1000 )
		Com_sprintf( b, 16, "%d %03d", n / 1000, n % 1000 );
	else
		Com_sprintf( b, 16, "%d", n );
	return b;
}

/*
===========================================================================
Modelo ao vivo
===========================================================================
*/

typedef struct {
	const vehicleInfo_t	*info;
	int					step;			// raios já lançados; VH_RAYS * 2 = pronto
	float				box[4], next[4];	// esquerda, direita, embaixo, em cima, no plano de quem olha
} vhFrame_t;

#define VH_GRID		17
#define VH_RAYS		( VH_GRID * VH_GRID )
#define VH_PERFRAME	24
#define VH_MAXFRAMES 24

static vhFrame_t	vhFrames[VH_MAXFRAMES];

void CG_RsVehicleReset( void ) {
	memset( vhFrames, 0, sizeof( vhFrames ) );
	memset( &vh, 0, sizeof( vh ) );
}

// de onde se olha: três quartos, de cima. Naves quase de cima, para ver as asas
static void VH_Pose( vehicleType_t type, vec3_t angles ) {
	VectorClear( angles );
	switch ( type ) {
	case VH_FIGHTER:	VectorSet( angles, -48.0f, 90.0f, 0.0f ); break;	// a frente para cima
	case VH_WALKER:		VectorSet( angles, -8.0f, 152.0f, 0.0f ); break;
	case VH_ANIMAL:		VectorSet( angles, -8.0f, 122.0f, 0.0f ); break;
	default:			VectorSet( angles, -20.0f, 128.0f, 0.0f ); break;
	}
}

// eixos do modelo no espaço da cena: a câmera olha para +X, com Y para a esquerda e Z para cima
static void VH_Axes( vehicleType_t type, vec3_t axis[3] ) {
	vec3_t	angles, yaw = { 0, 0, 0 };
	matrix3_t	turn, tilt;

	VH_Pose( type, angles );
	yaw[YAW] = angles[YAW];
	AnglesToAxis( yaw, turn );
	// a inclinação é a da câmera, e não a do modelo: gira em torno do Y da cena
	yaw[YAW] = 0.0f;
	yaw[PITCH] = angles[PITCH];
	AnglesToAxis( yaw, tilt );
	MatrixMultiply( turn, tilt, axis );
}

// mede mais um pouco da silhueta; devolve qtrue quando já dá para enquadrar
static qboolean VH_Measure( vhFrame_t *f, centity_t *cent, vec3_t axis[3], float radius ) {
	int n;

	if ( !f->step ) {
		f->box[0] = f->box[2] = -radius;
		f->box[1] = f->box[3] = radius;
	}
	for ( n = 0; n < VH_PERFRAME && f->step < VH_RAYS * 2; n++, f->step++ ) {
		const int			i = f->step % VH_RAYS;
		static CollisionRecord_t	hits[MAX_G2_COLLISIONS];
		vec3_t				start, end, from, to, angles = { 0, 0, 0 }, origin = { 0, 0, 0 }, scale;
		float				y, z;
		int					k;

		if ( !i ) {
			f->next[0] = f->next[2] = 99999.0f;
			f->next[1] = f->next[3] = -99999.0f;
		}
		y = f->box[0] + ( f->box[1] - f->box[0] ) * ( i % VH_GRID ) / ( VH_GRID - 1.0f );
		z = f->box[2] + ( f->box[3] - f->box[2] ) * ( i / VH_GRID ) / ( VH_GRID - 1.0f );
		VectorSet( start, -radius * 2.0f, y, z );
		VectorSet( end, radius * 2.0f, y, z );
		for ( k = 0; k < 3; k++ ) {		// da cena para o modelo
			from[k] = DotProduct( start, axis[k] );
			to[k] = DotProduct( end, axis[k] );
		}
		VectorSet( scale, 1.0f, 1.0f, 1.0f );
		if ( cent->currentState.iModelScale )
			VectorSet( scale, cent->currentState.iModelScale / 100.0f, cent->currentState.iModelScale / 100.0f, cent->currentState.iModelScale / 100.0f );
		for ( k = 0; k < MAX_G2_COLLISIONS; k++ )
			hits[k].mEntityNum = -1;
		trap->G2API_CollisionDetect( hits, cent->ghoul2, angles, origin, cg.time, cent->currentState.number, from, to, scale, 0, 0, 0.0f );
		if ( hits[0].mEntityNum >= 0 ) {
			if ( y < f->next[0] ) f->next[0] = y;
			if ( y > f->next[1] ) f->next[1] = y;
			if ( z < f->next[2] ) f->next[2] = z;
			if ( z > f->next[3] ) f->next[3] = z;
		}
		if ( i == VH_RAYS - 1 ) {
			if ( f->next[1] >= f->next[0] ) {	// achou: folga de um quadrado para cada lado
				const float gy = ( f->box[1] - f->box[0] ) / ( VH_GRID - 1.0f ), gz = ( f->box[3] - f->box[2] ) / ( VH_GRID - 1.0f );

				VectorCopy4( f->next, f->box );
				f->box[0] -= gy; f->box[1] += gy; f->box[2] -= gz; f->box[3] += gz;
			} else {		// nenhum raio acertou: fica com o raio do modelo
				f->box[0] = f->box[2] = -radius * 0.6f;
				f->box[1] = f->box[3] = radius * 0.6f;
				f->step = VH_RAYS * 2;
				break;
			}
		}
	}
	return f->step >= VH_RAYS ? qtrue : qfalse;
}

/*
O modelo num quadrado de lado "size" em volta de cx, cy (medidas da HUD). Devolve
qfalse enquanto mede o enquadramento ou se não há modelo.
*/
static qboolean VH_DrawModel( centity_t *cent, float cx, float cy, float size ) {
	const vehicleInfo_t	*info = cent->m_pVehicle->m_pVehicleInfo;
	const float			radius = CG_RadiusForCent( cent ) > 32.0f ? CG_RadiusForCent( cent ) : 100.0f;
	const float			half = tanf( DEG2RAD( 10.0f ) );	// lente longa: pouca perspectiva
	refdef_t			refdef;
	refEntity_t			ent;
	vhFrame_t			*f = NULL;
	vec3_t				light;
	float				x0 = cx - size * 0.5f, y0 = cy - size * 0.5f, x1 = cx + size * 0.5f, y1 = cy + size * 0.5f, reach, dist;
	int					i;

	if ( !cent->ghoul2 || !trap->G2_HaveWeGhoul2Models( cent->ghoul2 ) )
		return qfalse;
	for ( i = 0; i < VH_MAXFRAMES && !f; i++ )
		if ( vhFrames[i].info == info || !vhFrames[i].info )
			f = &vhFrames[i];
	if ( !f )
		return qfalse;
	f->info = info;

	memset( &ent, 0, sizeof( ent ) );
	VH_Axes( info->type, ent.axis );
	if ( !VH_Measure( f, cent, ent.axis, radius ) )
		return qfalse;

	reach = ( f->box[1] - f->box[0] > f->box[3] - f->box[2] ? f->box[1] - f->box[0] : f->box[3] - f->box[2] ) * 0.5f;
	dist = reach / half + radius * 0.5f;
	VectorSet( ent.origin, dist, -( f->box[0] + f->box[1] ) * 0.5f, -( f->box[2] + f->box[3] ) * 0.5f );
	VectorCopy( ent.origin, ent.lightingOrigin );
	VectorCopy( ent.origin, ent.oldorigin );
	ent.ghoul2 = cent->ghoul2;
	ent.radius = radius;
	if ( cent->currentState.iModelScale ) {
		const float s = cent->currentState.iModelScale / 100.0f;
		VectorSet( ent.modelScale, s, s, s );
	}
	ent.renderfx = RF_NOSHADOW | RF_LIGHTING_ORIGIN;
	for ( i = 0; i < 4; i++ )
		ent.shaderRGBA[i] = 255;

	memset( &refdef, 0, sizeof( refdef ) );
	RSD_ToScreen( &x0, &y0 );
	RSD_ToScreen( &x1, &y1 );
	refdef.x = (int)( x0 + 0.5f );
	refdef.y = (int)( y0 + 0.5f );
	refdef.width = (int)( x1 - x0 + 0.5f );
	refdef.height = (int)( y1 - y0 + 0.5f );
	if ( refdef.width < 8 || refdef.height < 8 || refdef.x < 0 || refdef.y < 0 || refdef.x + refdef.width > cgs.glconfig.vidWidth || refdef.y + refdef.height > cgs.glconfig.vidHeight )
		return qfalse;
	refdef.fov_x = refdef.fov_y = 20.0f;
	refdef.rdflags = RDF_NOWORLDMODEL;
	refdef.time = cg.time;
	AxisClear( refdef.viewaxis );

	trap->R_ClearScene();
	trap->R_AddRefEntityToScene( &ent );
	// luz forte de um lado só, e um fio ciano do outro
	VectorSet( light, ent.origin[0] - radius * 1.6f, ent.origin[1] + radius * 1.5f, ent.origin[2] + radius * 1.7f );
	trap->R_AddLightToScene( light, radius * 5.0f, 1.0f, 0.97f, 0.9f );
	VectorSet( light, ent.origin[0] + radius * 0.8f, ent.origin[1] - radius * 1.9f, ent.origin[2] + radius * 0.3f );
	trap->R_AddLightToScene( light, radius * 2.0f, 0.25f, 0.88f, 1.0f );
	trap->R_RenderScene( &refdef );
	return qtrue;
}

// 0 inteiro, 1 leve, 2 grave, 3 perdido
static int VH_Damage( int bits, int light, int heavy ) {
	const int l = ( bits >> light ) & 1, h = ( bits >> heavy ) & 1;
	return h ? ( l ? 3 : 2 ) : l;
}

static void VH_Sides( int bits, int side[SIDE_NUM] ) {
	side[SIDE_FRONT] = VH_Damage( bits, SHIPSURF_DAMAGE_FRONT_LIGHT, SHIPSURF_DAMAGE_FRONT_HEAVY );
	side[SIDE_BACK] = VH_Damage( bits, SHIPSURF_DAMAGE_BACK_LIGHT, SHIPSURF_DAMAGE_BACK_HEAVY );
	side[SIDE_LEFT] = VH_Damage( bits, SHIPSURF_DAMAGE_LEFT_LIGHT, SHIPSURF_DAMAGE_LEFT_HEAVY );
	side[SIDE_RIGHT] = VH_Damage( bits, SHIPSURF_DAMAGE_RIGHT_LIGHT, SHIPSURF_DAMAGE_RIGHT_HEAVY );
}

static const float *VH_SideColor( int damage, float *alpha ) {
	*alpha = damage == 3 ? 0.18f : 1.0f;
	return damage == 1 ? rsdAmber : damage == 2 ? rsdRed : rsdWhite;
}

// desenho do Resolve, em cinco partes pintadas pelo dano
static qboolean VH_DrawIcon( const vehicleInfo_t *info, float cx, float cy, float size, const int side[SIDE_NUM] ) {
	static const char	*parts[SIDE_NUM] = { "gfx/rs/veh_ship_front", "gfx/rs/veh_ship_right", "gfx/rs/veh_ship_back", "gfx/rs/veh_ship_left" };
	const float			x = cx - size * 0.5f, y = cy - size * 0.5f;
	float				a;
	int					i;

	if ( info->type == VH_SPEEDER ) {
		RSD_Pic( x, y, size, size, trap->R_RegisterShaderNoMip( "gfx/rs/veh_speeder" ), colorWhite, 1.0f );
		return qtrue;
	}
	if ( info->type != VH_FIGHTER )
		return qfalse;
	RSD_Pic( x, y, size, size, trap->R_RegisterShaderNoMip( "gfx/rs/veh_ship_core" ), colorWhite, 1.0f );
	for ( i = 0; i < SIDE_NUM; i++ ) {
		const float *c = side ? VH_SideColor( side[i], &a ) : colorWhite;
		RSD_Pic( x, y, size, size, trap->R_RegisterShaderNoMip( parts[i] ), side && side[i] ? c : colorWhite, side ? a : 1.0f );
	}
	return qtrue;
}

static void VH_Picture( centity_t *cent, float cx, float cy, float size, const int side[SIDE_NUM] ) {
	if ( rs_hudVehicle.integer == 1 && VH_DrawModel( cent, cx, cy, size ) )
		return;
	if ( rs_hudVehicle.integer )
		VH_DrawIcon( cent->m_pVehicle->m_pVehicleInfo, cx, cy, size, side );
}

/*
===========================================================================
Peças
===========================================================================
*/

// silhueta com os quatro lados: dano por dentro, escudo por fora, e de onde veio o golpe
static void VH_HullMap( centity_t *cent, float cx, float cy, float r, float shield, int bits, qboolean sides ) {
	const float	q = (float)M_PI * 0.25f;
	int			side[SIDE_NUM], i;

	VH_Sides( bits, side );
	RSD_Disc( cx, cy, r, rsdInk, 0.55f );
	VH_Picture( cent, cx, cy, r * 1.62f, sides ? side : NULL );
	for ( i = 0; i < SIDE_NUM; i++ ) {
		const float	mid = i * (float)M_PI * 0.5f, h = ( q - 0.05f );
		float		a;

		RSD_Arc( cx, cy, r, mid - h, mid + h, 2.0f, rsdWhite, 0.2f );
		if ( shield > 0.0f )
			RSD_Arc( cx, cy, r, mid - h * shield, mid + h * shield, 4.0f, rsdCyan, 1.0f );
		if ( sides ) {
			const float *c = VH_SideColor( side[i], &a );
			RSD_Arc( cx, cy, r - 9.0f, mid - h * 0.92f, mid + h * 0.92f, side[i] ? 6.0f : 2.5f, c, side[i] ? a * ( side[i] == 2 ? 0.75f + 0.25f * sinf( cg.time * 0.01f ) : 1.0f ) : 0.35f );
		}
	}
	if ( cent->damageTime > cg.time ) {
		const float left = Com_Clamp( 0.0f, 1.0f, ( cent->damageTime - cg.time ) / 2000.0f );
		const float at = -DEG2RAD( AngleSubtract( cent->damageAngles[YAW], cent->lerpAngles[YAW] ) );
		RSD_Arc( cx, cy, r + 9.0f, at - 0.42f, at + 0.42f, 5.0f, rsdRed, left );
	}
}

static float VH_HullFrac( const Vehicle_t *v ) {
	const int max = v->m_pVehicleInfo->armor > 0 ? v->m_pVehicleInfo->armor : 1;
	return Com_Clamp( 0.0f, 1.0f, (float)cg.predictedVehicleState.stats[STAT_HEALTH] / max );
}

static float VH_ShieldFrac( const Vehicle_t *v ) {
	return v->m_pVehicleInfo->shields > 0 ? Com_Clamp( 0.0f, 1.0f, (float)cg.predictedVehicleState.stats[STAT_ARMOR] / v->m_pVehicleInfo->shields ) : 0.0f;
}

// velocidade nas duas lâminas do centro, e o turbo
static void VH_Speed( const Vehicle_t *v ) {
	const vehicleInfo_t	*info = v->m_pVehicleInfo;
	const qboolean		turbo = ( info->turboSpeed > 0.0f && info->turboRecharge > 0 ) ? qtrue : qfalse, on = ( turbo && cg.time < v->m_iTurboTime ) ? qtrue : qfalse;
	const qboolean		animal = info->type == VH_ANIMAL ? qtrue : qfalse;
	const float			top = info->turboSpeed > info->speedMax ? info->turboSpeed : info->speedMax > 1.0f ? info->speedMax : 1.0f;
	const float			*c = on ? rsdAmber : rsdCyan, y = 996.0f;
	const float			dt = Com_Clamp( 0.0f, 0.2f, ( cg.time - vh.lastTime ) * 0.001f ), now = fabsf( cg.predictedVehicleState.speed );
	float				frac, ready;
	const char			*text;
	char				num[16];
	int					s, i;

	vh.speed += ( now - vh.speed ) * ( dt * 12.0f > 1.0f ? 1.0f : dt * 12.0f );
	frac = Com_Clamp( 0.0f, 1.0f, vh.speed / top );
	VH_View( RSD_MID, RSD_RIGHT );
	RSD_Veil( 960.0f, 1030.0f, 420.0f, 130.0f, 0.58f );
	CG_RsWings( 960.0f, y, frac, c );
	for ( s = -1; s <= 1; s += 2 )
		for ( i = 1; i < 4; i++ ) {
			const float x = 960.0f + s * ( 17.0f + 207.0f * i * 0.25f );
			RSD_Line( x, y - 1.0f, x + s * 12.0f, y + 13.0f, 2.0f, rsdInk, 0.7f );
		}
	Com_sprintf( num, sizeof( num ), "%d", (int)( vh.speed + 0.5f ) );
	RSD_Text( RSF_BOLD, 48.0f, 960.0f, y - 24.0f, RSD_MID, 0.0f, on ? rsdAmber : rsdWhite, 1.0f, RSD_SHADOW, num );
	RSD_Text( RSF_CAPS, 15.0f, 960.0f + RSD_TextWidth( RSF_BOLD, 48.0f, 0.0f, 0, num ) * 0.5f + 12.0f, y - 24.0f, RSD_LEFT, 0.12f, rsdWhite, 0.75f, RSD_SHADOW, VH_L( "VEL", "SPD" ) );
	if ( !turbo )
		return;
	ready = on ? Com_Clamp( 0.0f, 1.0f, (float)( v->m_iTurboTime - cg.time ) / ( info->turboDuration > 0 ? info->turboDuration : 1 ) )
		: Com_Clamp( 0.0f, 1.0f, (float)( cg.time - v->m_iTurboTime ) / info->turboRecharge );
	RSD_Rect( 810.0f, y + 26.0f, 300.0f, 3.0f, rsdInk, 0.75f );
	RSD_Rect( 960.0f - 150.0f * ready, y + 26.0f, 300.0f * ready, 3.0f, on ? rsdAmber : ready >= 1.0f ? rsdWhite : rsdRed, 1.0f );
	if ( on )
		text = animal ? VH_L( "DISPARADA", "GALLOP" ) : "TURBO";
	else if ( ready >= 1.0f )
		text = animal ? VH_L( "FÔLEGO PRONTO", "BREATH READY" ) : VH_L( "TURBO PRONTO", "TURBO READY" );
	else
		text = va( "%s %d%%", animal ? VH_L( "FÔLEGO", "BREATH" ) : "TURBO", (int)( ready * 100.0f ) );
	RSD_Text( RSF_CAPS, 17.0f, 960.0f, y + 54.0f, RSD_MID, 0.14f, on ? rsdAmber : rsdWhite, on || ready >= 1.0f ? 1.0f : 0.75f, RSD_SHADOW, text );
}

static const char *VH_WeaponName( const vehWeaponInfo_t *w ) {
	if ( w->fHoming > 0.0f || w->iLockOnTime > 0 )
		return VH_L( "MÍSSEIS", "MISSILES" );
	if ( w->bIonWeapon )
		return VH_L( "ÍONS", "ION CANNONS" );
	if ( w->bHasGravity )
		return VH_L( "BOMBAS", "BOMBS" );
	if ( w->name && ( Q_stristr( w->name, "laser" ) || Q_stristr( w->name, "wing" ) || Q_stristr( w->name, "tie" ) ) )
		return "LASERS";
	return VH_L( "CANHÕES", "CANNONS" );
}

static void VH_Weapon( const Vehicle_t *v, int slot, float y ) {
	const vehicleInfo_t		*info = v->m_pVehicleInfo;
	const int				id = info->weapon[slot].ID;
	const vehWeaponInfo_t	*w = &g_vehWeaponInfo[id];
	const int				per = w->iAmmoPerShot > 0 ? w->iAmmoPerShot : 1, max = info->weapon[slot].ammoMax, ammo = cg.predictedVehicleState.ammo[slot];
	const qboolean			empty = ( cg_vehicleAmmoWarningTime > cg.time && cg_vehicleAmmoWarning == slot ) ? qtrue : qfalse;
	const float				rx = 1876.0f, frac = max > 0 ? Com_Clamp( 0.0f, 1.0f, (float)ammo / max ) : 1.0f;
	const float				*c = empty || ( max > 0 && ammo < per ) ? rsdRed : slot ? rsdWhite : rsdCyan;
	const qboolean			always = info->weapon[slot].linkable == 2 ? qtrue : qfalse, linked = ( always || cg.predictedVehicleState.vehWeaponsLinked ) ? qtrue : qfalse;
	int						i;

	RSD_Text( RSF_BOLD, 18.0f, rx, y, RSD_RIGHT, 0.08f, c, empty ? 0.5f + 0.5f * sinf( cg.time * 0.02f ) : slot ? 0.9f : 1.0f, RSD_SHADOW, VH_WeaponName( w ) );
	if ( max > 0 && max / per <= 10 ) {		// poucos tiros: um losango para cada um
		const int have = ammo / per, all = max / per;

		for ( i = 0; i < all; i++ ) {
			if ( i < have )
				RSD_Dia( rx - 9.0f - i * 24.0f, y + 18.0f, 7.5f, 10.5f, rsdWhite, 1.0f );
			else
				RSD_DiaLine( rx - 9.0f - i * 24.0f, y + 18.0f, 7.0f, 10.0f, 1.4f, rsdWhite, 0.35f );
		}
		RSD_Text( RSF_BOLD, 30.0f, rx - 20.0f - all * 24.0f, y + 28.0f, RSD_RIGHT, 0.0f, have ? rsdWhite : rsdRed, 1.0f, RSD_SHADOW, va( "%d", have ) );
		return;
	}
	CG_RsSegments( rx - 236.0f, y + 12.0f, 236.0f, 9.0f, 6.0f, 4.0f, 10, frac, frac < 0.15f || empty ? rsdRed : rsdCyan, 0.6f );
	if ( info->weapon[slot].linkable ) {	// dois losangos juntos: os canhões atiram ao mesmo tempo
		const float x = rx - 262.0f;
		if ( linked ) {
			RSD_Dia( x - 7.0f, y + 16.0f, 6.0f, 8.0f, rsdCyan, 1.0f );
			RSD_Dia( x + 5.0f, y + 16.0f, 6.0f, 8.0f, rsdCyan, 1.0f );
		} else {
			RSD_DiaLine( x - 9.0f, y + 16.0f, 6.0f, 8.0f, 1.4f, rsdWhite, 0.6f );
			RSD_Dia( x + 7.0f, y + 16.0f, 6.0f, 8.0f, rsdCyan, 1.0f );
		}
	}
}

static const char *VH_Name( const vehicleInfo_t *info ) {
	static const struct { const char *part, *pt, *en; } names[] = {
		{ "atst", "AT-ST", "AT-ST" }, { "at-st", "AT-ST", "AT-ST" }, { "tauntaun", "TAUNTAUN", "TAUNTAUN" }, { "rancor", "RANCOR", "RANCOR" }, { "x-wing", "X-WING", "X-WING" }, { "xwing", "X-WING", "X-WING" },
		{ "y-wing", "Y-WING", "Y-WING" }, { "a-wing", "A-WING", "A-WING" }, { "tie-bomber", "TIE BOMBER", "TIE BOMBER" }, { "tie-int", "TIE INTERCEPTOR", "TIE INTERCEPTOR" },
		{ "tie", "TIE FIGHTER", "TIE FIGHTER" }, { "lambda", "LAMBDA", "LAMBDA" }, { "yt-1300", "YT-1300", "YT-1300" }, { "falcon", "YT-1300", "YT-1300" }, { "z-95", "Z-95", "Z-95" }, { "swoop", "SWOOP", "SWOOP" },
	};
	size_t i;

	if ( info->name )
		for ( i = 0; i < ARRAY_LEN( names ); i++ )
			if ( Q_stristr( info->name, names[i].part ) )
				return VH_L( names[i].pt, names[i].en );
	switch ( info->type ) {
	case VH_FIGHTER:	return VH_L( "NAVE", "SHIP" );
	case VH_WALKER:		return VH_L( "ANDADOR", "WALKER" );
	case VH_ANIMAL:		return VH_L( "MONTARIA", "MOUNT" );
	default:			return "SPEEDER";
	}
}

// casco e escudo à direita: espelho do canto da vida
static void VH_RightBars( centity_t *cent, const Vehicle_t *v, float weaponsY ) {
	const float	hull = VH_HullFrac( v ), shield = VH_ShieldFrac( v ), rx = 1876.0f, w = 300.0f, y = weaponsY - 68.0f;
	const float	*c = hull <= 0.25f ? rsdRed : rsdWhite, ghost = vh.hullGhost;
	char		buf[16];
	float		x = rx - w - 14.0f;

	if ( rs_hudVehicle.integer ) {
		RSD_Plate( rx - 90.0f, y - 98.0f, 150.0f, 104.0f, 0.62f );
		VH_Picture( cent, rx - 90.0f, y - 112.0f, 156.0f, NULL );
	}
	RSD_Text( RSF_BOLD, 20.0f, rx, y - 10.0f, RSD_RIGHT, 0.1f, rsdWhite, 1.0f, RSD_SHADOW, VH_Name( v->m_pVehicleInfo ) );
	CG_RsBar( rx - w, y + 4.0f, w, 20.0f, hull, ghost, c, hull <= 0.25f ? rsdWhite : rsdRed, 4, 1.0f, qtrue );
	Com_sprintf( buf, sizeof( buf ), "%d", (int)( hull * 100.0f + 0.5f ) );
	RSD_Text( RSF_BOLD, 34.0f, x, y + 27.0f, RSD_RIGHT, 0.0f, c, 1.0f, RSD_SHADOW, buf );
	if ( shield > 0.0f ) {
		x -= RSD_TextWidth( RSF_BOLD, 34.0f, 0.0f, 0, buf ) + 10.0f;
		RSD_Para( rx - ( w - 4.0f ) * shield, y + 28.0f, ( w - 4.0f ) * shield, 4.0f, -3.0f, rsdCyan, 0.95f );
		RSD_Text( RSF_MONO, 18.0f, x, y + 27.0f, RSD_RIGHT, 0.0f, rsdCyan, 1.0f, RSD_SHADOW, va( "+%d", (int)( shield * 100.0f + 0.5f ) ) );
	}
}

// naves e andadores: no lugar da vida do piloto
static void VH_LeftPanel( centity_t *cent, const Vehicle_t *v ) {
	static const char *const	pt[SIDE_NUM] = { "Frente", "Direita", "Traseira", "Esquerda" }, *const en[SIDE_NUM] = { "Front", "Right", "Back", "Left" };
	const qboolean				ship = v->m_pVehicleInfo->type == VH_FIGHTER ? qtrue : qfalse;
	const float					hull = VH_HullFrac( v ), shield = VH_ShieldFrac( v ), x = 300.0f;
	const float					*c = hull <= 0.25f ? rsdRed : rsdWhite;
	int							side[SIDE_NUM], i, worst = -1;

	VH_View( RSD_LEFT, RSD_RIGHT );
	RSD_Veil( 260.0f, 1000.0f, 640.0f, 240.0f, 0.72f );
	VH_HullMap( cent, 168.0f, 930.0f, 104.0f, shield, cg.predictedVehicleState.brokenLimbs, ship );
	RSD_Text( RSF_CAPS, 16.0f, x, 896.0f, RSD_LEFT, 0.14f, rsdWhite, 0.8f, RSD_SHADOW, VH_L( "CASCO", "HULL" ) );
	CG_RsBar( x, 908.0f, 250.0f, 18.0f, hull, vh.hullGhost, c, hull <= 0.25f ? rsdWhite : rsdRed, 4, 1.0f, qfalse );
	RSD_Text( RSF_BOLD, 32.0f, x + 264.0f, 928.0f, RSD_LEFT, 0.0f, c, 1.0f, RSD_SHADOW, va( "%d", (int)( hull * 100.0f + 0.5f ) ) );
	if ( v->m_pVehicleInfo->shields > 0 ) {
		RSD_Text( RSF_CAPS, 16.0f, x, 964.0f, RSD_LEFT, 0.14f, rsdWhite, 0.8f, RSD_SHADOW, VH_L( "ESCUDO", "SHIELD" ) );
		CG_RsSegments( x, 976.0f, 250.0f, 11.0f, 8.0f, 4.0f, 5, shield, rsdCyan, 0.6f );
		RSD_Text( RSF_MONO, 22.0f, x + 264.0f, 990.0f, RSD_LEFT, 0.0f, rsdCyan, 1.0f, RSD_SHADOW, va( "%d", (int)( shield * 100.0f + 0.5f ) ) );
	}
	if ( !ship )
		return;
	VH_Sides( cg.predictedVehicleState.brokenLimbs, side );
	for ( i = 0; i < SIDE_NUM; i++ )
		if ( side[i] && ( worst < 0 || side[i] > side[worst] ) )
			worst = i;
	if ( worst >= 0 )
		RSD_Text( RSF_TEXTB, 17.0f, x, 1026.0f, RSD_LEFT, 0.0f, side[worst] == 1 ? rsdAmber : rsdRed, 1.0f, RSD_SHADOW,
			va( "%s: %s", VH_L( pt[worst], en[worst] ), side[worst] == 1 ? VH_L( "dano leve", "light damage" ) : side[worst] == 2 ? VH_L( "dano grave", "heavy damage" ) : VH_L( "perdida", "lost" ) ) );
}

/*
No lugar de CG_DrawVehicleHud. Devolve qtrue se a vida do jogador ainda deve
aparecer (ele está exposto) e *mine = qtrue se o canto direito já é do veículo.
*/
qboolean CG_RsVehicleHUD( qboolean *mine ) {
	centity_t		*cent = NULL;
	Vehicle_t		*v = VH_Mine( &cent );
	const vehicleInfo_t	*info;
	int				i, hull, weapons = 0;
	float			y;
	qboolean		linked, inside;

	*mine = qfalse;
	if ( !v || !cg.snap )
		return qtrue;
	info = v->m_pVehicleInfo;
	*mine = qtrue;
	inside = ( info->hideRider || info->type == VH_WALKER || info->type == VH_FIGHTER ) ? qtrue : qfalse;

	hull = cg.predictedVehicleState.stats[STAT_HEALTH];
	if ( vh.vehicle != cent->currentState.number || cg.time - vh.lastTime > 1000 || cg.time < vh.lastTime ) {
		vh.vehicle = cent->currentState.number;
		vh.hullGhost = VH_HullFrac( v );
		vh.speed = fabsf( cg.predictedVehicleState.speed );
		vh.lastHull = hull;
		vh.linked = cg.predictedVehicleState.vehWeaponsLinked;
	}
	if ( hull < vh.lastHull )
		vh.hitTime = cg.time;
	vh.lastHull = hull;
	if ( vh.hullGhost < VH_HullFrac( v ) )
		vh.hullGhost = VH_HullFrac( v );
	else if ( cg.time - vh.hitTime > 400 )
		vh.hullGhost = vh.hullGhost - ( cg.time - vh.lastTime ) * 0.0006f > VH_HullFrac( v ) ? vh.hullGhost - ( cg.time - vh.lastTime ) * 0.0006f : VH_HullFrac( v );

	VH_Speed( v );
	if ( inside )
		VH_LeftPanel( cent, v );

	// ligar os canhões faz um som, como no JKA
	linked = cg.predictedVehicleState.vehWeaponsLinked ? qtrue : qfalse;
	if ( linked != vh.linked ) {
		vh.linked = linked;
		trap->S_StartSound( NULL, cg.predictedPlayerState.clientNum, CHAN_LOCAL, trap->S_RegisterSound( "sound/vehicles/common/linkweaps.wav" ) );
	}
	for ( i = 0; i < MAX_VEHICLE_WEAPONS; i++ )
		if ( info->weapon[i].ID > VEH_WEAPON_BASE && info->weapon[i].ID < MAX_VEH_WEAPONS )
			weapons++;
	VH_View( RSD_RIGHT, RSD_RIGHT );
	RSD_Veil( 1790.0f, 1030.0f, 560.0f, 250.0f, 0.72f );
	y = 1034.0f - ( weapons > 1 ? ( weapons - 1 ) * 60.0f : 0.0f );
	if ( inside )
		RSD_Text( RSF_BOLD, 20.0f, 1876.0f, y - 44.0f, RSD_RIGHT, 0.1f, rsdWhite, 1.0f, RSD_SHADOW, VH_Name( info ) );
	else
		VH_RightBars( cent, v, weapons ? y : 1056.0f );
	VH_View( RSD_RIGHT, RSD_RIGHT );
	for ( i = 0; i < MAX_VEHICLE_WEAPONS; i++ ) {
		if ( info->weapon[i].ID <= VEH_WEAPON_BASE || info->weapon[i].ID >= MAX_VEH_WEAPONS )
			continue;
		VH_Weapon( v, i, y );
		y += 60.0f;
	}
	vh.lastTime = cg.time;
	return inside ? qfalse : qtrue;
}

// mira dos veículos, no lugar da imagem do .veh. x, y na tela virtual
qboolean CG_RsVehicleReticle( float x, float y, const vec4_t color ) {
	const float	r = 30.0f;
	int			i;

	if ( !VH_Mine( NULL ) )
		return qfalse;
	VH_View( RSD_MID, RSD_MID );
	RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
	RSD_FromVirtual( &x, &y );
	RSD_Zoom( x, y, Com_Clamp( 0.25f, 4.0f, rs_hudScale.value ) );
	for ( i = 0; i < 4; i++ ) {
		const float a = i * (float)M_PI * 0.5f + (float)M_PI * 0.25f;
		RSD_Arc( x, y, r, a - 0.42f, a + 0.42f, 5.5f, rsdBlack, 0.45f );
		RSD_Arc( x, y, r, a - 0.42f, a + 0.42f, 2.6f, color, 0.95f );
	}
	RSD_Disc( x, y, 3.0f, color, 1.0f );
	RSD_Line( x - r - 16.0f, y, x - r - 5.0f, y, 2.0f, color, 0.9f );
	RSD_Line( x + r + 5.0f, y, x + r + 16.0f, y, 2.0f, color, 0.9f );
	RSD_Line( x, y + r + 5.0f, x, y + r + 16.0f, 2.0f, color, 0.9f );
	return qtrue;
}

/*
===========================================================================
Alvos
===========================================================================
*/

static void VH_Bracket( float x, float y, float s, const vec4_t c, float alpha, float w ) {
	const float	len = s * 0.34f > 9.0f ? s * 0.34f : 9.0f;
	int			i, k;

	for ( k = 0; k < 2; k++ ) {
		const float *col = k ? c : rsdBlack, al = k ? alpha : alpha * 0.45f, t = k ? w : w + 2.4f;

		for ( i = 0; i < 4; i++ ) {
			const float a = i & 1 ? 1.0f : -1.0f, b = i & 2 ? 1.0f : -1.0f, cx = x + a * s, cy = y + b * s;

			RSD_Line( cx - a * len, cy, cx - a * 6.0f, cy, t, col, al );
			RSD_Line( cx - a * 6.0f, cy, cx, cy - b * 6.0f, t, col, al );
			RSD_Line( cx, cy - b * 6.0f, cx, cy - b * len, t, col, al );
		}
	}
}

// inimigo, aliado ou ninguém
static const float *VH_Relation( const centity_t *cent, qboolean *enemy, const char **name ) {
	const entityState_t	*es = &cent->currentState;
	const int			pilot = es->m_iVehicleNum - 1;

	*enemy = qfalse;
	*name = "";
	if ( es->m_iVehicleNum && pilot >= 0 && pilot < MAX_CLIENTS && cgs.clientinfo[pilot].infoValid ) {
		*name = cgs.clientinfo[pilot].name;
		if ( cgs.gametype >= GT_TEAM && cgs.clientinfo[pilot].team == cgs.clientinfo[cg.snap->ps.clientNum].team )
			return rsdCyan;
		*enemy = qtrue;
		return rsdRed;
	}
	if ( es->teamowner ) {
		if ( cgs.gametype >= GT_TEAM && es->teamowner == cg.predictedPlayerState.persistant[PERS_TEAM] )
			return rsdCyan;
		*enemy = qtrue;
		return rsdRed;
	}
	return rsdWhite;
}

// onde mirar para o tiro chegar junto com o alvo
static void VH_LeadPoint( const centity_t *cent, float x, float y ) {
	const Vehicle_t			*v = VH_Mine( NULL );
	const vehWeaponInfo_t	*w;
	vec3_t					diff, lead;
	float					lx, ly, eta;

	if ( !rs_hudLead.integer || !cg_drawVehLeadIndicator.integer || !v || v->m_pVehicleInfo->weapon[0].ID <= VEH_WEAPON_BASE || v->m_pVehicleInfo->weapon[0].ID >= MAX_VEH_WEAPONS
		|| VectorCompare( cent->currentState.pos.trDelta, vec3_origin ) )
		return;
	w = &g_vehWeaponInfo[v->m_pVehicleInfo->weapon[0].ID];
	if ( !w->bIsProjectile || w->bHasGravity || w->fHoming || w->fSpeed <= 0.0f )
		return;
	VectorSubtract( cent->lerpOrigin, cg.predictedVehicleState.origin, diff );
	eta = VectorLength( diff ) / w->fSpeed;
	VectorMA( cent->lerpOrigin, eta, cent->currentState.pos.trDelta, lead );
	if ( !CG_WorldCoordToScreenCoordFloat( lead, &lx, &ly ) )
		return;
	RSD_FromVirtual( &lx, &ly );
	RSD_Dash( x, y, lx, ly, 2.0f, 3.0f, 8.0f, rsdRed, 0.8f );
	RSD_DiaLine( lx, ly, 13.0f, 13.0f, 5.0f, rsdBlack, 0.45f );
	RSD_DiaLine( lx, ly, 13.0f, 13.0f, 2.4f, rsdRed, 1.0f );
	RSD_Disc( lx, ly, 2.6f, rsdRed, 1.0f );
}

static void VH_Target( centity_t *cent ) {
	const entityState_t	*es = &cent->currentState;
	const qboolean		aimed = ( cg.crosshairClientNum == es->number || ( es->m_iVehicleNum && cg.crosshairClientNum == es->m_iVehicleNum - 1 && cg.time - cg.crosshairVehTime < 1500 )
							|| cg.snap->ps.rocketLockIndex == es->number ) ? qtrue : qfalse;
	const float			dist = Distance( cent->lerpOrigin, cg.refdef.vieworg );
	const float			*c;
	const char			*name;
	qboolean			enemy;
	trace_t				tr;
	float				x, y, s;

	if ( !aimed ) {
		if ( dist < 2000.0f )	// perto se vê sem moldura
			return;
		CG_Trace( &tr, cg.refdef.vieworg, NULL, NULL, cent->lerpOrigin, -1, CONTENTS_OPAQUE );
		if ( tr.fraction < 1.0f )
			return;
	}
	if ( !CG_WorldCoordToScreenCoordFloat( cent->lerpOrigin, &x, &y ) )
		return;
	RSD_FromVirtual( &x, &y );
	c = VH_Relation( cent, &enemy, &name );
	s = Com_Clamp( 20.0f, 170.0f, CG_RadiusForCent( cent ) * 450.0f / ( dist > 1.0f ? dist : 1.0f ) );
	VH_Bracket( x, y, s, c, aimed ? 1.0f : 0.8f, aimed ? 2.6f : 2.0f );
	if ( !aimed ) {
		char line[96];
		Com_sprintf( line, sizeof( line ), "%s  %s", name, VH_Number( (int)dist ) );
		RSD_Text( RSF_TEXT, 16.0f, x, y + s + 22.0f, RSD_MID, 0.0f, rsdWhite, 0.9f, RSD_SHADOW | RSD_STRIP, name[0] ? line : VH_Number( (int)dist ) );
	} else {
		const float	side = x < 420.0f ? 1.0f : -1.0f, tx = x + side * ( ( cg.snap->ps.rocketLockIndex == es->number ? s * 1.55f : s ) + 20.0f );
		const rsdAlign_t	al = side > 0.0f ? RSD_LEFT : RSD_RIGHT;

		RSD_Text( RSF_TEXTB, 20.0f, tx, y - 8.0f, al, 0.0f, rsdWhite, 1.0f, RSD_SHADOW | RSD_COLORS, name[0] ? name : cent->m_pVehicle && cent->m_pVehicle->m_pVehicleInfo ? VH_Name( cent->m_pVehicle->m_pVehicleInfo ) : "" );
		RSD_Text( RSF_MONO, 17.0f, tx, y + 14.0f, al, 0.0f, rsdWhite, 0.85f, RSD_SHADOW, VH_Number( (int)dist ) );
		if ( es->maxhealth > 0 ) {
			const float bx = side > 0.0f ? tx : tx - 96.0f, hp = Com_Clamp( 0.0f, 1.0f, (float)es->health / es->maxhealth );
			RSD_Para( bx, y + 24.0f, 96.0f, 7.0f, 5.0f, rsdInk, 0.8f );
			if ( hp > 0.0f )
				RSD_Para( bx, y + 24.0f, 5.0f + 91.0f * hp, 7.0f, 5.0f, hp <= 0.25f ? rsdRed : rsdWhite, 1.0f );
			if ( es->NPC_class == CLASS_VEHICLE && es->activeForcePass > 0 )
				RSD_Rect( bx, y + 34.0f, 90.0f * Com_Clamp( 0.0f, 1.0f, es->activeForcePass / 10.0f ), 2.5f, rsdCyan, 1.0f );
			if ( es->NPC_class == CLASS_VEHICLE && es->brokenLimbs ) {	// lados danificados dele
				int sides[SIDE_NUM], i;
				VH_Sides( es->brokenLimbs, sides );
				for ( i = 0; i < SIDE_NUM; i++ ) {
					const float at = i * (float)M_PI * 0.5f;
					float		a;
					const float	*sc = VH_SideColor( sides[i], &a );
					if ( sides[i] )
						RSD_Arc( side > 0.0f ? bx + 122.0f : bx - 26.0f, y + 26.0f, 13.0f, at - 0.65f, at + 0.65f, 4.0f, sc, a );
				}
			}
		}
	}
	if ( enemy && es->NPC_class == CLASS_VEHICLE )
		VH_LeadPoint( cent, x, y );
}

void CG_RsBrackets( void ) {
	int i;

	if ( !cg.snap || !cg.bracketedEntityCount )
		return;
	VH_View( RSD_MID, RSD_MID );
	RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
	for ( i = 0; i < cg.bracketedEntityCount; i++ )
		VH_Target( &cg_entities[cg.bracketedEntities[i]] );
}

/*
===========================================================================
Radar e míssil
===========================================================================
*/

extern float	cg_radarRange;	// o mapa pode mudar (cg_spawn.c)
#define RD_ROCKRANGE	10000.0f
#define RD_ROCKNEAR		1200.0f
#define RD_MISSILE		3000.0f

typedef enum { RD_DOT, RD_PLAYER, RD_ROCKET, RD_ROCK, RD_GOAL } rdMark_t;

static void RD_Mark( float cx, float cy, float r, float angle, float frac, rdMark_t mark, const vec4_t color, float size, float up, float alpha ) {
	const qboolean	edge = frac > 1.0f ? qtrue : qfalse;
	const float		d = edge ? r + 13.0f : r * frac, x = cx + sinf( angle ) * d, y = cy - cosf( angle ) * d;

	if ( edge ) {	// longe: seta na borda
		RSD_Tri( x, y, 14.0f, 12.0f, angle, color, alpha );
		return;
	}
	switch ( mark ) {
	case RD_ROCKET:
		RSD_Tri( x, y - 1.0f, 16.0f, 15.0f, 0.0f, color, alpha );
		RSD_Circle( x, y, 14.0f, 1.5f, color, alpha );
		return;
	case RD_ROCK:
		RSD_Disc( x, y, size, color, alpha * 0.8f );
		break;
	case RD_GOAL:
		RSD_DiaLine( x, y, size * 1.4f, size * 1.7f, 2.0f, color, alpha );
		RSD_Disc( x, y, 2.4f, color, alpha );
		break;
	default:
		RSD_Dia( x, y, size + 1.6f, size * 1.25f + 1.6f, rsdInk, 0.9f * alpha );
		RSD_Dia( x, y, size, size * 1.25f, color, alpha );
		break;
	}
	if ( fabsf( up ) > 160.0f ) {	// acima ou abaixo de mim
		const float s = up > 0.0f ? -1.0f : 1.0f, y0 = y + s * ( size * 1.25f + 5.0f );
		RSD_Line( x - 5.0f, y0, x, y0 + s * 5.0f, 2.0f, color, alpha );
		RSD_Line( x, y0 + s * 5.0f, x + 5.0f, y0, 2.0f, color, alpha );
	}
}

// asteroide ou nave grande: só aparece se dá para bater, e o alarme acelera
static qboolean RD_MayHit( const centity_t *cent, float dist, float *surface ) {
	int t;

	*surface = dist - cent->currentState.speed;	// speed = tamanho dele
	if ( *surface < 0.0f )
		*surface = 0.0f;
	if ( *surface < RD_ROCKNEAR )
		return qtrue;
	for ( t = 500; t < 5000; t += 500 ) {
		vec3_t rock, dir, me;

		BG_EvaluateTrajectory( &cent->currentState.pos, cg.time + t, rock );
		AngleVectors( cg.predictedVehicleState.viewangles, dir, NULL, NULL );
		VectorMA( cg.predictedVehicleState.origin, cg.predictedVehicleState.speed * t / 1000.0f, dir, me );
		if ( Distance( me, rock ) - cent->currentState.speed <= RD_ROCKNEAR )
			return qtrue;
	}
	return qfalse;
}

float CG_RsRadar( float y ) {
	static int			rockSound, missileSound;
	const playerState_t	*ps = &cg.predictedPlayerState;
	const clientInfo_t	*local = &cgs.clientinfo[cg.snap->ps.clientNum];
	const float			cx = 1756.0f, cy = y + 108.0f, r = 108.0f, inner = r - 10.0f;
	int					i;

	if ( cg.snap->ps.stats[STAT_HEALTH] <= 0 || ( ps->pm_flags & PMF_FOLLOW ) || ps->persistant[PERS_TEAM] == TEAM_SPECTATOR || !local->infoValid )
		return y;

	RSD_Veil( cx, cy, 200.0f, 180.0f, 0.5f );
	RSD_Disc( cx, cy, r, rsdInk, 0.62f );
	RSD_Circle( cx, cy, r, 1.5f, rsdWhite, 0.35f );
	RSD_Circle( cx, cy, r * 0.5f, 1.0f, rsdWhite, 0.18f );
	// o que está à frente, dentro da vista
	RSD_Pic( cx - r, cy - r, r * 2.0f, r * 2.0f, rsdImg.beam, rsdCyan, 0.12f );
	RSD_Arc( cx, cy, r, -0.62f, 0.62f, 3.0f, rsdCyan, 0.95f );
	for ( i = 1; i < 4; i++ ) {
		const float a = i * (float)M_PI * 0.5f;
		RSD_Line( cx + sinf( a ) * r, cy - cosf( a ) * r, cx + sinf( a ) * ( r - 9.0f ), cy - cosf( a ) * ( r - 9.0f ), 1.5f, rsdWhite, 0.5f );
	}

	for ( i = cg.radarEntityCount - 1; i >= 0; i-- ) {
		centity_t			*cent = &cg_entities[cg.radarEntities[i]];
		const entityState_t	*es = &cent->currentState;
		vec3_t				to;
		float				dist, frac, angle, up, alpha = 1.0f, size = 6.0f;
		const float			*c = rsdWhite;
		rdMark_t			mark = RD_DOT;

		VectorSubtract( cent->lerpOrigin, ps->origin, to );
		up = to[2];
		to[2] = 0.0f;
		dist = VectorLength( to );
		// 0 = à minha frente, sentido do relógio
		angle = DEG2RAD( AngleSubtract( ps->viewangles[YAW], RAD2DEG( atan2f( to[1], to[0] ) ) ) );
		frac = dist / cg_radarRange;
		if ( frac > 0.8f ) {
			if ( ( es->eFlags & EF_RADAROBJECT ) || ( es->eType == ET_NPC && es->NPC_class == CLASS_VEHICLE && es->speed > 0 ) )
				frac = frac > 1.0f ? 1.01f : 1.0f;	// só a direção
			else if ( es->eType != ET_MOVER )
				continue;
		}

		switch ( es->eType ) {
		case ET_PLAYER:
			if ( !cgs.clientinfo[es->number].infoValid )
				continue;
			c = rsdCyan;	// o servidor só manda os do meu time
			mark = RD_PLAYER;
			if ( cent->vChatTime + 2000 > cg.time )		// falou no rádio: cresce
				size += 4.0f * ( cent->vChatTime + 2000 - cg.time ) / 2000.0f;
			break;

		case ET_NPC:
			if ( es->NPC_class != CLASS_VEHICLE || es->speed <= 0 )
				continue;
			if ( es->m_iVehicleNum && es->m_iVehicleNum <= MAX_CLIENTS && cgs.clientinfo[es->m_iVehicleNum - 1].infoValid )
				c = ( cgs.gametype >= GT_TEAM && cgs.clientinfo[es->m_iVehicleNum - 1].team == local->team ) ? rsdCyan : rsdRed;
			break;

		case ET_MISSILE:
			if ( es->owner <= MAX_CLIENTS || es->owner >= ENTITYNUM_WORLD || cg_entities[es->owner].currentState.NPC_class != CLASS_VEHICLE )
				continue;
			mark = RD_ROCKET;
			{
				const int pilot = cg_entities[es->owner].currentState.m_iVehicleNum - 1;
				c = ( cgs.gametype >= GT_TEAM && pilot >= 0 && pilot < MAX_CLIENTS && cgs.clientinfo[pilot].infoValid && cgs.clientinfo[pilot].team == local->team ) ? rsdCyan : rsdRed;
			}
			if ( ps->m_iVehicleNum && ( es->otherEntityNum == ps->clientNum || es->otherEntityNum == ps->m_iVehicleNum ) ) {	// vem para mim
				if ( vh.missileTime != cg.time || dist < vh.missileDist ) {
					vh.missileTime = cg.time;
					vh.missileDist = dist;
					vh.missileAngle = angle;
				}
				if ( missileSound < cg.time || missileSound > cg.time + 2000 ) {
					const int	step = dist > RD_MISSILE * 0.66f ? 0 : dist > RD_MISSILE / 3.0f ? 1 : 2;
					vec3_t		org, dir;

					missileSound = cg.time + ( step == 0 ? 1000 : step == 1 ? 500 : 250 );
					VectorCopy( to, dir );
					VectorNormalize( dir );
					VectorMA( cg.refdef.vieworg, 500.0f * ( dist > RD_MISSILE ? 1.0f : dist / RD_MISSILE ), dir, org );
					trap->S_StartSound( org, ENTITYNUM_WORLD, CHAN_AUTO, trap->S_RegisterSound( va( "sound/vehicles/common/lockalarm%d.wav", step + 1 ) ) );
				}
			}
			break;

		case ET_MOVER: {
			float surface;

			if ( !es->speed || !ps->m_iVehicleNum || dist >= es->speed + RD_ROCKRANGE || !RD_MayHit( cent, dist, &surface ) )
				continue;
			if ( rockSound < cg.time || rockSound > cg.time + 2000 ) {
				vec3_t org, dir;

				rockSound = cg.time + ( surface > RD_ROCKRANGE * 0.66f ? 1000 : surface > RD_ROCKRANGE / 3.0f ? 400 : 100 );
				VectorCopy( to, dir );
				VectorNormalize( dir );
				VectorMA( cg.refdef.vieworg, 500.0f * ( surface / RD_ROCKRANGE ), dir, org );
				trap->S_StartSound( org, ENTITYNUM_WORLD, CHAN_AUTO, trap->S_RegisterSound( "sound/vehicles/common/impactalarm.wav" ) );
			}
			mark = RD_ROCK;
			frac = Com_Clamp( 0.0f, 1.0f, dist / RD_ROCKRANGE );
			size = Com_Clamp( 4.0f, 14.0f, es->speed / 220.0f );
			c = surface < RD_ROCKNEAR ? rsdRed : rsdAmber;
			break;
		}

		default:	// objetivos do Siege e o que o mapa marcar
			mark = RD_GOAL;
			if ( es->brokenLimbs ) {
				char state[8];

				trap->Cvar_VariableStringBuffer( va( "team%i_objective%i", es->brokenLimbs, es->frame ), state, sizeof( state ) );
				if ( atoi( state ) )
					continue;	// já cumprido
				c = es->brokenLimbs == cg.snap->ps.persistant[PERS_TEAM] ? rsdRed : rsdCyan;
			}
			if ( ( es->time2 && cg.time - es->time2 < 5000 ) || es->time2 == -1 )	// apanhando: pisca
				alpha = 0.55f + 0.45f * sinf( cg.time * 0.016f );
			break;
		}
		RD_Mark( cx, cy, inner, angle, frac, mark, c, size, up, alpha );
	}
	RSD_Sprite( cx, cy - 1.0f, 15.0f, 19.0f, 0.0f, rsdImg.ship, rsdWhite, 1.0f );
	return y + r * 2.0f + 38.0f;
}

// alarme: de que lado vem, e a que distância
void CG_RsMissileAlarm( void ) {
	const float	near01 = 1.0f - Com_Clamp( 0.0f, 1.0f, vh.missileDist / RD_MISSILE ), a = vh.missileAngle;
	const float	c = cosf( a ), s = sinf( a );
	const char	*where;

	if ( vh.missileTime != cg.time || !vh.missileTime )
		return;
	VH_View( RSD_MID, RSD_MID );
	RSD_Arc( 960.0f, 540.0f, 300.0f, a - 0.16f - near01 * 0.36f, a + 0.16f + near01 * 0.36f, 9.0f + near01 * 5.0f, rsdBlack, 0.4f );
	RSD_Arc( 960.0f, 540.0f, 300.0f, a - 0.15f - near01 * 0.35f, a + 0.15f + near01 * 0.35f, 4.0f + near01 * 5.0f, rsdRed, 0.8f + 0.2f * sinf( cg.time * 0.02f ) );
	where = fabsf( c ) > fabsf( s ) ? ( c > 0.0f ? VH_L( "MÍSSIL À FRENTE", "MISSILE AHEAD" ) : VH_L( "MÍSSIL ATRÁS", "MISSILE BEHIND" ) )
		: ( s > 0.0f ? VH_L( "MÍSSIL À DIREITA", "MISSILE RIGHT" ) : VH_L( "MÍSSIL À ESQUERDA", "MISSILE LEFT" ) );
	VH_View( RSD_MID, RSD_RIGHT );
	{
		static const vec4_t	dark = { 0.165f, 0.039f, 0.063f, 1.0f };
		char				line[64];
		float				w;

		Com_sprintf( line, sizeof( line ), "%s  ·  %s", where, VH_Number( (int)vh.missileDist ) );
		w = RSD_TextWidth( RSF_BOLD, 21.0f, 0.1f, 0, line ) + 100.0f;
		RSD_Para( 960.0f - w * 0.5f, 864.0f, w, 44.0f, 18.0f, dark, 0.86f );
		RSD_ParaLine( 960.0f - w * 0.5f, 864.0f, w, 44.0f, 18.0f, 1.6f, rsdRed, 0.95f );
		RSD_Text( RSF_BOLD, 21.0f, 960.0f, 893.5f, RSD_MID, 0.1f, rsdRed, 1.0f, RSD_SHADOW, line );
	}
}
