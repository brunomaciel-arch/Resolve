/*
RESOLVE 1.0.4 — teste da lâmina e do rastro (cg_resolve_trail.c) fora do jogo.

Motor falso com uma câmera. Confere: rastro igual em qualquer taxa de quadros, nada de rastro
ao andar ou virar parado, recomeço em teleporte e troca, limite de polígonos com muita gente,
cor RGB, jogo congelado, e a direção do golpe usada pelo ragdoll.

Uso: rs_trail_test                                    (confere)
     rs_trail_test <texturas.raw> <saida.ppm> <fps> <r> <g> <b> <tempo ms> <estilo>   (desenha um quadro)
As texturas vêm de tests/resolve/trail_preview.py.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cgame/cg_local.h"
#include "cgame/cg_resolve.h"

cg_t cg;
cgs_t cgs;
centity_t cg_entities[MAX_GENTITIES];
static cgameImport_t imp;
cgameImport_t *trap;
static snapshot_t snap;

#define RS_CVAR( name, defVal, flags, desc ) vmCvar_t name;
#include "cgame/rs_cg_cvars.h"
#undef RS_CVAR
static void setcv( vmCvar_t *v, const char *s ) { Q_strncpyz( v->string, s, sizeof( v->string ) ); v->integer = atoi( s ); v->value = (float)atof( s ); }

static int failures, checks;
#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )
static void PrintImpl( const char *fmt, ... ) { (void)fmt; }
static NORETURN void ErrorImpl( int level, const char *fmt, ... ) { va_list a; va_start( a, fmt ); vfprintf( stderr, fmt, a ); va_end( a ); exit( 3 ); }
void (*Com_Printf)( const char *msg, ... ) = PrintImpl;
NORETURN_PTR void (*Com_Error)( int level, const char *error, ... ) = ErrorImpl;

// ---------------------------------------------------------------- desenho
#define W 640
#define H 560
static float img[H][W][3];
static qboolean drawing;
enum { T_GLOW = 1, T_CORE, T_FAN, T_EDGE };
typedef struct { int w, h; unsigned char *px; } tex_t;
static tex_t tx[6];		// 1 glow, 2 core, 4 edge, 5 edgecore
static int polys, polysEdge, ents, lights;
static vec3_t minP, maxP;	// caixa do leque
static float fanArea;

static qhandle_t Reg( const char *n ) {
	if ( strstr( n, "saber_glow" ) ) return T_GLOW;
	if ( strstr( n, "saber_core" ) ) return T_CORE;
	if ( strstr( n, "saber_fan" ) ) return T_FAN;
	if ( strstr( n, "saber_edge" ) ) return T_EDGE;
	return 0;
}
static void Sample( int t, float s, float v, float *o ) {
	tex_t *x = &tx[t];
	float fx = Com_Clamp( 0, x->w - 1.001f, s * x->w - 0.5f ), fy = Com_Clamp( 0, x->h - 1.001f, v * x->h - 0.5f );
	int ix = (int)fx, iy = (int)fy, c;
	fx -= ix; fy -= iy;
	for ( c = 0; c < 4; c++ ) {
		float a = x->px[( iy * x->w + ix ) * 4 + c], b = x->px[( iy * x->w + ix + 1 ) * 4 + c];
		float d = x->px[( ( iy + 1 ) * x->w + ix ) * 4 + c], e = x->px[( ( iy + 1 ) * x->w + ix + 1 ) * 4 + c];
		o[c] = ( ( a + ( b - a ) * fx ) * ( 1 - fy ) + ( d + ( e - d ) * fx ) * fy ) / 255.0f;
	}
}
typedef struct { float x, y, iz, a[6]; } pv_t;	// a: s t r g b a (0..1), já divididos por z
static void Project( const polyVert_t *p, pv_t *o ) {
	vec3_t d; float z, f = ( W / 2 ) / tanf( DEG2RAD( cg.refdef.fov_x ) / 2 ); int i;
	VectorSubtract( p->xyz, cg.refdef.vieworg, d );
	z = DotProduct( d, cg.refdef.viewaxis[0] ); if ( z < 1 ) z = 1;
	o->x = W / 2 - DotProduct( d, cg.refdef.viewaxis[1] ) * f / z;
	o->y = H / 2 - DotProduct( d, cg.refdef.viewaxis[2] ) * f / z;
	o->iz = 1 / z;
	o->a[0] = p->st[0] / z; o->a[1] = p->st[1] / z;
	for ( i = 0; i < 4; i++ ) o->a[2 + i] = p->modulate[i] / 255.0f / z;
}
static void Tri( int sh, const pv_t *a, const pv_t *b, const pv_t *c ) {
	float ar = ( b->x - a->x ) * ( c->y - a->y ) - ( b->y - a->y ) * ( c->x - a->x );
	int x0, x1, y0, y1, x, y, i, ss;
	if ( fabsf( ar ) < 1e-6f ) return;
	x0 = (int)fmaxf( 0, fminf( a->x, fminf( b->x, c->x ) ) ); x1 = (int)fminf( W - 1, fmaxf( a->x, fmaxf( b->x, c->x ) ) + 1 );
	y0 = (int)fmaxf( 0, fminf( a->y, fminf( b->y, c->y ) ) ); y1 = (int)fminf( H - 1, fmaxf( a->y, fmaxf( b->y, c->y ) ) + 1 );
	for ( y = y0; y <= y1; y++ ) for ( x = x0; x <= x1; x++ ) for ( ss = 0; ss < 4; ss++ ) {
		float px = x + 0.25f + 0.5f * ( ss & 1 ), py = y + 0.25f + 0.5f * ( ss >> 1 );
		float u = ( ( b->x - px ) * ( c->y - py ) - ( b->y - py ) * ( c->x - px ) ) / ar;
		float v = ( ( c->x - px ) * ( a->y - py ) - ( c->y - py ) * ( a->x - px ) ) / ar;
		float w = 1 - u - v, z, at[6], t[4] = { 1, 1, 1, 1 };
		if ( u < 0 || v < 0 || w < 0 || ( w == 0 && u > 0 ) ) continue;
		z = 1 / ( u * a->iz + v * b->iz + w * c->iz );
		for ( i = 0; i < 6; i++ ) at[i] = ( u * a->a[i] + v * b->a[i] + w * c->a[i] ) * z;
		if ( sh != T_FAN ) Sample( sh, at[0], at[1], t );
		for ( i = 0; i < 3; i++ ) img[y][x][i] = fminf( 1.0f * 4, img[y][x][i] + 0.25f * t[i] * at[2 + i] );
		if ( sh == T_EDGE ) { Sample( 5, at[0], at[1], t ); for ( i = 0; i < 3; i++ ) img[y][x][i] += 0.25f * t[3] * at[5]; }
	}
}
static void AddPolys( qhandle_t sh, int nv, const polyVert_t *v, int num ) {
	int i, k; pv_t p[4];
	polys += num;
	if ( sh == T_EDGE ) polysEdge += num;
	for ( i = 0; i < num; i++, v += nv ) {
		if ( sh == T_FAN ) {
			vec3_t a, b, c;
			for ( k = 0; k < 4; k++ ) AddPointToBounds( v[k].xyz, minP, maxP );
			VectorSubtract( v[1].xyz, v[0].xyz, a ); VectorSubtract( v[2].xyz, v[0].xyz, b ); CrossProduct( a, b, c ); fanArea += VectorLength( c ) / 2;
			VectorSubtract( v[3].xyz, v[0].xyz, a ); CrossProduct( a, b, c ); fanArea += VectorLength( c ) / 2;
		}
		for ( k = 0; k < 4; k++ ) if ( !( v[k].xyz[0] == v[k].xyz[0] ) ) { CHECK( 0, "vértice inválido" ); return; }
		if ( !drawing ) continue;
		for ( k = 0; k < 4; k++ ) Project( &v[k], &p[k] );
		Tri( sh, &p[0], &p[1], &p[2] ); Tri( sh, &p[0], &p[2], &p[3] );
	}
}
static byte glowRGBA[4];
static float glowRadius, coreRadius;
static void AddEnt( const refEntity_t *re ) {
	polyVert_t v[4]; pv_t p[4]; int k, j; vec3_t l, u;
	ents++;
	if ( re->reType == RT_SABER_GLOW ) { memcpy( glowRGBA, re->shaderRGBA, 4 ); glowRadius = re->radius; }
	if ( re->reType == RT_LINE ) coreRadius = re->radius;
	if ( !drawing ) return;
	for ( k = 0; k < 4; k++ ) memcpy( v[k].modulate, re->shaderRGBA, 4 );
	v[0].st[0] = v[3].st[0] = 0; v[1].st[0] = v[2].st[0] = 1; v[0].st[1] = v[1].st[1] = 0; v[2].st[1] = v[3].st[1] = 1;
	if ( re->reType == RT_SABER_GLOW ) {	// igual ao RB_SurfaceSaberGlow
		float i, r = re->radius;
		for ( i = re->saberLength; ; i -= r * 0.65f ) {
			vec3_t o; qboolean hilt = i <= 0;
			if ( hilt ) { i = 0; r = 5.6f; }
			VectorMA( re->origin, i, re->axis[0], o );
			VectorScale( cg.refdef.viewaxis[1], r, l ); VectorScale( cg.refdef.viewaxis[2], r, u );
			for ( j = 0; j < 3; j++ ) { v[0].xyz[j] = o[j] + l[j] + u[j]; v[1].xyz[j] = o[j] - l[j] + u[j]; v[2].xyz[j] = o[j] - l[j] - u[j]; v[3].xyz[j] = o[j] + l[j] - u[j]; }
			for ( k = 0; k < 4; k++ ) Project( &v[k], &p[k] );
			Tri( T_GLOW, &p[0], &p[1], &p[2] ); Tri( T_GLOW, &p[0], &p[2], &p[3] );
			if ( hilt ) break;
			r += 0.017f;
		}
	} else {
		vec3_t a, b, s;
		VectorSubtract( re->origin, cg.refdef.vieworg, a ); VectorSubtract( re->oldorigin, cg.refdef.vieworg, b );
		CrossProduct( a, b, s ); VectorNormalize( s ); VectorScale( s, re->radius, s );
		for ( j = 0; j < 3; j++ ) { v[0].xyz[j] = re->origin[j] + s[j]; v[1].xyz[j] = re->origin[j] - s[j]; v[2].xyz[j] = re->oldorigin[j] - s[j]; v[3].xyz[j] = re->oldorigin[j] + s[j]; }
		for ( k = 0; k < 4; k++ ) Project( &v[k], &p[k] );
		Tri( T_CORE, &p[0], &p[1], &p[2] ); Tri( T_CORE, &p[0], &p[2], &p[3] );
	}
}
static void AddLight( const vec3_t o, float i, float r, float g, float b ) { (void)o; (void)i; (void)r; (void)g; (void)b; lights++; }

// ---------------------------------------------------------------- golpe de mentira
// corte da direita para a esquerda em 230 ms: a mão gira e avança, com a velocidade em sino
static void Swing( float t, vec3_t org, vec3_t dir ) {
	float u = Com_Clamp( 0, 1, t / 230.0f ), s = u * u * ( 3 - 2 * u ), a = DEG2RAD( 62 - 165 * s );
	VectorSet( dir, cosf( a ) * 0.45f, sinf( a ), 0.62f - 1.05f * s );
	VectorNormalize( dir );
	VectorSet( org, 14 + 9 * sinf( s * M_PI ) + 6 * dir[0], 9 - 16 * s + 7 * dir[1], 16 - 6 * s + 3 * dir[2] );
}
static centity_t *Ent( int n ) { cg_entities[n].currentState.number = n; return &cg_entities[n]; }
static void Reset( void ) { polys = polysEdge = ents = lights = 0; fanArea = 0; ClearBounds( minP, maxP ); memset( img, 0, sizeof( img ) ); }
static vec3_t col = { 0.10f, 0.32f, 1.0f };

// um quadro: guarda a posição e desenha
static void Frame( int ent, int t, const vec3_t org, const vec3_t dir, qboolean attack, qboolean thrown ) {
	cg.time = t; cg.clientFrame++;
	CG_RsTrailNote( Ent( ent ), 0, 0, org, dir, 40, thrown, attack );
	CG_RsBlade( Ent( ent ), 0, 0, org, dir, 40, 40, 3, col, 0, qtrue, qtrue );
}
static void PlaySwing( int ent, float dt, int start, int upTo ) {	// roda quadro a quadro até exatamente upTo
	float t; vec3_t o, d;
	int last = -1;
	for ( t = upTo - floorf( upTo / dt ) * dt; t <= upTo + 0.01f; t += dt ) {
		int ms = (int)( t + 0.5f );
		if ( ms == last ) continue;
		last = ms;
		Swing( ms, o, d ); VectorAdd( o, cg_entities[ent].lerpOrigin, o );
		Reset(); Frame( ent, start + ms, o, d, qtrue, qfalse );
	}
}

static void Setup( void ) {
	vec3_t ang = { 14, 0, 0 };
	trap = &imp;
	imp.R_RegisterShader = Reg; imp.R_AddPolysToScene = AddPolys; imp.R_AddRefEntityToScene = AddEnt; imp.R_AddLightToScene = AddLight;
	#define RS_CVAR( name, defVal, flags, desc ) setcv( &name, defVal );
	#include "cgame/rs_cg_cvars.h"
	#undef RS_CVAR
	cg.snap = &snap;
	VectorSet( cg.refdef.vieworg, -62, 0, 44 );
	AnglesToAxis( ang, cg.refdef.viewaxis );
	cg.refdef.fov_x = 80; cg.refdef.width = W; cg.refdef.height = H;
	CG_RsTrailRegister();
}

static int Render( char **v ) {
	FILE *f = fopen( v[1], "rb" ); int i, x, y, c, hd[2]; float dt = 1000.0f / atof( v[3] );
	if ( !f ) return 2;
	for ( i = 0; i < 4; i++ ) {
		static const int id[4] = { 1, 2, 4, 5 };
		tex_t *t = &tx[id[i]];
		if ( fread( hd, 4, 2, f ) != 2 ) return 2;
		t->w = hd[0]; t->h = hd[1]; t->px = malloc( hd[0] * hd[1] * 4 );
		if ( !fread( t->px, hd[0] * hd[1] * 4, 1, f ) ) return 2;
	}
	fclose( f );
	VectorSet( col, atof( v[4] ), atof( v[5] ), atof( v[6] ) );
	setcv( &rs_trail, v[8] );
	drawing = qtrue;
	cg.refdef.fov_x = 52;
	PlaySwing( 3, dt, 100000, atoi( v[7] ) );
	f = fopen( v[2], "wb" );
	fprintf( f, "P6 %d %d 255\n", W, H );
	for ( y = 0; y < H; y++ ) for ( x = 0; x < W; x++ ) for ( c = 0; c < 3; c++ ) {
		float o = fminf( 1, img[y][x][c] + 0.045f + 0.03f * y / H );
		fputc( (int)( o * 255 + 0.5f ), f );
	}
	fclose( f );
	return 0;
}

float CG_RsBladeWhite( int e ) { (void)e; return 0.0f; }	/* 1.3.1: cg_resolve_feel.c fica fora deste teste */

int main( int argc, char **argv ) {
	int i, k, style; vec3_t o, d, z = { 0, 0, 0 }, tip, vel;
	Setup();
	if ( argc >= 9 ) return Render( argv );

	// 1 a 6 valem para os dois rastros do Resolve: 2 (leque) e 3 (preciso)
	for ( style = 2; style <= 3; style++ ) {
	vmCvar_t *timeCv = style == 3 ? &rs_trailTimeSharp : &rs_trailTime;
	setcv( &rs_trail, va( "%d", style ) );
	// 1. mesma área de rastro em qualquer taxa de quadros
	{
		static const float dts[] = { 33.33f, 16.67f, 8, 4, 3, 1 };
		float ref = 0;
		for ( i = 5; i >= 0; i-- ) {
			CG_RsTrailRegister();
			PlaySwing( 3, dts[i], 100000, 115 );
			if ( i == 5 ) ref = fanArea;
			CHECK( ref > ( style == 3 ? 60 : 150 ), "rastro pequeno demais no meio do golpe: %.0f", ref );
			CHECK( fabsf( fanArea - ref ) < ref * 0.12f, "área do rastro a %.0f fps: %.0f, a 1000 fps: %.0f", 1000 / dts[i], fanArea, ref );
			CHECK( polys <= ( style == 3 ? 48 : 37 ), "polígonos por lâmina: %d", polys );
			CHECK( ents == 2 && lights == 1, "lâmina com %d entidades e %d luzes", ents, lights );
		}
	}
	// 2. a duração manda no tamanho
	{
		float a, b;
		CG_RsTrailRegister(); setcv( timeCv, "10" ); PlaySwing( 3, 8, 200000, 115 ); a = fanArea;
		CG_RsTrailRegister(); setcv( timeCv, "30" ); PlaySwing( 3, 8, 200000, 115 ); b = fanArea;
		CHECK( b > a * 2.3f && b < a * 3.6f, "30 ms / 10 ms = %.2f", b / a );
		setcv( timeCv, style == 3 ? "10" : "18" );
	}
	// 3. andar com o sabre parado, e virar a câmera (jogador desta tela): sem rastro
	CG_RsTrailRegister();
	Swing( 40, o, d );
	for ( i = 0; i < 20; i++ ) {
		vec3_t p; Ent( 3 ); VectorSet( cg_entities[3].lerpOrigin, i * 4.0f, 0, 0 );
		VectorAdd( o, cg_entities[3].lerpOrigin, p ); Reset(); Frame( 3, 300000 + i * 8, p, d, qfalse, qfalse );
	}
	CHECK( polys == 0, "andar riscou a tela: %d polígonos", polys );
	VectorClear( cg_entities[3].lerpOrigin );
	snap.ps.clientNum = 3; CG_RsTrailRegister();
	for ( i = 0; i < 20; i++ ) {
		float y = i * 9.0f, s = sinf( DEG2RAD( y ) ), c = cosf( DEG2RAD( y ) ); vec3_t p, q;
		cg_entities[3].lerpAngles[YAW] = AngleNormalize180( y );
		VectorSet( p, o[0] * c - o[1] * s, o[0] * s + o[1] * c, o[2] ); VectorSet( q, d[0] * c - d[1] * s, d[0] * s + d[1] * c, d[2] );
		Reset(); Frame( 3, 310000 + i * 8, p, q, qfalse, qfalse );
	}
	CHECK( polys == 0, "virar a câmera riscou a tela: %d", polys );
	cg_entities[3].lerpAngles[YAW] = 0; snap.ps.clientNum = 0;
	// 4. teleporte, sabre lançado e buraco no tempo recomeçam
	CG_RsTrailRegister(); PlaySwing( 3, 8, 320000, 100 ); CHECK( polys > 0, "sem rastro no golpe" );
	Swing( 108, o, d ); o[0] += 500; Reset(); Frame( 3, 320108, o, d, qtrue, qfalse ); CHECK( polys == 0, "rastro atravessando o teleporte" );
	PlaySwing( 3, 8, 330000, 100 ); Swing( 108, o, d ); Reset(); Frame( 3, 330108, o, d, qtrue, qtrue ); CHECK( polys == 0, "rastro ao lançar o sabre" );
	PlaySwing( 3, 8, 340000, 100 ); Swing( 108, o, d ); Reset(); Frame( 3, 341000, o, d, qtrue, qfalse ); CHECK( polys == 0, "rastro depois de 900 ms sem ver" );
	Reset(); Frame( 3, 335000, o, d, qtrue, qfalse ); CHECK( polys == 0, "relógio voltou (demo)" );
	// sabre lançado: rastro no mundo
	CG_RsTrailRegister();
	for ( i = 0; i < 12; i++ ) { float a = i * 0.35f; VectorSet( o, i * 7.0f, 0, 0 ); VectorSet( d, cosf( a ), sinf( a ), 0 ); Reset(); Frame( 3, 350000 + i * 8, o, d, qtrue, qtrue ); }
	CHECK( polys > 0, "sabre lançado sem rastro" );
	// 5. congelado (Photo mode): o rastro fica igual quadro após quadro
	{
		float a; int n;
		CG_RsTrailRegister(); PlaySwing( 3, 8, 360000, 112 ); a = fanArea; n = polys;
		Swing( 112, o, d );
		for ( i = 0; i < 30; i++ ) { Reset(); Frame( 3, 360112, o, d, qtrue, qfalse ); }
		CHECK( polys == n && fabsf( fanArea - a ) < 0.01f, "congelado mudou: %d/%d polígonos, %.1f/%.1f", polys, n, fanArea, a );
	}
	// 6. 16 lutadores com dois sabres: dentro do limite
	CG_RsTrailRegister(); setcv( timeCv, "60" );
	for ( k = 0; k < 14; k++ ) {
		cg.time = 370000 + k * 8; cg.clientFrame++; Swing( k * 8 + 10, o, d ); Reset();
		for ( i = 0; i < 32; i++ ) { CG_RsTrailNote( Ent( i / 2 ), i & 1, 0, o, d, 40, qfalse, qtrue ); CG_RsBlade( Ent( i / 2 ), i & 1, 0, o, d, 40, 40, 3, col, 0, qtrue, qtrue ); }
	}
	CHECK( polys <= 300 && polys > 150, "polígonos com 32 sabres: %d", polys );
	setcv( timeCv, style == 3 ? "10" : "18" );
	}
	// 7. estilos: 0 sem rastro, com lâmina
	setcv( &rs_trail, "0" ); CG_RsTrailRegister(); PlaySwing( 3, 8, 380000, 112 ); CHECK( polys == 0 && ents == 2, "rs_trail 0: %d polígonos, %d entidades", polys, ents );
	setcv( &rs_trail, "2" );
	// 7b. o preciso é mais curto que o leque, e a passada lenta só engrossa a lâmina
	{
		float fan, sharp;
		CG_RsTrailRegister(); PlaySwing( 3, 8, 382000, 115 ); fan = fanArea;
		setcv( &rs_trail, "3" ); CG_RsTrailRegister(); PlaySwing( 3, 8, 384000, 115 ); sharp = fanArea;
		CHECK( sharp > fan * 0.25f && sharp < fan * 0.65f, "preciso %.0f, leque %.0f", sharp, fan );
		CG_RsTrailRegister(); PlaySwing( 3, 8, 386000, 24 ); CHECK( fanArea < sharp * 0.6f, "começo do golpe já aberto: %.0f de %.0f", fanArea, sharp );
		setcv( &rs_trail, "2" );
	}
	// 8. cor RGB
	{
		vec3_t c;
		CHECK( CG_RsParseRGB( "00FFC8", c ) && c[0] == 0 && c[1] == 1 && fabsf( c[2] - 200 / 255.0f ) < 0.001f, "00FFC8" );
		CHECK( CG_RsParseRGB( "ff8000", c ) && c[0] == 1 && c[2] == 0, "minúsculas" );
		CHECK( !CG_RsParseRGB( "", c ) && !CG_RsParseRGB( "12345", c ) && !CG_RsParseRGB( "1234567", c ) && !CG_RsParseRGB( "12345G", c ) && !CG_RsParseRGB( NULL, c ) && !CG_RsParseRGB( "#12345", c ), "RGB inválido aceito" );
		CG_RsParseRGB( "00FFC8", col ); Reset(); PlaySwing( 3, 8, 390000, 112 );
		CHECK( glowRGBA[0] == 0 && glowRGBA[1] == 255 && glowRGBA[2] == 200, "cor da lâmina: %d %d %d", glowRGBA[0], glowRGBA[1], glowRGBA[2] );
		for ( i = SABER_RED; i <= SABER_PURPLE; i++ ) { CG_RsSaberColor( i, c ); CHECK( c[0] + c[1] + c[2] > 0.9f, "cor %d escura", i ); }
	}
	// 9. de longe a lâmina não some
	Swing( 0, o, d ); o[0] += 3000; Reset(); Frame( 9, 400000, o, d, qfalse, qfalse );
	{ float px = 2 * 3060 * tanf( DEG2RAD( 40 ) ) / W; CHECK( coreRadius >= px * 0.85f, "núcleo com %.2f, pixel %.2f", coreRadius, px ); CHECK( glowRadius <= 15.8f, "brilho enorme de longe: %.1f", glowRadius ); }
	// 10. direção do golpe para o ragdoll: no meio do corte a ponta vai para a direita (y negativo), rápido
	CG_RsTrailRegister(); PlaySwing( 3, 8, 410000, 115 );
	CHECK( CG_RsBladeMotion( 3, tip, vel ) && vel[1] < -300 && VectorLength( vel ) < 3000, "velocidade da ponta: %.0f %.0f %.0f", vel[0], vel[1], vel[2] );
	CHECK( !CG_RsBladeMotion( 77, tip, vel ), "lâmina inexistente com movimento" );
	(void)z;
	printf( "rastro: %d conferências, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
