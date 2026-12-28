/*
RESOLVE 1.3.0 — teste das dimensões no cliente (cg_resolve_duel.c) com um motor falso:
o filtro da foto do mundo e as mensagens automáticas.
*/

#include <stdio.h>
#include <string.h>
#include "cg_local.h"
#include "cg_resolve.h"

cg_t			cg;
cgs_t			cgs;
cgameImport_t	*trap;
vmCvar_t		rs_duelView, rs_hudDuel, rs_hudScale, rs_msgDuelTo;
static cgameImport_t fakeImport;
static int failures, checks, now = 1000, numCmds;
static char cmds[8][400], argv0[8][64], cvEnter[256], cvStart[256], cvWin[256];
#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

const char *CG_Argv( int n ) { return argv0[n]; }
#include <stdlib.h>
#include "tests/resolve/rs_draw_fake.inc"
void CG_RsIcon( int i, float x, float y, float s, const vec4_t c, float a ) { (void)i; (void)x; (void)y; (void)s; (void)c; (void)a; }
const char *CG_RsKeyName( int k ) { (void)k; return "K"; }
float CG_RsTop( float h ) { (void)h; return 60; }
vmCvar_t rs_kickHint;
static int Fake_Ms( void ) { return now; }
static int Fake_Key( const char *b ) { (void)b; return 107; }
static int Fake_Catcher( void ) { return 0; }
static void Fake_Cmd( const char *s ) { Q_strncpyz( cmds[numCmds++ & 7], s, 400 ); }
static void Fake_Cvar( const char *n, char *b, int size ) {
	Q_strncpyz( b, !strcmp( n, "rs_msgEnter" ) ? cvEnter : !strcmp( n, "rs_msgDuelStart" ) ? cvStart : !strcmp( n, "rs_msgDuelWin" ) ? cvWin : !strcmp( n, "ui_rsLang" ) ? "pt" : "", size );
}
static void rsd( const char *a, const char *b, const char *c, const char *d ) {
	strcpy( argv0[0], "rsd" ); strcpy( argv0[1], a ); strcpy( argv0[2], b ); strcpy( argv0[3], c ); strcpy( argv0[4], d );
	CG_RsDuelCommand();
}

static snapshot_t s;
static void put( int num, int type, int duel, int tag, int solid ) {
	entityState_t *e = &s.entities[s.numEntities++];
	memset( e, 0, sizeof( *e ) );
	e->number = num; e->eType = type; e->bolt1 = duel; e->solid = solid;
	if ( type != ET_PLAYER && type != ET_NPC ) RS_PackDimTag( e, tag );
}
/* 0 = eu; 1 = meu adversário; 2 e 3 duelam; 4 de fora; NPC 50; tiros de 1, 2 e 4; porta; efeito do mapa */
static void scene( int me, qboolean dueling, int opp ) {
	memset( &s, 0, sizeof( s ) );
	s.ps.clientNum = me; s.ps.duelInProgress = dueling; s.ps.duelIndex = dueling ? opp : ENTITYNUM_NONE;
	put( 1, ET_PLAYER, dueling, 0, 99 ); put( 2, ET_PLAYER, 1, 0, 99 ); put( 3, ET_PLAYER, 1, 0, 99 ); put( 4, ET_PLAYER, 0, 0, 99 );
	put( 50, ET_NPC, 0, 0, 99 ); put( 60, ET_MISSILE, 0, 2, 0 ); put( 61, ET_MISSILE, 0, 3, 0 ); put( 62, ET_EVENTS + EV_GENERAL_SOUND, 0, 5, 0 );
	put( 63, ET_EVENTS + EV_PLAY_EFFECT, 0, RS_DIMTAG_WORLD, 0 ); put( 70, ET_MOVER, 0, 0, SOLID_BMODEL ); put( 71, ET_EVENTS + EV_OBITUARY, 0, 0, 0 ); put( 72, ET_BODY, 0, 3, 5 );
}
static entityState_t *get( int num ) { int i; for ( i = 0; i < s.numEntities; i++ ) if ( s.entities[i].number == num ) return &s.entities[i]; return NULL; }
static const char *list( void ) { static char b[128]; int i; b[0] = 0; for ( i = 0; i < s.numEntities; i++ ) Q_strcat( b, sizeof( b ), va( "%d ", s.entities[i].number ) ); return b; }

void CG_RsProfileDuel( const char *what, int opp ) { (void)what; (void)opp; }

static char arenaCs[16];
const char *CG_ConfigString( int n ) { return n == CS_RS_ARENA ? arenaCs : ""; }

int main( void ) {
	fakeImport.Cvar_VariableStringBuffer = Fake_Cvar; fakeImport.Milliseconds = Fake_Ms; fakeImport.Key_GetCatcher = Fake_Catcher; fakeImport.SendClientCommand = Fake_Cmd; fakeImport.Key_GetKey = Fake_Key;
	DF_INSTALL( fakeImport );
	trap = &fakeImport;
	cgs.glconfig.vidWidth = 1920; cgs.glconfig.vidHeight = 1080;
	rsParams.rs_enable = rsParams.rs_duelIsolate = 1; rs_hudDuel.integer = 1; rs_hudScale.value = 1;
	cg.snap = &s;

	scene( 0, qtrue, 1 ); CG_RsDimFilter( &s );
	CHECK( !strcmp( list(), "1 60 70 71 " ), "no duelo sobram o adversário, o tiro dele e o mapa: %s", list() );
	CHECK( get( 1 )->solid == 99, "o adversário é sólido" );

	scene( 0, qfalse, 0 ); CG_RsDimFilter( &s );
	CHECK( s.numEntities == 12, "de fora, visível: tudo aparece" );
	CHECK( get( 2 )->solid == 0 && get( 3 )->solid == 0 && get( 1 )->solid == 99 && get( 4 )->solid == 99 && get( 50 )->solid == 99, "de fora: só os duelistas não têm corpo" );

	rs_duelView.integer = 2; scene( 0, qfalse, 0 ); CG_RsDimFilter( &s );
	CHECK( !strcmp( list(), "1 4 50 60 62 63 70 71 72 " ), "escondidos com os tiros deles; o corpo de quem já morreu fica: %s", list() );
	scene( 0, qfalse, 0 ); s.ps.pm_type = PM_SPECTATOR; CG_RsDimFilter( &s );
	CHECK( s.numEntities == 12, "espectador sempre vê os duelos" );
	rs_duelView.integer = 0;

	scene( 0, qfalse, 0 ); s.ps.stats[STAT_RS_FLAGS2] |= RS_FLAG2_GHOST; CG_RsDimFilter( &s );
	CHECK( get( 1 )->solid == 0 && get( 50 )->solid == 0 && get( 70 )->solid == SOLID_BMODEL, "saindo do duelo: atravesso jogadores, não paredes" );
	scene( 0, qfalse, 0 );
	{ playerState_t ps; memset( &ps, 0, sizeof( ps ) ); ps.stats[STAT_RS_FLAGS2] = RS_FLAG2_GHOST; RS_PackPosture( get( 4 ), &ps ); }
	CG_RsDimFilter( &s );
	CHECK( get( 4 )->solid == 0 && get( 1 )->solid == 99, "outro saindo do duelo: só ele" );

	rsParams.rs_duelIsolate = 0; scene( 0, qtrue, 1 ); CG_RsDimFilter( &s );
	CHECK( s.numEntities == 12 && get( 2 )->solid == 99, "desligado: nada muda" );
	rsParams.rs_duelIsolate = 1;

	/* 1.3.1: Arena: eu (0), 4 e o tiro dele de um lado; os outros do outro */
	rsParams.rs_arena = 1; strcpy( arenaCs, "11" ); scene( 0, qfalse, 0 ); CG_RsDimFilter( &s );
	CHECK( !strcmp( list(), "4 62 70 71 " ), "na Arena: só ela e o mapa (%s)", list() );
	strcpy( arenaCs, "10" ); scene( 0, qfalse, 0 ); CG_RsDimFilter( &s );
	CHECK( !strcmp( list(), "1 2 3 50 60 61 63 70 71 72 " ), "da Principal, a Arena não aparece (%s)", list() );
	strcpy( arenaCs, "3" ); scene( 0, qtrue, 1 ); CG_RsDimFilter( &s ); CHECK( !strcmp( list(), "1 60 70 71 " ), "duelando dentro da Arena: só a dupla (%s)", list() );
	rsParams.rs_duelIsolate = 0; strcpy( arenaCs, "11" ); scene( 0, qfalse, 0 ); CG_RsDimFilter( &s ); CHECK( !strcmp( list(), "4 62 70 71 " ), "sem duelo isolado a Arena continua valendo (%s)", list() ); rsParams.rs_duelIsolate = 1;
	rsd( "dim", "1", "2", "" ); CG_RsDrawDuel(); rsd( "dimwait", "3000", "", "" ); CG_RsDrawDuel(); rsd( "dim", "0", "0", "" ); rsd( "dimbots", "1", "", "" ); rsd( "nodim", "", "", "" ); CG_RsDrawDuel();
	arenaCs[0] = 0;

	/* mensagens automáticas */
	CG_RsDuelReset();
	cgs.clientinfo[1].infoValid = qtrue; strcpy( cgs.clientinfo[1].name, "^1Re\"i" );
	strcpy( cvEnter, "Oi!" ); strcpy( cvWin, "Boa luta, {nome}! \"x\"" );
	s.ps.duelInProgress = qfalse;
	rsd( "hello", "", "", "" ); CG_RsDuelFrame(); CHECK( numCmds == 0, "espera um pouco ao entrar" );
	now += 2100; CG_RsDuelFrame(); CG_RsDuelFrame();
	CHECK( numCmds == 1 && !strcmp( cmds[0], "say \"Oi!\"" ), "entrada: %s", cmds[0] );
	rsd( "start", "1", "0", "0" ); now += 5000; CG_RsDuelFrame(); CHECK( numCmds == 1, "vazia: nada vai" );
	rsd( "win", "1", "1", "0" ); now += 5000; CG_RsDuelFrame();
	CHECK( numCmds == 2 && !strcmp( cmds[1], "say \"Boa luta, Rei! x\"" ), "vitória: %s", cmds[1] );
	rs_msgDuelTo.integer = 1; rsd( "win", "1", "2", "0" ); now += 5000; CG_RsDuelFrame();
	CHECK( numCmds == 3 && !strcmp( cmds[2], "tell 1 \"Boa luta, Rei! x\"" ), "só para o adversário: %s", cmds[2] );
	strcpy( cvStart, "Valendo" ); rsd( "win", "1", "3", "0" ); rsd( "start", "1", "3", "0" ); now += 5000; CG_RsDuelFrame(); CG_RsDuelFrame();
	CHECK( numCmds == 4, "uma por vez" ); now += 1300; CG_RsDuelFrame(); CHECK( numCmds == 5, "a segunda sai depois" );
	cg.demoPlayback = qtrue; rsd( "win", "1", "3", "0" ); now += 5000; CG_RsDuelFrame(); CHECK( numCmds == 5, "numa demo nada vai" );

	CG_RsDrawDuel();

	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
