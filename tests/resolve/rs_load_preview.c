/*
RESOLVE — prévia da tela de carregamento do mapa (cg_resolve_load.c) fora do jogo.

Usa o código de verdade do cgame com um motor falso (rs_fake_engine.inc) e grava os
retângulos para tests/resolve/ui_preview.py desenhar com as imagens do pk3.

Uso: rs_load_preview <pasta do pk3> <saída.dump> <largura> <altura> <idioma> [etapa 0-8] [mapa]
*/
#include "cgame/cg_local.h"

static const char *pk3;
static FILE *dump;
static int W = 1920, H = 1080;
static vec4_t curColor = { 1, 1, 1, 1 };

#include "rs_fake_engine.inc"

cg_t cg;
cgs_t cgs;
static cgameImport_t imp;
cgameImport_t *trap;

static char csServer[1024], csSystem[256], csMessage[128], csMotd[128];
const char *CG_ConfigString( int index ) {
	switch ( index ) {
	case CS_SERVERINFO: return csServer;
	case CS_SYSTEMINFO: return csSystem;
	case CS_MESSAGE: return csMessage;
	case CS_MOTD: return csMotd;
	default: return "";
	}
}
const char *BG_GetGametypeString( int gt ) { return "Game"; }

static void PrintImpl( const char *fmt, ... ) { va_list a; va_start( a, fmt ); vfprintf( stderr, fmt, a ); va_end( a ); }
static NORETURN void ErrorImpl( int level, const char *fmt, ... ) { va_list a; va_start( a, fmt ); vfprintf( stderr, fmt, a ); va_end( a ); exit( 3 ); }
void (*Com_Printf)( const char *msg, ... ) = PrintImpl;
NORETURN_PTR void (*Com_Error)( int level, const char *error, ... ) = ErrorImpl;
static int Ms( void ) { return 23500; }

qboolean CG_RsDrawLoading( void );

int main( int argc, char **argv ) {
	const char *map = argc > 7 ? argv[7] : "mp/duel1";
	if ( argc < 6 ) { fprintf( stderr, "uso: pk3 dump w h idioma [etapa] [mapa]\n" ); return 1; }
	pk3 = argv[1];
	dump = fopen( argv[2], "w" );
	W = atoi( argv[3] ); H = atoi( argv[4] );

	imp.Milliseconds = Ms;
	imp.Cvar_VariableStringBuffer = CvGetStr;
	imp.R_RegisterFont = RegisterFont;
	imp.R_Font_StrLenPixels = StrLenI;
	imp.ext.R_Font_StrLenPixels = StrLenF;
	imp.R_Font_DrawString = DrawString;
	imp.R_SetColor = SetColor;
	imp.R_DrawStretchPic = StretchPic;
	imp.R_RegisterShaderNoMip = RegShader;
	imp.FS_Open = FSOpen;
	imp.FS_Read = FSRead;
	imp.FS_Close = FSClose;
	trap = &imp;

	cgs.glconfig.vidWidth = W;
	cgs.glconfig.vidHeight = H;
	cgs.gametype = GT_DUEL;
	cg.loadLCARSStage = argc > 6 ? atoi( argv[6] ) : 5;
	Q_strncpyz( cg.infoScreenText, "DL-44 Heavy Blaster Pistol", sizeof( cg.infoScreenText ) );
	Com_sprintf( csServer, sizeof( csServer ), "\\sv_hostname\\^5Saber ^7Club\\mapname\\%s\\g_gametype\\3\\duel_fraglimit\\10"
		"\\timelimit\\15\\g_maxForceRank\\7\\g_weaponDisable\\65531", map );
	Q_strncpyz( csSystem, "\\sv_pure\\1\\sv_cheats\\0", sizeof( csSystem ) );
	Q_strncpyz( csMessage, "Bespin Courtyard", sizeof( csMessage ) );
	Q_strncpyz( csMotd, "Resolve rules: perfect window 150 ms", sizeof( csMotd ) );
	CvSet( "ui_rsTheme", "1" );
	CvSet( "ui_rsLang", argv[5] );
	CvSet( "sv_running", "0" );
	CvSet( "r_fontSharpness", "1" );

	if ( !CG_RsDrawLoading() ) {
		fprintf( stderr, "a tela nova não desenhou (fontes do pk3?)\n" );
		return 2;
	}
	fclose( dump );
	return 0;
}
