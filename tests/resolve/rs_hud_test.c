/*
RESOLVE — teste da HUD (cg_resolve_hud.c) fora do jogo: eventos viram
etiqueta, número flutuante, histórico e flash certos; a HUD completa e a
barra central desenham, respeitam as cvars e a proporção da tela.
O motor é falso: conta o que seria desenhado.

Com a variável de ambiente RS_HUD_DUMP=<arquivo>, grava os desenhos de
algumas cenas para tests/resolve/hud_preview.py montar uma imagem.
*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "cgame/cg_local.h"
#include "cgame/rs_hud.h"
#include "game/bg_vehicles.h"
#include "ui/keycodes.h"

cg_t cg; cgs_t cgs; centity_t cg_entities[MAX_GENTITIES];
cgameImport_t *trap; static cgameImport_t fake;
#define RS_CVAR( name, defVal, flags, desc ) vmCvar_t name;
#include "cgame/rs_cg_cvars.h"
#undef RS_CVAR

static int failures, checks;
#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

#include "ui/rs_draw.h"
#include "tests/resolve/rs_draw_fake.inc"
static int count( const char *what ) { int n = 0; const char *p = allText; while ( ( p = strstr( p, what ) ) != NULL ) { n++; p++; } return n; }
/* a regra do jogo (cg_players.c): o bit do meu número, e o Sentir da Força desfaz */
int CG_IsMindTricked( int t1, int t2, int t3, int t4, int client ) {
	const int t[4] = { t1, t2, t3, t4 };
	if ( cg_entities[client].currentState.forcePowersActive & ( 1 << FP_SEE ) ) return 0;
	return ( t[client > 47 ? 3 : client > 31 ? 2 : client > 15 ? 1 : 0] >> ( client % 16 ) ) & 1;
}
__attribute__( ( weak ) ) void CG_RsVehicleReset( void ) {}	// gen_readme_images.py compila junto com o arquivo dos veículos
static int sounds, bladeSound, sounded;	/* bladeSound: o último som de lâmina, 100 + 10 x tipo + variação */
static sfxHandle_t F_Reg( const char *n, ... ) {
	static const char *kinds[4] = { "perfect", "normal", "poor", "clash" }; int k;
	if ( !strncmp( n, "sound/rs/blade_", 15 ) ) for ( k = 0; k < 4; k++ ) if ( !strncmp( n + 15, kinds[k], strlen( kinds[k] ) ) ) return 100 + 10 * k + atoi( n + 15 + strlen( kinds[k] ) );
	return 7;
}
static void F_Start( const vec3_t o, int e, int c, sfxHandle_t s ) { (void)o;(void)e;(void)c; if ( s ) sounds++; if ( s >= 100 ) bladeSound = s; }
void CG_RsContactSounded( int def, int atk ) { (void)def;(void)atk; sounded++; }
qboolean BG_KickMove( int m ) { return m == LS_KICK_F ? qtrue : qfalse; }
qboolean BG_KickingAnim( int a ) { (void)a; return qfalse; }
static float headX = 380, headY = 190;
qboolean CG_WorldCoordToScreenCoordFloat( vec3_t w, float *x, float *y ) { (void)w; *x = headX; *y = headY; return qtrue; }
qboolean BG_SabersOff( playerState_t *ps ) { return ps->saberHolstered ? qtrue : qfalse; }
static float traceFraction = 1.0f;
void CG_Trace( trace_t *result, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int skipNumber, int mask ) {
	(void)start;(void)mins;(void)maxs;(void)end;(void)skipNumber;(void)mask;
	memset( result, 0, sizeof( *result ) ); result->fraction = traceFraction;
}

static const char *fakeLang = "pt";
static char profile[256];
static void F_CvarBuf( const char *n, char *b, int sz ) { if ( sz > 0 ) b[0] = 0; if ( !strcmp( n, "rs_profile" ) ) Q_strncpyz( b, profile, sz ); if ( !strcmp( n, "ui_rsLang" ) ) Q_strncpyz( b, fakeLang, sz ); }

static void setcv( vmCvar_t *v, const char *s ) { Q_strncpyz( v->string, s, sizeof( v->string ) ); v->integer = atoi( s ); v->value = (float)atof( s ); }
static void defaults( void ) {
	#define RS_CVAR( name, defVal, flags, desc ) setcv( &name, defVal );
	#include "cgame/rs_cg_cvars.h"
	#undef RS_CVAR
}
static void draw( void ) { DF_Reset(); CG_RsDrawFullHUD( &cg_entities[0] ); CG_RsDrawHUD(); }
/* 1.3.1: peso da guarda e perfil */
qboolean CG_RsPhotoActive( void ) { return qfalse; }
qboolean CG_RsCamFrozen( void ) { return qfalse; }
qboolean CG_RsSimulating( void ) { return qfalse; }
void CG_RsDecisiveHit( int e ) { (void)e; }
static int localSounds, loops, cvarSets, msNow;
static void F_Local( sfxHandle_t s, int c ) { (void)c; if ( s ) localSounds++; }
static void F_Loop( int e, const vec3_t o, const vec3_t v, sfxHandle_t s ) { (void)e; (void)o; (void)v; if ( s ) loops++; }
static void F_CvarSet( const char *n, const char *v ) { if ( !strcmp( n, "rs_profile" ) ) { Q_strncpyz( profile, v, sizeof( profile ) ); Q_strncpyz( rs_profile.string, v, sizeof( rs_profile.string ) ); rs_profile.modificationCount++; cvarSets++; } }
static int F_Ms( void ) { return msNow; }
static int prof( int field ) { char *p = profile; int v = -1; while ( field-- >= 0 ) v = strtol( p, &p, 10 ); v = strtol( p, &p, 10 ); return v; }	/* 0 = primeiro número depois da versão */

static void ev( int kind, int subject, int other, int guardMs, int sg, int og, int flags ) {
	centity_t *c = &cg_entities[500];
	memset( c, 0, sizeof( *c ) );
	c->currentState.eventParm = kind; c->currentState.otherEntityNum = subject; c->currentState.otherEntityNum2 = other;
	c->currentState.time2 = guardMs; c->currentState.generic1 = sg; c->currentState.weapon = og; c->currentState.constantLight = flags;
	CG_RsCombatEvent( c );
}

static snapshot_t snap;

static void player( int health, int armor, int force, int posture, int guardMs ) {
	memset( &snap.ps, 0, sizeof( snap.ps ) );
	snap.ps.clientNum = 0;
	snap.ps.weapon = WP_SABER;
	snap.ps.stats[STAT_HEALTH] = health;
	snap.ps.stats[STAT_MAX_HEALTH] = 100;
	snap.ps.stats[STAT_ARMOR] = armor;
	snap.ps.fd.forcePower = force;
	snap.ps.fd.forcePowerMax = 100;
	snap.ps.fd.forcePowersKnown = 1;
	snap.ps.fd.saberAnimLevel = SS_STRONG;
	snap.ps.persistant[PERS_SCORE] = 3;
	snap.ps.stats[STAT_RS_POSTURE] = posture;
	snap.ps.stats[STAT_RS_GUARD] = guardMs >= 0 ? guardMs + 1 : -5000;
	cg.predictedPlayerState = snap.ps;
}

static void screen( int w, int h ) { cgs.glconfig.vidWidth = w; cgs.glconfig.vidHeight = h; }

/* cenas para tests/resolve/draw_view.py: os estados da prévia aprovada */
static void frames( int n, int ms ) { while ( n-- > 0 ) { cg.time += ms; draw(); } }
static void begin( const char *name, int w, int h ) {
	const char *bg = getenv( "RS_HUD_BG" );
	defaults(); setcv( &rs_hudStyle, "2" ); setcv( &rs_critSound, "0" );
	CG_RsResetHUD(); CG_RsFeelRegister(); cg.time += 50000; screen( w, h ); cgs.gametype = GT_FFA; snap.numEntities = 0; cg.weaponSelectTime = cg.forceSelectTime = 0;
	fprintf( dump, "SCENE %s %d %d%s%s\n", name, w, h, bg ? " " : "", bg ? bg : "" );
}
static void sync( void ) { cg.predictedPlayerState = snap.ps; }
static void shoot( void ) { cg.time += 16; CG_RsCrosshairDrawn( 320, 240, 24 ); fprintf( dump, "FRAME\n" ); DF_Reset(); CG_RsDrawFlash(); { vec4_t none = { 0, 0, 0, 0 }; CG_RsCrosshairColor( none ); } CG_RsDrawCross( 320, 240, 1 ); CG_RsDrawFullHUD( &cg_entities[0] ); CG_RsDrawHUD(); }
static void enemy( int posture, qboolean broken, const char *name ) {
	playerState_t other;
	memset( &other, 0, sizeof( other ) ); other.stats[STAT_RS_POSTURE] = posture;
	snap.numEntities = 1; memset( &snap.entities[0], 0, sizeof( entityState_t ) );
	snap.entities[0].number = 1; snap.entities[0].eType = ET_PLAYER;
	RS_PackPosture( &snap.entities[0], &other ); snap.entities[0].userInt1 = broken;
	cg_entities[1].currentState = snap.entities[0]; VectorSet( cg_entities[1].lerpOrigin, 100, 0, 0 );
	cgs.clientinfo[1].infoValid = qtrue; Q_strncpyz( cgs.clientinfo[1].name, name, sizeof( cgs.clientinfo[1].name ) );
}
/* 1.3.3: o resto da tela (cg_resolve_screen.c) */
vehWeaponInfo_t g_vehWeaponInfo[MAX_VEH_WEAPONS]; float CG_RadiusForCent( centity_t *c ) { return 90; }
int sortedTeamPlayers[TEAM_MAXOVERLAY], numSortedTeamPlayers;
int cg_genericTimerBar, cg_genericTimerDur; vec4_t cg_genericTimerColor; float zoomFov = 20; vmCvar_t cg_scoreboardBots, cl_paused, cg_chatBox, cg_chatBoxHeight, cg_centerTime, cg_drawTimer, cg_drawFPS, cg_drawSnapshot, cg_drawEnemyInfo, cg_drawScores, cg_drawTeamOverlay, cg_lagometer, cg_drawRadar, cg_drawVehLeadIndicator, cg_noPredict, g_synchronousClients; int cg_vehicleAmmoWarning, cg_vehicleAmmoWarningTime; float cg_radarRange = 2500;
void CG_RsLagSample( int back, int *frame, int *snapv, int *flags ) { *frame = (int)( 180 * sinf( back * 0.31f ) ); *snapv = back == 20 ? -1 : 60 + ( back * 37 ) % 70; *flags = 0; }
const char *CG_GetLocationString( const char *l ) { return l; }
const char *CG_ConfigString( int i ) { return i == CS_LOCATIONS + 1 ? "Sala do trono" : i == CS_SERVERINFO ? "\\mapname\\mp/ffa3\\sv_hostname\\^5Yavin ^7Saber Club\\sv_maxclients\\16\\timelimit\\15\\fraglimit\\20\\g_maxForceRank\\7" : i == CS_MESSAGE ? "Yavin Temple" : i == CS_MOTD ? ( getenv( "RS_HUD_LANG" ) && getenv( "RS_HUD_LANG" )[0] == 'e' ? "House rule: bow before you duel" : "Regras: sem ataque pelas costas" ) : i >= CS_PLAYERS && i < CS_PLAYERS + 9 ? "n" : ""; }
int CG_RsCmdBackup( int c ) { return 60; }
float *CG_FadeColor( int start, int total ) { static vec4_t c = { 1, 1, 1, 1 }; return cg.time - start < total ? c : NULL; }
static int F_CmdNumber( void ) { return 100; }
static void F_UserCmd( int n, usercmd_t *c ) { memset( c, 0, sizeof( *c ) ); }
static int F_Key( const char *b ) { return !strcmp( b, "vote yes" ) ? A_F1 : !strcmp( b, "vote no" ) ? A_F2 : -1; }
static void client( int n, const char *name, int team, int health, int armor, int weapon ) {
	clientInfo_t *ci = &cgs.clientinfo[n];
	memset( ci, 0, sizeof( *ci ) ); ci->infoValid = qtrue; Q_strncpyz( ci->name, name, sizeof( ci->name ) ); ci->team = team; ci->health = health; ci->armor = armor; ci->curWeapon = weapon; ci->location = 1;
}
static void chat( const char *t ) { char b[256]; Q_strncpyz( b, t, sizeof( b ) ); CG_ChatBox_AddString( b ); }
static void screen_all( void ) {
	cg.time += 16; cg.clientFrame++; fprintf( dump, "FRAME\n" ); DF_Reset();
	CG_RsZoomMask(); CG_RsHolocrons(); CG_RsActivePowers(); CG_RsMeters();
	if ( snap.ps.persistant[PERS_TEAM] == TEAM_SPECTATOR ) CG_RsSpectator();
	else { CG_RsDrawFullHUD( &cg_entities[0] ); CG_RsDrawHUD(); CG_RsPickup(); }
	CG_RsVotes(); CG_RsLagometer(); CG_RsUpperRight(); CG_RsTopScores();
	if ( !CG_RsFollow() ) CG_RsWarmup();
	CG_RsCenterString(); CG_RsChat();
}
static void screen_scenes( void ) {
	setcv( &cg_chatBox, "10000" ); setcv( &cg_chatBoxHeight, "350" ); setcv( &cg_centerTime, "3" ); setcv( &cg_drawTimer, "1" ); setcv( &cg_drawFPS, "1" ); setcv( &cg_drawEnemyInfo, "1" ); setcv( &cg_drawScores, "1" ); setcv( &cg_drawTeamOverlay, "1" ); setcv( &cg_lagometer, "1" );
	fake.GetCurrentCmdNumber = (void *)F_CmdNumber; fake.GetUserCmd = (void *)F_UserCmd; fake.Key_GetKey = (void *)F_Key;
	begin( "20_ffa", 1920, 1080 ); player( 88, 25, 40, 0, -1 ); snap.ps.fd.forcePowersActive = ( 1 << FP_SPEED ) | ( 1 << FP_RAGE ); snap.ps.fd.forceRageRecoveryTime = cg.time + 5000; snap.ps.jetpackFuel = 60; snap.ps.cloakFuel = 15; sync(); frames( 10, 16 );
	client( 0, "Peregrino", TEAM_FREE, 88, 25, WP_SABER ); client( 1, "^1Ser^7ath", TEAM_FREE, 100, 0, WP_SABER ); cgs.duelWinner = 1; cgs.scores1 = 18; cgs.levelStartTime = cg.time - 754000;
	cgs.voteTime = cg.time - 9000; Q_strncpyz( cgs.voteString, "map mp/ffa3", sizeof( cgs.voteString ) ); cgs.voteYes = 3; cgs.voteNo = 1;
	chat( "^1Ser^7ath: ^2boa luta, essa foi por pouco" ); chat( "Peregrino^7: ^2de novo? agora com dois sabres, sem For\xe7" "a, l\xe1 perto da ponte do mapa, longe de todo mundo, e quem perder paga a pr\xf3xima rodada para os dois" );
	Q_strncpyz( cg.centerPrint, "Voc\xea derrotou ^1Ser^7ath\nPrimeiro lugar com 18", sizeof( cg.centerPrint ) ); cg.centerPrintTime = cg.time; cg.centerPrintY = 144;
	cg.itemPickup = 3; cg.itemPickupTime = cg.time - 300; screen_all(); cgs.voteTime = 0; cg.centerPrintTime = 0; cg.itemPickup = 0; memset( cg.chatItems, 0, sizeof( cg.chatItems ) );

	begin( "21_ctf", 1920, 1080 ); player( 64, 50, 90, 0, -1 ); snap.ps.persistant[PERS_TEAM] = TEAM_BLUE; snap.ps.jetpackFuel = snap.ps.cloakFuel = 100; snap.ps.powerups[PW_REDFLAG] = 0x7fffffff; snap.ps.powerups[PW_FORCE_BOON] = cg.time + 17000; sync(); frames( 10, 16 );
	cgs.gametype = GT_CTF; cgs.scores1 = 2; cgs.scores2 = 4; cgs.redflag = FLAG_TAKEN; cgs.blueflag = FLAG_ATBASE; numSortedTeamPlayers = 3; sortedTeamPlayers[0] = 1; sortedTeamPlayers[1] = 2; sortedTeamPlayers[2] = 3;
	client( 1, "Serath", TEAM_BLUE, 22, 0, WP_BLASTER ); client( 2, "Kyle Katarn", TEAM_BLUE, 100, 75, WP_SABER ); cgs.clientinfo[2].powerups = 1 << PW_REDFLAG; client( 3, "Jan Ors", TEAM_BLUE, 80, 10, WP_DISRUPTOR ); screen_all(); numSortedTeamPlayers = 0;

	begin( "22_duelo_espectador", 1920, 1080 ); player( 100, 0, 100, 0, -1 ); snap.ps.persistant[PERS_TEAM] = TEAM_SPECTATOR; sync(); cgs.gametype = GT_DUEL; client( 0, "Eu", TEAM_SPECTATOR, 0, 0, 0 ); client( 1, "^1Ser^7ath", TEAM_FREE, 80, 0, WP_SABER ); client( 2, "Kyle Katarn", TEAM_FREE, 55, 0, WP_SABER );
	cgs.duelist1 = 1; cgs.duelist2 = 2; cgs.duelist3 = -1; cgs.showDuelHealths = 2; cgs.duelist1health = 80; cgs.duelist2health = 35; cgs.fraglimit = 5; cgs.clientinfo[1].score = 3; cgs.clientinfo[2].score = 1; screen_all();
	cgs.duelist1 = cgs.duelist2 = -1; cgs.showDuelHealths = 0;

	begin( "23_aquecimento", 1920, 1080 ); player( 100, 0, 100, 0, -1 ); snap.ps.jetpackFuel = snap.ps.cloakFuel = 100; sync(); cg.warmup = cg.time + 2600; screen_all(); cg.warmup = 0;
	begin( "24_disruptor", 1920, 1080 ); player( 100, 0, 100, 0, -1 ); snap.ps.jetpackFuel = snap.ps.cloakFuel = 100; snap.ps.zoomMode = 1; snap.ps.weapon = WP_DISRUPTOR; snap.ps.ammo[weaponData[WP_DISRUPTOR].ammoIndex] = 180; snap.ps.weaponstate = WEAPON_CHARGING_ALT; snap.ps.weaponChargeTime = cg.time - 900; sync(); screen_all();
	begin( "25_binoculo", 1920, 1080 ); player( 100, 0, 100, 0, -1 ); snap.ps.jetpackFuel = snap.ps.cloakFuel = 100; snap.ps.zoomMode = 2; snap.ps.zoomFov = 24; cg.refdef.viewangles[YAW] = 37; sync(); screen_all(); snap.ps.zoomMode = 0;
}
/* placar e carregamento (cg_resolve_load.c) */
void CG_LoadDeferredPlayers( void ) {}
static void load_scenes( void ) {
	static const char *names[] = { "Nevan", "Rosh", "^1Tav^7ion", "Desann", "Kyle", "Luke", "Jan", "Alora", "Cultist", "Boba", "Mara" };
	int i, k;
	for ( k = 0; k < 2; k++ ) {
		begin( k ? "41_placar_equipes" : "40_placar", 1920, 1080 ); player( 100, 0, 100, 0, -1 ); cgs.gametype = k ? GT_TEAM : GT_FFA; cgs.maxclients = 16; cg.numScores = 11; setcv( &cg_scoreboardBots, "1" );
		for ( i = 0; i < 11; i++ ) { client( i, names[i], i > 8 ? TEAM_SPECTATOR : k ? ( i & 1 ? TEAM_RED : TEAM_BLUE ) : TEAM_FREE, 100, 0, WP_SABER ); cgs.clientinfo[i].botSkill = i % 3 == 1 ? 4 : -1; cg.scores[i].client = i; cg.scores[i].score = 24 - i * 2; cg.scores[i].ping = 12 + i * 25; cg.scores[i].time = 9; cg_entities[i].currentState.bolt1 = i == 3; cg_entities[i].currentValid = qtrue; }
		snap.ps.persistant[PERS_SCORE] = 24; snap.ps.persistant[PERS_RANK] = 0; sync(); cg.teamScores[0] = 18; cg.teamScores[1] = 22; Q_strncpyz( cg.killerName, "Tavion", sizeof( cg.killerName ) ); cg.showScores = qtrue; cg.warmup = 0;
		fprintf( dump, "FRAME\n" ); CG_DrawOldScoreboard(); cg.showScores = qfalse;
	}
	begin( "42_carregando", 1920, 1080 ); cgs.gametype = GT_FFA; cg.loadLCARSStage = 6; fprintf( dump, "FRAME\n" ); CG_DrawInformation();
}
static void vehicle_scenes( void ) {
	static vehicleInfo_t info; static Vehicle_t car; int i;
	centity_t *c = &cg_entities[100], *t = &cg_entities[101];
	memset( &info, 0, sizeof( info ) ); memset( &car, 0, sizeof( car ) ); car.m_pVehicleInfo = &info;
	info.name = "swoop_mp"; info.type = VH_SPEEDER; info.armor = 250; info.shields = 0; info.speedMax = 900; info.turboSpeed = 1100; info.turboRecharge = 6000; info.turboDuration = 1500; info.weapon[0].ID = 1; info.weapon[0].ammoMax = 100; info.weapon[0].linkable = 1;
	g_vehWeaponInfo[1].name = "swoop_cannon"; g_vehWeaponInfo[1].iAmmoPerShot = 1; g_vehWeaponInfo[1].bIsProjectile = qtrue; g_vehWeaponInfo[1].fSpeed = 4000; g_vehWeaponInfo[2].name = "proton_torpedo"; g_vehWeaponInfo[2].fHoming = 0.5f; g_vehWeaponInfo[2].iAmmoPerShot = 1;
	c->m_pVehicle = &car; c->currentState.number = 100; setcv( &cg_drawRadar, "1" ); setcv( &cg_drawVehLeadIndicator, "1" ); setcv( &rs_hudVehicle, "2" ); setcv( &cg_drawTimer, "0" ); setcv( &cg_drawFPS, "0" ); setcv( &cg_lagometer, "0" );
	for ( i = 0; i < 2; i++ ) {
		begin( i ? "31_nave" : "30_speeder", 1920, 1080 ); setcv( &rs_hudVehicle, "2" ); player( 81, 50, 70, 0, -1 ); snap.ps.jetpackFuel = snap.ps.cloakFuel = 100; snap.ps.persistant[PERS_TEAM] = TEAM_FREE; snap.ps.m_iVehicleNum = 100; snap.ps.rocketLockIndex = i ? 101 : ENTITYNUM_NONE; sync(); cg.crosshairClientNum = 101; cgs.duelWinner = -1; cg.latestSnapshotNum = 0;
		if ( i ) { info.name = "x-wing"; info.type = VH_FIGHTER; info.hideRider = qtrue; info.shields = 100; info.speedMax = 1500; info.turboSpeed = 1800; info.weapon[1].ID = 2; info.weapon[1].ammoMax = 8; info.armor = 400; }
		memset( &cg.predictedVehicleState, 0, sizeof( cg.predictedVehicleState ) ); cg.predictedVehicleState.stats[STAT_HEALTH] = i ? 344 : 200; cg.predictedVehicleState.stats[STAT_ARMOR] = i ? 62 : 0; cg.predictedVehicleState.speed = i ? 1460 : 842; cg.predictedVehicleState.ammo[0] = 72; cg.predictedVehicleState.ammo[1] = 5; cg.predictedVehicleState.vehWeaponsLinked = 1;
		car.m_iTurboTime = cg.time - ( i ? 20000 : 3000 ); frames( 6, 16 ); cg.predictedVehicleState.stats[STAT_HEALTH] = i ? 296 : 170; if ( i ) { cg.predictedVehicleState.brokenLimbs = ( 1 << SHIPSURF_DAMAGE_LEFT_LIGHT ) | ( 1 << SHIPSURF_DAMAGE_BACK_HEAVY ); c->damageTime = cg.time + 1900; VectorSet( c->damageAngles, 0, 180, 0 ); }
		memset( t, 0, sizeof( *t ) ); t->currentState.number = 101; t->currentState.eType = ET_NPC; t->currentState.NPC_class = CLASS_VEHICLE; t->currentState.speed = 500; t->currentState.m_iVehicleNum = 3; t->currentState.health = 55; t->currentState.maxhealth = 100; t->currentState.activeForcePass = i ? 3 : 0; VectorSet( t->lerpOrigin, 1900, 700, 200 ); VectorSet( t->currentState.pos.trDelta, 0, 900, 0 ); client( 2, "Rosh", TEAM_FREE, 100, 0, 0 );
		cg_entities[102] = *t; cg_entities[102].currentState.number = 102; VectorSet( cg_entities[102].lerpOrigin, -900, -900, 0 ); cg_entities[103] = *t; cg_entities[103].currentState.number = 103; VectorSet( cg_entities[103].lerpOrigin, -5000, 3000, 0 );
		cg_entities[104] = *t; cg_entities[104].currentState.number = 104; cg_entities[104].currentState.eType = ET_MISSILE; cg_entities[104].currentState.owner = 102; cg_entities[104].currentState.otherEntityNum = 100; VectorSet( cg_entities[104].lerpOrigin, -1800, 200, 0 );
		cg.radarEntityCount = i ? 4 : 3; cg.radarEntities[0] = 101; cg.radarEntities[1] = 102; cg.radarEntities[2] = 103; cg.radarEntities[3] = 104; cg.bracketedEntityCount = 1; cg.bracketedEntities[0] = 101; VectorClear( cg.refdef.vieworg );
		headX = 260; headY = 170; cg.time += 480; cg.clientFrame++; fprintf( dump, "FRAME\n" ); DF_Reset(); CG_RsDrawFullHUD( &cg_entities[0] ); if ( i ) CG_RsLock( t->lerpOrigin, 6, 70 ); CG_RsBrackets(); { vec4_t w = { 1, 1, 1, 1 }; CG_RsVehicleReticle( 340, 200, w ); } CG_RsUpperRight(); CG_RsMissileAlarm();
	}
	snap.ps.m_iVehicleNum = 0; sync(); cg.radarEntityCount = cg.bracketedEntityCount = 0;
}
static void scene_dump( const char *path ) {
	int i;
	static const int list[] = { RS_EV_NORMAL, RS_EV_PERFECT, RS_EV_NORMAL, RS_EV_POOR, RS_EV_PERFECT, RS_EV_PERFECT, RS_EV_PERFECT };

	dump = fopen( path, "w" );
	if ( !dump ) return;
	headX = 264; headY = 150;

	begin( "01_combate", 1920, 1080 ); snap.ps.persistant[PERS_SCORE] = 12;
	player( 97, 42, 88, 23, 200 ); snap.ps.fd.saberAnimLevel = SS_MEDIUM; sync(); frames( 40, 16 );
	snap.ps.stats[STAT_RS_POSTURE] = 38; snap.ps.stats[STAT_HEALTH] = 84; snap.ps.stats[STAT_RS_GUARD] = 641; sync(); enemy( 45, qfalse, "Reborn" );
	draw(); ev( RS_EV_NORMAL, 0, 1, 640, 15, 0, 0 ); frames( 8, 16 ); shoot();

	begin( "02_perfeito", 1920, 1080 ); setcv( &rs_hudTiming, "1" );
	player( 72, 25, 64, 41, 121 ); snap.ps.fd.saberAnimLevel = SS_DUAL; sync(); enemy( 65, qfalse, "^1Ser^7ath" ); frames( 40, 16 );
	for ( i = 0; i < 7; i++ ) ev( list[i], 0, 1, list[i] == RS_EV_PERFECT ? 60 + i * 4 : list[i] == RS_EV_NORMAL ? 480 : 2200, 3, i == 6 ? 20 : 0, i == 6 ? RS_EVF_HEAVY : 0 );
	frames( 5, 16 ); shoot();

	begin( "03_critica", 1920, 1080 ); setcv( &rs_hudTiming, "1" );
	player( 41, 0, 36, 51, 2241 ); snap.ps.fd.saberAnimLevel = SS_DUAL; sync(); enemy( 28, qfalse, "Serath" ); frames( 40, 16 );
	for ( i = 0; i < 9; i++ ) ev( i == 0 ? RS_EV_PERFECT : i == 4 ? RS_EV_POOR : RS_EV_NORMAL, 0, 1, 90 + i * 200, 3, 0, 0 );
	snap.ps.stats[STAT_RS_POSTURE] = 91; snap.ps.stats[STAT_HEALTH] = 22; sync(); ev( RS_EV_POOR, 0, 1, 2200, 40, 0, 0 ); CG_RsFeelFrame(); frames( 9, 16 ); shoot();

	begin( "04_quebrada", 1920, 1080 );
	player( 31, 0, 22, 90, -1 ); frames( 20, 16 ); snap.ps.stats[STAT_RS_POSTURE] = 100; snap.ps.stats[STAT_RS_BREAK] = 1400; snap.ps.stats[STAT_RS_FLAGS] = RS_FLAG_BROKEN; sync();
	enemy( 0, qtrue, "Kyle" ); ev( RS_EV_BREAK, 0, 1, 0, 0, 0, 0 ); cg.time += 300 - cg.time % 300 + 150; draw(); frames( 2, 16 ); shoot();

	begin( "05_vida_estilo1", 1920, 1080 ); setcv( &rs_hudStyle, "1" );
	player( 100, 100, 78, 44, 121 ); snap.ps.fd.saberAnimLevel = SS_TAVION; snap.ps.stats[STAT_RS_FLAGS] = RS_FLAG_QUICKARMED; sync(); frames( 40, 16 ); snap.ps.stats[STAT_RS_POSTURE] = 63; sync(); draw(); frames( 8, 16 ); shoot();

	begin( "06_rifle", 1920, 1080 ); player( 100, 88, 92, 0, -1 ); snap.ps.weapon = WP_BLASTER; snap.ps.ammo[weaponData[WP_BLASTER].ammoIndex] = 186; sync(); frames( 20, 16 ); shoot();
	begin( "07_rifle_acabando", 1920, 1080 ); player( 100, 88, 92, 0, -1 ); snap.ps.weapon = WP_REPEATER; snap.ps.ammo[weaponData[WP_REPEATER].ammoIndex] = 12; sync(); frames( 20, 16 ); shoot();
	begin( "08_carga", 1920, 1080 ); player( 100, 88, 92, 0, -1 ); snap.ps.weapon = WP_BRYAR_PISTOL; snap.ps.weaponstate = WEAPON_CHARGING_ALT; snap.ps.weaponChargeTime = cg.time + 520 - 1000 + 200; sync(); cg.refdef.fov_y = 60; frames( 20, 16 ); snap.ps.weaponChargeTime = cg.time - 800; sync(); shoot(); CG_RsDrawReticle( 320, 240 );

	begin( "09_armas", 1920, 1080 ); player( 100, 100, 100, 0, -1 );
	snap.ps.stats[STAT_WEAPONS] = 0x7ffe; for ( i = 0; i < AMMO_MAX; i++ ) snap.ps.ammo[i] = 40 + i * 30; sync(); cg.weaponSelect = WP_BLASTER; cg.weaponSelectTime = cg.time + 340; frames( 20, 16 ); shoot(); CG_RsDrawWeaponSelect();
	begin( "10_poderes", 1920, 1080 ); player( 100, 100, 78, 0, -1 ); snap.ps.fd.forcePowersKnown = 0x3ffff; sync(); cg.forceSelect = FP_PULL; cg.forceSelectTime = cg.time + 340; frames( 20, 16 ); shoot(); CG_RsDrawForceSelect();
	begin( "11_720p", 1280, 720 ); player( 84, 42, 88, 38, 641 ); enemy( 45, qfalse, "Reborn" ); frames( 20, 16 ); ev( RS_EV_NORMAL, 0, 1, 640, 15, 0, 0 ); frames( 8, 16 ); shoot();
	begin( "12_4x3", 1024, 768 ); player( 84, 42, 88, 38, 641 ); enemy( 45, qfalse, "Reborn" ); frames( 20, 16 ); ev( RS_EV_NORMAL, 0, 1, 640, 15, 0, 0 ); frames( 8, 16 ); shoot();
	begin( "13_21x9", 2560, 1080 ); player( 84, 42, 88, 38, 641 ); enemy( 45, qfalse, "Reborn" ); frames( 20, 16 ); ev( RS_EV_NORMAL, 0, 1, 640, 15, 0, 0 ); frames( 8, 16 ); shoot();
	screen_scenes();
	vehicle_scenes();
	load_scenes();
	fclose( dump );
	dump = NULL;
	headX = 380; headY = 190;
	cgs.gametype = GT_DUEL; defaults();
}

/* as listas de poderes do jogo base, que não entra no teste */
qboolean ForcePower_Valid( int i ) { return ( i != FP_LEVITATION && i < FP_SABER_OFFENSE && ( cg.snap->ps.fd.forcePowersKnown & ( 1 << i ) ) ) ? qtrue : qfalse; }
qboolean CG_RsPistolView( void ) { return qfalse; }

void CG_RegisterWeapon( int weaponNum ) { (void)weaponNum; }	/* cg_weapons.c */
float CG_RsGunAimFrac( void ) { return 1.0f; }
float CG_RsGunOpenFrac( void ) { return 0.0f; }

static struct { float frame, speed; int sets; } bone;
static qboolean boneFrame( void *g, const char *b, const int t, float *f, int *m, const int i ) { (void)g; (void)b; (void)t; (void)m; (void)i; *f = bone.frame; return qtrue; }
static qboolean boneAnim( void *g, const int i, const char *b, const int s, const int e, const int fl, const float sp, const int t, const float f, const int bl ) {
	(void)g; (void)i; (void)b; (void)s; (void)e; (void)fl; (void)t; (void)bl; bone.speed = sp; bone.frame = f; bone.sets++; return qtrue; }

qboolean CG_RsContactEvent( int kind, int subject, int other, int flags ) { return qfalse; }	// tem o teste dele: rs_contact_test

int main( void ) {
	fake.S_RegisterSound = (void *)F_Reg; fake.S_StartSound = (void *)F_Start; fake.Cvar_VariableStringBuffer = F_CvarBuf;
	DF_INSTALL( fake ); fake.R_DrawRotatePic2 = (void *)DF_Rot;
	trap = &fake;
	fake.S_StartLocalSound = (void *)F_Local; fake.S_AddLoopingSound = (void *)F_Loop; fake.Cvar_Set = (void *)F_CvarSet; fake.Milliseconds = (void *)F_Ms;
	defaults();
	RS_ParamsDefault( &rsParams );
	cg.snap = &snap;
	cg.time = 10000;
	screen( 640, 480 );
	cgs.gametype = GT_DUEL; cgs.fraglimit = 10;
	CG_RsResetHUD();
	CG_RsRegisterMedia();
	player( 100, 0, 100, 0, -1 );
	cg_entities[1].currentValid = qtrue;

	/* HUD completa (padrão): vida, Força, cristal e o canto direito */
	draw();
	CHECK( CG_RsDrawFullHUD( &cg_entities[0] ), "a HUD do Resolve toma o lugar da do JKA" );
	CHECK( pics > 50 && strstr( allText, "100" ) && strstr( allText, "FORTE" ) && strstr( allText, "PLACAR 3/10" ), "HUD completa: vida, estilo e placar: %s", allText );
	setcv( &rs_hudStyle, "0" );
	CHECK( CG_RsDrawFullHUD( &cg_entities[0] ), "1.3.3: rs_hudStyle 0 (configuração antiga) também usa a do Resolve" );
	{ int with; draw(); with = pics; setcv( &rs_hudPosture, "0" ); draw(); CHECK( pics < with, "rs_hudStyle 0 é a Postura no centro, e rs_hudPosture 0 a tira (%d, %d)", with, pics ); }
	setcv( &rs_hudPosture, "1" ); setcv( &rs_hudStyle, "1" );

	/* estilo 2: HUD completa e a Postura no centro (não em cima da vida) */
	{
		int p1, p2;
		player( 100, 0, 100, 50, -1 );
		draw(); p1 = pics;
		setcv( &rs_hudStyle, "2" );
		CHECK( CG_RsDrawFullHUD( &cg_entities[0] ), "rs_hudStyle 2 também usa a HUD completa" );
		draw(); p2 = pics;
		CHECK( p2 != p1 && strstr( allText, "FORTE" ) && strstr( allText, "50|" ), "estilo 2: cantos e a barra do centro (%d -> %d) %s", p1, p2, allText );
		setcv( &rs_hudStyle, "1" );
		player( 100, 0, 100, 0, -1 );
	}

	/* proporção: em 16:9 nada passa da tela e o canto esquerdo encosta mais na borda */
	{
		float left43, left169;
		draw(); left43 = minX;
		screen( 1920, 1080 ); draw(); left169 = minX;
		CHECK( left169 < left43 && minX >= 0.0f && maxX <= 640.0f, "16:9: cantos presos às bordas (esq. %.1f -> %.1f, dir. %.1f)", left43, left169, maxX );
		screen( 640, 480 );
	}

	/* na guarda: anel */
	snap.ps.stats[STAT_RS_GUARD] = 101; cg.predictedPlayerState = snap.ps;
	{ int before; draw(); before = pics; setcv( &rs_hudRing, "0" ); draw(); CHECK( before - pics >= 12, "o anel é desenhado, e rs_hudRing 0 o tira (%d -> %d)", before, pics ); }
	setcv( &rs_hudRing, "1" );
	snap.ps.stats[STAT_RS_GUARD] = -5; cg.predictedPlayerState = snap.ps;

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
	CHECK( strstr( allText, "BLOQUEIO +15" ) && strstr( allText, "840 ms  ·  pesada" ), "BLOQUEIO +15 com tempo e pesada: %s", allText );

	/* a etiqueta some depois de rs_hudTextTime */
	cg.time += 601;
	draw();
	CHECK( !strstr( allText, "BLOQUEIO" ), "etiqueta sumiu depois de 600 ms: %s", allText );

	/* meu golpe foi aparado */
	ev( RS_EV_PERFECT, 1, 0, 90, 3, 20, 0 );
	draw();
	CHECK( strstr( allText, "APARADO +20" ) && strstr( allText, "+3" ), "atacante vê APARADO +20 e +3 sobre o defensor: %s", allText );

	/* choque: os dois ganham postura */
	cg.time += 700;
	ev( RS_EV_CLASH, 1, 0, 0, 10, 10, 0 );
	draw();
	CHECK( strstr( allText, "CHOQUE +10" ) && strstr( allText, "+10|" ), "CHOQUE +10 e +10 sobre o outro: %s", allText );

	/* luta de outros não mexe na minha etiqueta */
	cg.time += 700;
	ev( RS_EV_POOR, 2, 3, 2500, 40, 0, 0 );
	draw();
	CHECK( !strstr( allText, "RUIM" ) && !strstr( allText, "CHOQUE" ), "evento de outros jogadores não aparece: %s", allText );

	/* postura quebrada: etiqueta e flash */
	ev( RS_EV_BREAK, 0, 1, 0, 0, 0, 0 );
	snap.ps.stats[STAT_RS_POSTURE] = 100;
	snap.ps.stats[STAT_RS_BREAK] = 3000;
	snap.ps.stats[STAT_RS_FLAGS] = RS_FLAG_BROKEN;
	cg.predictedPlayerState = snap.ps;
	draw();
	CHECK( strstr( allText, "POSTURA QUEBRADA" ) != NULL, "postura quebrada na tela: %s", allText );
	fakeLang = "en"; cg.time += 1; draw();
	CHECK( strstr( allText, "POSTURE BROKEN" ) && strstr( allText, "fighting style" ) && strstr( allText, "STRONG" ), "HUD em inglês com ui_rsLang en: %s", allText );
	fakeLang = "pt"; cg.time += 1; draw();
	pics = 0; CG_RsDrawFlash();
	CHECK( pics > 0 && lastColor[0] > 0.9f && lastColor[1] < 0.3f, "flash vermelho" );
	cg.time += 421; pics = 0; CG_RsDrawFlash();
	CHECK( pics == 0, "o clarão da quebra acaba em 420 ms" );
	setcv( &rs_hudFlash, "0" ); ev( RS_EV_PERFECT, 0, 1, 10, 3, 20, 0 ); pics = 0; CG_RsDrawFlash();
	CHECK( pics == 0, "rs_hudFlash 0 desliga o flash" );
	/* 1.1.1: na mira: um anel onde a mira estava, abrindo e sumindo */
	{
		float w0, cx;
		screen( 1920, 1080 ); setcv( &rs_hudFlash, "2" ); ev( RS_EV_PERFECT, 0, 1, 10, 3, 20, 0 );
		CG_RsCrosshairDrawn( 400, 200, 24 ); DF_Reset(); CG_RsDrawFlash(); w0 = maxX - minX; cx = ( minX + maxX ) * 0.5f;
		CHECK( pics > 4 && fabs( cx - 400 ) < 0.5f && fabs( ( minY + maxY ) * 0.5f - 200 ) < 0.5f, "clarão na mira (%d desenhos, centro %.1f)", pics, cx );
		cg.time += 140; CG_RsCrosshairDrawn( 400, 200, 24 ); DF_Reset(); CG_RsDrawFlash(); CHECK( maxX - minX > w0 * 1.5f, "o anel abre (%.1f -> %.1f)", w0, maxX - minX );
		cg.time += 200; DF_Reset(); CG_RsDrawFlash(); CHECK( pics == 0, "clarão na mira dura 280 ms" );
		cg.time += 5000; ev( RS_EV_PERFECT, 0, 1, 10, 3, 20, 0 ); DF_Reset(); CG_RsDrawFlash(); CHECK( fabs( ( minX + maxX ) * 0.5f - 320 ) < 0.5f, "sem mira na tela: no centro" );
		screen( 640, 480 );
	}
	setcv( &rs_hudFlash, "1" );

	/* animação do sabre jogado para cima esticada para a quebra toda */
	{
		centity_t c; animation_t a;
		memset( &c, 0, sizeof( c ) ); memset( &a, 0, sizeof( a ) );
		a.numFrames = 20; a.frameLerp = 50;	/* 1 s */
		c.currentState.userInt1 = 1;
		{ float sp = CG_RsBreakAnimSpeed( &c, RS_BREAK_ANIM, &a ); CHECK( sp > 0.73f && sp < 0.75f, "1 s esticado para 1,35 s (velocidade %.3f)", sp ); }
		/* braço para trás pelo perfeito: segura a pose aberta e volta só no fim, no mesmo tempo total em qualquer animação */
		{
			static const struct { int anim, frames, lerp; } v[] = { { BOTH_V1__L_S1, 6, 40 }, { BOTH_V6_T__S6, 10, 50 }, { BOTH_V7_T__S7, 11, 50 }, { BOTH_V1_T__S1, 9, 100 }, { BOTH_V1_BR_S1, 12, 100 } };
			int k, t; static int fakeG2;

			rsParams.rs_pbOpenTime = 1200; fake.G2API_GetBoneFrame = boneFrame; fake.G2API_SetBoneAnim = boneAnim;
			for ( k = 0; k < 5; k++ ) {
				animation_t an; lerpFrame_t lf; float at700 = 0, end = 0;
				memset( &an, 0, sizeof( an ) ); memset( &lf, 0, sizeof( lf ) );
				an.firstFrame = 100; an.numFrames = v[k].frames; an.frameLerp = v[k].lerp; an.loopFrames = -1;
				c.ghoul2 = &fakeG2; lf.animation = &an; lf.animationTorsoSpeed = 1.0f; lf.rsOpenTime = cg.time;
				bone.frame = 100; bone.speed = 50.0f / an.frameLerp * CG_RsBreakAnimSpeed( &c, v[k].anim, &an ); bone.sets = 0;
				for ( t = 0; t < 1200; t += 10 ) {
					cg.time += 10; bone.frame += bone.speed * 10 / 50.0f; if ( bone.frame > 100 + an.numFrames ) { bone.frame = 100 + an.numFrames; if ( !end ) end = t; }
					CG_RsOpenAnimFrame( &c, &lf, v[k].anim, qtrue );
					if ( t == 500 ) at700 = ( bone.frame - 100 ) / an.numFrames;
				}
				CHECK( at700 < 0.2f, "animação %d: quase na metade do tempo ainda aberta (%.2f)", v[k].anim, at700 );
				CHECK( end > 1080 && end < 1200, "animação %d: volta perto do fim (%.0f ms)", v[k].anim, end );
				CHECK( bone.sets == 2, "uma troca só (tronco e Motion): %d", bone.sets );
			}
			c.ghoul2 = NULL;
		}
		CHECK( CG_RsBreakAnimSpeed( &c, BOTH_STAND1, &a ) == 1.0f, "outras animações na velocidade normal" );
		c.currentState.userInt1 = 0;
		CHECK( CG_RsBreakAnimSpeed( &c, RS_BREAK_ANIM, &a ) == 1.0f, "a mesma animação fora da quebra (perfeito comum) na velocidade normal" );
		c.currentState.userInt1 = 1; rsParams.rs_breakMode = RS_BREAK_KNOCKDOWN;
		CHECK( CG_RsBreakAnimSpeed( &c, RS_BREAK_ANIM, &a ) == 1.0f, "modo de queda: não mexe" );
		RS_ParamsDefault( &rsParams );
	}

	/* histórico de 10 */
	{
		int i;
		for ( i = 0; i < 15; i++ ) ev( RS_EV_NORMAL, 0, 1, 500, 15, 0, 0 );
		CHECK( 1, "15 bloqueios não estouram o histórico" );
		draw();
	}

	/* modo daltônico e escala não travam */
	setcv( &rs_hudColorblind, "1" ); setcv( &rs_hudScale, "3" );
	snap.ps.stats[STAT_RS_GUARD] = 3001; cg.predictedPlayerState = snap.ps;
	draw();
	CHECK( pics > 0, "daltônico e escala 3 desenham" );
	setcv( &rs_hudScale, "-5" ); draw(); CHECK( pics > 0, "escala inválida é limitada" );
	setcv( &rs_hudColorblind, "0" ); setcv( &rs_hudScale, "1" );

	/* arma de fogo: munição no lugar do estilo */
	snap.ps.weapon = WP_BLASTER; snap.ps.ammo[weaponData[WP_BLASTER].ammoIndex] = 42; cg.predictedPlayerState = snap.ps;
	draw();
	CHECK( strstr( allText, "42|" ) && strstr( allText, "RIFLE E-11" ) && !strstr( allText, "FORTE" ), "rifle: munição 42 (%s)", allText );
	/* 1.2.0: pistola sem gasto, falta de carga para o especial e a tira de armas */
	snap.ps.weapon = WP_BRYAR_PISTOL; cg.predictedPlayerState = snap.ps; draw();
	CHECK( strstr( allText, "ILIMITADA" ) || strstr( allText, "ilimitada" ), "DL-44: munição ilimitada (%s)", allText );
	snap.ps.weapon = WP_REPEATER; snap.ps.ammo[weaponData[WP_REPEATER].ammoIndex] = 10; cg.predictedPlayerState = snap.ps; draw();
	CHECK( strstr( allText, "especial" ), "repetidora com 10: não dá para o especial (%s)", allText );
	snap.ps.ammo[weaponData[WP_REPEATER].ammoIndex] = 15; cg.predictedPlayerState = snap.ps; draw();
	CHECK( !strstr( allText, "especial" ), "com 15 dá" );
	{
		int n;
		snap.ps.stats[STAT_WEAPONS] = ( 1 << WP_SABER ) | ( 1 << WP_BLASTER ) | ( 1 << WP_REPEATER ) | ( 1 << WP_THERMAL ); snap.ps.stats[STAT_HEALTH] = 100;
		snap.ps.ammo[weaponData[WP_THERMAL].ammoIndex] = 0; cg.predictedPlayerState = snap.ps; cg.weaponSelect = WP_BLASTER; cg.weaponSelectTime = cg.time;
		setcv( &rs_hudStyle, "1" ); DF_Reset();
		CHECK( CG_RsDrawWeaponSelect() && strstr( allText, "RIFLE E-11" ) && strstr( allText, "42|15|" ), "tira de armas: nome e munição, sem a granada vazia (%s)", allText );
		n = pics; cg.weaponSelectTime = cg.time - 5000; pics = 0; CHECK( CG_RsDrawWeaponSelect() && pics == 0 && n > 0, "a tira some com o tempo" );
	}

	/* barra de postura sobre a cabeça do adversário */
	{
		playerState_t other;
		int before, hidden;
		snap.ps.weapon = WP_SABER; cg.predictedPlayerState = snap.ps;
		memset( &other, 0, sizeof( other ) );
		other.stats[STAT_RS_POSTURE] = 60;
		snap.numEntities = 1;
		memset( &snap.entities[0], 0, sizeof( entityState_t ) );
		snap.entities[0].number = 1; snap.entities[0].eType = ET_PLAYER;
		RS_PackPosture( &snap.entities[0], &other );
		cg_entities[1].currentState = snap.entities[0]; cg_entities[1].currentValid = qtrue;
		VectorSet( cg_entities[1].lerpOrigin, 100, 0, 0 );
		VectorClear( cg.refdef.vieworg );
		setcv( &rs_hudEnemy, "0" ); draw(); before = pics;
		setcv( &rs_hudEnemy, "1" ); draw();
		CHECK( pics > before, "postura 60 do adversário: barra sobre a cabeça (%d -> %d)", before, pics );
		traceFraction = 0.5f; draw();
		CHECK( pics == before, "atrás de uma parede: sem barra" );
		traceFraction = 1.0f;
		VectorSet( cg_entities[1].lerpOrigin, 900, 0, 0 ); draw();
		CHECK( pics == before, "longe demais: sem barra" );
		VectorSet( cg_entities[1].lerpOrigin, 100, 0, 0 );
		other.stats[STAT_RS_POSTURE] = 0; RS_PackPosture( &cg_entities[1].currentState, &other ); draw();
		CHECK( pics == before, "postura 0: sem barra" );
		cg_entities[1].currentState.userInt1 = 1; draw();
		CHECK( pics > before && strstr( allText, "QUEBRADA" ), "postura quebrada: barra cheia e aviso (%s)", allText );
		/* truque mental: some a barra, o aviso, o nome e o número que sobe; com o Sentir da Força, tudo volta */
		cg_entities[1].currentValid = qtrue;
		Q_strncpyz( cgs.clientinfo[1].name, "Mon Mothma", sizeof( cgs.clientinfo[1].name ) ); cgs.clientinfo[1].infoValid = qtrue;
		snap.numEntities = 0; draw(); hidden = count( "QUEBRADA|" ); snap.numEntities = 1;	/* o que é da minha própria Postura */
		ev( RS_EV_BREAK, 1, 0, 0, 0, 0, 0 ); draw();
		CHECK( strstr( allText, "Mon Mothma" ) && count( "QUEBRADA|" ) == hidden + 2, "à vista: nome, aviso da barra e o que sobe (%s)", allText );
		/* 1.3.4: o aviso que sobe não passa por parede, nem de longe, nem de quem não está na foto do servidor */
		traceFraction = 0.5f; draw(); CHECK( !strstr( allText, "Mon Mothma" ) && count( "QUEBRADA|" ) == hidden, "atrás de uma parede: nem barra nem aviso (%s)", allText ); traceFraction = 1.0f;
		VectorSet( cg_entities[1].lerpOrigin, 900, 0, 0 ); draw(); CHECK( count( "QUEBRADA|" ) == hidden, "longe: sem aviso (%s)", allText ); VectorSet( cg_entities[1].lerpOrigin, 100, 0, 0 );
		cg_entities[1].currentValid = qfalse; draw(); CHECK( count( "QUEBRADA|" ) == hidden, "fora da foto do servidor: sem aviso (%s)", allText ); cg_entities[1].currentValid = qtrue;
		draw(); CHECK( count( "QUEBRADA|" ) == hidden + 2, "de volta à vista: aparece (%s)", allText );
		cg_entities[1].currentState.trickedentindex = 1 << 0; draw();
		CHECK( !strstr( allText, "Mon Mothma" ) && count( "QUEBRADA|" ) == hidden, "truque mental em mim: nada sobre ele (%s)", allText );
		cg_entities[0].currentState.forcePowersActive = 1 << FP_SEE; draw();
		CHECK( strstr( allText, "Mon Mothma" ) && count( "QUEBRADA|" ) == hidden + 2, "com o Sentir da Força: aparece (%s)", allText );
		cg_entities[0].currentState.forcePowersActive = 0;
		cg_entities[1].currentState.trickedentindex = 1 << 3; draw();
		CHECK( strstr( allText, "Mon Mothma" ) != NULL, "truque em outra pessoa: eu continuo vendo" );
		cg_entities[1].currentState.trickedentindex = 0;
		/* camuflagem: a mesma coisa, até ele a retirar (o aviso que sobe já é o segundo) */
		ev( RS_EV_BREAK, 1, 0, 0, 0, 0, 0 ); cg_entities[1].currentState.powerups = 1 << PW_CLOAKED; draw();
		CHECK( !strstr( allText, "Mon Mothma" ) && count( "QUEBRADA|" ) == hidden, "camuflado: nada sobre ele (%s)", allText );
		snap.ps.fd.forcePowersActive = 1 << FP_SEE; draw();
		CHECK( strstr( allText, "Mon Mothma" ) && count( "QUEBRADA|" ) == hidden + 3, "camuflado, com o Sentir da Força: aparece (%s)", allText );
		snap.ps.fd.forcePowersActive = 0; cg_entities[1].currentState.powerups = 0; draw();
		CHECK( strstr( allText, "Mon Mothma" ) && count( "QUEBRADA|" ) == hidden + 3, "camuflagem retirada: aparece (%s)", allText );
		snap.numEntities = 0; cg.time += 2000;
	}

	/* o som do choque: um para cada resultado, sem repetir a variação; nada de lâmina em tiro ou chute */
	{
		static const int kinds[4] = { RS_EV_PERFECT, RS_EV_NORMAL, RS_EV_POOR, RS_EV_CLASH };
		int k, n, last;
		CG_RsRegisterMedia(); cg_entities[1].currentState.weapon = WP_SABER; cg_entities[1].currentState.saberMove = 0; setcv( &rs_contact, "1" );
		for ( k = 0; k < 4; k++ ) for ( n = 0, last = 0; n < 12; n++ ) {
			bladeSound = sounded = 0; CG_RsCombatStrike( kinds[k], 0, 1, 0, vec3_origin );
			CHECK( bladeSound >= 101 + 10 * k && bladeSound <= 103 + 10 * k && bladeSound != last && sounded == 1, "som das lâminas do tipo %d: %d (antes %d)", kinds[k], bladeSound, last );
			last = bladeSound;
		}
		bladeSound = sounded = 0;
		CG_RsCombatStrike( RS_EV_PERFECT, 0, 1, RS_EVF_SHOT, vec3_origin );
		CHECK( !bladeSound && !sounded, "tiro aparado: sem som de lâmina" );
		cg_entities[1].currentState.saberMove = LS_KICK_F; CG_RsCombatStrike( RS_EV_NORMAL, 0, 1, 0, vec3_origin );
		CHECK( !bladeSound && !sounded, "chute na guarda: sem som de lâmina" );
		cg_entities[1].currentState.saberMove = 0; cg_entities[1].currentState.weapon = WP_MELEE; CG_RsCombatStrike( RS_EV_NORMAL, 0, 1, 0, vec3_origin );
		CHECK( !bladeSound && !sounded, "soco na guarda: sem som de lâmina" );
		cg_entities[1].currentState.weapon = WP_SABER; setcv( &rs_contact, "0" ); CG_RsCombatStrike( RS_EV_CLASH, 0, 1, 0, vec3_origin );
		CHECK( bladeSound >= 131 && sounded == 1, "rs_contact 0: o som das lâminas também" );
		setcv( &rs_contact, "1" );
	}

	/* eventos inválidos e servidor sem o mod */
	ev( 0, 0, 1, 0, 0, 0, 0 ); ev( 250, 0, 1, 0, 0, 0, 0 ); ev( RS_EV_NORMAL, 0, ENTITYNUM_NONE, 0, 0, 0, 0 );
	CHECK( 1, "eventos estranhos não travam" );
	rsParams.rs_enable = 0; setcv( &rs_hudStyle, "2" ); snap.ps.stats[STAT_RS_POSTURE] = 90; cg.predictedPlayerState = snap.ps; draw();
	CHECK( strstr( allText, "100|" ) && !strstr( allText, "90|" ) && !strstr( allText, "CHUTE" ), "regras do Resolve desligadas: a HUD continua, sem Postura nem chute (%s)", allText );
	setcv( &rs_hudStyle, "1" );
	RS_ParamsDefault( &rsParams );

	/* 1.3.1: tremor da guarda */
	{
		float a0, a50, a79, a80, a100, peak[4]; int k, t; static const int kinds[] = { RS_EV_NORMAL, RS_EV_NORMAL, RS_EV_PERFECT, RS_EV_BREAK }, post[] = { 10, 85, 10, 100 };

		RS_ParamsDefault( &rsParams ); setcv( &rs_shake, "1" ); setcv( &rs_critSound, "1" ); setcv( &rs_critBar, "1" ); setcv( &rs_perfectRing, "1" ); setcv( &rs_perfectBlade, "1" ); setcv( &rs_perfectTone, "1" );
		a0 = CG_RsGuardShake( 0 ); a50 = CG_RsGuardShake( .5f ); a79 = CG_RsGuardShake( .79f ); a80 = CG_RsGuardShake( .8f ); a100 = CG_RsGuardShake( 1 );
		CHECK( a0 < a50 && a50 < a79 && a80 > a79 * 1.35f && a100 > a80, "cresce com a Postura e muda de patamar em 80 (%.2f %.2f %.2f | %.2f %.2f)", a0, a50, a79, a80, a100 );
		for ( k = 0; k < 4; k++ ) {
			CG_RsFeelRegister(); player( 100, 0, 100, post[k], 500 ); cg.time += 5000; ev( kinds[k], 0, 1, 100, 5, 5, 0 );
			for ( peak[k] = 0, t = 0; t < 700; t += 5 ) { cg.time += 5; VectorClear( cg.refdef.viewangles ); cg.refdef.fov_x = 90; CG_RsFeelView(); if ( fabsf( cg.refdef.viewangles[PITCH] ) + fabsf( cg.refdef.viewangles[ROLL] ) > peak[k] ) peak[k] = fabsf( cg.refdef.viewangles[PITCH] ) + fabsf( cg.refdef.viewangles[ROLL] ); }
			CHECK( VectorLength( cg.refdef.viewangles ) == 0, "o tremor acaba sozinho" );
		}
		CHECK( peak[1] > peak[0] * 2 && peak[2] > peak[0] * 2 && peak[3] > peak[2] * 1.5f && peak[3] > peak[1] * 1.5f, "defesa %.2f, crítica %.2f, perfeito %.2f, quebra %.2f graus", peak[0], peak[1], peak[2], peak[3] );
		setcv( &rs_shake, "0" ); ev( RS_EV_BREAK, 0, 1, 0, 0, 0, 0 ); cg.time += 30; VectorClear( cg.refdef.viewangles ); CG_RsFeelView(); CHECK( VectorLength( cg.refdef.viewangles ) == 0, "rs_shake 0: nada" ); setcv( &rs_shake, "1" );
		CG_RsFeelRegister(); ev( RS_EV_NORMAL, 1, 2, 100, 5, 5, 0 ); cg.time += 30; CG_RsFeelView(); CHECK( VectorLength( cg.refdef.viewangles ) == 0, "a defesa dos outros não treme a minha tela" );

		/* Postura crítica */
		CG_RsFeelRegister(); player( 100, 0, 100, 79, -1 ); loops = localSounds = 0; CG_RsFeelFrame(); CHECK( CG_RsCritical() == 0 && !loops && !localSounds, "79: ainda não" );
		player( 100, 0, 100, 80, -1 ); CG_RsFeelFrame(); CHECK( CG_RsCritical() >= 0.25f && loops == 1 && localSounds == 1, "80: zumbido e batida" );
		for ( localSounds = 0, t = 0; t < 4000; t += 20 ) { cg.time += 20; CG_RsFeelFrame(); } k = localSounds;
		player( 100, 0, 100, 99, -1 ); for ( localSounds = 0, t = 0; t < 4000; t += 20 ) { cg.time += 20; CG_RsFeelFrame(); }
		CHECK( localSounds > k && k >= 3, "a batida acelera perto da quebra (%d, %d em 4 s)", k, localSounds );
		player( 100, 0, 100, 77, -1 ); CG_RsFeelFrame(); CHECK( CG_RsCritical() > 0, "folga: 77 ainda avisa" ); player( 100, 0, 100, 75, -1 ); CG_RsFeelFrame(); CHECK( CG_RsCritical() == 0, "75: acabou" );
		player( 100, 0, 100, 90, -1 ); setcv( &rs_critSound, "0" ); loops = localSounds = 0; CG_RsFeelFrame(); CHECK( !loops && !localSounds && CG_RsCritical() > 0, "sem som, só a barra" ); setcv( &rs_critSound, "1" );
		player( 100, 0, 100, 90, -1 ); draw(); k = pics; setcv( &rs_critBar, "0" ); draw(); CHECK( pics < k, "a barra crítica desenha o fantasma (%d, %d)", k, pics ); setcv( &rs_critBar, "1" );

		/* perfeito */
		CG_RsFeelRegister(); player( 100, 0, 100, 0, 60 ); cg.time += 20000; ev( RS_EV_PERFECT, 0, 1, 60, 3, 20, 0 ); CHECK( CG_RsBladeWhite( 0 ) > 0.9f && CG_RsBladeWhite( 1 ) == 0, "lâmina branca só de quem defendeu" );
		CHECK( CG_RsCounterLeft() > 0.99f, "anel do contra-ataque abre" ); cg.time += 300; CHECK( fabsf( CG_RsCounterLeft() - 0.5f ) < 0.02f && CG_RsBladeWhite( 0 ) == 0, "fecha junto com a janela" ); cg.time += 301; CHECK( CG_RsCounterLeft() == 0, "fechou" );
		ev( RS_EV_PERFECT, 0, 1, 60, 1, 0, RS_EVF_SHOT ); CHECK( CG_RsCounterLeft() == 0, "tiro devolvido não abre contra-ataque" );
	}

	/* 1.3.1: perfil */
	{
		int k;
		profile[0] = 0; rs_profile.string[0] = 0; for ( k = 0; k < 4; k++ ) { cgs.clientinfo[k].infoValid = qtrue; cgs.clientinfo[k].botSkill = k == 2 ? 5 : -1; } cgs.maxclients = 4; cgs.gametype = GT_FFA;
		player( 100, 0, 100, 0, 60 ); snap.ps.persistant[PERS_TEAM] = TEAM_FREE; CG_RsProfileInit();
		CG_RsProfileObituary( 2, 0, MOD_SABER ); CG_RsProfileObituary( 2, 0, MOD_SABER ); CG_RsProfileObituary( 1, 0, MOD_SABER ); CG_RsProfileObituary( 1, 2, MOD_SABER );
		CHECK( prof( 0 ) == 1 && prof( 9 ) == 2, "kills: 1 pessoa, 2 bots (%s)", profile );
		CHECK( prof( 18 ) == 3 && prof( 21 ) == 3 && prof( 19 ) == 1 && prof( 20 ) == 2, "sequências (%s)", profile );
		CG_RsProfileObituary( 0, 2, MOD_SABER ); CHECK( prof( 10 ) == 1 && prof( 18 ) == 0 && prof( 21 ) == 3, "morrer zera a sequência e guarda a melhor (%s)", profile );
		CG_RsProfileObituary( 0, 0, MOD_TEAM_CHANGE ); CHECK( prof( 1 ) == 0 && prof( 10 ) == 1, "trocar de equipe não é morte" );
		cvarSets = 0; ev( RS_EV_PERFECT, 0, 1, 60, 3, 20, 0 ); ev( RS_EV_NORMAL, 0, 1, 600, 3, 0, 0 ); ev( RS_EV_NORMAL, 0, 1, 600, 3, 0, RS_EVF_SHOT ); ev( RS_EV_DECISIVE, 2, 0, 0, 0, 0, 0 ); ev( RS_EV_SHOTHIT, 1, 0, 0, 0, 0, RS_EVF_SHOT ); ev( RS_EV_DECISIVE, 1, 2, 0, 0, 0, 0 );
		CHECK( cvarSets == 0, "não grava a cada bloqueio" ); msNow += 10001; CG_RsProfileFrame(); CHECK( cvarSets == 1 && prof( 2 ) == 1 && prof( 3 ) == 2 && prof( 13 ) == 1 && prof( 5 ) == 1, "perfeito, bloqueios, decisivo, tiro (%s)", profile );
		CG_RsProfileDuel( "start", 2 ); CG_RsProfileFrame(); CG_RsProfileDuel( "win", 2 ); CHECK( prof( 15 ) == 1 && prof( 16 ) == 1 && prof( 17 ) == 1, "duelo vencido sem perder vida (%s)", profile );
		CG_RsProfileDuel( "start", 1 ); snap.ps.damageEvent++; snap.ps.stats[STAT_HEALTH] = 60; CG_RsProfileFrame(); snap.ps.stats[STAT_HEALTH] = 100; CG_RsProfileFrame(); CG_RsProfileDuel( "win", 1 ); CHECK( prof( 6 ) == 1 && prof( 7 ) == 1 && prof( 8 ) == 0, "vencido, mas perdeu vida (%s)", profile );
		CG_RsProfileDuel( "start", 1 ); CG_RsProfileDuel( "cancel", 1 ); CHECK( prof( 7 ) == 1, "cancelado não conta" ); CG_RsProfileDuel( "start", 1 ); CG_RsProfileDuel( "lose", 1 ); CHECK( prof( 6 ) == 1 && prof( 7 ) == 2 && prof( 24 ) == 0 && prof( 27 ) == 2, "derrota: 1/2 e a sequência acaba (%s)", profile );
		CG_RsProfileInit(); CG_RsProfileObituary( 1, 0, MOD_SABER ); CHECK( prof( 0 ) == 2 && prof( 9 ) == 2 && prof( 7 ) == 2, "continua de onde parou no próximo mapa (%s)", profile );
		profile[0] = 0; rs_profile.string[0] = 0; rs_profile.modificationCount++; CG_RsProfileFrame(); CG_RsProfileObituary( 1, 0, MOD_SABER ); CHECK( prof( 0 ) == 1 && prof( 9 ) == 0, "zerar pelo menu no meio da partida (%s)", profile );
		cg.demoPlayback = qtrue; CG_RsProfileObituary( 1, 0, MOD_SABER ); cg.demoPlayback = qfalse; snap.ps.pm_flags |= PMF_FOLLOW; CG_RsProfileObituary( 1, 0, MOD_SABER ); CHECK( prof( 0 ) == 1, "demo e assistindo não contam" );
		{ int i; char big[256] = "1"; for ( i = 0; i < 30; i++ ) Q_strcat( big, sizeof( big ), " 9999999" ); CHECK( strlen( big ) < 256, "o maior perfil cabe na cvar (%d)", (int)strlen( big ) ); }
	}

	if ( getenv( "RS_HUD_DUMP" ) ) {
		if ( getenv( "RS_HUD_LANG" ) )
			fakeLang = getenv( "RS_HUD_LANG" );	/* idioma da prévia (pt ou en) */
		scene_dump( getenv( "RS_HUD_DUMP" ) );
	}

	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
