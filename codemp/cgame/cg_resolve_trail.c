/*
===========================================================================
RESOLVE — lâmina e rastro do sabre (1.0.4)

Visual na linha dos "SFX Sabers" (mods de JKA e Movie Battles II): núcleo branco,
halo na cor do sabre e, no golpe, um leque branco com a borda acesa entre a posição
de agora e a de instantes atrás. É um desenho novo, escrito para o Resolve; nenhum
código ou textura daqueles mods entra aqui.

O que muda em relação a eles e ao JKA:
  - o rastro tem duração fixa (rs_trailTime, em ms), como o obturador de uma câmera,
    então o tamanho é o mesmo a 60, 125 ou 333 quadros por segundo;
  - o caminho entre quadros é uma curva, então o arco sai redondo mesmo com poucos
    quadros, e não em gomos;
  - as posições são guardadas em relação ao dono: correr ou virar a câmera não
    risca a tela, só o golpe risca;
  - qualquer cor serve (a cor vai nos vértices), o que permite o RGB livre.

rs_trail 0 = só a lâmina, sem rastro; 1 = lâmina e rastro originais do JKA; 2 = o leque
do Resolve (RsFan); 3 = preciso (RsSweep): a própria lâmina esticada pelo caminho que fez
nos últimos rs_trailTimeSharp ms, curta e com todas as bordas nítidas.

O renderizador aceita 600 polígonos soltos por quadro, divididos com os efeitos.
RsBudget limita quanto o rastro gasta: com muita gente lutando os arcos usam menos
gomos, e ninguém perde faísca nem fumaça por causa do rastro.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"

#define RS_TR_SLOTS		64		// lâminas acompanhadas ao mesmo tempo
#define RS_TR_SAMPLES	40		// posições guardadas por lâmina
#define RS_TR_SPACING	2		// ms mínimos entre posições
#define RS_TR_GAP		250		// ms sem ver a lâmina = recomeça
#define RS_TR_JUMP		110.0f	// salto da base entre quadros = teleporte ou troca
#define RS_TR_STEPS		10		// gomos do arco, no máximo
#define RS_TR_BUDGET	300		// polígonos por quadro para todos os rastros

typedef struct {
	int		t;
	vec3_t	base;		// em relação ao dono (sabre na mão) ou no mundo (sabre lançado)
	vec3_t	dir;
	float	len;
	vec3_t	tipWorld;	// ponta no mundo, para o empurrão do ragdoll
} rsBladePos_t;

typedef struct {
	int				key;		// 0 = livre
	int				lastUse;
	qboolean		thrown;
	int				count, head;	// head = mais nova
	float			expo;		// exposição de agora, de 0 a 1 (cresce no golpe)
	rsBladePos_t	pos[RS_TR_SAMPLES];
} rsBladeHist_t;

static rsBladeHist_t	rsHist[RS_TR_SLOTS];
static qhandle_t		rsShGlow, rsShCore, rsShFan, rsShEdge;
static int				rsPolyFrame = -1, rsPolys;

void CG_RsTrailRegister( void ) {
	rsShGlow = trap->R_RegisterShader( "gfx/rs/saber_glow" );
	rsShCore = trap->R_RegisterShader( "gfx/rs/saber_core" );
	rsShFan = trap->R_RegisterShader( "gfx/rs/saber_fan" );
	rsShEdge = trap->R_RegisterShader( "gfx/rs/saber_edge" );
	memset( rsHist, 0, sizeof( rsHist ) );
	rsPolyFrame = -1;
}

// a cena voltou no tempo: as posições guardadas são do futuro
void CG_RsTrailForget( void ) {
	memset( rsHist, 0, sizeof( rsHist ) );
}

// cores do halo; o núcleo é sempre branco
void CG_RsSaberColor( int color, vec3_t rgb ) {
	switch ( color ) {
	case SABER_RED:		VectorSet( rgb, 1.0f, 0.09f, 0.07f ); break;
	case SABER_ORANGE:	VectorSet( rgb, 1.0f, 0.42f, 0.05f ); break;
	case SABER_YELLOW:	VectorSet( rgb, 1.0f, 0.82f, 0.10f ); break;
	case SABER_GREEN:	VectorSet( rgb, 0.10f, 1.0f, 0.14f ); break;
	case SABER_PURPLE:	VectorSet( rgb, 0.66f, 0.12f, 1.0f ); break;
	case SABER_BLUE:
	default:			VectorSet( rgb, 0.10f, 0.32f, 1.0f ); break;
	}
}

// "RRGGBB" -> 0..1; qfalse se não for exatamente isso (cor normal do sabre)
qboolean CG_RsParseRGB( const char *s, vec3_t rgb ) {
	int i, v[6];
	VectorClear( rgb );
	if ( !s || strlen( s ) != 6 )
		return qfalse;
	for ( i = 0; i < 6; i++ ) {
		char c = s[i];
		if ( c >= '0' && c <= '9' )			v[i] = c - '0';
		else if ( c >= 'a' && c <= 'f' )	v[i] = c - 'a' + 10;
		else if ( c >= 'A' && c <= 'F' )	v[i] = c - 'A' + 10;
		else return qfalse;
	}
	for ( i = 0; i < 3; i++ )
		rgb[i] = ( v[i * 2] * 16 + v[i * 2 + 1] ) / 255.0f;
	return qtrue;
}

// ---------------------------------------------------------------- histórico
static rsBladeHist_t *RsHist( int entNum, int saberNum, int bladeNum, qboolean create ) {
	int key = 1 + entNum * ( MAX_SABERS * MAX_BLADES ) + saberNum * MAX_BLADES + bladeNum;
	int i, old = 0;
	for ( i = 0; i < RS_TR_SLOTS; i++ ) {
		if ( rsHist[i].key == key )
			return &rsHist[i];
		if ( rsHist[i].lastUse < rsHist[old].lastUse || ( !rsHist[i].key && rsHist[old].key ) )
			old = i;
	}
	if ( !create )
		return NULL;
	memset( &rsHist[old], 0, sizeof( rsHist[old] ) );
	rsHist[old].key = key;
	return &rsHist[old];
}

static rsBladePos_t *RsPos( rsBladeHist_t *h, int back ) {	// 0 = mais nova
	return &h->pos[( h->head - back + RS_TR_SAMPLES * 2 ) % RS_TR_SAMPLES];
}

static void RsYaw( const vec3_t in, float yaw, vec3_t out ) {
	float s = sinf( DEG2RAD( yaw ) ), c = cosf( DEG2RAD( yaw ) );
	vec3_t v;
	v[0] = in[0] * c - in[1] * s;
	v[1] = in[0] * s + in[1] * c;
	v[2] = in[2];
	VectorCopy( v, out );
}

// referência do dono: origem e, só para o jogador desta tela, a rotação (a câmera vira junto)
static float RsFrameYaw( centity_t *cent, qboolean thrown ) {
	if ( thrown || !cg.snap || cent->currentState.number != cg.snap->ps.clientNum )
		return 0.0f;
	return cent->lerpAngles[YAW];
}

static void RsToLocal( centity_t *cent, qboolean thrown, const vec3_t p, vec3_t out ) {
	if ( thrown ) {
		VectorCopy( p, out );
		return;
	}
	VectorSubtract( p, cent->lerpOrigin, out );
	RsYaw( out, -RsFrameYaw( cent, thrown ), out );
}

static void RsToWorld( centity_t *cent, qboolean thrown, const vec3_t p, vec3_t out ) {
	if ( thrown ) {
		VectorCopy( p, out );
		return;
	}
	RsYaw( p, RsFrameYaw( cent, thrown ), out );
	VectorAdd( out, cent->lerpOrigin, out );
}

/*
Guarda a posição desta lâmina neste quadro. Chamado também com a lâmina escondida
(primeira pessoa, invisível), para o rastro não nascer de uma posição velha.
*/
void CG_RsTrailNote( centity_t *cent, int saberNum, int bladeNum, const vec3_t org, const vec3_t dir, float len, qboolean thrown, qboolean attacking ) {
	rsBladeHist_t	*h = RsHist( cent->currentState.number, saberNum, bladeNum, qtrue );
	rsBladePos_t	*p;
	vec3_t			base, ldir;
	float			want = attacking ? 1.0f : 0.5f;
	int				dt;

	RsToLocal( cent, thrown, org, base );
	RsYaw( dir, -RsFrameYaw( cent, thrown ), ldir );

	if ( h->count ) {
		p = RsPos( h, 0 );
		dt = cg.time - p->t;
		if ( dt < 0 || dt > RS_TR_GAP || h->thrown != thrown || Distance( base, p->base ) > RS_TR_JUMP )
			h->count = 0;
	}
	h->thrown = thrown;
	h->lastUse = cg.time;

	if ( !h->count ) {
		h->head = 0;
		h->count = 1;
		h->expo = want;
	} else {
		dt = cg.time - RsPos( h, 0 )->t;
		h->expo += ( want - h->expo ) * ( 1.0f - expf( -dt / 45.0f ) );
		// quadros muito curtos: a posição mais nova vai sendo atualizada até dar o espaço mínimo
		if ( h->count < 2 ? dt > 0 : RsPos( h, 0 )->t - RsPos( h, 1 )->t >= RS_TR_SPACING && dt > 0 ) {
			h->head = ( h->head + 1 ) % RS_TR_SAMPLES;
			if ( h->count < RS_TR_SAMPLES )
				h->count++;
		}
	}
	p = RsPos( h, 0 );
	p->t = cg.time;
	VectorCopy( base, p->base );
	VectorCopy( ldir, p->dir );
	p->len = len;
	VectorMA( org, len, dir, p->tipWorld );
}

/*
Ponta e velocidade da ponta (unidades por segundo) da lâmina que mais se mexeu nos
últimos 60 ms. Usado para empurrar o corpo (ragdoll) na direção do golpe.
*/
qboolean CG_RsBladeMotion( int entNum, vec3_t tip, vec3_t vel ) {
	int s, b, k;
	float best = 0.0f;
	for ( s = 0; s < MAX_SABERS; s++ ) for ( b = 0; b < MAX_BLADES; b++ ) {
		rsBladeHist_t *h = RsHist( entNum, s, b, qfalse );
		if ( !h || h->count < 2 || cg.time - RsPos( h, 0 )->t > 200 )
			continue;
		for ( k = 1; k < h->count; k++ ) {
			rsBladePos_t *a = RsPos( h, 0 ), *o = RsPos( h, k );
			int dt = a->t - o->t;
			vec3_t v;
			float sp;
			if ( dt < 8 )
				continue;
			if ( dt > 90 )
				break;
			VectorSubtract( a->tipWorld, o->tipWorld, v );
			VectorScale( v, 1000.0f / dt, v );
			sp = VectorLength( v );
			if ( sp > best ) {
				best = sp;
				VectorCopy( v, vel );
				VectorCopy( a->tipWorld, tip );
			}
			if ( dt > 60 )
				break;
		}
	}
	return ( best > 1.0f ) ? qtrue : qfalse;
}

// ---------------------------------------------------------------- curva do caminho
static void RsHermite( const float *p0, const float *p1, const float *p2, const float *p3, float t0, float t1, float t2, float t3, float u, int n, float *out ) {
	float dt = t2 - t1, u2 = u * u, u3 = u2 * u;
	float h1 = 2 * u3 - 3 * u2 + 1, h2 = u3 - 2 * u2 + u, h3 = -2 * u3 + 3 * u2, h4 = u3 - u2;
	int i;
	for ( i = 0; i < n; i++ ) {
		float sec = p2[i] - p1[i];
		float m1 = ( t2 > t0 ) ? ( p2[i] - p0[i] ) / ( t2 - t0 ) * dt : sec;
		float m2 = ( t3 > t1 ) ? ( p3[i] - p1[i] ) / ( t3 - t1 ) * dt : sec;
		out[i] = h1 * p1[i] + h2 * m1 + h3 * p2[i] + h4 * m2;
	}
}

// posição da lâmina no instante t, ainda na referência em que foi guardada
static void RsPosAt( rsBladeHist_t *h, float t, vec3_t base, vec3_t dir, float *len ) {
	int k;
	for ( k = 0; k < h->count - 1; k++ )
		if ( RsPos( h, k + 1 )->t <= t )
			break;
	if ( k >= h->count - 1 || t >= RsPos( h, 0 )->t ) {
		rsBladePos_t *p = ( t >= RsPos( h, 0 )->t ) ? RsPos( h, 0 ) : RsPos( h, h->count - 1 );
		VectorCopy( p->base, base );
		VectorCopy( p->dir, dir );
		*len = p->len;
		return;
	}
	{
		rsBladePos_t *p1 = RsPos( h, k + 1 ), *p2 = RsPos( h, k );
		rsBladePos_t *p0 = ( k + 2 < h->count ) ? RsPos( h, k + 2 ) : p1;
		rsBladePos_t *p3 = ( k > 0 ) ? RsPos( h, k - 1 ) : p2;
		float u = ( t - p1->t ) / (float)( p2->t - p1->t );
		RsHermite( p0->base, p1->base, p2->base, p3->base, p0->t, p1->t, p2->t, p3->t, u, 3, base );
		RsHermite( p0->dir, p1->dir, p2->dir, p3->dir, p0->t, p1->t, p2->t, p3->t, u, 3, dir );
		if ( VectorNormalize( dir ) < 0.01f )
			VectorCopy( p2->dir, dir );
		*len = p1->len + ( p2->len - p1->len ) * u;
	}
}

// ---------------------------------------------------------------- desenho
static void RsVert( polyVert_t *v, const vec3_t p, float s, float t, const vec3_t rgb, float k, float a ) {
	int i;
	VectorCopy( p, v->xyz );
	v->st[0] = s;
	v->st[1] = t;
	for ( i = 0; i < 3; i++ )
		v->modulate[i] = (byte)Com_Clamp( 0, 255, rgb[i] * k * 255.0f );
	v->modulate[3] = (byte)Com_Clamp( 0, 255, a * 255.0f );
}

static qboolean RsBudget( int want ) {
	if ( rsPolyFrame != cg.clientFrame ) {
		rsPolyFrame = cg.clientFrame;
		rsPolys = 0;
	}
	if ( rsPolys + want > RS_TR_BUDGET )
		return qfalse;
	rsPolys += want;
	return qtrue;
}

int CG_RsTrailPolys( void ) { return rsPolys; }

// lado da fita: perpendicular ao caminho e virado para a câmera
static void RsSide( const vec3_t p, const vec3_t tangent, float r, vec3_t prev, vec3_t out ) {
	vec3_t view;
	VectorSubtract( p, cg.refdef.vieworg, view );
	CrossProduct( tangent, view, out );
	if ( VectorNormalize( out ) < 0.001f )
		VectorCopy( prev, out );
	if ( DotProduct( out, prev ) < 0 )
		VectorScale( out, -1.0f, out );
	VectorCopy( out, prev );
	VectorScale( out, r, out );
}

/*
Fita ao longo de pts[0..n]: halo na cor (rgb dos vértices) e núcleo branco (alfa), num
polígono só por gomo. k0/k1 = força no começo e no fim; T fica no meio da textura, sem as pontas.
*/
static void RsRibbon( vec3_t *pts, int n, float r, const vec3_t rgb, float k0, float k1, float core0, float core1 ) {
	polyVert_t	v[( RS_TR_STEPS + 2 ) * 4];
	vec3_t		p, side, a, b, tan, prev = { 0, 0, 0 }, la, lb;
	float		lk = 0, lc = 0, lt = 0;
	int			i, q = 0;

	// i = -1 e n+1: pontas arredondadas, que se desmancham no halo das lâminas
	for ( i = -1; i <= n + 1; i++ ) {
		int		j = i < 0 ? 0 : i > n ? n : i;
		float	f = j / (float)n, k = k0 + ( k1 - k0 ) * f, c = core0 + ( core1 - core0 ) * f, t = ( i != j ) ? 0.0f : 0.1667f;
		if ( i != j )
			c = 0;	// a ponta é só halo: o núcleo não passa da lâmina
		VectorSubtract( pts[j < n ? j + 1 : n], pts[j > 0 ? j - 1 : 0], tan );
		VectorCopy( pts[j], p );
		if ( i != j ) {
			vec3_t u;
			VectorCopy( tan, u );
			VectorNormalize( u );
			VectorMA( p, i < 0 ? -r : r, u, p );
		}
		RsSide( p, tan, r, prev, side );
		VectorAdd( p, side, a );
		VectorSubtract( p, side, b );
		if ( i >= 0 ) {
			// no meio T fica parado em 0.5 (corpo da fita); só as pontas andam pela textura
			float t0 = ( i > 0 && i <= n ) ? 0.5f : lt, t1 = ( i > 0 && i <= n ) ? 0.5f : t;
			RsVert( &v[q++], la, 0, t0, rgb, lk, lc );
			RsVert( &v[q++], lb, 1, t0, rgb, lk, lc );
			RsVert( &v[q++], b, 1, t1, rgb, k, c );
			RsVert( &v[q++], a, 0, t1, rgb, k, c );
		}
		VectorCopy( a, la );
		VectorCopy( b, lb );
		lk = k;
		lc = c;
		lt = t;
	}
	trap->R_AddPolysToScene( rsShEdge, 4, v, n + 2 );
}

// cápsula: a lâmina de instantes atrás, com as pontas arredondadas (3 polígonos)
static void RsCapsule( const vec3_t p0, const vec3_t p1, float r, const vec3_t rgb, float k, float core ) {
	static const float	at[4] = { 0, 0.25f, 0.75f, 1.0f };
	polyVert_t	v[12];
	vec3_t		dir, side, prev = { 0, 0, 0 }, pt[4], a, b;
	int			i, j;

	VectorSubtract( p1, p0, dir );
	if ( VectorNormalize( dir ) < 0.5f )
		return;
	VectorMA( p0, -r, dir, pt[0] );
	VectorMA( p0, r * 0.5f, dir, pt[1] );
	VectorMA( p1, -r * 0.5f, dir, pt[2] );
	VectorMA( p1, r, dir, pt[3] );
	for ( i = 0; i < 3; i++ ) {
		for ( j = 0; j < 2; j++ ) {
			RsSide( pt[i + j], dir, r, prev, side );
			VectorAdd( pt[i + j], side, a );
			VectorSubtract( pt[i + j], side, b );
			RsVert( &v[i * 4 + ( j ? 3 : 0 )], a, 0, at[i + j], rgb, k, k * core );
			RsVert( &v[i * 4 + ( j ? 2 : 1 )], b, 1, at[i + j], rgb, k, k * core );
		}
	}
	trap->R_AddPolysToScene( rsShEdge, 4, v, 3 );
}

// tremor leve do brilho, pelo relógio do jogo: parado quando o jogo está congelado (Photo mode)
static float RsFlicker( int seed ) {
	float t = cg.time * 0.001f;
	return 0.5f * sinf( t * 71.0f + seed * 1.7f ) + 0.5f * sinf( t * 113.0f + seed * 2.9f );
}

static float RsDistScale( const vec3_t p, float *px ) {
	float d = Distance( p, cg.refdef.vieworg );
	float w = cg.refdef.width > 0 ? cg.refdef.width : 640;
	float fov = cg.refdef.fov_x > 1 ? cg.refdef.fov_x : 90;
	*px = 2.0f * d * tanf( DEG2RAD( fov ) * 0.5f ) / w;	// tamanho de um pixel, em unidades, nessa distância
	return d;
}

static void RsFan( rsBladeHist_t *h, centity_t *cent, const vec3_t org, const vec3_t dir, float len, float rGlow, float rCore, float dist, const vec3_t rgb ) {
	static const vec3_t	white = { 1, 1, 1 };
	vec3_t		base[RS_TR_STEPS + 1], tip[RS_TR_STEPS + 1], d, tailRgb;
	polyVert_t	v[RS_TR_STEPS * 4];
	float		expo = Com_Clamp( 4, 80, rs_trailTime.value ) * h->expo;
	float		l, wTip, wBase, ang, path = 0;
	int			i, n, k;

	if ( h->count < 2 )
		return;
	{
		float have = (float)( RsPos( h, 0 )->t - RsPos( h, h->count - 1 )->t );
		if ( expo > have )
			expo = have;
	}
	if ( expo < 1.0f )
		return;

	// quanto a lâmina varreu, medido por três pontos do caminho
	{
		vec3_t	b0, b1, d1, t1, tl;
		VectorMA( RsPos( h, 0 )->base, RsPos( h, 0 )->len, RsPos( h, 0 )->dir, tl );
		ang = 0;
		wBase = 0;
		VectorCopy( RsPos( h, 0 )->base, b0 );
		VectorCopy( RsPos( h, 0 )->dir, d );
		for ( i = 1; i <= 3; i++ ) {
			RsPosAt( h, cg.time - expo * i / 3.0f, b1, d1, &l );
			VectorMA( b1, l, d1, t1 );
			path += Distance( t1, tl );
			wBase += Distance( b1, b0 );
			ang += RAD2DEG( acosf( Com_Clamp( -1, 1, DotProduct( d, d1 ) ) ) );
			VectorCopy( t1, tl );
			VectorCopy( b1, b0 );
			VectorCopy( d1, d );
		}
	}
	wTip = Com_Clamp( 0, 1, ( path - rCore * 1.2f ) / ( rCore * 5.0f ) );
	wBase = Com_Clamp( 0, 1, ( wBase - rCore * 0.8f ) / ( rCore * 4.0f ) );
	if ( wTip < 0.02f )
		return;		// quase parada: a própria lâmina já cobre

	n = 1 + (int)( ang / 7.0f );
	if ( n > RS_TR_STEPS )
		n = RS_TR_STEPS;
	if ( dist > 900 )
		n = ( n + 1 ) / 2;
	if ( rsPolyFrame == cg.clientFrame && rsPolys > RS_TR_BUDGET / 2 )
		n = ( n + 1 ) / 2;
	if ( !RsBudget( n * 3 + 7 ) )
		return;

	for ( i = 0; i <= n; i++ ) {
		if ( i == 0 ) {
			VectorCopy( org, base[0] );
			VectorMA( org, len, dir, tip[0] );
			continue;
		}
		RsPosAt( h, cg.time - expo * i / (float)n, base[i], d, &l );
		VectorMA( base[i], l, d, tip[i] );
		RsToWorld( cent, h->thrown, base[i], base[i] );
		RsToWorld( cent, h->thrown, tip[i], tip[i] );
	}

	// leque: branco junto da lâmina, puxando para a cor do sabre no fim
	for ( k = 0; k < 3; k++ )
		tailRgb[k] = 0.80f + 0.20f * rgb[k];
	for ( i = 0; i < n; i++ ) {
		float f0 = i / (float)n, f1 = ( i + 1 ) / (float)n;
		vec3_t c0, c1;
		for ( k = 0; k < 3; k++ ) {
			c0[k] = white[k] + ( tailRgb[k] - white[k] ) * f0;
			c1[k] = white[k] + ( tailRgb[k] - white[k] ) * f1;
		}
		RsVert( &v[i * 4 + 0], base[i], 0, 0, c0, wTip * ( 1.0f - 0.14f * f0 ), 1 );
		RsVert( &v[i * 4 + 1], tip[i], 0, 0, c0, wTip * ( 1.0f - 0.14f * f0 ), 1 );
		RsVert( &v[i * 4 + 2], tip[i + 1], 0, 0, c1, wTip * ( 1.0f - 0.14f * f1 ), 1 );
		RsVert( &v[i * 4 + 3], base[i + 1], 0, 0, c1, wTip * ( 1.0f - 0.14f * f1 ), 1 );
	}
	trap->R_AddPolysToScene( rsShFan, 4, v, n );

	// borda acesa: ponta, base e a lâmina de instantes atrás
	RsRibbon( tip, n, rGlow, rgb, wTip * 0.9f, wTip * 0.75f, wTip * 0.9f, wTip * 0.45f );
	if ( wBase > 0.02f )
		RsRibbon( base, n, rGlow, rgb, wBase * 0.9f, wBase * 0.75f, wBase * 0.9f, wBase * 0.45f );
	RsCapsule( base[n], tip[n], rGlow, rgb, wTip * 0.75f, 0.5f );
}

/*
Núcleo branco ao longo de pts[0..n], com a mesma grossura da lâmina. caps = pontas
arredondadas da textura (para a lâmina de trás, que é uma reta só).
*/
static void RsCoreStrip( vec3_t *pts, int n, float r, float ext, qboolean caps ) {
	static const vec3_t	white = { 1, 1, 1 };
	polyVert_t	v[RS_TR_STEPS * 4];
	vec3_t		p, u, side, a, b, prev = { 0, 0, 0 }, la, lb;
	int			i, q = 0;

	for ( i = 0; i <= n; i++ ) {
		float t = caps ? i / (float)n : 0.5f, lt = caps ? ( i - 1 ) / (float)n : 0.5f;
		VectorSubtract( pts[i < n ? i + 1 : n], pts[i > 0 ? i - 1 : 0], u );
		VectorNormalize( u );
		VectorCopy( pts[i], p );
		if ( i == 0 )
			VectorMA( p, -ext, u, p );	// passa um pouco da lâmina, para o canto fechar
		if ( i == n )
			VectorMA( p, ext, u, p );
		RsSide( p, u, r, prev, side );
		VectorAdd( p, side, a );
		VectorSubtract( p, side, b );
		if ( i ) {
			RsVert( &v[q++], la, 0, lt, white, 1, 1 );
			RsVert( &v[q++], lb, 1, lt, white, 1, 1 );
			RsVert( &v[q++], b, 1, t, white, 1, 1 );
			RsVert( &v[q++], a, 0, t, white, 1, 1 );
		}
		VectorCopy( a, la );
		VectorCopy( b, lb );
	}
	trap->R_AddPolysToScene( rsShCore, 4, v, n );
}

/*
rs_trail 3: a lâmina esticada. Diferenças para o leque (RsFan):
  - exposição curta (rs_trailTimeSharp), então o rastro fica colado na lâmina;
  - corpo todo branco e as quatro bordas com o núcleo na grossura exata da lâmina: a
    lâmina de trás é tão nítida quanto a da frente, sem esmaecer;
  - perto do punho o rastro anda só metade: abre da mão para a ponta, sem um degrau na base;
  - sem limiar de velocidade: em movimento lento a lâmina só engrossa um pouco.
*/
static void RsSweep( rsBladeHist_t *h, centity_t *cent, const vec3_t org, const vec3_t dir, float len, float rGlow, float rCore, float dist, const vec3_t rgb, float bright ) {
	static const vec3_t	white = { 1, 1, 1 };
	vec3_t		base[RS_TR_STEPS + 1], tip[RS_TR_STEPS + 1], d, last[2];
	polyVert_t	v[RS_TR_STEPS * 4];
	float		expo = Com_Clamp( 3, 40, rs_trailTimeSharp.value ) * h->expo, have, l, l0, ang, pathTip = 0, pathBase = 0, wTip, wBase;
	int			i, n;

	if ( h->count < 2 )
		return;
	have = (float)( RsPos( h, 0 )->t - RsPos( h, h->count - 1 )->t );
	if ( expo > have )
		expo = have;
	if ( expo < 1.0f )
		return;

	RsPosAt( h, cg.time - expo, base[0], d, &l );
	ang = RAD2DEG( acosf( Com_Clamp( -1, 1, DotProduct( d, RsPos( h, 0 )->dir ) ) ) );
	n = 1 + (int)( ang / 5.0f );
	if ( n > 8 )
		n = 8;
	if ( dist > 900 || ( rsPolyFrame == cg.clientFrame && rsPolys > RS_TR_BUDGET / 2 ) )
		n = ( n + 1 ) / 2;

	l0 = len - rCore * 0.9f;	// a borda da ponta fica por dentro do arredondado da lâmina
	if ( l0 < 1.0f )
		return;
	VectorCopy( org, base[0] );
	VectorMA( org, l0, dir, tip[0] );
	for ( i = 1; i <= n; i++ ) {
		vec3_t wb, wt;
		RsPosAt( h, cg.time - expo * i / (float)n, wb, d, &l );
		if ( l > rCore )
			l -= rCore * 0.9f;
		VectorMA( wb, l, d, wt );
		RsToWorld( cent, h->thrown, wb, wb );
		RsToWorld( cent, h->thrown, wt, wt );
		if ( !h->thrown ) {
			// metade do caminho da base, com a lâmina no mesmo comprimento
			VectorAdd( wb, org, wb );
			VectorScale( wb, 0.5f, wb );
			VectorSubtract( wt, wb, d );
			VectorNormalize( d );
			VectorMA( wb, l, d, wt );
		}
		VectorCopy( wb, base[i] );
		VectorCopy( wt, tip[i] );
		pathTip += Distance( tip[i], tip[i - 1] );
		pathBase += Distance( base[i], base[i - 1] );
	}
	if ( pathTip < rCore * 0.25f && pathBase < rCore * 0.25f )
		return;		// parada
	if ( !RsBudget( n * 5 + 8 ) )
		return;

	for ( i = 0; i < n; i++ ) {
		RsVert( &v[i * 4 + 0], base[i], 0, 0, white, 1, 1 );
		RsVert( &v[i * 4 + 1], tip[i], 0, 0, white, 1, 1 );
		RsVert( &v[i * 4 + 2], tip[i + 1], 0, 0, white, 1, 1 );
		RsVert( &v[i * 4 + 3], base[i + 1], 0, 0, white, 1, 1 );
	}
	trap->R_AddPolysToScene( rsShFan, 4, v, n );

	// núcleo nas bordas, com a grossura da lâmina
	VectorCopy( base[n], last[0] );
	VectorCopy( tip[n], last[1] );
	RsCoreStrip( last, 1, rCore, rCore * 0.9f, qtrue );
	RsCoreStrip( tip, n, rCore, rCore * 0.1f, qfalse );
	if ( pathBase > rCore * 0.5f )
		RsCoreStrip( base, n, rCore, 0, qfalse );

	// halo em volta; cresce com a distância entre as duas lâminas, para não dobrar o brilho quando estão juntas
	wTip = Com_Clamp( 0, 1, pathTip / ( rGlow * 1.5f ) ) * bright;
	wBase = Com_Clamp( 0, 1, pathBase / ( rGlow * 1.5f ) ) * bright;
	if ( wTip > 0.02f ) {
		RsCapsule( base[n], tip[n], rGlow, rgb, wTip, 0 );
		RsRibbon( tip, n, rGlow, rgb, wTip, wTip, 0, 0 );
	}
	if ( wBase > 0.02f )
		RsRibbon( base, n, rGlow, rgb, wBase, wBase, 0, 0 );
}

/*
Luz dos sabres, 1.3.2: cada lâmina acesa ilumina o cenário, e é o que mais pesa com muitos
sabres na tela (o motor redesenha as paredes para cada luz e aceita 32 no máximo). Ficam as
rs_saberLights mais próximas da câmera; as da beira do limite saem aos poucos, sem piscar.
Devolve quanto acender (0 a 1). A conta usa as distâncias do quadro anterior.
*/
#define RS_LIGHTS_MAX	128

float CG_RsSaberLight( const vec3_t mid ) {
	static float	dist[RS_LIGHTS_MAX], cut = -1.0f;
	static int		count, frame = -1;
	float			d = Distance( mid, cg.refdef.vieworg );
	int				max = rs_saberLights.integer, i, k;

	if ( cg.clientFrame != frame ) {
		cut = -1.0f;
		if ( max > 0 && count > max ) {		// a distância da de número "max"
			for ( i = 0; i <= max; i++ )
				for ( k = i + 1; k < count; k++ )
					if ( dist[k] < dist[i] ) {
						float t = dist[i];
						dist[i] = dist[k];
						dist[k] = t;
					}
			cut = dist[max];
		}
		count = 0;
		frame = cg.clientFrame;
	}
	if ( count < RS_LIGHTS_MAX )
		dist[count++] = d;
	if ( cut < 0.0f )
		return 1.0f;
	return Com_Clamp( 0.0f, 1.0f, ( cut - d ) / ( cut * 0.15f + 1.0f ) );
}


/*
Desenha a lâmina (núcleo + halo) e, com rs_trail 2 ou 3, o rastro do golpe.
rgb: cor do halo e da luz, de 0 a 1.
*/
void CG_RsBlade( centity_t *cent, int saberNum, int bladeNum, const vec3_t org, const vec3_t dir, float len, float lenMax, float radius, const vec3_t color, int rfx, qboolean trail, qboolean doLight ) {
	refEntity_t	re;
	vec3_t		mid, rgb;
	const float	white = CG_RsBladeWhite( cent->currentState.number );	// 1.3.1: acabou de fazer um perfeito
	float	lit;
	float		mult, dist, px, rGlow, rCore, flick, bright = 1.0f;
	int			i, seed = cent->currentState.number * 7 + saberNum * 3 + bladeNum;

	if ( len < 0.5f )
		return;
	for ( i = 0; i < 3; i++ )
		rgb[i] = color[i] + ( 1.0f - color[i] ) * white;
	radius *= 1.0f + 0.45f * white;
	mult = ( len < lenMax ) ? 1.0f + 2.0f / len : 1.0f;	// acendendo: um clarão curto, como no JKA
	if ( mult > 3.0f )
		mult = 3.0f;
	flick = RsFlicker( seed );
	VectorMA( org, len * 0.5f, dir, mid );
	dist = RsDistScale( mid, &px );

	rGlow = radius * 1.6f * ( 1.0f + dist / 1400.0f ) * ( 1.0f + 0.05f * flick ) * mult * Com_Clamp( 0.2f, 3.0f, rs_bladeGlow.value );
	rCore = radius * 0.4f * ( 1.0f + 0.03f * flick ) * mult * Com_Clamp( 0.3f, 3.0f, rs_bladeCore.value );
	if ( rCore < px * 0.9f )
		rCore = px * 0.9f;		// de longe a lâmina não some entre os pixels
	if ( rGlow > radius * 5.0f * Com_Clamp( 0.2f, 3.0f, rs_bladeGlow.value ) * mult )
		rGlow = radius * 5.0f * Com_Clamp( 0.2f, 3.0f, rs_bladeGlow.value ) * mult;

	if ( rs_trail.integer == 3 ) {
		// apontada para a câmera, a lâmina junta todo o brilho num ponto: diminui, para o miolo continuar nítido
		vec3_t	tip;
		float	a;
		VectorMA( org, len, dir, tip );
		a = ( Distance( tip, cg.refdef.vieworg ) - Distance( org, cg.refdef.vieworg ) ) / len;
		bright = Com_Clamp( 0.45f, 1.0f, 1.35f - a * a );
		rGlow *= Com_Clamp( 0.7f, 1.0f, 1.6f - a * a );
	}

	if ( doLight && ( lit = CG_RsSaberLight( mid ) ) > 0.0f )
		trap->R_AddLightToScene( mid, ( len * 1.4f + 1.5f + 1.5f * flick ) * lit, 0.15f + 0.85f * rgb[0], 0.15f + 0.85f * rgb[1], 0.15f + 0.85f * rgb[2] );

	memset( &re, 0, sizeof( re ) );
	re.renderfx = rfx;
	re.reType = RT_SABER_GLOW;
	re.customShader = rsShGlow;
	re.saberLength = len;
	re.radius = rGlow;
	VectorCopy( org, re.origin );
	VectorCopy( dir, re.axis[0] );
	for ( i = 0; i < 3; i++ )
		re.shaderRGBA[i] = (byte)Com_Clamp( 0, 255, rgb[i] * bright * 255.0f );
	re.shaderRGBA[3] = 255;
	trap->R_AddRefEntityToScene( &re );

	memset( &re, 0, sizeof( re ) );
	re.renderfx = rfx;
	re.reType = RT_LINE;
	re.customShader = rsShCore;
	re.radius = rCore;
	VectorMA( org, len, dir, re.origin );
	VectorMA( org, -1, dir, re.oldorigin );
	re.shaderTexCoord[0] = re.shaderTexCoord[1] = 1.0f;
	re.shaderRGBA[0] = re.shaderRGBA[1] = re.shaderRGBA[2] = re.shaderRGBA[3] = 0xff;
	trap->R_AddRefEntityToScene( &re );

	if ( trail && rs_trail.integer >= 2 ) {
		rsBladeHist_t *h = RsHist( cent->currentState.number, saberNum, bladeNum, qfalse );
		if ( h && rs_trail.integer == 3 )
			RsSweep( h, cent, org, dir, len, rGlow, rCore, dist, rgb, bright );
		else if ( h )
			RsFan( h, cent, org, dir, len, rGlow, rCore, dist, rgb );
	}
}

// cor RGB com o desenho clássico do JKA (rs_trail 1): mesmo tamanho, com o brilho tingido
void CG_RsClassicShaders( qhandle_t *glow, qhandle_t *core ) {
	*glow = rsShGlow;
	*core = rsShCore;
}
