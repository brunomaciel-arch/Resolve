/*
RESOLVE 1.0.4 — teste do Photo mode e da câmera (cg_resolve_photo.c) fora do jogo.

Motor falso: teclas, cvars, comandos de console, relógio e traços contra uma parede.
Confere entrar e sair, congelar (demo, pausa do servidor local, servidor de outra pessoa),
movimento, mouse, limite de distância, parede, foto (comando e formato), caminho de câmera
relógio (pausa exata, passo, velocidade, sair do mesmo instante), gravação com pausa e a
montagem do AVI, voltar no tempo, luzes, esconder personagens, painel e limites da câmera de jogo.

Uso: rs_photo_test <pasta do pk3> [saída.dump idioma]
Com o dump, grava o desenho do Photo mode (painel e efeitos) para tests/resolve/photo_preview.py.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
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
static char printed[4096];
static void PrintF( const char *fmt, ... ) { char b[512]; va_list a; va_start( a, fmt ); vsnprintf( b, sizeof( b ), fmt, a ); va_end( a ); Q_strcat( printed, sizeof( printed ), b ); }

// arquivos de verdade, numa pasta temporária
static char tmp[256];
static FILE *files[16];
static int FsOpen( const char *q, fileHandle_t *f, fsMode_t mode ) {
	char path[512]; int i, len;
	snprintf( path, sizeof( path ), "%s/%s", tmp, q );
	if ( f ) *f = 0;
	for ( i = 1; i < 16 && files[i]; i++ ) ;
	if ( i == 16 ) { printf( "arquivos demais abertos\n" ); exit( 4 ); }
	files[i] = fopen( path, mode == FS_READ ? "rb" : "wb" );
	if ( !files[i] ) return -1;
	*f = i;
	if ( mode != FS_READ ) return 0;
	fseek( files[i], 0, SEEK_END ); len = (int)ftell( files[i] ); fseek( files[i], 0, SEEK_SET );
	return len;
}
static int FsRead( void *b, int len, fileHandle_t f ) { return (int)fread( b, 1, len, files[f] ); }
static int FsWrite( const void *b, int len, fileHandle_t f ) { return (int)fwrite( b, 1, len, files[f] ); }
static void FsClose( fileHandle_t f ) { fclose( files[f] ); files[f] = NULL; }
static int FsOpenCount( void ) { int i, n = 0; for ( i = 1; i < 16; i++ ) if ( files[i] ) n++; return n; }
static void CvReg( vmCvar_t *v, const char *n, const char *d, uint32_t fl ) { char b[64]; (void)v; (void)fl; CvGetStr( n, b, sizeof( b ) ); if ( !b[0] ) CvSet( n, d ); }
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
void CG_RsPhotoInit( void );
void CG_RsPhotoShutdown( void );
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

/*
O relógio do motor, como nos códigos do OpenJK e do EternalJK (Com_ModifyMsec, CL_Frame,
CL_SetCGameTime): o que o Photo mode escreve em timescale, fixedtime, cl_freezeDemo e
cl_paused decide quanto a cena anda. E o gravador: "video", "stopvideo" e "screenshot".
*/
static qboolean ejk;
static int realtime, delta, engT;	// engT: até onde o motor leu a demo
// cg_resolve_rewind.c não entra neste teste (precisa do cgame inteiro): só diz até onde dá para voltar
static int rwFirst = 50000;
int CG_RsRewindFirst( void ) { return rwFirst; }
int CG_RsClockBack( void );
static float cvf( const char *n ) { char b[64]; CvGetStr( n, b, sizeof( b ) ); return (float)atof( b ); }
static FILE *aviF;
static char aviName[256];
static int aviFrames, aviMsec0, divZero;
static int aviClosed, soundCleared, musicEarly, musicPlays;	// ao fechar um AVI o relógio do som volta: os canais têm de estar vazios antes do próximo quadro
void CG_StartMusic( qboolean f ) { musicPlays++; if ( soundCleared != aviClosed || aviF ) musicEarly++; }
static int lastTook, closedEarly;	// o motor atende a captura só no quadro seguinte: fechar antes derruba o jogo no Windows
static float aviRem;
static void P4( FILE *f, int v ) { fputc( v & 255, f ); fputc( ( v >> 8 ) & 255, f ); fputc( ( v >> 16 ) & 255, f ); fputc( ( v >> 24 ) & 255, f ); }
static byte frameMark;		// conteúdo que identifica o quadro
static void aviHead( FILE *f, int frames, int samples, int movi, int total ) {	// o mesmo desenho do CL_WriteAVIHeader
	int i;
	fwrite( "RIFF", 1, 4, f ); P4( f, total ); fwrite( "AVI LIST", 1, 8, f ); P4( f, 4 + 64 + 124 + 102 ); fwrite( "hdrlavih", 1, 8, f ); P4( f, 56 );
	P4( f, 33333 ); P4( f, 0 ); P4( f, 0 ); P4( f, 0x110 ); P4( f, frames ); P4( f, 0 ); P4( f, 2 ); P4( f, 101 ); P4( f, 64 ); P4( f, 48 ); for ( i = 0; i < 4; i++ ) P4( f, 0 );
	fwrite( "LIST", 1, 4, f ); P4( f, 116 ); fwrite( "strlstrh", 1, 8, f ); P4( f, 56 ); fwrite( "vidsMJPG", 1, 8, f );
	P4( f, 0 ); P4( f, 0 ); P4( f, 0 ); P4( f, 1 ); P4( f, 30 ); P4( f, 0 ); P4( f, frames ); P4( f, 101 ); P4( f, -1 ); P4( f, 0 ); P4( f, 0 ); P4( f, 0 );
	fwrite( "strf", 1, 4, f ); P4( f, 40 ); for ( i = 0; i < 10; i++ ) P4( f, 0 );
	fwrite( "LIST", 1, 4, f ); P4( f, 94 ); fwrite( "strlstrh", 1, 8, f ); P4( f, 56 ); fwrite( "auds", 1, 4, f );
	for ( i = 0; i < 4; i++ ) P4( f, 0 );
	P4( f, 4 ); P4( f, 176400 ); P4( f, 0 ); P4( f, samples ); P4( f, 0 ); P4( f, -1 ); P4( f, 4 ); P4( f, 0 ); P4( f, 0 );
	fwrite( "strf", 1, 4, f ); P4( f, 18 ); for ( i = 0; i < 18; i++ ) fputc( 0, f );
	fwrite( "LIST", 1, 4, f ); P4( f, movi + 4 ); fwrite( "movi", 1, 4, f );
}
static void aviOpen( const char *n ) {
	snprintf( aviName, sizeof( aviName ), "%s/videos/%s.avi", tmp, n );
	aviF = fopen( aviName, "wb" ); aviFrames = 0; aviRem = 0;
	aviHead( aviF, 0, 0, 0, 0 );
}
static void aviClose( void ) {	// cada quadro: 101 bytes de imagem (ímpar, com enchimento) e 8 de som
	int i;
	if ( !aviF ) return;
	fwrite( "idx1", 1, 4, aviF ); P4( aviF, aviFrames * 32 );
	for ( i = 0; i < aviFrames; i++ ) { fwrite( "00dc", 1, 4, aviF ); P4( aviF, 16 ); P4( aviF, 4 + i * 126 ); P4( aviF, 101 ); fwrite( "01wb", 1, 4, aviF ); P4( aviF, 0 ); P4( aviF, 4 + i * 126 + 110 ); P4( aviF, 8 ); }
	i = (int)ftell( aviF );
	fseek( aviF, 0, SEEK_SET );
	aviHead( aviF, aviFrames, aviFrames * 2, aviFrames * 126, i - 8 );
	fclose( aviF ); aviF = NULL;
}
static int engineFrames( void ) { return aviFrames; }
static char *cmdPos;		// até onde o console já executou
static void runCmds( void ) {
	char *c = cmdPos ? cmdPos : cmds, line[256], *e, name[128];
	if ( c > cmds + strlen( cmds ) ) c = cmds;	// o teste limpou a lista
	while ( ( e = strchr( c, '\n' ) ) != NULL ) {
		Q_strncpyz( line, c, (int)( e - c + 1 ) < (int)sizeof( line ) ? (int)( e - c + 1 ) : (int)sizeof( line ) );
		c = e + 1;
		if ( sscanf( line, "video %120s", name ) == 1 ) aviOpen( name );
		else if ( !strcmp( line, "stopvideo" ) ) { if ( lastTook ) closedEarly++; if ( aviF ) aviClosed++; aviClose(); }
		else if ( !strcmp( line, "soundstop" ) ) soundCleared++;
		else if ( sscanf( line, "screenshot %120s", name ) == 1 ) {
			char p[512]; FILE *f; int i;
			snprintf( p, sizeof( p ), "%s/screenshots/%s.jpg", tmp, name );
			f = fopen( p, "wb" );
			if ( f ) { for ( i = 0; i < 50 + aviMsec0 % 3; i++ ) fputc( frameMark, f ); fclose( f ); }
			aviMsec0++;
		}
	}
	cmdPos = c;
}

static void frame( int ms ) {
	qboolean take = qfalse;
	int msec = ms;

	nowMs += ms;
	runCmds();
	if ( CvInt( "fixedtime" ) ) msec = CvInt( "fixedtime" );
	else if ( cvf( "timescale" ) != 0.0f ) msec = (int)( msec * cvf( "timescale" ) );
	if ( msec < 1 && cvf( "timescale" ) != 0.0f ) msec = 1;
	if ( aviF && msec && CvInt( "cl_aviFrameRate" ) ) {
		float fps = CvInt( "cl_aviFrameRate" ) * cvf( "timescale" ), d;
		if ( fps <= 0.0f ) { divZero++; fps = 30; }
		d = 1000.0f / fps + aviRem;
		msec = (int)d; aviRem = d - msec;
		take = qtrue;
	}
	realtime += msec;
	if ( cg.demoPlayback ) {
		if ( ejk && ( cvf( "timescale" ) == 0.0f || CvInt( "cl_paused" ) ) ) delta -= msec;
		else if ( ejk || !CvInt( "cl_freezeDemo" ) ) { if ( realtime + delta > engT ) engT = realtime + delta; }
		cg.time = engT - CG_RsClockBack();
	} else if ( !( CvInt( "cl_paused" ) && CvInt( "sv_running" ) && CvInt( "sv_paused" ) ) ) {
		cg.time += msec;
	}
	frameMark++;
	CG_RsPhotoFrame();
	if ( CG_RsPhotoActive() )
		CG_RsPhotoView();
	lastTook = take;
	if ( take ) {
		int i;
		fwrite( "00dc", 1, 4, aviF ); P4( aviF, 101 ); for ( i = 0; i < 102; i++ ) fputc( i < 101 ? frameMark : 0, aviF );
		fwrite( "01wb", 1, 4, aviF ); P4( aviF, 8 ); for ( i = 0; i < 8; i++ ) fputc( 7, aviF );
		aviFrames++;
	}
}
static void frames( int n, int ms ) { while ( n-- > 0 ) frame( ms ); }

// confere um AVI pronto: tamanhos, contagens e cada entrada do índice. Devolve os quadros, ou um erro negativo.
static int G4( const byte *p ) { return p[0] | p[1] << 8 | p[2] << 16 | (int)( (unsigned)p[3] << 24 ); }
static int checkAvi( const char *name, int *sound, byte *marks ) {
	static byte b[4 << 20];
	char path[512]; FILE *f; int n, movi, msize, ix, i, v = 0, a = 0;
	snprintf( path, sizeof( path ), "%s/videos/%s.avi", tmp, name );
	f = fopen( path, "rb" ); if ( !f ) return -1;
	n = (int)fread( b, 1, sizeof( b ), f ); fclose( f );
	if ( n < 200 || memcmp( b, "RIFF", 4 ) || G4( b + 4 ) != n - 8 ) return -2;
	for ( movi = 12; movi < 400 && memcmp( b + movi, "movi", 4 ); movi++ ) ;
	msize = G4( b + movi - 4 );
	ix = movi + msize;
	if ( ix + 8 > n || memcmp( b + ix, "idx1", 4 ) || ix + 8 + G4( b + ix + 4 ) != n ) return -3;
	for ( i = ix + 8; i < n; i += 16 ) {
		const byte *c = b + movi + G4( b + i + 8 );
		if ( memcmp( c, b + i, 4 ) || G4( c + 4 ) != G4( b + i + 12 ) ) return -4;
		if ( c[2] == 'd' ) { if ( marks ) marks[v] = c[8]; v++; } else a++;
	}
	if ( G4( b + 48 ) != v ) return -5;
	if ( sound ) *sound = a;
	return v;
}
static char *savedName( void ) {	// o nome que a mensagem final deu
	static char n[128]; char *p = strstr( printed, "videos/" );
	n[0] = 0;
	while ( p && strstr( p + 1, "videos/" ) ) p = strstr( p + 1, "videos/" );
	if ( p ) sscanf( p, "videos/%120[^.]", n );
	return n;
}
// como o motor manda: a tecla e, para letras e sinais, também o caractere digitado
static void key( int k ) { CG_RsPhotoKey( k, qtrue ); if ( k > 32 && k < 127 ) CG_RsPhotoKey( k | K_CHAR_FLAG, qtrue ); CG_RsPhotoKey( k, qfalse ); }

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
	cg.time = engT = 50000; realtime = 7000; delta = 43000; rwFirst = 50000;
	VectorSet( cg.refdef.vieworg, -100, 0, 60 );
	VectorSet( cg.refdef.viewangles, 0, 0, 0 );
	cg.refdef.fov_x = 97; cg.refdef.fov_y = 73.7f;
	cg.refdef.width = W; cg.refdef.height = H;
	cgs.glconfig.vidWidth = W; cgs.glconfig.vidHeight = H;
	Q_strncpyz( cgs.mapname, "maps/mp/duel1.bsp", sizeof( cgs.mapname ) );
	CvSet( "sv_running", local ? "1" : "0" );
	CvSet( "sv_paused", "0" );
	CvSet( "timescale", "1" ); CvSet( "fixedtime", "0" ); CvSet( "com_maxfps", "125" ); CvSet( "cl_aviMotionJpeg", "0" );
	CvSet( "com_renderfps", ejk ? "0" : "" );
	CvSet( "rs_photoSaved", "" ); CvSet( "rs_photoClock", "0" ); CvSet( "rs_photoSeek", "0" );
	printed[0] = 0; cmdPos = NULL;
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
	imp.FS_Open = FsOpen; imp.FS_Read = FsRead; imp.FS_Write = FsWrite; imp.FS_Close = FsClose; imp.Cvar_Register = CvReg;
	snprintf( tmp, sizeof( tmp ), "/tmp/rs_photo_test.%d", (int)getpid() );
	{ char c[1024]; snprintf( c, sizeof( c ), "mkdir -p %s/videos/resolve_tmp %s/screenshots/resolve_tmp", tmp, tmp ); if ( system( c ) ) return 5; }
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
	CG_RsPhotoTestSet( 18, 2, 0 );	// linha "Outros personagens", congelado (pausa)
	key( A_CURSOR_RIGHT );
	CHECK( CG_RsPhotoHidePlayer( &cg_entities[1] ) && !CG_RsPhotoHidePlayer( &cg_entities[0] ), "esconde os outros e mantém você" );
	key( A_CURSOR_RIGHT );

	// navegação: a linha do alvo da órbita só vale em órbita
	CG_RsPhotoTestSet( 6, 2, 0 );	// "Câmera" (livre)
	key( A_CURSOR_DOWN );
	CHECK( CG_RsPhotoTestRow() == 8, "pula o alvo da órbita quando a câmera é livre (linha %d)", CG_RsPhotoTestRow() );

	// luz
	lights = 0;
	CG_RsPhotoTestSet( 13, 2, 0 );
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
		byte marks[4096]; int i, n;

		setcv( &rs_photoVideoTime, "5" );
		printed[0] = 0;
		CvSet( "sv_paused", "1" );
		key( A_LOW_V );
		frames( 100, 10 );
		CHECK( !strstr( cmds, "screenshot" ), "espera a contagem antes de gravar" );
		frames( 110, 10 );
		CHECK( !strstr( cmds, "video " ), "contra bots não usa o AVI do motor (só toca demo)" );
		CHECK( CvInt( "com_maxfps" ) == 30, "a tela anda no ritmo do vídeo" );
		frames( 400, 33 );
		CHECK( !strcmp( savedName(), "resolve_duel1_2026-12-21_09-05-07" ), "avisa onde salvou: %s", printed );
		n = checkAvi( savedName(), NULL, marks );
		CHECK( n == 151, "5 s a 30 quadros = 151 quadros com o primeiro e o último ponto, num AVI válido (deu %d)", n );
		for ( i = 1; i < n && marks[i] == (byte)( marks[i - 1] + 1 ); i++ ) ;
		CHECK( i == n, "nenhum quadro repetido ou perdido (quadro %d)", i );
		CHECK( CvInt( "cl_aviFrameRate" ) == 25 && CvInt( "com_maxfps" ) == 125 && CvInt( "cl_aviMotionJpeg" ) == 0, "devolve as cvars do motor" );
		CHECK( CvInt( "cl_paused" ) == 1 && CvInt( "fixedtime" ) == 0, "volta a ficar pausado" );
		CHECK( FsOpenCount() == 0, "fecha todos os arquivos" );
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

	// demo, nos dois motores: a pausa é de verdade
	for ( ejk = qfalse; ejk <= qtrue; ejk++ ) {
		const char *eng = ejk ? "EternalJK" : "OpenJK";
		int t, n, a;
		byte marks[4096];

		setcv( &rs_photoVideoFps, "30" );
		reset_world( qfalse, qtrue );
		CG_RsPhotoTestSet( 0, 0, 0 );	// sem caminho: câmera livre
		frames( 5, 16 );
		CG_RsPhoto_f();
		frame( 16 );
		t = cg.time;
		frames( 500, 16 );
		CHECK( cg.time == t, "%s: 8 s parado e a demo não saiu do lugar (%d)", eng, cg.time - t );
		key( A_PERIOD ); frames( 4, 16 );
		CHECK( cg.time == t + 33, "%s: '.' anda um quadro do vídeo (%d)", eng, cg.time - t );
		keyDown[A_SHIFT] = qtrue; key( A_PERIOD ); keyDown[A_SHIFT] = qfalse; frames( 4, 16 );
		CHECK( cg.time == t + 33 + 333, "%s: Shift+'.' anda dez (%d)", eng, cg.time - t );
		t = cg.time;
		key( A_LOW_P ); frames( 101, 10 );
		CHECK( abs( cg.time - t - 1000 ) <= 20, "%s: P toca na velocidade normal (%d em 1000 ms)", eng, cg.time - t );
		key( A_LOW_P ); frames( 3, 10 ); key( A_LOW_Z ); key( A_LOW_Z ); t = cg.time;
		key( A_LOW_P ); frames( 200, 5 ); key( A_LOW_P ); frames( 3, 5 );
		CHECK( abs( cg.time - t - 250 ) <= 12, "%s: Z Z = 1/4 da velocidade (%d em 1000 ms)", eng, cg.time - t );
		key( A_LOW_X ); key( A_LOW_X );
		t = cg.time;
		frames( 400, 16 );
		key( A_F8 );	// sai
		CHECK( !CG_RsPhotoActive(), "%s: F8 sai", eng );
		frame( 16 );
		CHECK( cg.time - t <= 17, "%s: a demo continua do mesmo instante (andou %d)", eng, cg.time - t );
		frames( 10, 16 );
		CHECK( abs( cg.time - t - 176 ) <= 17, "%s: e na velocidade normal (%d)", eng, cg.time - t );
		CHECK( cvf( "timescale" ) == 1 && CvInt( "fixedtime" ) == 0 && !CvInt( "cl_freezeDemo" ) && !CvInt( "cl_paused" ) && !CvInt( "rs_photoClock" ), "%s: nada do relógio fica para trás", eng );

		// vídeo livre, com pausa no meio
		CG_RsPhoto_f(); frames( 3, 16 );
		t = cg.time; cmds[0] = 0; printed[0] = 0;
		key( A_LOW_V );
		frames( 100, 16 );
		CHECK( cg.time == t, "%s: a cena espera a contagem (%d)", eng, cg.time - t );
		frames( 40, 16 ); n = 0;
		while ( aviFrames < 60 && n++ < 500 ) frame( 33 );
		CHECK( n < 100 && aviF, "%s: um toque só começa e continua gravando", eng );
		CHECK( abs( cg.time - t - 2000 ) <= 40, "%s: 60 quadros = 2 s de cena (%d)", eng, cg.time - t );
		key( A_LOW_P ); t = cg.time; frames( 300, 16 );
		CHECK( !aviF && engineFrames() == 60 && cg.time == t, "%s: P pausa a gravação e a cena (%d quadros, andou %d)", eng, engineFrames(), cg.time - t );
		key( A_PERIOD ); frames( 4, 16 );
		CHECK( cg.time == t + 33, "%s: pausada, o quadro a quadro funciona (%d)", eng, cg.time - t );
		key( A_LOW_P ); frames( 46, 33 );
		CHECK( aviF != NULL, "%s: P continua", eng );
		catcher &= ~KEYCATCH_CGAME;		// Esc durante a gravação: termina e salva, sem sair
		frames( 30, 16 );
		n = engineFrames();
		CHECK( CG_RsPhotoActive() && !aviF, "%s: Esc gravando termina e continua no Photo mode", eng );
		a = 0;
		{ int got = checkAvi( savedName(), &a, marks );
		CHECK( got == 60 + n && a == 60 + n, "%s: os dois trechos viram um AVI com som (%d quadros, %d de som, esperava %d)", eng, got, a, 60 + n ); }
		CHECK( closedEarly == 0, "%s: nunca fecha o AVI com uma captura na fila", eng );
		CHECK( aviClosed > 0 && soundCleared == aviClosed && musicPlays == aviClosed && !musicEarly, "%s: cada trecho fechado esvazia os canais de som e a música volta depois (%d, %d, %d)", eng, aviClosed, soundCleared, musicPlays );
		CHECK( divZero == 0, "%s: nunca grava com timescale 0", eng );
		CHECK( CvInt( "cl_aviFrameRate" ) == 25 && CvInt( "com_maxfps" ) == 125 && FsOpenCount() == 0, "%s: devolve as cvars e fecha os arquivos", eng );

		// câmera lenta: 30 quadros = 1/4 s de cena
		key( A_LOW_Z ); key( A_LOW_Z ); t = cg.time;
		aviFrames = 0; key( A_LOW_V );
		for ( n = 0; n < 400 && aviFrames < 30; n++ ) frame( 33 );
		key( A_LOW_V ); frames( 30, 16 );
		CHECK( abs( cg.time - t - 250 ) <= 24, "%s: em 1/4 da velocidade, 1 s de vídeo mostra 1/4 s (%d)", eng, cg.time - t );

		// cena parada: o relógio do motor corre, e a demo não pode saltar depois
		CG_RsPhotoTestSet( 25, 1, 0 ); key( A_CURSOR_RIGHT ); t = cg.time;
		aviFrames = 0; key( A_LOW_V );
		for ( n = 0; n < 400 && aviFrames < 90; n++ ) frame( 33 );
		key( A_LOW_V ); frames( 30, 16 );
		CHECK( cg.time == t, "%s: cena parada no vídeo não anda (%d)", eng, cg.time - t );
		key( A_F8 ); frames( 2, 16 );
		CHECK( cg.time - t <= 34, "%s: nem salta ao sair (%d)", eng, cg.time - t );

		CHECK( closedEarly == 0 && divZero == 0, "%s: idem na câmera lenta e com a cena parada", eng );

		// a demo acaba no meio da gravação: o motor fecha o AVI, o cgame salva ao sair
		CG_RsPhoto_f(); frames( 3, 16 ); printed[0] = 0;
		CG_RsPhotoTestSet( 25, 1, 0 ); key( A_CURSOR_RIGHT );
		key( A_LOW_V ); frames( 127, 16 ); frames( 40, 33 ); n = aviFrames;
		aviClose(); CG_RsPhotoShutdown();
		CHECK( checkAvi( savedName(), NULL, NULL ) == n && n >= 39, "%s: fim da demo gravando salva o vídeo (%d)", eng, checkAvi( savedName(), NULL, NULL ) );
		CHECK( cvf( "timescale" ) == 1 && CvInt( "com_maxfps" ) == 125, "%s: e devolve tudo", eng );

		// voltar quadro a quadro, gravar do passado e sair no passado
		CG_RsPhotoInit(); reset_world( qfalse, qtrue ); frames( 300, 16 );
		CG_RsPhoto_f(); frames( 3, 16 );
		t = cg.time;
		key( A_COMMA ); frames( 2, 16 );
		CHECK( cg.time == t - 33, "%s: ',' volta um quadro (%d)", eng, cg.time - t );
		keyDown[A_SHIFT] = qtrue; key( A_COMMA ); keyDown[A_SHIFT] = qfalse; frames( 2, 16 );
		CHECK( cg.time == t - 33 - 333, "%s: Shift+',' volta dez (%d)", eng, cg.time - t );
		key( A_PERIOD ); frames( 3, 16 );
		CHECK( cg.time == t - 333, "%s: '.' avança pelo que já passou (%d)", eng, cg.time - t );
		keyDown[A_SHIFT] = qtrue; key( A_PERIOD ); key( A_PERIOD ); frames( 4, 16 ); key( A_PERIOD ); keyDown[A_SHIFT] = qfalse; frames( 4, 16 );
		CHECK( cg.time == t + 333, "%s: e passa do ponto em que o motor estava (%d)", eng, cg.time - t );
		CG_RsPhotoTestSet( 2, 1, 0 ); t = cg.time; key( A_ENTER ); frames( 3, 16 );
		CHECK( cg.time == t - 5000, "%s: 'Voltar 5 segundos' (%d)", eng, cg.time - t );
		key( A_ENTER ); frames( 3, 16 );
		CHECK( cg.time == 50000, "%s: 'Voltar 5 segundos' para no começo da demo (%d)", eng, cg.time - 50000 );
		{
			int got, eng0 = engT, end; printed[0] = 0; aviFrames = 0;
			t = cg.time;
			key( A_LOW_V ); frames( 127, 16 );
			CHECK( cg.time - t <= 70, "%s: a contagem espera no passado (%d)", eng, cg.time - t );
			frames( 180, 33 );	// 6 s: passa do ponto em que o motor estava
			key( A_LOW_V ); end = cg.time; frames( 30, 16 );
			got = checkAvi( savedName(), NULL, marks );
			CHECK( end > eng0 && cg.time - end <= 1, "%s: gravou até depois do motor e parou ali (%d, %d)", eng, end - eng0, cg.time - end );
			CHECK( got > 160 && abs( ( end - t ) - got * 100 / 3 ) <= 70, "%s: sem salto na emenda: %d quadros para %d ms de cena", eng, got, end - t );
		}
		CHECK( closedEarly == 0 && divZero == 0, "%s: idem na emenda", eng );
		keyDown[A_SHIFT] = qtrue; key( A_COMMA ); keyDown[A_SHIFT] = qfalse; frames( 2, 16 );
		t = cg.time; key( A_F8 ); frames( 11, 16 );
		CHECK( abs( cg.time - t - 160 ) <= 34, "%s: sair no passado segue dali, na velocidade normal (%d)", eng, cg.time - t );
		frames( 40, 16 );
		CHECK( CG_RsClockBack() == 0 && !CvInt( "rs_photoClock" ) && abs( cg.time - t - 800 ) <= 50, "%s: até alcançar o motor, sem salto (%d)", eng, cg.time - t );

		// além do que está na memória: a demo recomeça e corre até 5 s antes, com a câmera no lugar
		CG_RsPhotoInit(); reset_world( qfalse, qtrue ); frames( 700, 16 );
		CvSet( "rs_demoName", "duel_1" );
		CG_RsPhoto_f(); frames( 3, 16 );
		CG_RsPhotoMouse( 100, 0 ); frame( 16 );
		{
			float yaw = cg.refdef.viewangles[YAW];
			t = cg.time; cmds[0] = 0;
			rwFirst = cg.time - 1000;
			CG_RsPhotoTestSet( 2, 1, 0 ); key( A_ENTER );
			CHECK( strstr( cmds, "demo \"duel_1\"" ) != NULL, "%s: reabre a demo: %s", eng, cmds );
			CG_RsPhotoShutdown();
			CG_RsPhotoInit(); cg.time = engT = 50000; realtime = 7000; delta = 43000;
			catcher = 0; VectorSet( cg.refdef.viewangles, 0, 77, 0 );
			frames( 60, 16 );
			CHECK( cg.time == t - 5000, "%s: volta 5 s exatos (%d)", eng, cg.time - t );
			CHECK( CG_RsPhotoActive() && fabsf( AngleNormalize180( cg.refdef.viewangles[YAW] - yaw ) ) < 0.1f, "%s: com a câmera onde estava", eng );
		}
		CG_RsPhotoExit(); frames( 2, 16 );
	}
	ejk = qfalse;

	// se o jogo fechou no meio de uma gravação, o próximo mapa põe tudo no lugar
	reset_world( qfalse, qtrue );
	CvSet( "rs_photoSaved", "125 25 1" ); CvSet( "com_maxfps", "30" ); CvSet( "rs_photoClock", "1" ); CvSet( "timescale", "0" );
	CG_RsPhotoInit();
	CHECK( CvInt( "com_maxfps" ) == 125 && cvf( "timescale" ) == 1, "recupera as cvars depois de uma saída brusca" );

	// servidor de outra pessoa: não congela; limite de distância; o servidor pode desligar
	reset_world( qfalse, qfalse );
	rsParams.rs_photoOnline = 0;
	CG_RsPhoto_f();
	CHECK( !CG_RsPhotoActive() && centerMsg[0], "servidor com rs_photoOnline 0 recusa" );
	rsParams.rs_photoOnline = 1;
	CG_RsPhoto_f();
	CHECK( CG_RsPhotoActive() && CvInt( "cl_paused" ) == 0, "liberado, sem pausar" );
	cmds[0] = 0;
	key( A_LOW_K ); key( A_LOW_K ); key( A_LOW_V ); frames( 200, 16 );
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

	{ char c[300]; snprintf( c, sizeof( c ), "rm -rf %s", tmp ); if ( system( c ) ) failures++; }
	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
