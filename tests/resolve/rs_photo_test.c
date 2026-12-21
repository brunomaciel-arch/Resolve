/*
RESOLVE 1.0.4 — teste do Photo mode e da câmera (cg_resolve_photo.c) fora do jogo.

Motor falso: teclas, cvars, comandos de console, relógio e traços contra uma parede.
Confere entrar e sair, congelar (demo, pausa do servidor local, servidor de outra pessoa),
movimento, mouse, limite de distância, parede, foto (comando e formato), caminho de câmera
com gravação de vídeo, luzes, esconder personagens, painel e limites da câmera de jogo.

Uso: rs_photo_test <pasta do pk3> [saída.dump idioma]
Com o dump, grava o desenho do Photo mode (painel e efeitos) para tests/resolve/photo_preview.py.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cgame/cg_local.h"
#include "ui/keycodes.h"

static const char *pk3 = ".";
static FILE *dump;
static int W = 1920, H = 1080;
static vec4_t curColor = { 1, 1, 1, 1 };
#include "rs_fake_engine.inc"

cg_t cg;
cgs_t cgs;
centity_t cg_entities[MAX_GENTITIES];
static cgameImport_t imp;
cgameImport_t *trap;

#define RS_CVAR( name, defVal, flags, desc ) vmCvar_t name;
#include "cgame/rs_cg_cvars.h"
#undef RS_CVAR
vmCvar_t cg_thirdPersonRange, cg_thirdPersonVertOffset, cg_thirdPersonHorzOffset, cg_thirdPersonAngle, cg_thirdPersonPitchOffset;

static int failures, checks;
#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

static void PrintImpl( const char *fmt, ... ) { (void)fmt; }
static NORETURN void ErrorImpl( int level, const char *fmt, ... ) { va_list a; va_start( a, fmt ); vfprintf( stderr, fmt, a ); va_end( a ); exit( 3 ); }
void (*Com_Printf)( const char *msg, ... ) = PrintImpl;
NORETURN_PTR void (*Com_Error)( int level, const char *error, ... ) = ErrorImpl;

// ---------------------------------------------------------------- motor falso
static int nowMs = 100000;
static int Ms( void ) { return nowMs; }
static int RealTimeF( qtime_t *t ) { memset( t, 0, sizeof( *t ) ); t->tm_year = 126; t->tm_mon = 11; t->tm_mday = 21; t->tm_hour = 9; t->tm_min = 5; t->tm_sec = 7; return 0; }
static int catcher;
static int GetCatcher( void ) { return catcher; }
static void SetCatcher( int c ) { catcher = c; }
static qboolean keyDown[MAX_KEYS];
static qboolean IsDown( int k ) { return ( k >= 0 && k < MAX_KEYS ) ? keyDown[k] : qfalse; }
static int GetKey( const char *b ) { return !Q_stricmp( b, "rs_photo" ) ? A_F8 : -1; }
static char cmds[8192];
static void SendCmd( const char *t ) { Q_strcat( cmds, sizeof( cmds ), t ); }
static int lights;
static void AddLight( const vec3_t o, float i, float r, float g, float b ) { (void)o; (void)i; (void)r; (void)g; (void)b; lights++; }
static void PrintF( const char *fmt, ... ) { (void)fmt; }
static void CvSetF( const char *n, const char *v ) {
	CvSet( n, v );
	// as cvars do Resolve registradas no cgame acompanham (o motor faz isso no Cvar_Update)
	#define RS_CVAR( name, defVal, flags, desc ) if ( !Q_stricmp( n, #name ) ) { Q_strncpyz( name.string, v, sizeof( name.string ) ); name.integer = atoi( v ); name.value = (float)atof( v ); }
	#include "cgame/rs_cg_cvars.h"
	#undef RS_CVAR
}
static int CvInt( const char *n ) { char b[64]; CvGetStr( n, b, sizeof( b ) ); return atoi( b ); }

// parede: plano x = wallX (0 = sem parede)
static float wallX;
void CG_Trace( trace_t *result, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int skipNumber, int mask ) {
	(void)mins; (void)maxs; (void)skipNumber; (void)mask;
	memset( result, 0, sizeof( *result ) );
	result->fraction = 1.0f;
	VectorCopy( end, result->endpos );
	if ( wallX != 0.0f && end[0] > wallX - 4.0f && start[0] <= wallX - 4.0f && end[0] != start[0] ) {
		float f = ( wallX - 4.0f - start[0] ) / ( end[0] - start[0] );
		result->fraction = f;
		{ int k; for ( k = 0; k < 3; k++ ) result->endpos[k] = start[k] + f * ( end[k] - start[k] ); }
	}
}
int CG_PointContents( const vec3_t p, int pass ) { (void)p; (void)pass; return 0; }
static char centerMsg[256];
void CG_CenterPrint( const char *str, int y, int cw ) { (void)y; (void)cw; Q_strncpyz( centerMsg, str, sizeof( centerMsg ) ); }
static char argv1[64];
const char *CG_Argv( int arg ) { return arg == 1 ? argv1 : "rs_cam"; }
qboolean CG_WorldCoordToScreenCoordFloat( vec3_t w, float *x, float *y ) { *x = 300 + w[1] * 0.2f; *y = 250 - w[2] * 0.2f; return qtrue; }
const char *CG_ConfigString( int index ) { (void)index; return ""; }

// cg_resolve_photo.c
qboolean CG_RsPhotoActive( void );
void CG_RsPhoto_f( void );
void CG_RsPhotoExit( void );
void CG_RsPhotoFrame( void );
void CG_RsPhotoView( void );
void CG_RsPhotoAddLights( void );
qboolean CG_RsPhotoHidePlayer( centity_t *cent );
qboolean CG_RsPhotoDraw2D( void );
qboolean CG_RsPhotoKey( int key, qboolean down );
qboolean CG_RsPhotoMouse( int dx, int dy );
float CG_RsCamRange( float want );
float CG_RsCamSide( float want );
void CG_RsPhotoTestSet( int row, int freeze, int pathN );
int CG_RsPhotoTestRow( void );
void CG_RsPhotoTestPath( const float *keys, int n, float u, float *out );

static void setcv( vmCvar_t *v, const char *s ) { Q_strncpyz( v->string, s, sizeof( v->string ) ); v->integer = atoi( s ); v->value = (float)atof( s ); }
static void defaults( void ) {
	#define RS_CVAR( name, defVal, flags, desc ) setcv( &name, defVal ); CvSet( #name, defVal );
	#include "cgame/rs_cg_cvars.h"
	#undef RS_CVAR
}

static snapshot_t snap;

static void frame( int ms ) {
	nowMs += ms;
	cg.time += ms;
	CG_RsPhotoFrame();
	if ( CG_RsPhotoActive() )
		CG_RsPhotoView();
}
static void key( int k ) { CG_RsPhotoKey( k, qtrue ); CG_RsPhotoKey( k, qfalse ); }

static void reset_world( qboolean local, qboolean demo ) {
	if ( CG_RsPhotoActive() ) CG_RsPhotoExit();
	memset( &snap, 0, sizeof( snap ) );
	memset( keyDown, 0, sizeof( keyDown ) );
	snap.ps.clientNum = 0;
	snap.ps.viewheight = 36;
	VectorSet( snap.ps.origin, 0, 0, 0 );
	cg.snap = &snap;
	cg.predictedPlayerState = snap.ps;
	cg.demoPlayback = demo;
	cg.clientNum = 0;
	cg.time = 50000;
	VectorSet( cg.refdef.vieworg, -100, 0, 60 );
	VectorSet( cg.refdef.viewangles, 0, 0, 0 );
	cg.refdef.fov_x = 97; cg.refdef.fov_y = 73.7f;
	cg.refdef.width = W; cg.refdef.height = H;
	cgs.glconfig.vidWidth = W; cgs.glconfig.vidHeight = H;
	Q_strncpyz( cgs.mapname, "maps/mp/duel1.bsp", sizeof( cgs.mapname ) );
	CvSet( "sv_running", local ? "1" : "0" );
	CvSet( "sv_paused", "0" );
	CvSet( "cl_paused", "0" );
	CvSet( "cl_freezeDemo", "0" );
	CvSet( "sensitivity", "5" ); CvSet( "m_yaw", "0.022" ); CvSet( "m_pitch", "0.022" );
	CvSet( "r_screenshotJpegQuality", "90" ); CvSet( "cl_aviFrameRate", "25" );
	CvSet( "r_DynamicGlow", "1" ); CvSet( "r_DynamicGlowIntensity", "1.13" );
	catcher = 0; cmds[0] = 0; wallX = 0; lights = 0; centerMsg[0] = 0;
	RS_ParamsDefault( &rsParams );
	rsParams.rs_enable = 1;
	cgs.clientinfo[1].infoValid = qtrue;
	Q_strncpyz( cgs.clientinfo[1].name, "^1Desann", sizeof( cgs.clientinfo[1].name ) );
	cg_entities[1].currentValid = qtrue;
	cg_entities[1].currentState.number = 1;
	VectorSet( cg_entities[1].lerpOrigin, 120, 0, 0 );
	cg_entities[0].currentState.number = 0;
}

int main( int argc, char **argv ) {
	if ( argc > 1 ) pk3 = argv[1];

	imp.Print = PrintF;
	imp.Milliseconds = Ms;
	imp.RealTime = RealTimeF;
	imp.Cvar_Set = CvSetF;
	imp.Cvar_VariableStringBuffer = CvGetStr;
	imp.SendConsoleCommand = SendCmd;
	imp.Key_GetCatcher = GetCatcher;
	imp.Key_SetCatcher = SetCatcher;
	imp.Key_IsDown = IsDown;
	imp.Key_GetKey = GetKey;
	imp.R_RegisterShaderNoMip = RegShader;
	imp.R_SetColor = SetColor;
	imp.R_DrawStretchPic = StretchPic;
	imp.R_AddLightToScene = AddLight;
	imp.R_RegisterFont = RegisterFont;
	imp.R_Font_StrLenPixels = StrLenI;
	imp.R_Font_DrawString = DrawString;
	imp.R_Font_HeightPixels = HeightPixels;
	trap = &imp;
	cgs.media.whiteShader = Sh( "white" );
	defaults();
	CvSet( "ui_rsLang", "pt" );

	// --- câmera de jogo: limites do servidor
	RS_ParamsDefault( &rsParams );
	CHECK( CG_RsCamRange( 80 ) == 80, "distância comum passa" );
	CHECK( CG_RsCamRange( 500 ) == rsParams.rs_camMaxRange, "distância acima do limite é cortada (%g)", CG_RsCamRange( 500 ) );
	CHECK( CG_RsCamRange( -500 ) == -rsParams.rs_camMaxRange, "distância negativa também" );
	CHECK( CG_RsCamSide( 100 ) == rsParams.rs_camMaxSide && CG_RsCamSide( -100 ) == -rsParams.rs_camMaxSide, "ombro limitado dos dois lados" );
	rsParams.rs_camMaxRange = 0;
	CHECK( CG_RsCamRange( 900 ) == 900, "rs_camMaxRange 0 = sem limite" );

	// --- próprio jogo contra bots: pausa o servidor local
	reset_world( qtrue, qfalse );
	CG_RsPhoto_f();
	CHECK( CG_RsPhotoActive(), "entra no Photo mode" );
	CHECK( catcher & KEYCATCH_CGAME, "pega as teclas" );
	CHECK( CvInt( "cl_paused" ) == 1, "pede a pausa do servidor local" );
	CvSet( "sv_paused", "1" );
	frame( 16 );
	{
		char b[64]; CvGetStr( "cl_paused", b, sizeof( b ) );
		CHECK( !strcmp( b, "1" ), "continua pausado com o servidor pausado" );
	}
	CHECK( cg.renderingThirdPerson, "mostra o próprio personagem" );
	CHECK( fabsf( cg.refdef.vieworg[0] + 100 ) < 0.01f, "começa onde a câmera do jogo estava" );

	// andar para frente 1 s a 220/s
	keyDown[A_LOW_W] = qtrue;
	{ int i; for ( i = 0; i < 50; i++ ) frame( 20 ); }
	keyDown[A_LOW_W] = qfalse;
	frame( 20 );
	CHECK( fabsf( cg.refdef.vieworg[0] - ( -100 + 220 ) ) < 3.0f, "W anda %d unidades em 1 s (andou %.1f)", rs_photoSpeed.integer, cg.refdef.vieworg[0] + 100 );
	// Shift = 3x
	keyDown[A_LOW_D] = qtrue; keyDown[A_SHIFT] = qtrue;
	{ int i; for ( i = 0; i < 10; i++ ) frame( 20 ); }
	keyDown[A_LOW_D] = qfalse; keyDown[A_SHIFT] = qfalse;
	frame( 20 );
	CHECK( fabsf( cg.refdef.vieworg[1] - ( -132 ) ) < 3.0f, "Shift+D anda 3x para a direita (y = %.1f)", cg.refdef.vieworg[1] );

	// mouse: 100 de deslocamento para a direita = yaw -11
	CG_RsPhotoMouse( 100, 0 );
	frame( 16 );
	CHECK( fabsf( AngleNormalize180( cg.refdef.viewangles[YAW] ) + 11.0f ) < 0.05f, "mouse gira (yaw %.2f)", cg.refdef.viewangles[YAW] );
	CG_RsPhotoMouse( -100, 0 );
	frame( 16 );

	// parede em x = 200: não passa
	wallX = 200;
	keyDown[A_LOW_W] = qtrue;
	{ int i; for ( i = 0; i < 100; i++ ) frame( 20 ); }
	keyDown[A_LOW_W] = qfalse;
	CHECK( cg.refdef.vieworg[0] <= 196.01f, "não atravessa a parede (x = %.1f)", cg.refdef.vieworg[0] );
	wallX = 0;

	// roda do mouse = lente
	{
		float before = cg.refdef.fov_y;
		key( A_MWHEELUP );
		frame( 16 );
		CHECK( cg.refdef.fov_y < before, "roda para cima fecha a lente" );
		CHECK( fabsf( cg.refdef.fov_x - RAD2DEG( 2.0f * atanf( tanf( DEG2RAD( cg.refdef.fov_y ) * 0.5f ) * W / H ) ) ) < 0.05f, "fov_x segue a proporção da tela" );
	}
	// Q inclina
	keyDown[A_LOW_Q] = qtrue;
	{ int i; for ( i = 0; i < 25; i++ ) frame( 20 ); }
	keyDown[A_LOW_Q] = qfalse;
	CHECK( fabsf( cg.refdef.viewangles[ROLL] + 20.0f ) < 1.0f, "Q inclina 40 graus/s (roll %.1f)", cg.refdef.viewangles[ROLL] );
	key( A_LOW_R );
	frame( 16 );
	CHECK( fabsf( cg.refdef.viewangles[ROLL] ) < 0.01f && fabsf( cg.refdef.fov_y - 73.7f ) < 0.01f, "R volta a lente e a inclinação" );

	// foto em JPG: some a interface, manda o comando, avisa
	cmds[0] = 0;
	key( A_MOUSE1 );
	{
		int i, drewPanel = 0;
		for ( i = 0; i < 6; i++ ) {
			frame( 16 );
			dump = fopen( "/dev/null", "w" );
			CG_RsPhotoDraw2D();
			fclose( dump ); dump = NULL;
		}
		(void)drewPanel;
	}
	CHECK( strstr( cmds, "screenshot resolve_duel1_2026-12-21_09-05-07" ) != NULL, "comando da foto com mapa e data: %s", cmds );
	CHECK( CvInt( "r_screenshotJpegQuality" ) == 95, "JPG em qualidade 95 durante o Photo mode" );
	setcv( &rs_photoFormat, "1" );
	cmds[0] = 0;
	key( A_MOUSE1 );
	{ int i; for ( i = 0; i < 6; i++ ) frame( 16 ); }
	CHECK( strstr( cmds, "screenshot_png resolve_duel1_" ) != NULL, "PNG quando rs_photoFormat 1: %s", cmds );
	setcv( &rs_photoFormat, "0" );

	// esconder os outros personagens pelo painel
	CHECK( !CG_RsPhotoHidePlayer( &cg_entities[1] ), "outros aparecem por padrão" );
	CG_RsPhotoTestSet( 15, 2, 0 );	// linha "Outros personagens", congelado (pausa)
	key( A_CURSOR_RIGHT );
	CHECK( CG_RsPhotoHidePlayer( &cg_entities[1] ) && !CG_RsPhotoHidePlayer( &cg_entities[0] ), "esconde os outros e mantém você" );
	key( A_CURSOR_RIGHT );

	// navegação: a linha do alvo da órbita só vale em órbita
	CG_RsPhotoTestSet( 3, 2, 0 );	// "Câmera" (livre)
	key( A_CURSOR_DOWN );
	CHECK( CG_RsPhotoTestRow() == 5, "pula o alvo da órbita quando a câmera é livre (linha %d)", CG_RsPhotoTestRow() );

	// luz
	lights = 0;
	CG_RsPhotoTestSet( 10, 2, 0 );
	key( A_ENTER );
	CG_RsPhotoAddLights();
	CHECK( lights == 1, "uma luz colocada" );

	// órbita em volta do Desann (T)
	key( A_LOW_T );
	frame( 16 );
	{
		vec3_t d; float dist;
		VectorSubtract( cg_entities[1].lerpOrigin, cg.refdef.vieworg, d );
		d[2] += 24;
		dist = VectorLength( d );
		vectoangles( d, d );
		CHECK( fabsf( AngleNormalize180( d[YAW] - cg.refdef.viewangles[YAW] ) ) < 0.5f, "a órbita olha para o alvo" );
		CHECK( dist > 10.0f, "a órbita fica longe do alvo (%.1f)", dist );
	}
	key( A_LOW_F );	// volta à câmera livre

	// caminho de câmera e vídeo
	cmds[0] = 0;
	key( A_LOW_K );
	keyDown[A_LOW_A] = qtrue; { int i; for ( i = 0; i < 25; i++ ) frame( 20 ); } keyDown[A_LOW_A] = qfalse;
	key( A_LOW_K );
	keyDown[A_SPACE] = qtrue; { int i; for ( i = 0; i < 25; i++ ) frame( 20 ); } keyDown[A_SPACE] = qfalse;
	key( A_LOW_K );
	{
		int i, frames = 0, shots = 0;
		const char *c;
		setcv( &rs_photoVideoTime, "5" );
		key( A_LOW_V );
		CHECK( !strstr( cmds, "video " ), "contra bots não usa o AVI do motor (só toca demo)" );
		for ( i = 0; i < 400 && CvInt( "r_screenshotJpegQuality" ) == 95 && strlen( cmds ) < sizeof( cmds ) - 200; i++ ) {
			frame( 3 ); frames++;
			if ( !strstr( cmds, "0151" ) ) continue;
			break;
		}
		for ( c = cmds; ( c = strstr( c, "screenshot resolve_duel1_" ) ) != NULL; c++ ) shots++;
		CHECK( strstr( cmds, "screenshot resolve_duel1_2026-12-21_09-05-07/0001" ) != NULL, "contra bots grava quadros JPG numa pasta: %.80s", cmds );
		CHECK( shots == 151, "5 s a 30 quadros = 151 quadros com o primeiro e o último ponto (foram %d)", shots );
		frame( 3 ); frame( 3 );
		CHECK( CvInt( "cl_aviFrameRate" ) == 25, "não mexe no cl_aviFrameRate fora de demo" );
	}

	// sair com Esc: o motor tira a captura; devolve pausa, qualidade do JPG e brilho
	catcher &= ~KEYCATCH_CGAME;
	frame( 16 );
	CHECK( !CG_RsPhotoActive(), "Esc sai" );
	CHECK( CvInt( "cl_paused" ) == 0, "tira a pausa ao sair" );
	CHECK( CvInt( "r_screenshotJpegQuality" ) == 90, "devolve a qualidade do JPG" );

	// servidor local com outro humano: não pausa, avisa
	reset_world( qtrue, qfalse );
	CG_RsPhoto_f();
	{ int i; for ( i = 0; i < 14; i++ ) frame( 16 ); }
	CHECK( CvInt( "cl_paused" ) == 0, "sem pausa do servidor, volta cl_paused a 0" );
	CG_RsPhoto_f();
	CHECK( !CG_RsPhotoActive(), "/rs_photo de novo sai" );

	// demo: congela e o '.' anda um pouco
	reset_world( qfalse, qtrue );
	CG_RsPhoto_f();
	CHECK( CvInt( "cl_freezeDemo" ) == 1, "demo congelada" );
	key( A_PERIOD );
	CHECK( CvInt( "cl_freezeDemo" ) == 0, "'.' solta a demo" );
	frame( 16 ); frame( 16 );
	CHECK( CvInt( "cl_freezeDemo" ) == 1, "e congela de novo" );
	cmds[0] = 0;
	key( A_LOW_K );
	keyDown[A_LOW_W] = qtrue; { int i; for ( i = 0; i < 10; i++ ) frame( 20 ); } keyDown[A_LOW_W] = qfalse;
	key( A_LOW_K );
	setcv( &rs_photoVideoTime, "2" );
	key( A_LOW_V );
	CHECK( strstr( cmds, "video resolve_duel1_" ) != NULL && CvInt( "cl_aviFrameRate" ) == 30, "em demo grava AVI a 30 quadros: %s", cmds );
	{ int i; for ( i = 0; i < 200 && !strstr( cmds, "stopvideo" ); i++ ) frame( 3 ); }
	CHECK( strstr( cmds, "stopvideo" ) && CvInt( "cl_aviFrameRate" ) == 25, "para o AVI e devolve o cl_aviFrameRate" );
	key( A_F8 );	// a tecla do /rs_photo também sai
	CHECK( !CG_RsPhotoActive() && CvInt( "cl_freezeDemo" ) == 0, "F8 sai e solta a demo" );

	// servidor de outra pessoa: não congela; limite de distância; o servidor pode desligar
	reset_world( qfalse, qfalse );
	rsParams.rs_photoOnline = 0;
	CG_RsPhoto_f();
	CHECK( !CG_RsPhotoActive() && centerMsg[0], "servidor com rs_photoOnline 0 recusa" );
	rsParams.rs_photoOnline = 1;
	CG_RsPhoto_f();
	CHECK( CG_RsPhotoActive() && CvInt( "cl_paused" ) == 0, "liberado, sem pausar" );
	cmds[0] = 0;
	key( A_LOW_K ); key( A_LOW_K ); key( A_LOW_V );
	CHECK( !strstr( cmds, "video" ) && !strstr( cmds, "screenshot" ), "em servidor de outra pessoa não grava vídeo" );
	keyDown[A_LOW_W] = qtrue;
	{ int i; for ( i = 0; i < 200; i++ ) frame( 20 ); }
	keyDown[A_LOW_W] = qfalse;
	{
		vec3_t anchor = { 0, 0, 36 };
		float d = Distance( anchor, cg.refdef.vieworg );
		CHECK( d <= rsParams.rs_photoMaxRange + 0.5f, "fica a até %d do jogador (%.1f)", rsParams.rs_photoMaxRange, d );
	}
	CG_RsPhotoExit();

	// caminho: começa no primeiro ponto, termina no último, passa pelo meio
	{
		float keys[3 * 7] = { 0, 0, 0, 0, 0, 0, 60,   100, 0, 0, 0, 90, 0, 50,   200, 100, 0, 0, 180, 0, 40 };
		float o[7];
		CG_RsPhotoTestPath( keys, 3, 0.0f, o );
		CHECK( fabsf( o[0] ) < 0.01f && fabsf( o[6] - 60 ) < 0.01f, "u=0 é o primeiro ponto" );
		CG_RsPhotoTestPath( keys, 3, 1.0f, o );
		CHECK( fabsf( o[0] - 200 ) < 0.01f && fabsf( o[4] - 180 ) < 0.01f, "u=1 é o último ponto" );
		CG_RsPhotoTestPath( keys, 3, 0.5f, o );
		CHECK( fabsf( o[0] - 100 ) < 0.01f && fabsf( o[4] - 90 ) < 0.01f, "u=0.5 passa pelo ponto do meio" );
	}

	// --- prévia: painel e efeitos (com o desenho de verdade e as fontes do pk3)
	if ( argc > 3 ) {
		dump = fopen( argv[2], "w" );
		CvSet( "ui_rsLang", argv[3] );
		reset_world( qtrue, qfalse );
		CG_RsPhoto_f();
		CvSet( "sv_paused", "1" );
		frame( 16 );
		setcv( &rs_photoFilter, "3" ); setcv( &rs_photoVignette, "60" ); setcv( &rs_photoBars, "1" ); setcv( &rs_photoGuide, "1" );
		setcv( &rs_photoMark, "1" ); setcv( &rs_photoGrain, "1" );
		CG_RsPhotoTestSet( 5, 2, 3 );
		fprintf( dump, "SCENE painel\n" );
		CG_RsPhotoDraw2D();
		// a foto: os mesmos efeitos, sem a interface
		key( A_MOUSE1 );
		frame( 16 );
		fprintf( dump, "SCENE foto\n" );
		CG_RsPhotoDraw2D();
		fclose( dump );
	}

	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
