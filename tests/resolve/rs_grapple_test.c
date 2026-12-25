/*
RESOLVE 1.3.0 — teste do gancho no servidor (rs_grapple.c) com um motor falso:
lançar, voar, prender em parede e em jogador, soltar, e quando não pode.
*/

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "game/g_local.h"
#include "game/rs_main.h"

level_locals_t	level;
gentity_t		g_entities[MAX_GENTITIES];
gameImport_t	*trap = NULL;
static gclient_t clients[MAX_CLIENTS];
static gameImport_t fakeImport;
static int failures, checks, numSent, freed;
static char sent[256];
#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

gentity_t *G_Spawn( void ) { gentity_t *e = &g_entities[100]; while ( e->inuse ) e++; memset( e, 0, sizeof( *e ) ); e->inuse = qtrue; e->s.number = e - g_entities; return e; }
void G_FreeEntity( gentity_t *e ) { freed++; memset( e, 0, sizeof( *e ) ); }
void G_SetOrigin( gentity_t *e, vec3_t o ) { VectorCopy( o, e->s.pos.trBase ); e->s.pos.trType = TR_STATIONARY; VectorCopy( o, e->r.currentOrigin ); }
gentity_t *G_PlayEffect( int fx, vec3_t o, vec3_t a ) { return NULL; }
void G_Sound( gentity_t *e, int c, int s ) {}
int G_SoundIndex( const char *n ) { return 1; }
void G_SetAnim( gentity_t *e, usercmd_t *u, int p, int a, int f, int b ) {}
void BG_EvaluateTrajectory( const trajectory_t *tr, int at, vec3_t r ) {
	if ( tr->trType == TR_LINEAR ) VectorMA( tr->trBase, ( at - tr->trTime ) * 0.001f, tr->trDelta, r ); else VectorCopy( tr->trBase, r );
}
qboolean PM_InKnockDown( playerState_t *p ) { return qfalse; }
qboolean RS_SameDim( const gentity_t *a, const gentity_t *b ) { return qtrue; }
void RS_GrappleSlow( playerState_t *ps, float max ) { float s = VectorLength( ps->velocity ); if ( s > max ) VectorScale( ps->velocity, max / s, ps->velocity ); }
static void Fake_Send( int to, const char *t ) { numSent++; Q_strncpyz( sent, t, sizeof( sent ) ); }
static void Fake_Link( sharedEntity_t *e ) {}
static float wallX = 1000; static int wallFlags; static int foe = -1;
static void Fake_Trace( trace_t *r, const vec3_t s, const vec3_t mi, const vec3_t ma, const vec3_t e, int pass, int mask, int c, int tf, int lod ) {
	float x = foe >= 0 ? clients[foe].ps.origin[0] : wallX;
	memset( r, 0, sizeof( *r ) );
	r->fraction = 1; r->entityNum = ENTITYNUM_NONE; VectorCopy( e, r->endpos );
	if ( s[0] <= x && e[0] > x ) {
		r->fraction = ( x - s[0] ) / ( e[0] - s[0] ); r->endpos[0] = x;
		r->entityNum = foe >= 0 ? foe : ENTITYNUM_WORLD; r->surfaceFlags = foe >= 0 ? 0 : wallFlags;
	}
}
static gentity_t *me;
static void tick( int buttons ) {
	int i;
	level.time += 50;
	me->client->pers.cmd.buttons = buttons;
	RS_GrappleClientThink( me );
	for ( i = 100; i < 110; i++ ) if ( g_entities[i].inuse && g_entities[i].think ) g_entities[i].think( &g_entities[i] );
}
static void again( void ) {
	int i;
	for ( i = 0; i < 2; i++ ) {
		memset( &g_entities[i], 0, sizeof( gentity_t ) ); memset( &clients[i], 0, sizeof( gclient_t ) );
		g_entities[i].inuse = qtrue; g_entities[i].client = &clients[i]; g_entities[i].s.number = i; g_entities[i].health = 100;
		clients[i].ps.weapon = WP_SABER; clients[i].ps.stats[STAT_HEALTH] = 100; clients[i].ps.duelIndex = ENTITYNUM_NONE;
	}
	for ( i = 100; i < 110; i++ ) memset( &g_entities[i], 0, sizeof( gentity_t ) );
	me = &g_entities[0]; wallX = 1000; wallFlags = 0; foe = -1; level.time += 100000; numSent = 0; level.gametype = GT_FFA;
	rsParams.rs_grapple = 1;
}
#define G BUTTON_RS_GRAPPLE
static int fly( void ) { int i; for ( i = 0; i < 60 && !( me->client->ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GRAPPLE ); i++ ) { tick( G ); if ( !me->client->rsHook ) return -1; } return i * 50; }

int main( void ) {
	int t;

	fakeImport.Trace = Fake_Trace; fakeImport.SendServerCommand = Fake_Send; fakeImport.LinkEntity = Fake_Link;
	trap = &fakeImport; level.clients = clients; level.time = 1000;
	RS_ParamsDefault( &rsParams );

	again(); t = fly();
	CHECK( t > 200 && t < 450, "1000 unidades em %d ms", t );
	CHECK( fabs( me->client->ps.lastHitLoc[0] - 1000 ) < 2 && me->client->rsHookFall, "ponto do puxão (%.0f)", me->client->ps.lastHitLoc[0] );
	CHECK( me->client->rsHook->s.generic1 == RS_HOOK_MARK && me->client->rsHook->r.ownerNum == 0, "marca e dono" );
	tick( 0 );
	CHECK( !me->client->rsHook && !( me->client->ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GRAPPLE ), "soltar a tecla solta" );
	tick( G ); CHECK( me->client->rsHook == NULL || level.time >= me->client->rsHookNext - 400, "espera entre lançamentos" );

	again(); wallX = 9000; CHECK( fly() == -1, "longe demais: volta" );
	tick( G ); tick( G ); CHECK( !me->client->rsHook, "segurar não relança: precisa apertar de novo" );
	again(); wallFlags = SURF_SKY; CHECK( fly() == -1, "céu não prende" );

	/* o pmove soltou (ataque, pulo): o gancho some */
	again(); fly(); me->client->ps.stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_GRAPPLE; tick( G );
	CHECK( !me->client->rsHook, "o movimento soltou" );

	/* preso em jogador: segue, e solta perto dele */
	again(); foe = 1; clients[1].ps.origin[0] = 800; fly();
	clients[1].ps.origin[0] = 850; tick( G );
	CHECK( me->client->rsHook && me->client->ps.lastHitLoc[0] == 850, "segue o jogador (%.0f)", me->client->ps.lastHitLoc[0] );
	clients[0].ps.origin[0] = 760; clients[0].ps.velocity[0] = 1000; tick( G );
	CHECK( !me->client->rsHook && clients[0].ps.velocity[0] <= 201, "chegou perto: solta devagar (%.0f)", clients[0].ps.velocity[0] );
	again(); foe = 1; clients[1].ps.origin[0] = 800; fly(); g_entities[1].health = 0; tick( G );
	CHECK( !me->client->rsHook, "ele morreu: solta" );

	/* quando não pode */
	again(); clients[0].rsLastFight = level.time; tick( G );
	CHECK( !me->client->rsHook && numSent == 1 && !strncmp( sent, "rsd hook ", 9 ), "acabou de lutar: aviso (%s)", sent );
	level.time += 3000; tick( 0 ); tick( G ); CHECK( me->client->rsHook != NULL, "3 s depois pode" );
	again(); clients[0].ps.duelInProgress = qtrue; tick( G ); CHECK( !me->client->rsHook, "não em duelo" );
	again(); rsParams.rs_grapple = 2; clients[0].ps.duelInProgress = qtrue; tick( G ); CHECK( me->client->rsHook != NULL, "rs_grapple 2: também em duelo" );
	clients[0].ps.duelTime = level.time + 2000; tick( G ); CHECK( !me->client->rsHook, "mas não na contagem" );
	again(); clients[0].ps.weaponTime = 300; tick( G ); CHECK( !me->client->rsHook, "não no meio de um golpe" );
	again(); clients[0].ps.stats[STAT_RS_GUARD] = 10; tick( G ); CHECK( !me->client->rsHook, "não na guarda" );
	again(); clients[0].ps.powerups[PW_REDFLAG] = 1; tick( G ); CHECK( !me->client->rsHook, "não com a bandeira" );
	again(); level.gametype = GT_DUEL; tick( G ); CHECK( !me->client->rsHook, "não no modo Duelo" );
	again(); rsParams.rs_grapple = 0; tick( G ); CHECK( !me->client->rsHook, "rs_grapple 0" );
	again(); fly(); RS_GrappleDrop( me ); CHECK( !me->client->rsHook, "apanhou: solta" );

	/* queda sem dano até pousar */
	again(); fly(); clients[0].ps.groundEntityNum = ENTITYNUM_NONE; tick( 0 ); tick( 0 );
	CHECK( me->client->rsHookFall, "ainda no ar" );
	clients[0].ps.groundEntityNum = ENTITYNUM_WORLD; for ( t = 0; t < 8; t++ ) tick( 0 );
	CHECK( !me->client->rsHookFall, "pousou: a próxima queda machuca" );

	/* o dono saiu ou renasceu: o gancho some sozinho */
	again(); fly(); memset( &clients[0], 0, sizeof( gclient_t ) ); level.time += 50; g_entities[100].think( &g_entities[100] );
	CHECK( !g_entities[100].inuse, "sem dono, some" );

	printf( "gancho: %d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
