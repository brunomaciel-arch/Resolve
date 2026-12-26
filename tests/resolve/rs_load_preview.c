/*
RESOLVE — prévia da tela de carregamento do mapa (cg_resolve_load.c) fora do jogo.

Usa o código de verdade do cgame com um motor falso (rs_fake_engine.inc) e grava os
retângulos para tests/resolve/ui_preview.py desenhar com as imagens do pk3.

Uso: rs_load_preview <pasta do pk3> <saída.dump> <largura> <altura> <idioma> [etapa 0-8] [mapa]
*/
#include "cgame/cg_local.h"
#include "game/bg_saga.h"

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
qboolean CG_RsDrawScoreboard( float fade );
// o placar lê estes do resto do cgame
vmCvar_t cg_scoreboardBots;
int cg_siegeWinTeam;
siegeClass_t bgSiegeClasses[MAX_SIEGE_CLASSES];
static snapshot_t fakeSnap;

// RS_SCORE=ffa|team: placar com jogadores falsos no lugar da tela de carregamento
static void FakeScores( qboolean team ) {
	static const char *names[] = { "^5Nevan", "Rosh", "Tavion", "^1Desann", "Kyle", "Luke", "Jan", "Alora", "Cultist", "Boba" };
	int i, n = 10;
	cgs.maxclients = 32;
	cgs.gametype = team ? GT_TEAM : GT_FFA;
	cg.numScores = n;
	for ( i = 0; i < n; i++ ) {
		clientInfo_t *ci = &cgs.clientinfo[i];
		Q_strncpyz( ci->name, names[i], sizeof( ci->name ) );
		ci->infoValid = qtrue;
		ci->botSkill = i == 0 ? -1 : 3;
		ci->siegeIndex = -1;
		ci->team = i == n - 1 ? TEAM_SPECTATOR : team ? ( i % 2 ? TEAM_BLUE : TEAM_RED ) : TEAM_FREE;
		cg.scores[i].client = i;
		cg.scores[i].score = 24 - i * 2;
		cg.scores[i].ping = i == 0 ? 12 : 0;
		cg.scores[i].time = 9;
	}
	cgs.clientinfo[2].powerups = 1 << PW_REDFLAG;
	cg_scoreboardBots.integer = 1;
	cg.teamScores[0] = 3;
	cg.teamScores[1] = 5;
	fakeSnap.ps.clientNum = 0;
	fakeSnap.ps.persistant[PERS_TEAM] = team ? TEAM_RED : TEAM_FREE;
	fakeSnap.ps.persistant[PERS_RANK] = 0;
	fakeSnap.ps.persistant[PERS_SCORE] = 24;
	fakeSnap.ps.stats[STAT_CLIENTS_READY] = 1 << 3;
	cg.snap = &fakeSnap;
	Q_strncpyz( cg.killerName, "Tavion", sizeof( cg.killerName ) );
}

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

	if ( getenv( "RS_SCORE" ) ) {
		FakeScores( !strcmp( getenv( "RS_SCORE" ), "team" ) );
		if ( !CG_RsDrawScoreboard( 1.0f ) ) {
			fprintf( stderr, "o placar novo não desenhou\n" );
			return 2;
		}
		fclose( dump );
		return 0;
	}
	if ( !CG_RsDrawLoading() ) {
		fprintf( stderr, "a tela nova não desenhou (fontes do pk3?)\n" );
		return 2;
	}
	fclose( dump );
	return stretched ? 3 : 0;	// letra esticada = borrada
}
