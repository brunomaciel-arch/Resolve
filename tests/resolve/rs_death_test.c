/*
RESOLVE 1.0.4 — teste do ragdoll e do corte quente (cg_resolve_death.c) fora do jogo.

Confere: só mortos entram, a espera depois da morte, quem morreu longe não entra, corpos deixados
para trás não recebem empurrão, a soma do empurrão é a mesma em qualquer taxa de quadros, a direção
segue a lâmina de quem matou, o golpe decisivo empurra mais, o limite de corpos caindo juntos, jogo
congelado sem passos, a cvar do motor, o brilho do corte e o giro do pedaço cortado.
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
vmCvar_t broadsword;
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

static qhandle_t Reg( const char *n ) { (void)n; return 1; }
static vec3_t kickSum; static int kicks;
static qboolean Kick( void *g, const char *bone, vec3_t v ) { (void)g; if ( !strcmp( bone, "thoracic" ) ) { VectorAdd( kickSum, v, kickSum ); kicks++; } return qtrue; }
static char broad[8];
static void CvSet( const char *n, const char *v ) { if ( !strcmp( n, "broadsword" ) ) Q_strncpyz( broad, v, sizeof( broad ) ); }
static void CvUpd( vmCvar_t *v ) { if ( v == &broadsword ) setcv( v, broad ); }
static int ents, lights, fx, ragReset;
static void AddEnt( const refEntity_t *re ) { (void)re; ents++; }
static void AddLight( const vec3_t o, float i, float r, float g, float b ) { (void)o; (void)i; (void)r; (void)g; (void)b; lights++; }
static void PlayFx( int id, vec3_t o, vec3_t f, int v, int r, qboolean p ) { (void)id; (void)o; (void)f; (void)v; (void)r; (void)p; fx++; }
static qboolean Bolt( void *g, const int m, const int b, mdxaBone_t *mt, const vec3_t a, const vec3_t p, const int t, qhandle_t *l, vec3_t s ) { (void)g; (void)m; (void)b; (void)a; (void)p; (void)t; (void)l; (void)s; memset( mt, 0, sizeof( *mt ) ); mt->matrix[1][1] = -1; return qtrue; }
static void SetRag( void *g, sharedRagDollParams_t *p ) { (void)g; if ( !p ) ragReset++; }
static void AddPolys( qhandle_t s, int n, const polyVert_t *v, int c ) { (void)s; (void)n; (void)v; (void)c; }
void BG_GiveMeVectorFromMatrix( mdxaBone_t *m, int flags, vec3_t v ) { (void)flags; v[0] = m->matrix[0][3]; v[1] = m->matrix[1][3]; v[2] = m->matrix[2][3]; }

static centity_t *Ent( int n, int type, float x ) {
	centity_t *c = &cg_entities[n];
	c->currentState.number = n; c->currentState.eType = type; c->currentState.eFlags = 0; c->ghoul2 = (void *)1;
	VectorSet( c->lerpOrigin, x, 0, 0 ); VectorClear( c->currentState.pos.trDelta ); c->currentValid = qtrue;
	return c;
}
static void Fresh( void ) { CG_RsTrailRegister(); CG_RsDeathRegister(); VectorClear( kickSum ); kicks = 0; }

// quem matou (ent 1, na origem) corta para y negativo; a vítima (ent 2) está em x = 50
static float Kill( float dt, int start, qboolean decisive, vec3_t dirOut, int *ragAt ) {
	centity_t *k = Ent( 1, ET_PLAYER, 0 ), *v = Ent( 2, ET_PLAYER, 50 );
	float t; int last = -1, begun = 0;
	Fresh();
	*ragAt = -1;
	for ( t = -100; t < 700; t += dt ) {
		int ms = (int)t; vec3_t org, dir; float a = DEG2RAD( 60 - ( ms + 100 ) * 0.7f );
		if ( ms == last ) continue;
		last = ms; cg.time = start + ms; cg.clientFrame++;
		VectorSet( org, 12, 0, 10 ); VectorSet( dir, cosf( a ), sinf( a ), 0 );
		CG_RsTrailNote( k, 0, 0, org, dir, 40, qfalse, qtrue );
		CG_RsDeathTrack( k );
		if ( ms >= 0 ) { if ( decisive && !( v->currentState.eFlags & EF_DEAD ) ) CG_RsDecisiveHit( 2 ); v->currentState.eFlags |= EF_DEAD; }
		CG_RsDeathTrack( v );
		if ( !begun ) {
			if ( ( v->currentState.eFlags & EF_DEAD ) && CG_RsRagNow( v ) ) { begun = 1; *ragAt = ms; CG_RsRagBegin( v ); }
		}
		if ( begun && !CG_RsRagSkip( v ) )
			CG_RsRagKick( v );
	}
	VectorCopy( kickSum, dirOut );
	return VectorNormalize( dirOut );
}

float CG_RsBladeWhite( int e ) { (void)e; return 0.0f; }	/* 1.3.1: cg_resolve_feel.c fica fora deste teste */

int main( void ) {
	int at, i; vec3_t d; float ref = 0, f;
	trap = &imp;
	imp.R_RegisterShader = Reg; imp.G2API_RagEffectorKick = Kick; imp.Cvar_Set = CvSet; imp.Cvar_Update = CvUpd; imp.R_AddRefEntityToScene = AddEnt;
	imp.R_AddLightToScene = AddLight; imp.FX_PlayEffectID = PlayFx; imp.G2API_GetBoltMatrix = Bolt; imp.G2API_SetRagDoll = SetRag; imp.R_AddPolysToScene = AddPolys;
	#define RS_CVAR( name, defVal, flags, desc ) setcv( &name, defVal );
	#include "cgame/rs_cg_cvars.h"
	#undef RS_CVAR
	cg.snap = &snap; snap.ps.clientNum = 1; snap.numEntities = 1; snap.entities[0].number = 2;

	// 1. cvar do motor
	setcv( &broadsword, "0" ); Q_strncpyz( broad, "0", sizeof( broad ) );
	CHECK( CG_RsRagAllowed() && broadsword.integer == 1, "rs_ragdoll 1 não ligou o cálculo do motor" );
	setcv( &rs_ragdoll, "0" ); CHECK( !CG_RsRagAllowed(), "rs_ragdoll 0 deixou o ragdoll" ); setcv( &rs_ragdoll, "1" );

	// 2. espera, direção e soma do empurrão iguais em qualquer taxa de quadros
	{
		static const float dts[] = { 8, 33.3f, 16.67f, 4, 2, 1 };
		for ( i = 0; i < 6; i++ ) {
			f = Kill( dts[i], 100000 + i * 10000, qfalse, d, &at );
			if ( !i ) ref = f;
			CHECK( at >= 220 && at < 260 + (int)dts[i], "corpo solto %d ms depois da morte", at );
			CHECK( ref > 80 && fabsf( f - ref ) < ref * 0.12f, "empurrão a %.0f fps: %.1f (125 fps: %.1f)", 1000 / dts[i], f, ref );
			CHECK( d[1] < -0.3f && d[0] > 0.2f, "direção do empurrão: %.2f %.2f %.2f", d[0], d[1], d[2] );
		}
		f = Kill( 8, 200000, qtrue, d, &at );
		CHECK( f > ref * 1.35f && at >= 120 && at < 140, "golpe decisivo: %.1f (normal %.1f) em %d ms", f, ref, at );
		setcv( &rs_ragdollPush, "0" ); CHECK( Kill( 8, 210000, qfalse, d, &at ) == 0, "rs_ragdollPush 0 empurrou" ); setcv( &rs_ragdollPush, "1" );
	}
	// 3. vivo nunca entra; morto que apareceu agora (longe) também não; corpo antigo não é empurrado
	Fresh(); cg.time = 300000;
	{ centity_t *v = Ent( 2, ET_PLAYER, 50 ); for ( i = 0; i < 100; i++ ) { cg.time += 10; CG_RsDeathTrack( v ); CHECK( !CG_RsRagNow( v ), "vivo entrou no ragdoll" ); } }
	Fresh(); { centity_t *v = Ent( 3, ET_PLAYER, 50 ); v->currentState.eFlags = EF_DEAD; for ( i = 0; i < 100; i++ ) { cg.time += 10; CHECK( !CG_RsRagNow( v ), "morto que não vi morrer entrou" ); } }
	{ centity_t *b = Ent( 70, ET_BODY, 50 ); b->currentState.eFlags = EF_DEAD; CHECK( !CG_RsRagNow( b ), "corpo antigo entrou sozinho" ); VectorClear( kickSum ); CG_RsRagBegin( b ); cg.time += 20; CG_RsRagKick( b ); CHECK( VectorLength( kickSum ) == 0, "corpo antigo empurrado" ); }
	// 4. explosão: vai com a velocidade do corpo
	Fresh(); snap.numEntities = 0; snap.ps.clientNum = 2;
	{
		centity_t *v = Ent( 2, ET_PLAYER, 50 ); int go = 0; VectorClear( kickSum );
		for ( i = 0; i < 80; i++ ) { cg.time += 8; if ( i == 5 ) { v->currentState.eFlags = EF_DEAD; VectorSet( v->currentState.pos.trDelta, 0, 500, 200 ); } CG_RsDeathTrack( v ); if ( !go && CG_RsRagNow( v ) ) { go = 1; CG_RsRagBegin( v ); } if ( go ) CG_RsRagKick( v ); }
		CHECK( go && kickSum[1] > 100 && fabsf( kickSum[0] ) < 1, "explosão: %.1f %.1f %.1f", kickSum[0], kickSum[1], kickSum[2] );
	}
	// 5. no máximo 8 começam juntos; os outros esperam a vez
	Fresh();
	{
		int started = 0, late = 0;
		for ( i = 10; i < 30; i++ ) { Ent( i, ET_NPC, i * 10.0f ); CG_RsDeathTrack( &cg_entities[i] ); }
		for ( i = 10; i < 30; i++ ) cg_entities[i].currentState.eFlags = EF_DEAD;
		cg.time += 10; for ( i = 10; i < 30; i++ ) CG_RsDeathTrack( &cg_entities[i] );
		cg.time += 300; for ( i = 10; i < 30; i++ ) if ( CG_RsRagNow( &cg_entities[i] ) ) { CG_RsRagBegin( &cg_entities[i] ); started++; }
		cg.time += 2600; for ( i = 10; i < 30; i++ ) if ( CG_RsRagNow( &cg_entities[i] ) ) { CG_RsRagBegin( &cg_entities[i] ); late++; }
		CHECK( started == 8 && late == 8, "corpos juntos: %d, depois %d", started, late );
	}
	// 6. passos do cálculo: 100 por segundo no máximo, nenhum com o jogo congelado, e o renascido recomeça
	{
		centity_t *v = &cg_entities[10]; int steps = 0;
		CG_RsRagBegin( v ); for ( i = 0; i < 1000; i++ ) { cg.time++; if ( !CG_RsRagSkip( v ) ) steps++; }
		CHECK( steps >= 99 && steps <= 101, "passos em 1 s a 1000 fps: %d", steps );
		steps = 0; for ( i = 0; i < 50; i++ ) if ( !CG_RsRagSkip( v ) ) steps++; CHECK( steps <= 1, "congelado andou %d passos", steps );
		steps = 0; for ( i = 0; i < 60; i++ ) { cg.time += 16; if ( !CG_RsRagSkip( v ) ) steps++; } CHECK( steps == 60, "a 60 fps pulou passo: %d", steps );
		v->currentState.eFlags = 0; CG_RsDeathTrack( v ); CHECK( !CG_RsRagNow( v ), "renascido ainda no ragdoll" );
	}
	// 7. corte: brilha, esfria e apaga; o pedaço termina na posição certa; o tronco não gira
	{
		vec3_t a, b, c; centity_t *l = Ent( 200, ET_GENERAL, 60 ), *o = Ent( 2, ET_PLAYER, 50 ); float y0;
		CG_RsCutColor( 0, a ); CG_RsCutColor( 0.5f, b ); CG_RsCutColor( 1, c );
		CHECK( a[0] == 1 && a[1] > 0.8f && b[0] > b[1] * 2 && c[0] < 0.01f, "cor do corte: %.2f/%.2f %.2f/%.2f %.2f", a[0], a[1], b[0], b[1], c[0] );
		o->currentState.eFlags = EF_DEAD; o->torsoBolt = 1; o->isRagging = qtrue; l->currentState.modelGhoul2 = G2_MODELPART_RARM; l->bolt4 = 3;
		ragReset = 0; CG_RsLimbMade( l, o, 5 ); CHECK( ragReset == 1, "o pedaço continuou como ragdoll" );
		ents = lights = 0; VectorClear( l->lerpAngles ); cg.time += 20; CG_RsLimbFrame( l ); y0 = l->lerpAngles[PITCH];
		CHECK( ents == 4 && lights == 2 && fabsf( y0 ) > 200, "corte novo: %d brilhos, %d luzes, giro %.0f", ents, lights, y0 );
		cg.time += 900; VectorClear( l->lerpAngles ); CG_RsLimbFrame( l ); CHECK( l->lerpAngles[PITCH] == 0, "o pedaço ficou torto: %.1f", l->lerpAngles[PITCH] );
		o->currentState.eFlags = 0; ents = 0; CG_RsLimbFrame( l ); CHECK( ents == 2, "o dono renasceu e o corte dele ainda brilha" );
		cg.time += 4000; ents = 0; CG_RsLimbFrame( l ); CHECK( ents == 0, "corte quente demais tempo" );
		l->currentState.modelGhoul2 = G2_MODELPART_WAIST; CG_RsLimbMade( l, o, 5 ); cg.time += 50; VectorClear( l->lerpAngles ); CG_RsLimbFrame( l ); CHECK( l->lerpAngles[PITCH] == 0, "o tronco girou" );
	}
	printf( "ragdoll e corte: %d conferências, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
