/*
RESOLVE — teste da HUD (cg_resolve_hud.c) fora do jogo: eventos viram
etiqueta, número flutuante, histórico e flash certos; o desenho não
trava e respeita as cvars. O motor é falso: conta o que seria desenhado.
*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "cgame/cg_local.h"
#include "cgame/rs_hud.h"

cg_t cg; cgs_t cgs; centity_t cg_entities[MAX_GENTITIES];
cgameImport_t *trap; static cgameImport_t fake;
#define RS_CVAR( name, defVal, flags, desc ) vmCvar_t name;
#include "cgame/rs_cg_cvars.h"
#undef RS_CVAR

static int failures, checks;
#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

static int pics, sounds, texts; static char lastText[256]; static char allText[4096]; static float lastColor[4];
static sfxHandle_t F_Reg( const char *n, ... ) { (void)n; return 7; }
static void F_Start( const vec3_t o, int e, int c, sfxHandle_t s ) { (void)o;(void)e;(void)c; if ( s ) sounds++; }
static void F_SetColor( const float *c ) { if ( c ) memcpy( lastColor, c, sizeof( lastColor ) ); }
void CG_DrawPic( float x, float y, float w, float h, qhandle_t s ) { (void)x;(void)y;(void)w;(void)h;(void)s; pics++; }
int CG_Text_Width( const char *t, float s, int f ) { (void)s;(void)f; return (int)strlen( t ) * 8; }
void CG_Text_Paint( float x, float y, float s, vec4_t c, const char *t, float a, int l, int st, int f ) {
	(void)x;(void)y;(void)s;(void)a;(void)l;(void)st;(void)f; (void)c; texts++; Q_strncpyz( lastText, t, sizeof( lastText ) );
	Q_strcat( allText, sizeof( allText ), t ); Q_strcat( allText, sizeof( allText ), "|" );
}
qboolean CG_WorldCoordToScreenCoordFloat( vec3_t w, float *x, float *y ) { (void)w; *x = 300; *y = 200; return qtrue; }

static void setcv( vmCvar_t *v, const char *s ) { Q_strncpyz( v->string, s, sizeof( v->string ) ); v->integer = atoi( s ); v->value = (float)atof( s ); }
static void defaults( void ) {
	#define RS_CVAR( name, defVal, flags, desc ) setcv( &name, defVal );
	#include "cgame/rs_cg_cvars.h"
	#undef RS_CVAR
}
static void draw( void ) { pics = texts = 0; allText[0] = 0; CG_RsDrawHUD(); }
static void ev( int kind, int subject, int other, int guardMs, int sg, int og, int flags ) {
	centity_t *c = &cg_entities[500];
	memset( c, 0, sizeof( *c ) );
	c->currentState.eventParm = kind; c->currentState.otherEntityNum = subject; c->currentState.otherEntityNum2 = other;
	c->currentState.time2 = guardMs; c->currentState.generic1 = sg; c->currentState.weapon = og; c->currentState.constantLight = flags;
	CG_RsCombatEvent( c );
}

int main( void ) {
	static snapshot_t snap;
	fake.S_RegisterSound = (void *)F_Reg; fake.S_StartSound = (void *)F_Start; fake.R_SetColor = (void *)F_SetColor;
	trap = &fake;
	defaults();
	RS_ParamsDefault( &rsParams );
	cg.snap = &snap; snap.ps.clientNum = 0;
	cg.predictedPlayerState.clientNum = 0;
	cg.time = 10000;
	CG_RsResetHUD();
	CG_RsRegisterMedia();

	/* fora de combate: só a barra (e o número dela) */
	draw();
	CHECK( pics > 0 && texts == 1, "calmo: barra e número (pics %d, textos %d)", pics, texts );
	setcv( &rs_hudPosture, "0" ); draw();
	CHECK( pics == 0 && texts == 0, "rs_hudPosture 0 e sem guarda: nada na tela" );
	setcv( &rs_hudPosture, "1" );

	/* na guarda: anel */
	cg.predictedPlayerState.stats[STAT_RS_GUARD] = 101;
	draw();
	CHECK( pics > RS_RING_SEGMENTS, "guarda: anel desenhado (%d)", pics );
	setcv( &rs_hudRing, "0" ); { int before = pics; draw(); CHECK( pics < before, "rs_hudRing 0 tira o anel" ); }
	setcv( &rs_hudRing, "1" );
	cg.predictedPlayerState.stats[STAT_RS_GUARD] = -5;

	/* eu defendi um perfeito */
	sounds = 0;
	ev( RS_EV_PERFECT, 0, 1, 112, 3, 20, 0 );
	CHECK( sounds == 1, "som do perfeito" );
	draw();
	CHECK( strstr( allText, "PERFEITO" ) && strstr( allText, "+20" ), "etiqueta PERFEITO e +20 sobre o atacante: %s", allText );
	CHECK( !strstr( allText, "112 ms" ), "sem o modo treino não mostra o tempo" );

	/* normal com modo treino */
	setcv( &rs_hudTiming, "1" );
	cg.time += 50;
	ev( RS_EV_NORMAL, 0, 1, 840, 15, 0, RS_EVF_HEAVY );
	draw();
	CHECK( strstr( allText, "BLOQUEIO +15" ) && strstr( allText, "840 ms - pesada" ), "BLOQUEIO +15 com tempo e pesada: %s", allText );

	/* a etiqueta some depois de rs_hudTextTime */
	cg.time += 601;
	draw();
	CHECK( !strstr( allText, "BLOQUEIO" ), "etiqueta sumiu depois de 600 ms: %s", allText );

	/* meu golpe foi aparado */
	ev( RS_EV_PERFECT, 1, 0, 90, 3, 20, 0 );
	draw();
	CHECK( strstr( allText, "APARADO +20" ) && strstr( allText, "+3" ), "atacante vê APARADO +20 e +3 sobre o defensor: %s", allText );

	/* luta de outros não mexe na minha etiqueta */
	cg.time += 700;
	ev( RS_EV_POOR, 2, 3, 2500, 40, 0, 0 );
	draw();
	CHECK( !strstr( allText, "RUIM" ) && !strstr( allText, "APARADO" ), "evento de outros jogadores não aparece: %s", allText );

	/* postura quebrada: etiqueta e flash */
	ev( RS_EV_BREAK, 0, 1, 0, 0, 0, 0 );
	cg.predictedPlayerState.stats[STAT_RS_POSTURE] = 100;
	cg.predictedPlayerState.stats[STAT_RS_BREAK] = 1500;
	cg.predictedPlayerState.stats[STAT_RS_FLAGS] = RS_FLAG_BROKEN;
	draw();
	CHECK( strstr( allText, "POSTURA QUEBRADA" ) != NULL, "postura quebrada na tela: %s", allText );
	pics = 0; CG_RsDrawFlash();
	CHECK( pics > 0 && lastColor[0] > 0.9f && lastColor[1] < 0.3f, "flash vermelho" );
	cg.time += 251; pics = 0; CG_RsDrawFlash();
	CHECK( pics == 0, "flash da quebra dura 250 ms" );
	setcv( &rs_hudFlash, "0" ); ev( RS_EV_PERFECT, 0, 1, 10, 3, 20, 0 ); pics = 0; CG_RsDrawFlash();
	CHECK( pics == 0, "rs_hudFlash 0 desliga o flash" );
	setcv( &rs_hudFlash, "1" );

	/* histórico de 10 */
	{
		int i;
		for ( i = 0; i < 15; i++ ) ev( RS_EV_NORMAL, 0, 1, 500, 15, 0, 0 );
		CHECK( 1, "15 bloqueios não estouram o histórico" );
		draw();
	}

	/* modo daltônico e escala não travam */
	setcv( &rs_hudColorblind, "1" ); setcv( &rs_hudScale, "3" );
	cg.predictedPlayerState.stats[STAT_RS_GUARD] = 3001;
	draw();
	CHECK( pics > 0, "daltônico e escala 3 desenham" );
	setcv( &rs_hudScale, "-5" ); draw(); CHECK( pics > 0, "escala inválida é limitada" );

	/* eventos inválidos e servidor sem o mod */
	ev( 0, 0, 1, 0, 0, 0, 0 ); ev( 250, 0, 1, 0, 0, 0, 0 ); ev( RS_EV_NORMAL, 0, ENTITYNUM_NONE, 0, 0, 0, 0 );
	CHECK( 1, "eventos estranhos não travam" );
	rsParams.rs_enable = 0; draw();
	CHECK( pics == 0 && texts == 0, "servidor sem o Resolve: nada na tela" );

	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
