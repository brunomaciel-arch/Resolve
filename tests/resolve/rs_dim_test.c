/*
RESOLVE 1.3.0 — teste das dimensões no servidor (rs_dim.c) com um motor falso.

Colisão entre camadas, vários duelos ao mesmo tempo, sabres e tiros com dono,
portas, etiquetas de rede, 5 s sem lutar, começo, vitória, empate,
cancelamento, placar e quem volta em cima de outro jogador.
*/

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "game/g_local.h"

level_locals_t	level;
gentity_t		g_entities[MAX_GENTITIES];
gameImport_t	*trap = NULL;
static gclient_t clients[MAX_CLIENTS + 1];
static gameImport_t fakeImport;
static int failures, checks, traces;
static char sent[16][256];
static int sentTo[16], numSent;
#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

const char *G_GetStringEdString( char *a, char *b ) { (void)a; return b; }
static int engaged = -1; static float engagedYaw;
void Cmd_EngageDuel_f( gentity_t *e ) { engaged = e->s.number; engagedYaw = e->client->ps.viewangles[YAW]; }
static gentity_t *botFoe, *fakeFoe;
static unsigned vanished; static int veiled[8];	/* rs_admin vanish (rs_admin.c) */
qboolean RS_AdminVanished( int n ) { return n >= 0 && n < 32 && ( vanished & ( 1u << n ) ) ? qtrue : qfalse; }
void RS_AdminVeil( gentity_t *e, int owner ) { if ( RS_AdminVanished( owner ) && e->s.number < 8 ) veiled[e->s.number]++; else if ( RS_AdminVanished( owner ) ) veiled[7]++; }
qboolean OnSameTeam( gentity_t *a, gentity_t *b ) { (void)a; (void)b; return qfalse; }
void RS_BotSetEnemy( int n, gentity_t *e ) { (void)n; botFoe = e; }
gentity_t *RS_BotEnemyOf( int n ) { (void)n; return fakeFoe; }
static void Fake_Send( int to, const char *text ) { if ( numSent < 16 ) { sentTo[numSent] = to; Q_strncpyz( sent[numSent++], text, 256 ); } }

/* traço falso: caixas alinhadas aos eixos, movimento só em x */
static void Fake_Trace( trace_t *r, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int pass, int mask, int capsule, int tf, int lod ) {
	int i;
	(void)capsule; (void)tf; (void)lod;
	traces++;
	memset( r, 0, sizeof( *r ) );
	r->fraction = 1.0f;
	r->entityNum = ENTITYNUM_NONE;
	for ( i = 0; i < level.num_entities; i++ ) {
		gentity_t *e = &g_entities[i];
		float lo, hi, f;
		if ( !e->inuse || i == pass || !( e->r.contents & mask ) ) continue;
		if ( fabsf( e->r.currentOrigin[1] - start[1] ) > 30 ) continue;
		lo = e->r.currentOrigin[0] - 15 - ( maxs ? maxs[0] : 0 );
		hi = e->r.currentOrigin[0] + 15 - ( mins ? mins[0] : 0 );
		if ( start[0] > lo && start[0] < hi ) { r->startsolid = r->allsolid = 1; r->fraction = 0; r->entityNum = i; return; }
		if ( start[0] <= lo && end[0] > lo ) {
			f = ( lo - start[0] ) / ( end[0] - start[0] );
			if ( f < r->fraction ) { r->fraction = f; r->entityNum = i; }
		}
	}
}

static gentity_t *player( int n, float x ) {
	gentity_t *e = &g_entities[n];
	memset( e, 0, sizeof( *e ) );
	memset( &clients[n], 0, sizeof( clients[n] ) );
	e->inuse = qtrue; e->client = &clients[n]; e->s.number = n; e->s.eType = ET_PLAYER;
	e->r.ownerNum = ENTITYNUM_NONE; e->r.contents = CONTENTS_BODY; e->r.linked = qtrue;
	e->health = 100; clients[n].ps.stats[STAT_HEALTH] = 100; clients[n].ps.stats[STAT_MAX_HEALTH] = 100;
	clients[n].ps.clientNum = n; clients[n].ps.duelIndex = ENTITYNUM_NONE;
	clients[n].ps.fd.forcePowerMax = 100;
	VectorSet( e->r.mins, -15, -15, -24 ); VectorSet( e->r.maxs, 15, 15, 40 );
	Com_sprintf( clients[n].pers.netname, sizeof( clients[n].pers.netname ), "J%d", n );
	e->r.currentOrigin[0] = clients[n].ps.origin[0] = x;
	return e;
}
static gentity_t *thing( int n, int type, int owner, int contents, float x ) {
	gentity_t *e = &g_entities[n];
	memset( e, 0, sizeof( *e ) );
	e->inuse = qtrue; e->s.number = n; e->s.eType = type; e->r.ownerNum = owner; e->r.contents = contents; e->r.linked = qtrue;
	e->r.currentOrigin[0] = x;
	return e;
}
static void duel( int a, int b ) {
	clients[a].ps.duelInProgress = clients[b].ps.duelInProgress = qtrue;
	clients[a].ps.duelIndex = b; clients[b].ps.duelIndex = a;
	RS_DuelStart( &g_entities[a], &g_entities[b] );
}
static int hitFrom( int pass, float from, float to, int mask ) {
	trace_t tr;
	vec3_t s = { 0, 0, 0 }, e = { 0, 0, 0 };
	s[0] = from; e[0] = to;
	trap->Trace( &tr, s, NULL, NULL, e, pass, mask, qfalse, 0, 0 );
	return tr.startsolid ? -tr.entityNum - 1 : tr.entityNum;
}
static qboolean said( int to, const char *what ) {
	int i;
	for ( i = 0; i < numSent; i++ ) if ( sentTo[i] == to && !strncmp( sent[i], what, strlen( what ) ) ) return qtrue;
	return qfalse;
}

static char arenaCs[32] = "?"; static int csSets;
static void Fake_CS( int n, const char *v ) { if ( n == CS_RS_ARENA ) { Q_strncpyz( arenaCs, v, sizeof( arenaCs ) ); csSets++; } }
static int Fake_Box( const vec3_t mn, const vec3_t mx, int *l, int max ) { int i, n = 0; (void)mn; (void)mx; for ( i = 0; i < level.num_entities && n < max; i++ ) if ( g_entities[i].inuse && g_entities[i].r.linked ) l[n++] = i; return n; }
static const char *av[3] = { "rs_dim", "", "" }; static int ac = 1;
static int Fake_Argc( void ) { return ac; }
static void Fake_Argv( int n, char *b, int sz ) { Q_strncpyz( b, n < ac ? av[n] : "", sz ); }
static void dim( gentity_t *e, const char *a, const char *b ) { av[1] = a ? a : ""; av[2] = b ? b : ""; ac = b ? 3 : a ? 2 : 1; numSent = 0; Cmd_RsDim_f( e ); }

int main( void ) {
	gentity_t *a, *b, *c, *d, *o, *e;

	fakeImport.Trace = Fake_Trace;
	fakeImport.SendServerCommand = Fake_Send; fakeImport.SetConfigstring = Fake_CS; fakeImport.EntitiesInBox = Fake_Box; fakeImport.Argc = Fake_Argc; fakeImport.Argv = Fake_Argv;
	trap = RS_DimTable( &fakeImport );
	rsParams.rs_enable = 1; rsParams.rs_duelIsolate = 1; rsParams.rs_duelCalm = 5000; rsParams.rs_duelDistance = 1024;
	level.maxclients = 8; level.num_entities = 64; level.time = 100000; level.clients = clients;

	a = player( 0, 0 ); b = player( 1, 300 ); o = player( 2, 100 ); c = player( 3, 200 ); d = player( 4, 400 );
	thing( 40, ET_MOVER, ENTITYNUM_NONE, CONTENTS_SOLID, 500 );

	/* sem duelo: um traço só, e bate em quem está na frente */
	traces = 0;
	CHECK( hitFrom( 0, 0, 1000, MASK_PLAYERSOLID ) == 2 && traces == 1, "sem duelo o traço é o do motor (%d traços)", traces );

	/* dois duelos ao mesmo tempo: 0x1 e 3x4; 2 é de fora */
	duel( 0, 1 ); duel( 3, 4 );
	CHECK( hitFrom( 0, 0, 1000, MASK_PLAYERSOLID ) == 1, "duelista só acha o adversário" );
	CHECK( hitFrom( 3, 200, 1000, MASK_PLAYERSOLID ) == 4, "o outro duelo é separado" );
	CHECK( hitFrom( 2, 100, 1000, MASK_PLAYERSOLID ) == 40, "quem é de fora atravessa os duelistas e para na porta" );
	CHECK( hitFrom( 0, 100, 1000, MASK_PLAYERSOLID ) == 1, "começar dentro de alguém de fora não prende (veio %d)", hitFrom( 0, 100, 1000, MASK_PLAYERSOLID ) );
	CHECK( hitFrom( 40, 250, 1000, MASK_PLAYERSOLID ) == 1, "a porta empurra todo mundo" );
	CHECK( hitFrom( ENTITYNUM_NONE, 50, 1000, MASK_PLAYERSOLID ) == 2, "traço sem dono não muda" );
	CHECK( o->r.contents == CONTENTS_BODY && c->r.contents == CONTENTS_BODY, "conteúdo devolvido depois do traço" );
	CHECK( !RS_SameDim( a, o ) && RS_SameDim( a, b ) && !RS_SameDim( a, c ) && RS_SameDim( a, &g_entities[40] ), "RS_SameDim" );

	/* sabres e tiros seguem o dono */
	thing( 41, ET_GENERAL, 2, CONTENTS_LIGHTSABER, 60 );
	thing( 42, ET_GENERAL, 1, CONTENTS_LIGHTSABER, 260 );
	e = thing( 43, ET_MISSILE, 2, 0, 50 );
	CHECK( hitFrom( 0, 0, 1000, CONTENTS_LIGHTSABER ) == 42, "lâmina: só a do adversário" );
	CHECK( hitFrom( 43, 120, 1000, MASK_SHOT | CONTENTS_LIGHTSABER ) == 40, "tiro de fora passa pelos duelistas" );
	CHECK( !RS_SameDim( e, a ) && RS_SameDim( e, o ), "tiro é do dono" );
	e = thing( 44, ET_NPC, ENTITYNUM_NONE, CONTENTS_BODY, 150 ); e->client = &clients[MAX_CLIENTS];
	CHECK( hitFrom( 0, 120, 1000, MASK_PLAYERSOLID ) == 1, "NPC fica na Principal" );
	CHECK( RS_DimTag( e ) == RS_DIMTAG_WORLD, "etiqueta de NPC" );
	g_entities[44].inuse = qfalse;

	/* etiquetas de rede */
	e = thing( 45, ET_EVENTS + EV_GENERAL_SOUND, ENTITYNUM_NONE, 0, 0 );
	RS_DimActor( b ); RS_DimStamp( e, EV_PLAY_EFFECT );
	CHECK( RS_UnpackDimTag( &e->s ) == 2, "efeito de quem está agindo (%d)", RS_UnpackDimTag( &e->s ) );
	RS_DimStamp( e, EV_OBITUARY );
	CHECK( RS_UnpackDimTag( &e->s ) == 0, "aviso de morte vai para todos" );
	RS_DimStampFor( e, &g_entities[40] );
	CHECK( RS_UnpackDimTag( &e->s ) == 0, "som de porta vai para todos" );
	{ int i, bad = 0; for ( i = 0; i <= RS_DIMTAG_WORLD; i++ ) { RS_PackDimTag( &e->s, i ); if ( RS_UnpackDimTag( &e->s ) != i ) bad++; } CHECK( !bad, "ida e volta das etiquetas" ); }
	RS_DimEndFrame();
	CHECK( RS_UnpackDimTag( &g_entities[43].s ) == 3 && RS_UnpackDimTag( &g_entities[42].s ) == 2, "tiros e sabres etiquetados no fim do quadro" );

	/* vitória: escudo de antes, Força cheia, Postura zerada, placar */
	a->client->rsDuelArmor = 60; a->client->ps.stats[STAT_ARMOR] = 5; a->client->ps.stats[STAT_RS_POSTURE] = 80; a->client->ps.fd.forcePower = 10;
	b->health = 0; b->client->ps.stats[STAT_HEALTH] = 0; b->r.contents = CONTENTS_CORPSE;
	a->client->ps.duelInProgress = b->client->ps.duelInProgress = qfalse;
	a->client->rsLastFight = b->client->rsLastFight = level.time;
	numSent = 0;
	CHECK( RS_DuelWon( a, b ), "aviso só para a dupla" );
	CHECK( a->client->ps.stats[STAT_ARMOR] == 60 && a->client->ps.fd.forcePower == 100 && a->client->ps.stats[STAT_RS_POSTURE] == 0, "vencedor recomposto" );
	CHECK( said( 0, "rsd win 1 1 0" ) && said( 1, "rsd lose 0 0 1" ), "avisos com placar" );
	CHECK( said( -1, "print" ) && !said( -1, "cp" ), "o servidor só vê uma linha no console" );
	CHECK( a->client->rsLastFight == 0, "pode desafiar de novo na hora" );

	/* volta em cima de outro: atravessa até se separar */
	a->client->ps.origin[0] = 100; a->r.currentOrigin[0] = 100;
	RS_DimFrame();
	CHECK( a->client->ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GHOST, "em cima de alguém: ainda atravessa" );
	CHECK( hitFrom( 0, 100, 1000, MASK_PLAYERSOLID ) == 40, "não fica preso (veio %d)", hitFrom( 0, 100, 1000, MASK_PLAYERSOLID ) );
	CHECK( hitFrom( 2, 100, 1000, MASK_PLAYERSOLID ) == 40, "o outro também não" );
	a->client->ps.origin[0] = 0; a->r.currentOrigin[0] = 0;
	RS_DimFrame();
	CHECK( !( a->client->ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GHOST ), "separou: volta ao normal" );
	CHECK( hitFrom( 0, 0, 1000, MASK_PLAYERSOLID ) == 2, "e esbarra de novo" );
	CHECK( hitFrom( 2, 100, 1000, MASK_PLAYERSOLID ) == 40, "o outro duelo continua isolado" );

	/* cancelamento: vida e escudo de antes */
	c->client->rsDuelHealth = 90; c->client->rsDuelArmor = 25; c->health = c->client->ps.stats[STAT_HEALTH] = 12;
	d->client->rsDuelHealth = 40; d->health = d->client->ps.stats[STAT_HEALTH] = 7;
	numSent = 0;
	CHECK( RS_DuelTooFar( 1024 ) && !RS_DuelTooFar( 1000 ), "distância" );
	CHECK( RS_DuelCancelled( c, d ), "cancelado" );
	c->client->ps.duelInProgress = d->client->ps.duelInProgress = qfalse;
	CHECK( c->health == 90 && c->client->ps.stats[STAT_HEALTH] == 90 && c->client->ps.stats[STAT_ARMOR] == 25 && d->health == 40, "vida de antes" );
	CHECK( said( 3, "rsd cancel 4" ) && said( 4, "rsd cancel 3" ), "aviso aos dois" );
	rsParams.rs_duelDistance = 0;
	CHECK( !RS_DuelTooFar( 9999 ), "distância 0 nunca cancela" );

	/* o adversário saiu do servidor */
	duel( 3, 4 ); d->inuse = qfalse; numSent = 0;
	RS_DuelCancelled( c, NULL );
	CHECK( said( 3, "rsd cancel -1" ), "adversário saiu" );
	c->client->ps.duelInProgress = qfalse; d->inuse = qtrue; d->client->ps.duelInProgress = qfalse;

	/* 5 s sem lutar */
	level.time = 200000; numSent = 0;
	RS_DuelMarkFight( a, o );
	level.time += 2000;
	CHECK( !RS_DuelMayEngage( a, o ) && said( 0, "rsd calm 3000" ), "faltam 3 s" );
	CHECK( !RS_DuelMayEngage( a, o ) && numSent == 1, "o aviso não repete a cada tecla" );
	level.time += 3000;
	CHECK( RS_DuelMayEngage( a, o ) && RS_DuelMayEngage( o, a ), "depois de 5 s pode" );
	RS_DuelMarkFight( a, a );
	CHECK( RS_DuelMayEngage( a, o ), "queda e dano próprio não contam" );
	rsParams.rs_duelCalm = 0; RS_DuelMarkFight( a, o );
	CHECK( RS_DuelMayEngage( a, o ), "0 desliga a espera" );

	/* bots: dá para desafiar no meio da luta com ele, e ele aceita dali a pouco, virado para quem desafiou */
	rsParams.rs_duelCalm = 5000; rsParams.rs_duelBots = 1; o->r.svFlags |= SVF_BOT; level.time += 60000;
	a->client->ps.origin[0] = 0; o->client->ps.origin[0] = 100;
	RS_DuelMarkFight( a, o );
	CHECK( RS_DuelMayEngage( a, o ) && !RS_DuelMayEngage( a, c ), "no meio da luta: só com aquele bot" );
	RS_DuelMarkFight( a, c );
	CHECK( !RS_DuelMayEngage( a, o ), "lutando com outra pessoa, o bot não serve de fuga" );
	a->client->ps.duelIndex = 2; a->client->ps.duelTime = level.time + 5000;
	RS_DuelChallenged( a, o ); RS_DimFrame(); CHECK( engaged == -1, "ainda não" );
	{ usercmd_t u; memset( &u, 0, sizeof( u ) ); u.buttons = BUTTON_ATTACK | BUTTON_RS_BLOCK; RS_DuelBotWaits( o, &u ); CHECK( u.buttons == BUTTON_RS_BLOCK, "desafiado: guarda, mas não golpeia" ); u.buttons = BUTTON_ATTACK; RS_DuelBotWaits( c, &u ); CHECK( u.buttons == BUTTON_ATTACK, "os outros bots seguem" ); }
	level.time += 800; RS_DimFrame();
	CHECK( engaged == 2 && fabs( engagedYaw - 180 ) < 1 && o->client->ps.viewangles[YAW] == 0, "aceita (yaw %.0f)", engagedYaw );
	engaged = -1; RS_DimFrame(); CHECK( engaged == -1, "uma vez só" );
	RS_DuelStart( a, o ); CHECK( botFoe == a, "o bot passa a lutar com o adversário" );
	rsParams.rs_duelBots = 0; RS_DuelChallenged( a, o ); level.time += 800; RS_DimFrame(); CHECK( engaged == -1, "rs_duelBots 0" );
	o->r.svFlags = 0; a->client->ps.duelIndex = ENTITYNUM_NONE;

	/* entrada no servidor */
	numSent = 0;
	RS_ClientFirstConnect( 0 ); RS_ClientBegin( a ); RS_ClientBegin( a );
	CHECK( numSent == 1 && said( 0, "rsd hello" ), "aviso de entrada uma vez" );
	b->health = 100; b->r.contents = CONTENTS_BODY; b->client->ps.stats[STAT_HEALTH] = 100; duel( 0, 1 ); numSent = 0; a->health = a->client->ps.stats[STAT_HEALTH] = 0; b->health = b->client->ps.stats[STAT_HEALTH] = 0;
	RS_DuelWon( a, b );
	CHECK( said( 0, "rsd draw 1 0 0" ) && said( 1, "rsd draw 0 0 0" ), "empate; placar zerado para quem entrou agora" );
	a->client->ps.duelInProgress = b->client->ps.duelInProgress = qfalse;

	/* desafio aceito no meio de um golpe: os dois largam tudo e a contagem é igual */
	a->client->ps.saberMove = LS_A_T2B; a->client->ps.weaponTime = 900; a->client->ps.stats[STAT_RS_SWING] = 250; a->client->ps.stats[STAT_RS_POSTURE] = 70;
	b->client->ps.saberMove = LS_V1_BR; b->client->ps.stats[STAT_RS_BREAK] = 500; b->client->ps.stats[STAT_RS_FLAGS] = RS_FLAG_BROKEN | RS_FLAG_BTN_BLOCK; b->client->ps.stats[STAT_RS_GUARD] = 300;
	a->client->ps.duelInProgress = b->client->ps.duelInProgress = qtrue;
	a->client->ps.duelTime = level.time + 5000; b->client->ps.duelTime = level.time + 2000;
	RS_DuelPrepare( a, b );
	CHECK( a->client->ps.duelTime == level.time + 2000 && b->client->ps.duelTime == level.time + 2000, "contagem igual para os dois" );
	CHECK( a->client->ps.saberMove == LS_READY && a->client->ps.stats[STAT_RS_SWING] == 0 && a->client->ps.stats[STAT_RS_POSTURE] == 0 && a->client->ps.weaponTime <= 400, "o golpe em andamento some" );
	CHECK( b->client->ps.stats[STAT_RS_BREAK] == 0 && b->client->ps.stats[STAT_RS_FLAGS] == RS_FLAG_BTN_BLOCK && b->client->ps.stats[STAT_RS_GUARD] < 0, "quebra e guarda também" );
	/* 1.3.3: a vida enche na contagem e o duelo começa cheio para os dois */
	{
		int k, was = 0, up = 1; const int t0 = level.time;
		rsParams.rs_duelHeal = 1; a->health = a->client->ps.stats[STAT_HEALTH] = 15; b->health = b->client->ps.stats[STAT_HEALTH] = 100; a->client->rsDuelHealth = 15; b->client->rsDuelHealth = 100;
		RS_DuelPrepare( a, b );
		for ( k = 0; k <= 1700; k += 25 ) { level.time = t0 + k; RS_DimFrame(); if ( a->health < was ) up = 0; was = a->health; if ( k == 850 ) CHECK( a->health > 50 && a->health < 65 && a->client->ps.stats[STAT_HEALTH] == a->health, "no meio da contagem: %d", a->health ); }
		CHECK( up && a->health == 100 && b->health == 100, "cheia antes de começar (%d, %d)", a->health, b->health );
		a->health = a->client->ps.stats[STAT_HEALTH] = 40; level.time = t0 + 2001; RS_DimFrame(); CHECK( a->health == 100, "conferida no começo (%d)", a->health );
		a->health = a->client->ps.stats[STAT_HEALTH] = 60; level.time += 25; RS_DimFrame(); CHECK( a->health == 60, "no duelo não enche mais (%d)", a->health );
		/* cancelado na contagem: volta a vida de antes, sem ganhar nada com isso */
		a->health = a->client->ps.stats[STAT_HEALTH] = 15; a->client->rsDuelHealth = 15; RS_DuelPrepare( a, b ); level.time += 1000; RS_DimFrame(); CHECK( a->health > 50, "enchendo (%d)", a->health );
		RS_DuelCancelled( a, b ); a->client->ps.duelInProgress = b->client->ps.duelInProgress = qfalse; level.time += 25; RS_DimFrame(); CHECK( a->health == 15, "cancelado: %d", a->health );
		/* desligado, como no JKA */
		a->client->ps.duelInProgress = b->client->ps.duelInProgress = qtrue; rsParams.rs_duelHeal = 0; RS_DuelPrepare( a, b ); level.time += 1900; RS_DimFrame(); CHECK( a->health == 15, "rs_duelHeal 0: %d", a->health ); rsParams.rs_duelHeal = 1;
		a->health = a->client->ps.stats[STAT_HEALTH] = 100; level.time = t0; RS_DuelPrepare( a, b );
	}
	CHECK( RS_DuelPreparing( &a->client->ps, level.time + 1999 ) && !RS_DuelPreparing( &a->client->ps, level.time + 2001 ), "a contagem acaba" );
	a->client->ps.duelInProgress = b->client->ps.duelInProgress = qfalse;

	/* 1.3.1: Arena */
	{
		int k, list[64], n, seen;
		gentity_t *p[6];

		rsParams.rs_arena = 1; rsParams.rs_arenaCalm = 5000; rsParams.rs_arenaBots = 1; rsParams.rs_duelBots = 1; level.gametype = GT_FFA; level.time += 60000;
		for ( k = 0; k < 6; k++ ) { p[k] = player( k, 100.0f * k ); p[k]->client->pers.connected = CON_CONNECTED; p[k]->client->sess.sessionTeam = TEAM_FREE; if ( k >= 3 ) p[k]->r.svFlags |= SVF_BOT; }
		thing( 41, ET_MISSILE, 0, 0, 10 ); thing( 42, ET_MISSILE, 1, 0, 10 );
		RS_DimFrame(); CHECK( !strcmp( arenaCs, "0" ), "começa vazia (%s)", arenaCs );
		dim( p[0], NULL, NULL ); RS_DimFrame();
		CHECK( p[0]->client->pers.rsDim == 1 && said( 0, "rsd dim 1 0" ) && !strcmp( arenaCs, "1" ), "/rs_dim leva para a Arena (%s)", arenaCs );
		CHECK( !RS_SameDim( p[0], p[1] ) && RS_SameDim( p[1], p[2] ) && !RS_SameDim( &g_entities[41], p[1] ) && RS_SameDim( &g_entities[41], p[0] ) && RS_SameDim( &g_entities[40], p[0] ), "os tiros vão junto; o mapa é das duas" );
		CHECK( hitFrom( 0, 0, 1000, MASK_PLAYERSOLID ) == 40, "na Arena, atravessa quem ficou" );
		RS_DimActor( p[0] ); n = trap->EntitiesInBox( vec3_origin, vec3_origin, list, 64 ); for ( seen = 0, k = 0; k < n; k++ ) if ( list[k] < 8 ) seen |= 1 << list[k]; CHECK( seen == 1, "Força e explosões: só a dimensão de quem age (%x)", seen );
		RS_DimActor( p[1] ); n = trap->EntitiesInBox( vec3_origin, vec3_origin, list, 64 ); for ( seen = 0, k = 0; k < n; k++ ) if ( list[k] < 8 ) seen |= 1 << list[k]; CHECK( seen == 0x3E, "e a Principal não alcança a Arena (%x)", seen ); RS_DimActor( NULL );
		level.time += 1000; RS_DimFrame(); CHECK( !strcmp( arenaCs, "1" ), "ainda há gente na Principal: os bots ficam (%s)", arenaCs );
		dim( p[0], "arena", "2" ); RS_DimFrame(); CHECK( said( 0, "rsd dimbots 2" ) && !strcmp( arenaCs, "19" ), "/rs_dim arena 2 leva os dois bots mais perto (%s)", arenaCs );
		level.time += 1000; dim( p[0], NULL, NULL ); CHECK( p[0]->client->pers.rsDim == 1 && said( 0, "rsd dimwait 1000" ) + said( 0, "rsd dimwait 2000" ) >= 1, "não fica trocando sem parar (%s)", sent[0] );
		level.time += 5000; RS_DuelMarkFight( p[0], p[1] ); dim( p[0], NULL, NULL ); CHECK( p[0]->client->pers.rsDim == 1 && said( 0, "rsd dimwait 5000" ), "lutou com uma pessoa: espera (%s)", sent[0] );
		RS_DuelMarkFight( p[0], p[3] ); dim( p[0], "principal", NULL ); CHECK( p[0]->client->pers.rsDim == 0, "lutar com bot não prende" );
		CHECK( said( 0, "rsd dim 0 0 2" ), "avisa quantos bots ficaram na Arena (%s)", sent[0] ); level.time += 9000; RS_DimFrame(); CHECK( !strcmp( arenaCs, "18" ), "os bots levados ficam na Arena (%s)", arenaCs );
		dim( p[0], "main", "32" ); RS_DimFrame(); CHECK( said( 0, "rsd dimbots 2" ) && !strcmp( arenaCs, "0" ), "/rs_dim main 32 traz todos de volta (%s)", arenaCs );
		/* o que o Bruno achou: sozinho com bots, todos iam junto e nada parecia mudar */
		p[1]->client->sess.sessionTeam = p[2]->client->sess.sessionTeam = TEAM_SPECTATOR; level.time += 9000; botFoe = p[0]; fakeFoe = p[0]; dim( p[0], NULL, NULL );
		CHECK( said( 0, "rsd dim 1 0 3" ) && botFoe == NULL, "sozinho na Arena: 3 bots ficam, e largam quem saiu (%s)", sent[0] ); fakeFoe = NULL;
		for ( k = 0; k < 20; k++ ) { level.time += 600; RS_DimFrame(); } CHECK( !strcmp( arenaCs, "1" ), "e não vão atrás (%s)", arenaCs );
		dim( p[0], "arena", "1" ); RS_DimFrame(); CHECK( said( 0, "rsd dimbots 1" ) && !strcmp( arenaCs, "9" ), "só vai o que foi pedido (%s)", arenaCs );
		level.time += 9000; dim( p[0], "principal", "32" ); RS_DimFrame(); CHECK( said( 0, "rsd dim 0 1 0" ) && !strcmp( arenaCs, "0" ), "volta com ele (%s)", sent[0] );
		rsParams.rs_arenaBots = 0; dim( p[0], "arena", "3" ); level.time += 9000; dim( p[0], "arena", "3" ); RS_DimFrame(); CHECK( !strcmp( arenaCs, "1" ), "rs_arenaBots 0: ninguém os leva (%s)", arenaCs );
		level.time += 9000; dim( p[0], "principal", NULL ); rsParams.rs_arenaBots = 2;
		level.time += 9000; dim( p[0], "arena", NULL ); level.time += 600; RS_DimFrame(); CHECK( !strcmp( arenaCs, "39" ), "rs_arenaBots 2, só você no servidor: os bots vão atrás (%s)", arenaCs );
		dim( p[1], "arena", NULL ); CHECK( p[1]->client->pers.rsDim == 1, "espectador escolhe o que assiste" );
		CHECK( botFoe == p[0], "o bot chega atrás da pessoa" );
		level.time += 9000; dim( p[0], NULL, NULL ); level.time += 9000; RS_DimFrame(); dim( p[0], "arena", "2" ); CHECK( said( 0, "rsd dim 1 2" ), "conta os bots que vão junto (%s)", sent[0] ); level.time += 600; RS_DimFrame();
		duel( 0, 3 ); CHECK( !RS_SameDim( p[0], p[4] ) && RS_SameDim( p[0], p[3] ), "duelo dentro da Arena é outra camada" ); level.time += 9000; dim( p[0], NULL, NULL ); CHECK( said( 0, "rsd dimduel" ), "duelando não troca" );
		p[0]->client->ps.duelInProgress = p[3]->client->ps.duelInProgress = qfalse; RS_DimFrame(); CHECK( RS_SameDim( p[0], p[4] ), "acabou: volta para a Arena" );
		dim( p[0], "xyz", NULL ); CHECK( said( 0, "rsd dimhelp" ), "ajuda" );
		level.gametype = GT_CTF; level.time += 9000; dim( p[0], NULL, NULL ); CHECK( said( 0, "rsd nodim" ), "não vale no CTF" ); level.gametype = GT_FFA;
		rsParams.rs_arenaBots = 1; p[0]->inuse = p[1]->inuse = p[2]->inuse = qfalse; level.time += 9000; RS_DimFrame(); CHECK( p[3]->client->pers.rsDim == 0 && p[4]->client->pers.rsDim == 0, "servidor vazio: os bots voltam à Principal" ); p[0]->inuse = p[1]->inuse = p[2]->inuse = qtrue; dim( p[0], "arena", "3" );
		rsParams.rs_arena = 0; RS_DimFrame(); CHECK( !strcmp( arenaCs, "0" ) && p[0]->client->pers.rsDim == 0, "rs_arena 0 devolve todos (%s)", arenaCs );
		a = player( 0, 0 ); b = player( 1, 300 ); o = player( 2, 100 ); player( 3, 200 ); player( 4, 400 ); g_entities[5].inuse = g_entities[41].inuse = g_entities[42].inuse = qfalse;
	}

	/* 1.3.4: invisível: atravessa e é atravessado, não acerta nem é acertado, e o mapa continua valendo */
	rsParams.rs_arena = 1; a->client->ps.duelInProgress = b->client->ps.duelInProgress = o->client->ps.duelInProgress = qfalse;
	vanished = 1u << o->s.number; RS_DimFrame();
	CHECK( !RS_SameDim( a, o ) && !RS_SameDim( o, a ) && RS_SameDim( a, b ) && RS_SameDim( o, &g_entities[40] ), "invisível: numa camada só dele" );
	CHECK( hitFrom( 0, 0, 1000, MASK_PLAYERSOLID ) != 2 && hitFrom( 2, 100, 1000, MASK_PLAYERSOLID ) == 40, "ninguém esbarra nele, nem ele nos outros; na parede, sim (%d, %d)", hitFrom( 0, 0, 1000, MASK_PLAYERSOLID ), hitFrom( 2, 100, 1000, MASK_PLAYERSOLID ) );
	CHECK( ( o->client->ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GHOST ) && !( a->client->ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GHOST ), "e o jogo de quem o vê também o atravessa" );
	{ gentity_t *shot = thing( 43, ET_MISSILE, 2, 0, 150 ); memset( veiled, 0, sizeof( veiled ) ); RS_DimEndFrame(); CHECK( veiled[2] == 1 && veiled[7] == 1 && !veiled[0] && !veiled[1], "ele e o tiro dele ficam escondidos, os outros não (%d %d %d %d)", veiled[2], veiled[7], veiled[0], veiled[1] ); shot->inuse = qfalse; }
	vanished = 0; o->r.currentOrigin[0] = 5000; RS_DimFrame(); CHECK( RS_SameDim( a, o ) && !( o->client->ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GHOST ), "voltou a aparecer: tudo normal" );
	o->r.currentOrigin[0] = 100;

	/* desligado: tudo como no JKA */
	rsParams.rs_duelIsolate = 0; a->health = b->health = 100; duel( 0, 1 );
	CHECK( hitFrom( 0, 0, 1000, MASK_PLAYERSOLID ) == 2, "rs_duelIsolate 0: esbarra em quem é de fora" );

	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
