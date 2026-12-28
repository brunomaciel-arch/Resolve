/*
RESOLVE — teste de RS_SaberHit (rs_main.c): o que acontece com o
defensor e o atacante em cada resultado, com o código real do servidor e
um motor falso.

Confere dano que passa, Postura dos dois, postura quebrada (queda ou
desequilíbrio, golpe decisivo), rebote e atraso do atacante, animação de
aparar, arco frontal, golpes especiais, anti-spam, desarme, contra-ataque,
interrupção, guarda pesada, eventos da HUD, queda da barra com o tempo e
a regra da Força.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "game/g_local.h"
#include "game/rs_block.h"

/* só o lado dos golpes comuns, como em bg_saber.c */
saberMoveData_t saberMoveData[LS_MOVE_MAX] = { [LS_A_TL2BR] = { .startQuad = Q_TL, .endQuad = Q_BR }, [LS_A_L2R] = { .startQuad = Q_L, .endQuad = Q_R }, [LS_A_BL2TR] = { .startQuad = Q_BL, .endQuad = Q_TR },
	[LS_A_BR2TL] = { .startQuad = Q_BR, .endQuad = Q_TL }, [LS_A_R2L] = { .startQuad = Q_R, .endQuad = Q_L }, [LS_A_TR2BL] = { .startQuad = Q_TR, .endQuad = Q_BL }, [LS_A_T2B] = { .startQuad = Q_T, .endQuad = Q_B } };
level_locals_t	level;
gentity_t		g_entities[MAX_GENTITIES];
gameImport_t	*trap = NULL;
static float botSkillStub = 3.0f;
float RS_BotSkillOf( int clientNum ) { (void)clientNum; return botSkillStub; }
static gentity_t *botEnemyStub = NULL;
static int soundCalls;
void G_Sound( gentity_t *ent, int channel, int soundIndex ) { (void)ent; (void)channel; (void)soundIndex; soundCalls++; }
int G_SoundIndex( const char *name ) { (void)name; return 1; }
gentity_t *RS_BotEnemyOf( int clientNum ) { (void)clientNum; return botEnemyStub; }

static gameImport_t fakeImport;
static int failures = 0, checks = 0;
#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

/* --- motor falso e funções do jogo base que RS_SaberHit usa -------------- */

static int parryCalls;
static char lastPrint[2048];

static void Fake_Cvar_Register( vmCvar_t *vmCvar, const char *name, const char *def, uint32_t flags ) {
	(void)name; (void)flags;
	if ( !vmCvar ) return;
	Q_strncpyz( vmCvar->string, def, sizeof( vmCvar->string ) );
	vmCvar->integer = atoi( def );
	vmCvar->value = (float)atof( def );
}
static void Fake_GetConfigstring( int n, char *buf, int size ) { (void)n; Q_strncpyz( buf, "0", size ); }
static void Fake_SetConfigstring( int n, const char *v ) { (void)n; (void)v; }
static void QDECL Fake_Print( const char *fmt, ... ) { va_list ap; va_start( ap, fmt ); Q_vsnprintf( lastPrint, sizeof( lastPrint ), fmt, ap ); va_end( ap ); }
static void Fake_SendServerCommand( int clientNum, const char *text ) { (void)clientNum; Q_strncpyz( lastPrint, text, sizeof( lastPrint ) ); }

void BG_FixSaberMoveData( void ) {}
void BG_FixWeaponAttackAnim( void ) {}
/* cópia fiel de w_saber.c (sem o caso de tiros), contando as chamadas */
void WP_SaberBlockNonRandom( gentity_t *self, vec3_t hitloc, qboolean missileBlock ) {
	vec3_t diff, fwdangles = { 0, 0, 0 }, right, clEye;
	float rightdot, zdiff;
	(void)missileBlock;
	parryCalls++;
	VectorCopy( self->client->ps.origin, clEye );
	clEye[2] += self->client->ps.viewheight;
	VectorSubtract( hitloc, clEye, diff );
	diff[2] = 0;
	VectorNormalize( diff );
	fwdangles[1] = self->client->ps.viewangles[1];
	AngleVectors( fwdangles, NULL, right, NULL );
	rightdot = DotProduct( right, diff );
	zdiff = hitloc[2] - clEye[2];
	if ( zdiff > 0 )
		self->client->ps.saberBlocked = rightdot > 0.3 ? BLOCKED_UPPER_RIGHT : rightdot < -0.3 ? BLOCKED_UPPER_LEFT : BLOCKED_TOP;
	else if ( zdiff > -20 )
		self->client->ps.saberBlocked = rightdot > 0.1 ? BLOCKED_UPPER_RIGHT : rightdot < -0.1 ? BLOCKED_UPPER_LEFT : BLOCKED_TOP;
	else
		self->client->ps.saberBlocked = rightdot >= 0 ? BLOCKED_LOWER_RIGHT : BLOCKED_LOWER_LEFT;
}
qboolean PM_SaberInStart( int move ) { return ( move >= LS_S_TL2BR && move <= LS_S_T2B ) ? qtrue : qfalse; }
qboolean PM_SaberInTransition( int move ) { return ( move >= LS_T1_BR__R && move <= LS_T1_BL__L ) ? qtrue : qfalse; }
qboolean BG_SaberInAttack( int move ) { return ( ( move >= LS_A_TL2BR && move <= LS_A_T2B ) || move == LS_A_LUNGE ) ? qtrue : qfalse; }
qboolean BG_SaberInSpecial( int move ) { return ( move == LS_A_LUNGE ) ? qtrue : qfalse; }
qboolean BG_KickMove( int move ) { return ( move >= LS_KICK_F && move <= LS_KICK_L_AIR ) ? qtrue : qfalse; }
qboolean BG_SabersOff( playerState_t *ps ) { return ps->saberHolstered ? qtrue : qfalse; }
int BG_BrokenParryForAttack( int move ) { (void)move; return LS_V1_BR; }
int BG_BrokenParryForParry( int move ) { return move == LS_PARRY_UP ? LS_H1_T_ : LS_H1_B_; }
static int disarmCalls;
static qboolean disarmWorks = qtrue;
qboolean saberKnockOutOfHand( gentity_t *saberent, gentity_t *owner, vec3_t velocity ) {
	(void)saberent; (void)velocity;
	disarmCalls++;
	if ( !disarmWorks ) return qfalse;
	owner->client->ps.saberInFlight = qtrue;
	owner->client->ps.saberEntityNum = 0;
	return qtrue;
}
qboolean PM_InKnockDown( playerState_t *ps ) { return ps->legsAnim == BOTH_KNOCKDOWN1 ? qtrue : qfalse; }
qboolean BG_KnockDownable( playerState_t *ps ) { return ps->m_iVehicleNum ? qfalse : qtrue; }
qboolean PM_SaberInBrokenParry( int move ) { return ( move >= LS_V1_BR && move <= LS_H1_BL ) ? qtrue : qfalse; }
qboolean PM_SaberInKnockaway( int move ) { return ( move >= LS_K1_T_ && move <= LS_K1_BL ) ? qtrue : qfalse; }
static qboolean sameTeam;
qboolean OnSameTeam( gentity_t *a, gentity_t *b ) { (void)a; (void)b; return sameTeam; }

/* eventos da HUD: G_TempEntity falso que guarda o que foi enviado */
#define MAX_EV 16
static gentity_t evEnts[MAX_EV];
static int evCount;
gentity_t *G_TempEntity( vec3_t origin, int event ) {
	gentity_t *e = &evEnts[evCount < MAX_EV - 1 ? evCount : MAX_EV - 1];
	(void)origin;
	memset( e, 0, sizeof( *e ) );
	e->s.eType = ET_EVENTS + event;
	evCount++;
	return e;
}
static gentity_t *findEv( int kind ) {
	int i;
	for ( i = 0; i < evCount && i < MAX_EV; i++ )
		if ( evEnts[i].s.eType == ET_EVENTS + EV_RS_COMBAT && evEnts[i].s.eventParm == kind ) return &evEnts[i];
	return NULL;
}
/* cópia fiel de NPC_senses.c */
qboolean InFront( vec3_t spot, vec3_t from, vec3_t fromAngles, float threshHold ) {
	vec3_t dir, forward, angles;
	VectorSubtract( spot, from, dir ); dir[2] = 0; VectorNormalize( dir );
	VectorCopy( fromAngles, angles ); angles[0] = 0;
	AngleVectors( angles, forward, NULL, NULL );
	return ( DotProduct( dir, forward ) > threshHold );
}

/* --- cenário: defensor (cliente 0) olhando para +X, atacante (cliente 1) à frente */

static gclient_t clients[2];
static gentity_t *def, *atk;
static vec3_t hitPoint = { 20, 0, 0 };

/* sala com o bot olhando para +X: parede atrás (-X), à esquerda (+Y) e à direita (-Y), chão em toda parte */
static float room[3];
static void Room_Trace( trace_t *r, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int pass, int mask, int cap, int tl, int lod ) {
	float f = 1.0f, d[3], lim[3]; int i;
	(void)mins; (void)maxs; (void)pass; (void)mask; (void)cap; (void)tl; (void)lod;
	memset( r, 0, sizeof( *r ) );
	if ( end[2] < start[2] - 50 ) { r->fraction = 0.4f; r->entityNum = ENTITYNUM_WORLD; return; }
	d[0] = -( end[0] - start[0] ); lim[0] = room[0] + start[0];
	d[1] = end[1] - start[1]; lim[1] = room[1] - start[1];
	d[2] = -( end[1] - start[1] ); lim[2] = room[2] + start[1];
	for ( i = 0; i < 3; i++ ) if ( d[i] > 0.01f && lim[i] < d[i] ) { float g = lim[i] / d[i]; if ( g < f ) f = g < 0 ? 0 : g; }
	r->fraction = f; r->entityNum = f < 1.0f ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
	VectorCopy( end, r->endpos );
}

static void scene( int guardMs, int defPosture ) {
	memset( clients, 0, sizeof( clients ) );
	def = &g_entities[0]; atk = &g_entities[1];
	memset( def, 0, sizeof( *def ) ); memset( atk, 0, sizeof( *atk ) );
	def->client = &clients[0]; atk->client = &clients[1];
	def->s.number = 0; atk->s.number = 1;
	def->r.svFlags = atk->r.svFlags = SVF_BOT;	/* sem humanos: rs_debug vai para o console */
	Q_strncpyz( def->client->pers.netname, "Defensor", sizeof( def->client->pers.netname ) );
	Q_strncpyz( atk->client->pers.netname, "Atacante", sizeof( atk->client->pers.netname ) );

	def->client->ps.weapon = atk->client->ps.weapon = WP_SABER;
	def->client->ps.saberEntityNum = atk->client->ps.saberEntityNum = 5;
	def->client->ps.saberMove = LS_READY;
	atk->client->ps.saberMove = LS_A_TL2BR;
	VectorSet( def->client->ps.origin, 0, 0, 0 );
	VectorSet( def->client->ps.viewangles, 0, 0, 0 );	/* olhando +X */
	VectorSet( atk->client->ps.origin, 40, 0, 0 );		/* à frente */

	def->client->ps.stats[STAT_RS_POSTURE] = defPosture;
	atk->client->ps.stats[STAT_RS_POSTURE] = 0;
	def->client->ps.stats[STAT_HEALTH] = atk->client->ps.stats[STAT_HEALTH] = 100;
	def->client->ps.stats[STAT_MAX_HEALTH] = atk->client->ps.stats[STAT_MAX_HEALTH] = 100;
	evCount = 0;
	def->client->ps.stats[STAT_RS_GUARD] = guardMs >= 0 ? guardMs + 1 : -5000;
	parryCalls = 0;
	disarmCalls = 0;
	disarmWorks = qtrue;
	level.time = 10000;
}

static int hit( int baseDmg, qboolean unblockable, int *outDmg ) {
	int dmg = baseDmg;
	int r = RS_SaberHit( atk, def, hitPoint, &dmg, unblockable );
	if ( outDmg ) *outDmg = dmg;
	return r;
}

/* um quadro de bot: a IA e, depois, a parte do pmove que importa (guarda num aperto novo, finta;
   com emulateSwing, também o golpe: começa com o ataque e dura ~700 ms) */
static qboolean emulateSwing = qfalse;
static int swingsStarted = 0;
static void botFrame( gentity_t *e, usercmd_t *uc, int msec ) {
	playerState_t *ps = &e->client->ps;
	int *fl = &ps->stats[STAT_RS_FLAGS];
	qboolean blk, prevBlk, fnt, prevFnt;
	RS_AIUserCmd( e, uc );
	blk = ( uc->buttons & BUTTON_RS_BLOCK ) ? qtrue : qfalse;
	fnt = ( uc->buttons & BUTTON_RS_FEINT ) ? qtrue : qfalse;
	prevBlk = ( *fl & RS_FLAG_BTN_BLOCK ) ? qtrue : qfalse;
	prevFnt = ( *fl & RS_FLAG_BTN_FEINT ) ? qtrue : qfalse;
	*fl = blk ? ( *fl | RS_FLAG_BTN_BLOCK ) : ( *fl & ~RS_FLAG_BTN_BLOCK );
	*fl = fnt ? ( *fl | RS_FLAG_BTN_FEINT ) : ( *fl & ~RS_FLAG_BTN_FEINT );
	/* swingblock: segurando no golpe, no chão, a guarda sobe sozinha no fim */
	if ( !blk || ps->groundEntityNum == ENTITYNUM_NONE ) ps->stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_SWINGBLOCK;
	else if ( ps->stats[STAT_RS_SWING] > 0 ) ps->stats[STAT_RS_FLAGS2] |= RS_FLAG2_SWINGBLOCK;
	if ( ps->stats[STAT_RS_GUARD] > 0 ) {
		if ( !blk || ps->stats[STAT_RS_SWING] > 0 ) ps->stats[STAT_RS_GUARD] = -1;
		else ps->stats[STAT_RS_GUARD] += msec;
	}
	else {
		if ( ps->stats[STAT_RS_GUARD] < 0 ) ps->stats[STAT_RS_GUARD] -= msec;
		if ( blk && ( !prevBlk || ( ps->stats[STAT_RS_FLAGS2] & RS_FLAG2_SWINGBLOCK ) )
			&& ps->stats[STAT_RS_SWING] <= 0 && !BG_SaberInAttack( ps->saberMove ) )
		{ ps->stats[STAT_RS_GUARD] = 1; ps->stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_SWINGBLOCK; }
	}
	if ( fnt && !prevFnt && RS_CanFeint( ps ) ) { ps->saberMove = LS_READY; ps->stats[STAT_RS_SWING] = -300; *fl |= RS_FLAG_FEINTED; }
	if ( emulateSwing ) {
		if ( ps->stats[STAT_RS_SWING] > 0 ) {
			ps->stats[STAT_RS_SWING] += msec;
			if ( ps->stats[STAT_RS_SWING] > 150 ) ps->saberMove = LS_A_TL2BR;
			if ( ps->stats[STAT_RS_SWING] > 700 ) {
				if ( uc->buttons & BUTTON_ATTACK ) { ps->saberMove = LS_A_TR2BL; ps->stats[STAT_RS_SWING] = 1; swingsStarted++; }	/* encadeia */
				else { ps->saberMove = LS_READY; ps->stats[STAT_RS_SWING] = -300; }
			}
		}
		else {
			if ( ps->stats[STAT_RS_SWING] < 0 ) ps->stats[STAT_RS_SWING] = ps->stats[STAT_RS_SWING] + msec > 0 ? 0 : ps->stats[STAT_RS_SWING] + msec;
			if ( ( uc->buttons & BUTTON_ATTACK ) && ps->stats[STAT_RS_GUARD] <= 0 ) { ps->saberMove = LS_S_TL2BR; ps->stats[STAT_RS_SWING] = 1; swingsStarted++; }
		}
	}
}

static void Fake_Trace( trace_t *r, const vec3_t s, const vec3_t mi, const vec3_t ma, const vec3_t e, int pass, int mask, int c, int tf, int lod ) { memset( r, 0, sizeof( *r ) ); r->fraction = 1.0f; r->entityNum = ENTITYNUM_NONE; }

static float wallX;
static void Fake_WallTrace( trace_t *tr, const vec3_t a, const vec3_t mn, const vec3_t mx, const vec3_t b, int p, int m, int c, int tf, int ul ) {
	float f = ( wallX - a[0] ) / ( b[0] - a[0] ); int i; (void)mn; (void)mx; (void)p; (void)m; (void)c; (void)tf; (void)ul;
	memset( tr, 0, sizeof( *tr ) ); tr->fraction = ( f > 0 && f < 1 ) ? f : 1.0f; tr->entityNum = ENTITYNUM_WORLD;
	for ( i = 0; i < 3; i++ ) tr->endpos[i] = a[i] + ( b[i] - a[i] ) * tr->fraction;
}
static void Fake_FloorTrace( trace_t *tr, const vec3_t a, const vec3_t mn, const vec3_t mx, const vec3_t b, int p, int m, int c, int tf, int ul ) {
	(void)mn; (void)mx; (void)p; (void)m; (void)c; (void)tf; (void)ul; memset( tr, 0, sizeof( *tr ) ); tr->fraction = b[2] < a[2] - 1 ? 0.4f : 1.0f; tr->entityNum = ENTITYNUM_WORLD; VectorCopy( b, tr->endpos );
}
static void Fake_VoidTrace( trace_t *tr, const vec3_t a, const vec3_t mn, const vec3_t mx, const vec3_t b, int p, int m, int c, int tf, int ul ) {
	(void)a; (void)mn; (void)mx; (void)p; (void)m; (void)c; (void)tf; (void)ul; memset( tr, 0, sizeof( *tr ) ); tr->fraction = 1.0f; tr->entityNum = ENTITYNUM_NONE; VectorCopy( b, tr->endpos );
}

int main( void ) {
	int r, dmg;

	fakeImport.Cvar_Register = Fake_Cvar_Register;
	fakeImport.GetConfigstring = Fake_GetConfigstring;
	fakeImport.SetConfigstring = Fake_SetConfigstring;
	fakeImport.Print = Fake_Print;
	fakeImport.SendServerCommand = Fake_SendServerCommand;
	trap = &fakeImport;
	G_RegisterCvars();
	RS_UpdateParams();

	/* perfeito: quase nada para quem defende, +20 para quem atacou */
	scene( 100, 50 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_PERFECT && dmg == 0, "perfeito sem dano (r %d, dano %d)", r, dmg );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 53, "defensor +3 (veio %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	CHECK( atk->client->ps.stats[STAT_RS_POSTURE] == 20, "atacante +20 (veio %d)", atk->client->ps.stats[STAT_RS_POSTURE] );
	CHECK( atk->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN && atk->client->ps.saberMove == LS_V1_BR, "perfeito: atacante em desequilíbrio (rs_pbReaction 1)" );
	CHECK( atk->client->ps.stats[STAT_RS_FLAGS] & RS_FLAG_STAGGER, "atacante recebe o atraso" );
	CHECK( parryCalls == 1, "defensor apara" );
	CHECK( hit( 60, qfalse, &dmg ) == RS_HIT_REPEAT && dmg == 0 && def->client->ps.stats[STAT_RS_POSTURE] == 53, "outro pedaço do mesmo golpe: nada" );
	{
		gentity_t *e = findEv( RS_EV_PERFECT );
		CHECK( e && e->s.otherEntityNum == 0 && e->s.otherEntityNum2 == 1 && e->s.time2 == 100 && e->s.generic1 == 3 && e->s.weapon == 20,
			"evento PERFEITO com defensor, atacante, 100 ms, +3 e +20" );
		CHECK( e && ( e->r.svFlags & SVF_BROADCAST ), "evento vai para todos" );
	}

	/* o mesmo golpe atravessando o defensor depois dos 300 ms: continua defendido, sem cobrar de novo */
	scene( 1000, 0 );
	atk->client->ps.stats[STAT_RS_SWING] = 120;
	hit( 60, qfalse, NULL );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 15, "primeiro contato: +15" );
	level.time += 400; atk->client->ps.stats[STAT_RS_SWING] = 520; evCount = 0; atk->client->ps.saberMove = LS_A_L2R;
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NORMAL && def->client->ps.stats[STAT_RS_POSTURE] == 30, "com o relógio do jogador parado, 520 é outro golpe (postura %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	scene( 1000, 0 );
	atk->client->ps.commandTime = 50120; atk->client->ps.stats[STAT_RS_SWING] = 120;
	hit( 60, qfalse, NULL );
	level.time += 400; atk->client->ps.commandTime += 400; atk->client->ps.stats[STAT_RS_SWING] = 520; evCount = 0;
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_HIT_REPEAT && dmg == 0 && def->client->ps.stats[STAT_RS_POSTURE] == 15 && evCount == 0, "mesmo golpe: já foi cobrado (postura %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	atk->client->ps.stats[STAT_RS_SWING] = 1; atk->client->ps.saberMove = LS_A_L2R;	/* golpe novo, de outro lado */
	r = hit( 60, qfalse, &dmg );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 30, "golpe novo: cobra de novo (%d)", def->client->ps.stats[STAT_RS_POSTURE] );
	level.time += 301; atk->client->ps.commandTime += 301; atk->client->ps.stats[STAT_RS_SWING] += 301;
	def->client->ps.stats[STAT_RS_GUARD] = -50;	/* soltou a guarda */
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NONE && dmg == 60, "sem a guarda, o mesmo golpe acerta" );

	/* 1.3.0, achado pelo Bruno: "defendi e a postura ficou em 0". Dez golpes seguidos, cada um
	   encostando um pouco mais tarde que o anterior: todos têm de cobrar */
	{
		int i, total = 0;
		scene( 1000, 0 );
		atk->client->ps.commandTime = 90000;
		rsParams.rs_blockNormalPosture = 2;
		for ( i = 0; i < 10; i++ ) {
			level.time += 900; atk->client->ps.commandTime += 900;
			atk->client->ps.stats[STAT_RS_SWING] = 200 + i * 15;
			atk->client->ps.saberMove = i & 1 ? LS_A_L2R : LS_A_TL2BR; atk->client->ps.saberBlocked = BLOCKED_NONE;
			def->client->ps.stats[STAT_RS_GUARD] = 1001;
			if ( hit( 60, qfalse, NULL ) == RS_BLOCK_NORMAL ) total++;
			hit( 60, qfalse, NULL ); hit( 1, qfalse, NULL );	/* o resto do golpe */
		}
		CHECK( total == 10 && def->client->ps.stats[STAT_RS_POSTURE] == 20, "10 golpes, 10 cobranças (%d, postura %d)", total, def->client->ps.stats[STAT_RS_POSTURE] );
		RS_UpdateParams();
	}
	/* lâmina que passa rente à guarda entre dois quadros do servidor */
	{
		void *before = (void *)fakeImport.Trace;
		bladeInfo_t *b;
		int k, want[4] = { 15, 0, 0, 0 }, dist[4] = { 20, 45, 20, 20 };
		fakeImport.Trace = Fake_Trace;
		for ( k = 0; k < 4; k++ ) {
			scene( k == 2 ? -1 : 1000, 0 );
			level.num_entities = 2; def->inuse = atk->inuse = qtrue; def->health = atk->health = 100;
			atk->client->saber[0].model[0] = 'x'; atk->client->saber[0].numBlades = 1;
			b = &atk->client->saber[0].blade[0]; b->lengthMax = 40; b->storageTime = level.time;
			atk->client->ps.stats[STAT_RS_SWING] = 200;
			VectorSet( b->muzzlePointOld, dist[k], -60, 10 ); VectorSet( b->muzzlePoint, dist[k], 60, 10 );	/* atravessa na frente dele */
			VectorSet( b->muzzleDirOld, 0, 0, 1 ); VectorSet( b->muzzleDir, 0, 0, 1 );
			if ( k == 3 ) VectorSet( atk->client->ps.origin, -40, 0, 0 );	/* pelas costas */
			RS_GuardSweep( atk ); RS_GuardSweep( atk );
			CHECK( def->client->ps.stats[STAT_RS_POSTURE] == want[k], "passada %d a %d unidades: postura %d", k, dist[k], def->client->ps.stats[STAT_RS_POSTURE] );
		}
		level.num_entities = 0;
		fakeImport.Trace = before;
	}

	/* golpe emendado com a lâmina ainda encostada: não quica no mesmo instante, mas é cobrado logo depois */
	scene( 1000, 0 );
	atk->client->saber[0].model[0] = 'x'; atk->client->saber[0].numBlades = 1; atk->client->saber[0].blade[0].lengthMax = 40;
	def->inuse = atk->inuse = qtrue; def->health = atk->health = 100;
	atk->client->ps.commandTime = 50200; atk->client->ps.stats[STAT_RS_SWING] = 200;
	hit( 60, qfalse, NULL );
	level.time += 150; atk->client->ps.commandTime += 150; atk->client->ps.stats[STAT_RS_SWING] = 1;
	atk->client->ps.saberMove = LS_A_TR2BL; atk->client->ps.saberBlocked = BLOCKED_NONE;
	CHECK( hit( 60, qfalse, &dmg ) == RS_HIT_REPEAT && def->client->ps.stats[STAT_RS_POSTURE] == 15, "ainda é o contato anterior" );
	level.time += 100; atk->client->ps.commandTime += 100; atk->client->ps.stats[STAT_RS_SWING] = 101;
	RS_ClientThink( atk );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 30, "o golpe emendado cobra (postura %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	RS_ClientThink( atk ); hit( 60, qfalse, NULL );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 30, "e uma vez só" );

	/* um golpe fatiado em pedaços de 1 de dano também é um golpe */
	scene( 1000, 0 );
	CHECK( hit( 1, qfalse, &dmg ) == RS_BLOCK_NORMAL && dmg == 0 && def->client->ps.stats[STAT_RS_POSTURE] == 15, "pedaço de 1 de dano cobra (postura %d)", def->client->ps.stats[STAT_RS_POSTURE] );

	/* o golpe entrou e só depois a guarda subiu: segura o resto, sem perfeito */
	scene( -1, 0 );
	atk->client->ps.stats[STAT_RS_SWING] = 200;
	CHECK( hit( 5, qfalse, &dmg ) == RS_BLOCK_NONE && dmg == 5, "entrou" );
	def->client->ps.stats[STAT_RS_GUARD] = 20;
	CHECK( hit( 5, qfalse, &dmg ) == RS_BLOCK_NORMAL && dmg == 0 && atk->client->ps.stats[STAT_RS_POSTURE] == 0, "guarda no meio do golpe: normal, não perfeito" );

	/* bloqueio ruim: metade de CADA pedaço, sem perder os centésimos, cobrado uma vez */
	{
		int i, total = 0;
		scene( 2500, 0 );
		atk->client->ps.stats[STAT_RS_SWING] = 200;
		for ( i = 0; i < 10; i++ ) { hit( 3, qfalse, &dmg ); total += dmg; }
		CHECK( total == 7 && def->client->ps.stats[STAT_RS_POSTURE] == 40, "ruim: 7 de 30, +40 uma vez (%d, %d)", total, def->client->ps.stats[STAT_RS_POSTURE] );
		scene( 3500, 0 );
		atk->client->ps.stats[STAT_RS_SWING] = 200;
		def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_HEAVY;
		for ( i = total = 0; i < 80; i++ ) { hit( 1, qfalse, &dmg ); total += dmg; }
		CHECK( total == 10 && def->client->ps.stats[STAT_RS_POSTURE] == 20, "ruim na guarda pesada: 10 de 80 (12,5%%), +20 (%d, %d)", total, def->client->ps.stats[STAT_RS_POSTURE] );
	}

	/* sabre arremessado: mesma regra, e o lado é o do sabre */
	{
		static gentity_t flying;
		scene( 1000, 0 );
		atk->client->ps.saberInFlight = qtrue; atk->client->ps.saberMove = LS_READY;
		VectorSet( flying.r.currentOrigin, 60, 0, 0 );
		VectorSet( atk->client->ps.origin, -400, 0, 0 );
		dmg = 30;
		CHECK( RS_ThrownHit( atk, def, &flying, hitPoint, &dmg, qfalse ) == RS_BLOCK_NORMAL && dmg == 0 && def->client->ps.stats[STAT_RS_POSTURE] == 15, "arremesso defendido cobra (postura %d)", def->client->ps.stats[STAT_RS_POSTURE] );
		dmg = 30;
		CHECK( RS_ThrownHit( atk, def, &flying, hitPoint, &dmg, qfalse ) == RS_HIT_REPEAT && def->client->ps.stats[STAT_RS_POSTURE] == 15, "uma vez por passada" );
		level.time += 600; VectorSet( flying.r.currentOrigin, -60, 0, 0 ); dmg = 30;
		CHECK( RS_ThrownHit( atk, def, &flying, hitPoint, &dmg, qfalse ) == RS_BLOCK_NONE && dmg == 30, "pelas costas passa" );
		scene( 100, 0 );
		atk->client->ps.saberInFlight = qtrue; atk->client->ps.saberMove = LS_READY; VectorSet( flying.r.currentOrigin, 60, 0, 0 ); dmg = 30;
		CHECK( RS_ThrownHit( atk, def, &flying, hitPoint, &dmg, qfalse ) == RS_BLOCK_PERFECT && atk->client->ps.stats[STAT_RS_POSTURE] == 20
			&& !( atk->client->ps.stats[STAT_RS_FLAGS] & RS_FLAG_STAGGER ) && atk->client->ps.saberBlocked == BLOCKED_NONE, "perfeito no arremesso: +20, sem desequilíbrio à distância" );
	}

	/* perfeito com a reação curta do JKA */
	rsParams.rs_pbReaction = 0;
	scene( 100, 50 );
	hit( 60, qfalse, NULL );
	CHECK( atk->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE && atk->client->ps.saberMove == LS_A_TL2BR, "rs_pbReaction 0: quique curto" );
	RS_UpdateParams();

	/* normal: só quem defende enche */
	scene( 1000, 50 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NORMAL && dmg == 0, "normal sem dano" );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 65 && atk->client->ps.stats[STAT_RS_POSTURE] == 0, "normal: defensor +15, atacante nada (%d, %d)",
		def->client->ps.stats[STAT_RS_POSTURE], atk->client->ps.stats[STAT_RS_POSTURE] );
	CHECK( atk->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE && !( atk->client->ps.stats[STAT_RS_FLAGS] & RS_FLAG_STAGGER ), "normal: quica sem atraso" );
	CHECK( findEv( RS_EV_NORMAL ) && findEv( RS_EV_NORMAL )->s.generic1 == 15, "evento BLOQUEIO +15" );

	/* ruim */
	scene( 2500, 50 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_POOR && dmg == 15, "ruim: 25%% do dano (veio %d)", dmg );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 90, "ruim: +40 (veio %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	CHECK( atk->client->ps.saberBlocked == BLOCKED_NONE, "ruim: o golpe não quica" );
	CHECK( parryCalls == 1, "ruim: defensor ainda apara" );

	/* golpe no corpo: dano do JKA, nenhuma barra se mexe */
	scene( -1, 50 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NONE && dmg == 60, "sem guarda: dano inteiro" );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 50 && atk->client->ps.stats[STAT_RS_POSTURE] == 0 && parryCalls == 0, "sem guarda: barras paradas" );
	CHECK( atk->client->ps.saberAttackWound == 0, "sem guarda: a espera é a do JKA" );
	CHECK( evCount == 0, "golpe no corpo não manda evento" );

	/* postura quebrada pelo bloqueio, modo 0 (padrão): aberto, sem queda (o pmove faz a pose) */
	scene( 1000, 90 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NORMAL && dmg == 0, "o bloqueio que quebra ainda defende o golpe" );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 100 && def->client->ps.stats[STAT_RS_BREAK] == 1500 && RS_PostureBroken( &def->client->ps ),
		"barra cheia e 1500 ms de quebra (%d, %d)", def->client->ps.stats[STAT_RS_POSTURE], def->client->ps.stats[STAT_RS_BREAK] );
	CHECK( def->client->ps.forceHandExtend != HANDEXTEND_KNOCKDOWN && disarmCalls == 0, "modo 0: nem queda nem desarme" );
	CHECK( parryCalls == 0, "quem quebrou não apara" );
	CHECK( !RS_IsGuarding( &def->client->ps ) && def->client->ps.stats[STAT_RS_GUARD] < 0, "a guarda cai" );
	CHECK( def->client->ps.weaponTime >= 1500, "não ataca a quebra toda" );
	CHECK( findEv( RS_EV_BREAK ) && findEv( RS_EV_BREAK )->s.otherEntityNum == 0, "evento POSTURA QUEBRADA do defensor" );
	CHECK( !( def->client->ps.stats[STAT_RS_FLAGS] & RS_FLAG_BREAKNEW ), "a quebra é aplicada uma vez" );

	/* golpe decisivo: o primeiro golpe que entra tira +50% */
	level.time += 400;
	atk->client->ps.saberAttackWound = 0;
	evCount = 0;
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NONE && dmg == 90, "golpe decisivo: 60 + 50%% = 90 (veio %d)", dmg );
	CHECK( findEv( RS_EV_DECISIVE ) != NULL, "evento GOLPE DECISIVO" );
	r = hit( 60, qfalse, &dmg );
	CHECK( dmg == 90, "o golpe decisivo vale até ele acabar (veio %d)", dmg );
	atk->client->ps.stats[STAT_RS_SWING] = 1; level.time += 700; atk->client->ps.commandTime += 700;
	r = hit( 60, qfalse, &dmg );
	CHECK( dmg == 60, "só o primeiro golpe é decisivo (veio %d)", dmg );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 100, "golpe no corpo não mexe na barra quebrada" );

	/* modo 1: desarmado e aberto */
	rsParams.rs_breakMode = RS_BREAK_DISARM;
	scene( 2500, 70 );
	hit( 60, qfalse, NULL );
	CHECK( RS_PostureBroken( &def->client->ps ) && disarmCalls == 1 && def->client->ps.saberInFlight, "modo 1: o sabre voa" );
	CHECK( findEv( RS_EV_DISARM ) && findEv( RS_EV_DISARM )->s.otherEntityNum == 0, "modo 1: evento DESARMADO de quem quebrou" );
	CHECK( def->client->ps.forceHandExtend != HANDEXTEND_KNOCKDOWN, "modo 1: sem queda" );

	/* modo 2: queda do JKA */
	rsParams.rs_breakMode = RS_BREAK_KNOCKDOWN;
	scene( 1000, 90 );
	hit( 60, qfalse, NULL );
	CHECK( def->client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN && def->client->ps.forceHandExtendTime == level.time + 750, "modo 2: queda como o Empurrão nível 3" );
	/* quem não pode cair (veículo) cambaleia em pé */
	scene( 2500, 70 );
	def->client->ps.m_iVehicleNum = 1;
	def->client->ps.saberMove = LS_PARRY_UP;
	hit( 60, qfalse, NULL );
	CHECK( RS_PostureBroken( &def->client->ps ) && def->client->ps.forceHandExtend != HANDEXTEND_KNOCKDOWN
		&& def->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN && def->client->ps.saberMove == LS_H1_T_, "modo 2, não derrubável: cambaleia em pé (move %d)", def->client->ps.saberMove );
	RS_UpdateParams();

	/* perfeito que quebra a postura do atacante */
	rsParams.rs_disarmPosture = 0;	/* só a quebra, sem desarme */
	scene( 100, 0 );
	atk->client->ps.stats[STAT_RS_POSTURE] = 85;
	hit( 60, qfalse, NULL );
	CHECK( RS_PostureBroken( &atk->client->ps ) && atk->client->ps.forceHandExtend != HANDEXTEND_KNOCKDOWN, "perfeito quebrou o atacante: aberto" );
	CHECK( !( atk->client->ps.stats[STAT_RS_FLAGS] & RS_FLAG_STAGGER ), "quebrado não recebe também o atraso" );
	CHECK( findEv( RS_EV_BREAK ) && findEv( RS_EV_BREAK )->s.otherEntityNum == 1, "evento de quebra do atacante" );
	RS_UpdateParams();
	scene( 100, 0 );
	atk->client->ps.stats[STAT_RS_POSTURE] = 85;
	hit( 60, qfalse, NULL );
	CHECK( disarmCalls == 1 && RS_PostureBroken( &atk->client->ps ), "postura 85 + perfeito: desarmado e quebrado" );

	/* pelas costas */
	scene( 100, 50 );
	VectorSet( atk->client->ps.origin, -40, 0, 0 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NONE && dmg == 60, "golpe pelas costas não é bloqueado" );
	VectorSet( atk->client->ps.origin, -40, 30, 0 );	/* atrás, de lado (143 graus) */
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NONE, "fora dos 240 graus não bloqueia" );
	scene( 100, 50 );
	VectorSet( atk->client->ps.origin, 0, 40, 0 );	/* exatamente de lado (90 graus) */
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_PERFECT, "de lado bloqueia (arco de 240)" );
	scene( 100, 50 );
	VectorSet( atk->client->ps.origin, -20, 40, 0 );	/* um pouco atrás do lado (117 graus) */
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_PERFECT, "117 graus ainda bloqueia" );
	rsParams.rs_blockArc = 180;
	scene( 100, 50 );
	VectorSet( atk->client->ps.origin, 0, 40, 0 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NONE, "rs_blockArc 180: de lado já é costas" );
	RS_UpdateParams();
	rsParams.rs_blockArc = 360;
	scene( 100, 50 ); VectorSet( atk->client->ps.origin, -40, 0, 0 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_PERFECT, "rs_blockArc 360 bloqueia pelas costas" );
	RS_UpdateParams();

	/* especiais: imbloqueáveis por padrão */
	scene( 100, 50 );
	atk->client->ps.saberMove = LS_A_LUNGE;
	r = hit( 90, qtrue, &dmg );
	CHECK( r == RS_BLOCK_NONE && dmg == 90, "especial passa pela guarda (padrão)" );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 50, "especial não mexe na postura do defensor" );
	rsParams.rs_specialsBlockable = 1;
	scene( 100, 50 ); atk->client->ps.saberMove = LS_A_LUNGE;
	r = hit( 90, qtrue, &dmg );
	CHECK( r == RS_BLOCK_PERFECT && dmg == 0, "rs_specialsBlockable 1: especial bloqueável" );
	CHECK( atk->client->ps.saberBlocked == BLOCKED_NONE, "especial não quica" );
	CHECK( atk->client->ps.stats[STAT_RS_FLAGS] & RS_FLAG_STAGGER, "especial perfeito ainda atrasa" );
	RS_UpdateParams();

	/* anti-spam */
	scene( 50, 50 );
	def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_MASHLOCK;
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NORMAL, "anti-spam rebaixa o perfeito" );
	CHECK( findEv( RS_EV_NORMAL ) && ( findEv( RS_EV_NORMAL )->s.constantLight & RS_EVF_MASHLOCK ), "evento marca o anti-spam" );

	/* condições que derrubam a guarda */
	scene( 100, 50 ); def->client->ps.saberHolstered = 2;
	CHECK( hit( 60, qfalse, NULL ) == RS_BLOCK_NONE, "sabre desligado" );
	scene( 100, 50 ); def->client->ps.legsAnim = BOTH_KNOCKDOWN1;
	CHECK( hit( 60, qfalse, NULL ) == RS_BLOCK_NONE, "caído" );
	scene( 100, 50 ); def->client->ps.forceHandExtend = HANDEXTEND_FORCEPUSH;
	CHECK( hit( 60, qfalse, NULL ) == RS_BLOCK_NONE, "usando a Força" );
	scene( 100, 50 ); def->client->ps.stats[STAT_RS_BREAK] = 100;
	CHECK( hit( 60, qfalse, NULL ) == RS_BLOCK_NONE, "abertura de especial" );

	/* não é do mod resolver */
	rsParams.rs_enable = 0;
	CHECK( hit( 60, qfalse, NULL ) == -1, "rs_enable 0 fica com o JKA" );
	RS_UpdateParams();

	/* rs_debug */
	rs_debug.integer = 1;
	scene( 112, 50 );
	lastPrint[0] = 0;
	hit( 60, qfalse, NULL );
	CHECK( strstr( lastPrint, "PERFEITO" ) && strstr( lastPrint, "112 ms" ) && strstr( lastPrint, "aberto por 1200 ms" ) && strstr( lastPrint, "postura 0 -> 20" ),
		"rs_debug mostra resultado, tempo e postura: %s", lastPrint );
	scene( 50, 50 ); def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_MASHLOCK;
	hit( 60, qfalse, NULL );
	CHECK( strstr( lastPrint, "anti-spam" ) != NULL, "rs_debug explica o anti-spam: %s", lastPrint );
	printf( "exemplo de rs_debug: %s", lastPrint );
	scene( 1000, 95 );
	hit( 60, qfalse, NULL );
	CHECK( strstr( lastPrint, "POSTURA QUEBRADA" ) != NULL, "rs_debug avisa a quebra: %s", lastPrint );
	rs_debug.integer = 0;

	/* 1.3.0: quem levou o perfeito aperta o bloqueio com o braço para trás e leva o contra-ataque mesmo assim */
	scene( 100, 0 );
	CHECK( hit( 60, qfalse, NULL ) == RS_BLOCK_PERFECT, "perfeito" );
	{
		gentity_t *t = def; def = atk; atk = t;
		def->client->ps.stats[STAT_RS_GUARD] = 50;	/* guarda erguida depois do perfeito (o erro da 1.3.0) */
		def->client->ps.stats[STAT_RS_SWING] = 0;
		def->client->ps.weaponTime = 900;
		def->client->ps.viewangles[YAW] = 180;
		CHECK( RS_OffBalance( &def->client->ps ) && !RS_IsGuarding( &def->client->ps ), "desequilibrado não conta como guarda" );
		CHECK( !RS_SaberCollidable( def ), "a lâmina jogada para o alto não segura golpe" );
		CHECK( !RS_GuardStopsTouch( atk, def, qfalse ) && !RS_GuardStopsMelee( atk, def ), "nem raspão nem chute param nela" );
		level.time += 400;
		CHECK( hit( 40, qfalse, &dmg ) == RS_BLOCK_NONE && dmg == 50, "contra-ataque inteiro (dano %d)", dmg );
		def->client->ps.saberBlocked = BLOCKED_NONE;
		def->client->rs.lastThink = level.time;
		level.time += 200; RS_ClientThink( def );
		CHECK( RS_OffBalance( &def->client->ps ), "200 ms depois ainda está aberto" );
		level.time += 150; RS_ClientThink( def );
		CHECK( !RS_OffBalance( &def->client->ps ) && def->client->ps.saberMove == LS_READY && def->client->ps.weaponTime == 0, "e então se recompõe" );
		rsParams.rs_pbOpen = 0; def->client->ps.saberMove = LS_V1_BR; def->client->ps.weaponTime = 900;
		CHECK( RS_IsGuarding( &def->client->ps ), "rs_pbOpen 0: como antes" );
		rsParams.rs_pbOpen = 1;
		t = def; def = atk; atk = t;
	}

	/* 1.3.0: na contagem do duelo a lâmina e o chute não contam */
	scene( -1, 0 );
	def->client->ps.duelInProgress = atk->client->ps.duelInProgress = qtrue;
	def->client->ps.duelTime = level.time + 1500;
	CHECK( hit( 60, qfalse, &dmg ) == RS_HIT_REPEAT && dmg == 0 && def->client->ps.stats[STAT_RS_POSTURE] == 0 && RS_GuardStopsMelee( atk, def ), "contagem: sem dano, sem Postura" );
	level.time += 1501;
	CHECK( hit( 60, qfalse, &dmg ) == RS_BLOCK_NONE && dmg == 60, "acabou a contagem: vale" );

	/* contra-ataque: depois do perfeito, o golpe de quem defendeu tira +25% por 600 ms */
	scene( 100, 50 );
	hit( 60, qfalse, NULL );
	CHECK( def->client->rs.counterUntil == level.time + 600, "perfeito abre 600 ms de contra-ataque" );
	{	/* agora o defensor golpeia o atacante, que não está na guarda */
		gentity_t *t = def; def = atk; atk = t;
		def->client->ps.stats[STAT_RS_GUARD] = -5000;
		level.time += 500;
		r = hit( 40, qfalse, &dmg );
		CHECK( r == RS_BLOCK_NONE && dmg == 50, "contra-ataque: 40 + 25%% = 50 (veio %d)", dmg );
		CHECK( atk->client->rs.counterUntil == 0, "contra-ataque vale um golpe só" );
		r = hit( 40, qfalse, &dmg );
		CHECK( dmg == 50, "o bônus vale o golpe inteiro (veio %d)", dmg );
		level.time += 700; atk->client->ps.commandTime += 700;
		r = hit( 40, qfalse, &dmg );
		CHECK( dmg == 40, "segundo golpe sem bônus (veio %d)", dmg );
		t = def; def = atk; atk = t;
	}
	scene( 100, 50 );
	hit( 60, qfalse, NULL );
	{
		gentity_t *t = def; def = atk; atk = t;
		def->client->ps.stats[STAT_RS_GUARD] = -5000;
		level.time += 601;
		hit( 40, qfalse, &dmg );
		CHECK( dmg == 40, "depois de 600 ms não há bônus (veio %d)", dmg );
		t = def; def = atk; atk = t;
	}

	/* desarme: perfeito contra atacante com a postura acima de 80 */
	scene( 100, 50 );
	atk->client->ps.stats[STAT_RS_POSTURE] = 81;
	r = hit( 60, qfalse, NULL );
	CHECK( r == RS_BLOCK_PERFECT && disarmCalls == 1 && atk->client->ps.saberInFlight, "postura 81: desarmado" );
	CHECK( atk->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN, "desarmado não entra também no desequilíbrio" );
	CHECK( findEv( RS_EV_DISARM ) && findEv( RS_EV_DISARM )->s.otherEntityNum == 1, "evento DESARMADO de quem atacou" );
	scene( 100, 50 );
	atk->client->ps.stats[STAT_RS_POSTURE] = 60;
	hit( 60, qfalse, NULL );
	CHECK( disarmCalls == 0 && atk->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN, "postura 60: só desequilíbrio" );
	scene( 100, 50 );
	atk->client->ps.stats[STAT_RS_POSTURE] = 80;
	hit( 60, qfalse, NULL );
	CHECK( disarmCalls == 0, "postura 80 exata: não desarma (precisa passar de 80)" );
	scene( 1000, 50 );
	atk->client->ps.stats[STAT_RS_POSTURE] = 95;
	hit( 60, qfalse, NULL );
	CHECK( disarmCalls == 0, "bloqueio normal nunca desarma" );
	scene( 100, 50 );
	atk->client->ps.stats[STAT_RS_POSTURE] = 70;
	disarmWorks = qfalse;	/* sabre que não pode ser desarmado */
	atk->client->ps.stats[STAT_RS_POSTURE] = 81;
	hit( 60, qfalse, NULL );
	CHECK( disarmCalls == 1 && RS_PostureBroken( &atk->client->ps ), "se o desarme falha, o perfeito quebra a postura (81 + 20)" );

	/* interrupção: acertado no meio do próprio golpe */
	scene( -1, 50 );
	def->client->ps.saberMove = LS_A_TL2BR;
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NONE && dmg == 60 && def->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE, "golpe do defensor interrompido" );
	scene( -1, 50 );
	def->client->ps.saberMove = LS_A_LUNGE;
	hit( 60, qfalse, NULL );
	CHECK( def->client->ps.saberBlocked == BLOCKED_NONE, "especial não é interrompido" );
	rsParams.rs_interrupt = 0;
	scene( -1, 50 );
	def->client->ps.saberMove = LS_A_TL2BR;
	hit( 60, qfalse, NULL );
	CHECK( def->client->ps.saberBlocked == BLOCKED_NONE, "rs_interrupt 0: sem interrupção" );
	RS_UpdateParams();

	/* choque de golpes */
	scene( -1, 50 );
	def->client->ps.saberMove = LS_A_BR2TL;
	CHECK( RS_SaberClash( atk, def ), "choque tratado" );
	CHECK( atk->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE && def->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE, "os dois golpes se cancelam" );
	CHECK( atk->client->ps.saberAttackWound > level.time && def->client->ps.saberAttackWound > level.time, "o choque não se repete no mesmo golpe" );
	CHECK( findEv( RS_EV_CLASH ) != NULL, "evento CHOQUE" );
	CHECK( atk->client->ps.stats[STAT_RS_POSTURE] == 10 && def->client->ps.stats[STAT_RS_POSTURE] == 60, "choque custa 10 de postura aos dois (%d, %d)",
		atk->client->ps.stats[STAT_RS_POSTURE], def->client->ps.stats[STAT_RS_POSTURE] );
	CHECK( findEv( RS_EV_CLASH ) && findEv( RS_EV_CLASH )->s.generic1 == 10 && findEv( RS_EV_CLASH )->s.weapon == 10, "evento do choque leva os +10" );
	scene( -1, 95 );
	def->client->ps.saberMove = LS_A_BR2TL;
	RS_SaberClash( atk, def );
	CHECK( RS_PostureBroken( &def->client->ps ) && findEv( RS_EV_BREAK ) != NULL, "choque com a barra quase cheia quebra a postura" );
	CHECK( !RS_PostureBroken( &atk->client->ps ), "o outro só ganha os 10" );
	rsParams.rs_clashPosture = 0;
	scene( -1, 50 );
	def->client->ps.saberMove = LS_A_BR2TL;
	RS_SaberClash( atk, def );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 50 && atk->client->ps.stats[STAT_RS_POSTURE] == 0, "rs_clashPosture 0: choque de graça" );
	RS_UpdateParams();
	scene( -1, 50 );
	def->client->ps.saberMove = LS_A_LUNGE;
	CHECK( !RS_SaberClash( atk, def ), "choque com especial fica com o JKA" );

	/* guarda pesada */
	scene( 1000, 50 );
	def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_HEAVY;
	r = hit( 60, qfalse, NULL );
	CHECK( r == RS_BLOCK_NORMAL && def->client->ps.stats[STAT_RS_POSTURE] == 57, "pesada: normal enche metade de 15 = 7 (veio %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	CHECK( findEv( RS_EV_NORMAL ) && ( findEv( RS_EV_NORMAL )->s.constantLight & RS_EVF_HEAVY ), "evento marca a guarda pesada" );
	scene( 2500, 50 );
	def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_HEAVY;
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NORMAL && dmg == 0, "pesada: 2,5 s ainda é normal" );
	scene( 3500, 50 );
	def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_HEAVY;
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_POOR && dmg == 7 && def->client->ps.stats[STAT_RS_POSTURE] == 70, "pesada: ruim passa 12,5%% e enche 20 (dano %d, postura %d)", dmg, def->client->ps.stats[STAT_RS_POSTURE] );
	scene( 100, 50 );
	def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_HEAVY;
	CHECK( hit( 60, qfalse, NULL ) == RS_BLOCK_PERFECT && atk->client->ps.stats[STAT_RS_POSTURE] == 20, "pesada não muda a janela do perfeito nem o +20 do atacante" );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 53, "pesada: o perfeito custa os mesmos 3 (veio %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	scene( 2500, 50 );
	CHECK( hit( 60, qfalse, NULL ) == RS_BLOCK_POOR, "sem a pesada, 2,5 s é ruim" );

	/* a barra esvazia com o tempo (RS_ClientThink), depois de 3 s sem subir (1.3.2) */
	scene( -1, 50 );
	level.time = 20000;
	RS_ClientThink( def );		/* primeiro quadro: marca o relógio */
	{
		int i;
		for ( i = 0; i < 59; i++ ) { level.time += 50; RS_ClientThink( def ); }	/* 2,95 s */
	}
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 50, "nos 3 primeiros segundos depois de subir não cai (veio %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	{
		int i;
		for ( i = 0; i < 41; i++ ) { level.time += 50; RS_ClientThink( def ); }	/* chega aos 5 s: 2 s caindo */
	}
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] >= 43 && def->client->ps.stats[STAT_RS_POSTURE] <= 45, "parado: cai 3 por segundo (veio %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	{
		int before = def->client->ps.stats[STAT_RS_POSTURE], i;
		def->client->ps.stats[STAT_RS_GUARD] = 1;
		def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_HEAVY;
		for ( i = 0; i < 40; i++ ) { level.time += 50; RS_ClientThink( def ); }
		CHECK( before - def->client->ps.stats[STAT_RS_POSTURE] >= 8 && before - def->client->ps.stats[STAT_RS_POSTURE] <= 10,
			"na guarda, parado ou devagar: cai 4,5 por segundo (%d -> %d em 2 s)", before, def->client->ps.stats[STAT_RS_POSTURE] );
		def->client->ps.stats[STAT_RS_GUARD] = -5000;
		def->client->ps.stats[STAT_RS_FLAGS] = 0;
	}
	{
		int before = def->client->ps.stats[STAT_RS_POSTURE], i;
		def->client->ps.velocity[0] = 300;	/* correndo */
		for ( i = 0; i < 40; i++ ) { level.time += 50; RS_ClientThink( def ); }
		CHECK( before - def->client->ps.stats[STAT_RS_POSTURE] >= 2 && before - def->client->ps.stats[STAT_RS_POSTURE] <= 4,
			"correndo: cai 1,5 por segundo (%d -> %d em 2 s)", before, def->client->ps.stats[STAT_RS_POSTURE] );
		def->client->ps.velocity[0] = 0;
	}
	{
		int before, i;
		def->client->ps.stats[STAT_HEALTH] = 1;	/* quase morto */
		before = def->client->ps.stats[STAT_RS_POSTURE];
		for ( i = 0; i < 40; i++ ) { level.time += 50; RS_ClientThink( def ); }
		CHECK( before - def->client->ps.stats[STAT_RS_POSTURE] >= 1 && before - def->client->ps.stats[STAT_RS_POSTURE] <= 2,
			"pouca vida: cai uns 0,9 por segundo (%d -> %d em 2 s)", before, def->client->ps.stats[STAT_RS_POSTURE] );
		def->client->ps.stats[STAT_HEALTH] = 100;
	}
	{
		int i;
		def->client->ps.stats[STAT_RS_POSTURE] += 15;	/* subiu de novo */
		RS_ClientThink( def );
		for ( i = 0; i < 38; i++ ) { level.time += 50; RS_ClientThink( def ); }
		CHECK( def->client->ps.stats[STAT_RS_POSTURE] == def->client->rs.prevPosture && def->client->rs.lastGain == level.time - 38 * 50, "subir reinicia a espera (1,9 s depois ainda não caiu)" );
	}
	{
		int i, p0;
		def->client->ps.stats[STAT_RS_POSTURE] = 100;
		def->client->ps.stats[STAT_RS_BREAK] = 3000;
		def->client->ps.stats[STAT_RS_FLAGS] = RS_FLAG_BROKEN;
		p0 = 100;
		for ( i = 0; i < 60; i++ ) { level.time += 50; RS_ClientThink( def ); }
		CHECK( def->client->ps.stats[STAT_RS_POSTURE] == p0, "durante a quebra a barra não cai sozinha" );
		def->client->ps.stats[STAT_RS_BREAK] = 0;
		def->client->ps.stats[STAT_RS_FLAGS] = 0;
		def->client->ps.stats[STAT_RS_POSTURE] = 30;
	}

	/* defesa automática: na guarda, o sabre segue o golpe que está chegando */
	{
		bladeInfo_t *blade;

		scene( 300, 0 );
		level.num_entities = 2;
		def->inuse = atk->inuse = qtrue;
		def->health = atk->health = 100;
		atk->client->saber[0].model[0] = 'x';
		atk->client->saber[0].numBlades = 1;
		blade = &atk->client->saber[0].blade[0];
		blade->lengthMax = 40.0f;
		VectorSet( blade->muzzlePoint, 30, 10, 60 );		/* lâmina alta, à esquerda de quem defende (y+) */
		VectorSet( blade->muzzleDir, 0, 1, 0 );
		VectorSet( atk->client->ps.viewangles, 0, 180, 0 );	/* atacante olhando para o defensor */
		atk->client->ps.saberMove = LS_A_TR2BL;
		def->client->ps.saberBlocked = BLOCKED_NONE;
		def->client->ps.stats[STAT_HEALTH] = 100;
		RS_ClientThink( def );
		CHECK( def->client->ps.saberBlocked == BLOCKED_UPPER_LEFT, "lâmina alta à esquerda: aparada alta à esquerda (veio %d)", def->client->ps.saberBlocked );
		CHECK( def->client->rs.nextAutoParry > level.time, "espera antes de trocar de lado de novo" );

		def->client->ps.saberBlocked = BLOCKED_NONE;
		def->client->ps.saberMove = LS_PARRY_UL; def->client->ps.weaponTime = 300;
		def->client->rs.nextAutoParry = 0;
		RS_ClientThink( def );
		CHECK( def->client->ps.saberBlocked == BLOCKED_NONE, "já aparando desse lado: não recomeça" );

		def->client->ps.weaponTime = 0; def->client->ps.saberMove = LS_READY;
		atk->client->ps.saberMove = LS_READY;
		RS_ClientThink( def );
		CHECK( def->client->ps.saberBlocked == BLOCKED_NONE, "adversário parado: nada" );

		atk->client->ps.saberMove = LS_A_TR2BL;
		VectorSet( atk->client->ps.viewangles, 0, 0, 0 );	/* golpeando para o outro lado */
		RS_ClientThink( def );
		CHECK( def->client->ps.saberBlocked == BLOCKED_NONE, "golpe para longe de mim: nada" );

		VectorSet( atk->client->ps.viewangles, 0, 180, 0 );
		VectorSet( atk->client->ps.origin, 300, 0, 0 );
		RS_ClientThink( def );
		CHECK( def->client->ps.saberBlocked == BLOCKED_NONE, "longe demais: nada" );
		VectorSet( atk->client->ps.origin, 120, 0, 0 );
		RS_ClientThink( def );
		CHECK( def->client->ps.saberBlocked == BLOCKED_NONE, "a lâmina não chega até aqui: não finge que aparou" );
		VectorSet( atk->client->ps.velocity, -250, 0, 0 );
		RS_ClientThink( def );
		CHECK( def->client->ps.saberBlocked != BLOCKED_NONE, "correndo para cima, chega: apara" );
		def->client->ps.saberBlocked = BLOCKED_NONE; def->client->rs.nextAutoParry = 0; VectorClear( atk->client->ps.velocity );
		VectorSet( atk->client->ps.origin, 40, 0, 0 );

		def->client->ps.stats[STAT_RS_GUARD] = -50;
		RS_ClientThink( def );
		CHECK( def->client->ps.saberBlocked == BLOCKED_NONE, "sem guarda: nada" );
		def->client->ps.stats[STAT_RS_GUARD] = 301;

		atk->client->ps.saberMove = LS_A_LUNGE;
		RS_ClientThink( def );
		CHECK( def->client->ps.saberBlocked == BLOCKED_NONE, "especial imbloqueável: o sabre não finge que segura" );
		atk->client->ps.saberMove = LS_A_TR2BL;

		sameTeam = qtrue;
		RS_ClientThink( def );
		CHECK( def->client->ps.saberBlocked == BLOCKED_NONE, "colega de time: nada" );
		sameTeam = qfalse;

		VectorSet( blade->muzzlePoint, 30, -10, -30 );	/* lâmina baixa, à direita */
		VectorSet( blade->muzzleDir, 0, -1, 0 );
		RS_ClientThink( def );
		CHECK( def->client->ps.saberBlocked == BLOCKED_LOWER_RIGHT, "lâmina baixa à direita: aparada baixa à direita (veio %d)", def->client->ps.saberBlocked );

		rsParams.rs_autoParry = 0;
		def->client->ps.saberBlocked = BLOCKED_NONE; def->client->rs.nextAutoParry = 0;
		RS_ClientThink( def );
		CHECK( def->client->ps.saberBlocked == BLOCKED_NONE, "rs_autoParry 0: desligado" );
		RS_UpdateParams();
		level.num_entities = 0;
	}

	/* toque fraco em quem está na guarda (d_saberSPStyleDamage do JKA): não passa */
	scene( 300, 0 );
	CHECK( RS_GuardStopsTouch( atk, def, qfalse ), "na guarda e de frente: o toque não passa" );
	CHECK( !RS_GuardStopsTouch( atk, def, qtrue ), "especial imbloqueável passa" );
	VectorSet( atk->client->ps.origin, -40, 0, 0 );
	CHECK( !RS_GuardStopsTouch( atk, def, qfalse ), "pelas costas passa" );
	VectorSet( atk->client->ps.origin, 40, 0, 0 );
	def->client->ps.stats[STAT_RS_GUARD] = -50;
	CHECK( !RS_GuardStopsTouch( atk, def, qfalse ), "sem guarda passa" );

	/* --- Fase 4: bots e NPCs apertam o bloqueio sozinhos --- */
	{
		usercmd_t	uc;
		int			trial, perfect, sum, minG, maxG, t, pressT, releaseT;
		int			skills[4] = { 1, 2, 3, 4 }, k;

		for ( k = 0; k < 4; k++ ) {
			char skillStr[4];
			rsParams.rs_botSkill = skills[k];
			rsParams.rs_botEarlyChance = 0;
			perfect = sum = 0; minG = 99999; maxG = -99999;
			for ( trial = 0; trial < 300; trial++ ) {
				scene( -1, 0 );
				level.num_entities = 2;
				def->inuse = atk->inuse = qtrue; def->health = atk->health = 100;
				VectorSet( atk->client->ps.viewangles, 0, 180, 0 );
				atk->client->ps.fd.saberAnimLevel = SS_MEDIUM;	/* tabela: 405 ms até o contato (com a preparação) */
				atk->client->ps.saberMove = LS_S_TL2BR;
				atk->client->ps.stats[STAT_RS_SWING] = 1;
				RS_AIReset( 0 );
				pressT = releaseT = -1;
				for ( t = 0; t <= 1200; t += 25 ) {
					memset( &uc, 0, sizeof( uc ) );
					uc.buttons = BUTTON_ATTACK;
					botFrame( def, &uc, 25 );
					if ( pressT < 0 && ( uc.buttons & BUTTON_RS_BLOCK ) ) pressT = t;
					if ( pressT >= 0 && releaseT < 0 && !( uc.buttons & BUTTON_RS_BLOCK ) ) releaseT = t;
					if ( t < 405 && ( uc.buttons & BUTTON_ATTACK ) ) { CHECK( 0, "nível %d: atacou enquanto esperava para defender (t %d)", skills[k], t ); break; }
					level.time += 25;
					atk->client->ps.stats[STAT_RS_SWING] += 25;
				}
				if ( pressT < 0 ) { CHECK( 0, "nível %d: não apertou o bloqueio", skills[k] ); continue; }
				{
					int g = 404 - pressT;	/* guarda no contato (o golpe chega em 404 ms do relógio dele) */
					sum += g;
					if ( g <= 150 ) perfect++;
					if ( g < minG ) minG = g;
					if ( g > maxG ) maxG = g;
				}
				if ( trial == 0 )
					CHECK( releaseT > 404 && releaseT <= 404 + 300 + 50, "nível %d: solta logo depois do golpe (solta em %d ms)", skills[k], releaseT );
			}
			printf( "bots nivel %d: guarda no contato %d a %d ms (media %d), perfeito em %d de 300\n", skills[k], minG, maxG, sum / 300, perfect );
			CHECK( minG > 0, "nível %d: nunca aperta tarde (mínimo %d)", skills[k], minG );
			if ( skills[k] == 1 ) CHECK( perfect < 60 && sum / 300 > 300, "Aprendiz quase nunca faz perfeito (%d de 300, média %d)", perfect, sum / 300 );
			if ( skills[k] == 2 ) CHECK( perfect > 30 && perfect < 250, "Cavaleiro mistura normal e perfeito (%d de 300)", perfect );
			if ( skills[k] == 3 ) CHECK( perfect > 180, "Mestre faz perfeito com frequência (%d de 300)", perfect );
			if ( skills[k] == 4 ) CHECK( perfect > 285, "Grão-Mestre faz perfeito quase sempre (%d de 300)", perfect );
			Com_sprintf( skillStr, sizeof( skillStr ), "%d", skills[k] );
		}

		/* nível pelo /addbot quando rs_botSkill 0; NPC pela Defesa de sabre */
		rsParams.rs_botSkill = 0;
		rs_debug.integer = 2;
		{
			float addbot[4] = { 2.0f, 3.0f, 4.0f, 5.0f };
			const char *want[4] = { "nivel 1", "nivel 2", "nivel 3", "nivel 4" };
			for ( k = 0; k < 4; k++ ) {
				botSkillStub = addbot[k];
				scene( -1, 0 ); level.num_entities = 2; def->inuse = atk->inuse = qtrue; def->health = atk->health = 100;
				VectorSet( atk->client->ps.viewangles, 0, 180, 0 ); atk->client->ps.saberMove = LS_A_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1;
				RS_AIReset( 0 ); lastPrint[0] = 0;
				memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc );
				CHECK( strstr( lastPrint, want[k] ) != NULL, "/addbot nível %.0f -> %s: %s", addbot[k], want[k], lastPrint );
			}
			scene( -1, 0 ); level.num_entities = 2; def->inuse = atk->inuse = qtrue; def->health = atk->health = 100;
			def->r.svFlags = 0; def->s.eType = ET_NPC; def->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] = 3;
			VectorSet( atk->client->ps.viewangles, 0, 180, 0 ); atk->client->ps.saberMove = LS_A_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1;
			RS_AIReset( 0 ); lastPrint[0] = 0;
			memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc );
			CHECK( strstr( lastPrint, "nivel 3" ) != NULL, "NPC com Defesa 3 -> Mestre: %s", lastPrint );
		}
		rs_debug.integer = 0;
		botSkillStub = 3.0f;
		RS_UpdateParams();

		/* sem golpe vindo na direção dele: não aperta */
		scene( -1, 0 ); level.num_entities = 2; def->inuse = atk->inuse = qtrue; def->health = atk->health = 100;
		VectorSet( atk->client->ps.viewangles, 0, 0, 0 ); atk->client->ps.saberMove = LS_A_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1;
		RS_AIReset( 0 );
		for ( t = 0; t < 800; t += 25 ) { memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc ); CHECK( !( uc.buttons & BUTTON_RS_BLOCK ), "golpe para o outro lado: não defende" ); if ( uc.buttons & BUTTON_RS_BLOCK ) break; level.time += 25; atk->client->ps.stats[STAT_RS_SWING] += 25; }
		VectorSet( atk->client->ps.viewangles, 0, 180, 0 );
		atk->client->ps.saberMove = LS_READY; atk->client->ps.stats[STAT_RS_SWING] = 0;
		RS_AIReset( 0 );
		memset( &uc, 0, sizeof( uc ) ); uc.buttons = BUTTON_ATTACK; RS_AIUserCmd( def, &uc );
		CHECK( !( uc.buttons & BUTTON_RS_BLOCK ) && ( uc.buttons & BUTTON_ATTACK ), "inimigo parado: o bot ataca normalmente" );

		/* cedo de propósito: aperta na hora e segura uns segundos (bloqueio ruim) */
		rsParams.rs_botEarlyChance = 1; rsParams.rs_botSkill = 1;	/* Aprendiz: 1 em N */
		atk->client->ps.saberMove = LS_A_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1;
		RS_AIReset( 0 );
		pressT = releaseT = -1;
		for ( t = 0; t <= 3500; t += 25 ) {
			memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 );
			if ( pressT < 0 && ( uc.buttons & BUTTON_RS_BLOCK ) ) pressT = t;
			if ( pressT >= 0 && releaseT < 0 && !( uc.buttons & BUTTON_RS_BLOCK ) ) releaseT = t;
			level.time += 25;
			if ( t < 600 ) atk->client->ps.stats[STAT_RS_SWING] += 25; else { atk->client->ps.saberMove = LS_READY; atk->client->ps.stats[STAT_RS_SWING] = 0; }
		}
		CHECK( pressT == 0 && releaseT >= 2500, "cedo de propósito: aperta já e segura (%d -> %d ms)", pressT, releaseT );
		RS_UpdateParams();

		/* postura alta: recua e não ataca */
		def->client->ps.stats[STAT_RS_POSTURE] = 75;
		atk->client->ps.saberMove = LS_READY; atk->client->ps.stats[STAT_RS_SWING] = 0;
		RS_AIReset( 0 );
		memset( &uc, 0, sizeof( uc ) ); uc.buttons = BUTTON_ATTACK; uc.forwardmove = 127;
		RS_AIUserCmd( def, &uc );
		CHECK( uc.forwardmove < 0 && !( uc.buttons & BUTTON_ATTACK ), "postura 75: recua e não ataca (frente %d)", uc.forwardmove );
		def->client->ps.stats[STAT_RS_POSTURE] = 10;
		level.time += 1600;
		memset( &uc, 0, sizeof( uc ) ); uc.buttons = BUTTON_ATTACK; uc.forwardmove = 127;
		RS_AIUserCmd( def, &uc );
		CHECK( uc.forwardmove == 127 && ( uc.buttons & BUTTON_ATTACK ), "postura baixa de novo: volta a atacar" );

		/* contra-ataque rápido do Mestre depois de um perfeito */
		rsParams.rs_botSkill = 3; rsParams.rs_botEarlyChance = 0;
		atk->client->ps.saberMove = LS_A_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1;
		RS_AIReset( 0 );
		atk->client->ps.saberMove = LS_S_TL2BR;
		for ( t = 0; t < 500; t += 25 ) { memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 ); level.time += 25; atk->client->ps.stats[STAT_RS_SWING] += 25; }
		CHECK( uc.buttons & BUTTON_RS_BLOCK, "Mestre na guarda no contato" );
		def->client->rs.counterUntil = level.time + 600;	/* acabou de fazer um perfeito */
		memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc );
		CHECK( ( uc.buttons & BUTTON_RS_BLOCK ) && ( uc.buttons & BUTTON_ATTACK ), "carrega o ataque rápido (bloqueio + ataque)" );
		def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_QUICKARMED;
		level.time += 25;
		memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc );
		memset( &uc, 0, sizeof( uc ) ); level.time += 25; RS_AIUserCmd( def, &uc );
		CHECK( !( uc.buttons & BUTTON_RS_BLOCK ) && ( uc.buttons & BUTTON_ATTACK ), "solta o bloqueio com o ataque seguro: contra-ataque" );
		def->client->ps.stats[STAT_RS_FLAGS] = 0;
		RS_UpdateParams();

		/* o bot aprende quanto o golpe leva até chegar */
		scene( 1000, 0 ); level.num_entities = 2; def->inuse = atk->inuse = qtrue; def->health = atk->health = 100;
		VectorSet( atk->client->ps.viewangles, 0, 180, 0 );
		atk->client->ps.fd.saberAnimLevel = SS_STRONG;	/* tabela: 600 */
		RS_AIReset( 0 );
		for ( k = 0; k < 12; k++ ) {
			atk->client->ps.stats[STAT_RS_SWING] = 301 + Q_irand( -5, 5 );	/* na prática chega em ~300 */
			memset( atk->client->rs.contact, 0, sizeof( atk->client->rs.contact ) );
			def->client->ps.stats[STAT_RS_GUARD] = 1001; def->client->ps.stats[STAT_RS_POSTURE] = 0;
			level.time += 2000;
			hit( 60, qfalse, NULL );
		}
		rs_debug.integer = 2; rsParams.rs_botSkill = 3;
		atk->client->ps.saberMove = LS_S_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1;
		def->client->ps.stats[STAT_RS_GUARD] = -50; lastPrint[0] = 0;
		memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc );
		{
			const char *p = strstr( lastPrint, "contato em ~" );
			int ms = p ? atoi( p + 12 ) : -1;
			CHECK( ms >= 280 && ms <= 320, "aprendeu: contato estimado em ~300 ms em vez de 600 (%d) %s", ms, lastPrint );
		}
		rs_debug.integer = 0;
		RS_UpdateParams();
		level.num_entities = 0;
	}

	/* --- 1.0.3: guarda e swingblock seguram chute e soco --- */
	scene( -1, 0 );
	def->client->ps.saberMove = LS_A_TL2BR; def->client->ps.stats[STAT_RS_SWING] = 100;
	def->client->ps.stats[STAT_RS_FLAGS2] = RS_FLAG2_SWINGBLOCK; def->client->ps.stats[STAT_RS_POSTURE] = 0;
	evCount = 0; soundCalls = 0;
	CHECK( RS_GuardStopsMelee( atk, def ), "swingblock: chute/soco de frente não passa" );
	CHECK( findEv( RS_EV_NORMAL ) != NULL && soundCalls == 1, "swingblock: aviso de bloqueio e som" );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 5, "segurar o chute custa rs_meleeBlockPosture (veio %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	VectorSet( atk->client->ps.origin, -40, 0, 0 );
	CHECK( !RS_GuardStopsMelee( atk, def ), "pelas costas passa" );
	VectorSet( atk->client->ps.origin, 40, 0, 0 );
	def->client->ps.groundEntityNum = ENTITYNUM_NONE;
	CHECK( !RS_GuardStopsMelee( atk, def ), "swingblock no ar: passa" );
	def->client->ps.groundEntityNum = 0;
	def->client->ps.stats[STAT_RS_FLAGS2] = 0;
	CHECK( !RS_GuardStopsMelee( atk, def ), "golpeando sem segurar o bloqueio: passa" );
	def->client->ps.stats[STAT_RS_FLAGS2] = RS_FLAG2_SWINGBLOCK;
	rsParams.rs_swingBlock = 0;
	CHECK( !RS_GuardStopsMelee( atk, def ), "rs_swingBlock 0: passa" );
	RS_UpdateParams();
	/* guarda comum, sem golpear */
	scene( 500, 0 );
	def->client->ps.stats[STAT_RS_POSTURE] = 0;
	CHECK( RS_GuardStopsMelee( atk, def ), "guarda erguida: chute/soco de frente não passa" );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 5, "guarda: +5 de postura (veio %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_HEAVY; def->client->ps.stats[STAT_RS_POSTURE] = 0;
	RS_GuardStopsMelee( atk, def );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 2, "guarda pesada: metade (veio %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	def->client->ps.stats[STAT_RS_FLAGS] &= ~RS_FLAG_HEAVY;
	def->client->ps.groundEntityNum = ENTITYNUM_NONE;
	CHECK( RS_GuardStopsMelee( atk, def ), "guarda no ar também segura" );
	def->client->ps.groundEntityNum = 0;
	def->client->ps.stats[STAT_RS_POSTURE] = RS_PostureMax() - 2; evCount = 0;
	RS_GuardStopsMelee( atk, def );
	CHECK( RS_PostureBroken( &def->client->ps ) && findEv( RS_EV_BREAK ), "chute na guarda com a postura no limite quebra" );
	CHECK( !RS_GuardStopsMelee( atk, def ), "postura quebrada: o chute passa" );
	scene( -1, 0 );
	CHECK( !RS_GuardStopsMelee( atk, def ), "sem guarda: passa" );

	/* --- 1.0.3: os bots lutam como duelistas (distância, investidas, fintas, defesa no meio do golpe) --- */
	{
		usercmd_t	uc;
		int			t, k, n, cnt, attacks, badAttack, backedOff, feints, guarded, pressed;
		float		minD, d;

#define DUEL_SETUP( dist ) do { scene( -1, 0 ); level.num_entities = 2; def->inuse = atk->inuse = qtrue; def->health = atk->health = 100; \
	VectorSet( atk->client->ps.origin, (dist), 0, 0 ); VectorSet( atk->client->ps.viewangles, 0, 180, 0 ); \
	atk->client->ps.saberMove = LS_READY; atk->client->ps.stats[STAT_RS_SWING] = 0; atk->client->ps.stats[STAT_RS_GUARD] = -5000; \
	def->client->ps.stats[STAT_RS_GUARD] = -5000; def->client->ps.stats[STAT_RS_FLAGS] = 0; botEnemyStub = atk; RS_AIReset( 0 ); } while ( 0 )
#define DIST() ( atk->client->ps.origin[0] - def->client->ps.origin[0] )

		RS_UpdateParams();
		rsParams.rs_botEarlyChance = 0;

		/* longe: chega perto, sem golpear o ar */
		rsParams.rs_botSkill = 3; DUEL_SETUP( 300 );
		memset( &uc, 0, sizeof( uc ) ); uc.buttons = BUTTON_ATTACK | BUTTON_ALT_ATTACK; uc.forwardmove = 127;
		botFrame( def, &uc, 25 );
		CHECK( uc.forwardmove > 0 && !( uc.buttons & ( BUTTON_ATTACK | BUTTON_ALT_ATTACK ) ), "longe: aproxima sem golpear nem arremessar (frente %d)", uc.forwardmove );

		/* colado: dá um passo para trás */
		DUEL_SETUP( 30 );
		memset( &uc, 0, sizeof( uc ) ); uc.buttons = BUTTON_ATTACK; uc.forwardmove = 127;
		botFrame( def, &uc, 25 );
		CHECK( uc.forwardmove < 0 && !( uc.buttons & BUTTON_ATTACK ), "colado (30): recua (frente %d)", uc.forwardmove );

		/* na distância: circula devagar (guarda pesada) e não golpeia de longe */
		DUEL_SETUP( 112 );
		memset( &uc, 0, sizeof( uc ) ); uc.buttons = BUTTON_ATTACK; uc.forwardmove = 127;
		botFrame( def, &uc, 25 );
		CHECK( uc.rightmove != 0 && ( uc.buttons & BUTTON_WALKING ) && !( uc.buttons & BUTTON_ATTACK ),
			"na distância: circula andando, sem golpear (lado %d)", uc.rightmove );
		rsParams.rs_botSkill = 1; DUEL_SETUP( 112 );
		memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 );
		CHECK( !( uc.buttons & BUTTON_WALKING ), "Aprendiz não usa a guarda pesada" );

		/* 6 s de luta contra um adversário parado: entra, golpeia de perto, sai */
		for ( k = 1; k <= 4; k++ ) {
			rsParams.rs_botSkill = k; DUEL_SETUP( 112 );
			attacks = badAttack = backedOff = 0; minD = 9999.0f;
			emulateSwing = qtrue; swingsStarted = 0;
			for ( t = 0; t < 6000; t += 25 ) {
				memset( &uc, 0, sizeof( uc ) ); uc.buttons = BUTTON_ATTACK; uc.forwardmove = 127;	/* o bot do JKA quer ir para cima */
				botFrame( def, &uc, 25 );
				{
					float v = ( uc.buttons & BUTTON_WALKING ) ? 90.0f : 250.0f;
					def->client->ps.origin[0] += uc.forwardmove / 127.0f * v * 0.025f;	/* olhando +X: frente = +X */
				}
				d = DIST();
				if ( d < minD ) minD = d;
				if ( uc.buttons & BUTTON_ATTACK ) { attacks++; if ( d > 84.0f ) badAttack++; }
				if ( attacks && d >= 100.0f ) backedOff = 1;
				level.time += 25;
			}
			emulateSwing = qfalse;
			printf( "bots nivel %d: duelo de 6 s parado: %d golpes, %d quadros com o ataque, mais perto %.0f\n", k, swingsStarted, attacks, minD );
			CHECK( swingsStarted >= 2 && swingsStarted <= 9, "nível %d: investidas com pausa, não golpe sem parar (%d golpes em 6 s)", k, swingsStarted );
			CHECK( attacks > 0, "nível %d: investe e golpeia", k );
			CHECK( badAttack == 0, "nível %d: só golpeia ao alcance (%d de %d longe)", k, badAttack, attacks );
			CHECK( backedOff, "nível %d: sai do alcance depois de golpear", k );
			CHECK( minD >= 40.0f, "nível %d: não gruda (mais perto %.0f)", k, minD );
		}

		/* postura quebrada do adversário: investe na hora */
		rsParams.rs_botSkill = 4; DUEL_SETUP( 112 );
		atk->client->ps.stats[STAT_RS_BREAK] = 3000;
		for ( t = 0, n = -1; t < 1500; t += 25 ) {
			memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 );
			def->client->ps.origin[0] += uc.forwardmove / 127.0f * 250.0f * 0.025f;
			if ( ( uc.buttons & BUTTON_ATTACK ) && n < 0 ) n = t;
			level.time += 25;
		}
		CHECK( n >= 0 && n < 700, "postura quebrada: o Grão-Mestre ataca em %d ms", n );
		atk->client->ps.stats[STAT_RS_BREAK] = 0;

		/* finta de leitura: golpe do bot a 100 ms do contato e o adversário ergue a guarda agora */
		for ( k = 1; k <= 4; k += 3 ) {
			rsParams.rs_botSkill = k; feints = 0;
			for ( n = 0; n < 60; n++ ) {
				DUEL_SETUP( 70 );
				memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 );	/* entra no duelo */
				def->client->ps.saberMove = LS_S_TL2BR; def->client->ps.stats[STAT_RS_SWING] = 1; def->client->ps.fd.saberAnimLevel = SS_MEDIUM;
				level.time += 3000;	/* espera vencida: investe */
				memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 );
				def->client->ps.stats[STAT_RS_SWING] = 231;		/* 405 - 230: faltam ~175 ms, o fim da finta */
				atk->client->ps.stats[STAT_RS_GUARD] = 1;		/* guarda nova agora */
				memset( &uc, 0, sizeof( uc ) ); level.time += 25; botFrame( def, &uc, 25 );
				if ( uc.buttons & BUTTON_RS_FEINT ) feints++;
			}
			printf( "bots nivel %d: finta de leitura em %d de 60\n", k, feints );
			if ( k == 1 ) CHECK( feints == 0, "Aprendiz não lê a guarda (%d)", feints );
			else CHECK( feints >= 40, "Grão-Mestre finta quando a guarda sobe a tempo do perfeito (%d de 60)", feints );
		}

		/* no meio do próprio golpe: o Grão-Mestre finta e a guarda sobe antes do contato;
		   sem finta, segura o bloqueio no golpe (swingblock) e a guarda sobe quando o golpe acaba */
		for ( k = 0; k < 2; k++ ) {
			rsParams.rs_botSkill = 4; rsParams.rs_botFeint = k;
			DUEL_SETUP( 70 );
			def->client->ps.saberMove = LS_S_TL2BR; def->client->ps.stats[STAT_RS_SWING] = 50; def->client->ps.fd.saberAnimLevel = SS_STRONG;	/* golpe lento: falta muito */
			atk->client->ps.saberMove = LS_A_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1; atk->client->ps.fd.saberAnimLevel = SS_MEDIUM;	/* encadeado: ~230 ms */
			feints = guarded = 0; pressed = 0;
			for ( t = 0; t < 230; t += 25 ) {
				memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 );
				if ( uc.buttons & BUTTON_RS_FEINT ) feints++;
				if ( ( uc.buttons & BUTTON_RS_BLOCK ) && def->client->ps.stats[STAT_RS_SWING] > 0 ) pressed++;
				if ( def->client->ps.stats[STAT_RS_GUARD] > 0 ) guarded = 1;
				if ( def->client->ps.stats[STAT_RS_SWING] > 0 ) def->client->ps.stats[STAT_RS_SWING] += 25;
				if ( !k && t == 150 ) { def->client->ps.saberMove = LS_READY; def->client->ps.stats[STAT_RS_SWING] = -300; }	/* o golpe dele acaba */
				atk->client->ps.stats[STAT_RS_SWING] += 25; level.time += 25;
			}
			if ( k ) CHECK( feints == 1 && guarded && pressed == 0, "Grão-Mestre finta o golpe e a guarda sobe antes do contato (fintas %d, guarda %d)", feints, guarded );
			else CHECK( feints == 0 && pressed > 0 && guarded, "rs_botFeint 0: swingblock, a guarda sobe no fim do golpe (no golpe %d, guarda %d)", pressed, guarded );
		}
		/* no ar: sem swingblock, espera com a tecla solta */
		rsParams.rs_botSkill = 4; rsParams.rs_botFeint = 0; DUEL_SETUP( 70 );
		def->client->ps.groundEntityNum = ENTITYNUM_NONE;
		def->client->ps.saberMove = LS_S_TL2BR; def->client->ps.stats[STAT_RS_SWING] = 50; def->client->ps.fd.saberAnimLevel = SS_STRONG;
		atk->client->ps.saberMove = LS_A_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1; atk->client->ps.fd.saberAnimLevel = SS_MEDIUM;
		for ( t = 0, pressed = 0; t < 230; t += 25 ) {
			memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 );
			if ( uc.buttons & BUTTON_RS_BLOCK ) pressed++;
			def->client->ps.stats[STAT_RS_SWING] += 25; atk->client->ps.stats[STAT_RS_SWING] += 25; level.time += 25;
		}
		CHECK( pressed == 0, "no ar: não segura o bloqueio no golpe (%d)", pressed );
		rsParams.rs_botFeint = 1;

		/* investida: no último golpe, o Grão-Mestre segura o bloqueio (swingblock) */
		rsParams.rs_botSkill = 4; DUEL_SETUP( 70 );
		emulateSwing = qtrue;
		for ( t = 0, n = 0, cnt = 0; t < 4000 && !cnt; t += 25 ) {
			memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 );
			if ( ( uc.buttons & BUTTON_RS_BLOCK ) && def->client->ps.stats[STAT_RS_SWING] > 0 ) n = 1;
			if ( n && def->client->ps.stats[STAT_RS_GUARD] > 0 ) cnt = 1;
			level.time += 25;
		}
		emulateSwing = qfalse;
		CHECK( n && cnt, "último golpe da investida com swingblock e guarda no fim (segurou %d, guarda %d)", n, cnt );

		/* andando de verdade: movimento até 64 (senão o pmove apaga a tecla de andar) */
		rsParams.rs_botSkill = 3; DUEL_SETUP( 112 );
		memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 );
		CHECK( ( uc.buttons & BUTTON_WALKING ) && abs( uc.forwardmove ) <= 64 && abs( uc.rightmove ) <= 64,
			"bot andando devagar: movimento de andar (frente %d, lado %d)", uc.forwardmove, uc.rightmove );

		/* o golpe do bot chega antes: não finta (a interrupção é dele) */
		rsParams.rs_botSkill = 4; DUEL_SETUP( 70 );
		def->client->ps.saberMove = LS_S_TL2BR; def->client->ps.stats[STAT_RS_SWING] = 356; def->client->ps.fd.saberAnimLevel = SS_MEDIUM;	/* faltam ~50 ms */
		atk->client->ps.saberMove = LS_S_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1; atk->client->ps.fd.saberAnimLevel = SS_STRONG;	/* 895 ms */
		for ( t = 0, feints = 0; t < 600; t += 25 ) {
			memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 );
			if ( uc.buttons & BUTTON_RS_FEINT ) feints++;
			atk->client->ps.stats[STAT_RS_SWING] += 25; level.time += 25;
			if ( def->client->ps.stats[STAT_RS_SWING] > 0 ) def->client->ps.stats[STAT_RS_SWING] += 25;
		}
		CHECK( feints == 0, "golpe do bot chega antes: não finta (%d)", feints );

		/* golpe encadeado: a guarda sobe a tempo (contato em ~155 ms, não 405) */
		rsParams.rs_botSkill = 4; cnt = 0;
		for ( n = 0; n < 100; n++ ) {
			int up = -1;
			DUEL_SETUP( 70 );
			atk->client->ps.saberMove = LS_A_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1; atk->client->ps.fd.saberAnimLevel = SS_MEDIUM;
			for ( t = 0; t <= 155; t += 25 ) {
				memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 );
				if ( up < 0 && def->client->ps.stats[STAT_RS_GUARD] > 0 ) up = t;
				atk->client->ps.stats[STAT_RS_SWING] += 25; level.time += 25;
			}
			if ( up >= 0 && 155 - up <= 150 ) cnt++;
		}
		printf( "bots nivel 4: golpe encadeado bloqueado no perfeito em %d de 100\n", cnt );
		CHECK( cnt >= 85, "golpe encadeado: a guarda sobe a tempo do perfeito (%d de 100)", cnt );

		/* especial imbloqueável vindo: sai da frente */
		rsParams.rs_botSkill = 4; DUEL_SETUP( 150 );
		atk->client->ps.saberMove = LS_A_LUNGE; atk->client->ps.stats[STAT_RS_SWING] = 1;
		memset( &uc, 0, sizeof( uc ) ); uc.buttons = BUTTON_ATTACK; uc.forwardmove = 127;
		botFrame( def, &uc, 25 );
		CHECK( uc.forwardmove < 0 && !( uc.buttons & BUTTON_ATTACK ), "estocada vindo: o Grão-Mestre sai da frente (frente %d)", uc.forwardmove );

		/* finta do adversário: o golpe some antes de chegar */
		for ( k = 1; k <= 4; k += 3 ) {
			rsParams.rs_botSkill = k; cnt = 0;
			for ( n = 0; n < 60; n++ ) {
				DUEL_SETUP( 70 );
				atk->client->ps.saberMove = LS_S_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1; atk->client->ps.fd.saberAnimLevel = SS_STRONG;
				pressed = 0;
				for ( t = 0; t < 600; t += 25 ) {
					if ( t == 100 ) { atk->client->ps.saberMove = LS_READY; atk->client->ps.stats[STAT_RS_SWING] = -300; }	/* fintou */
					memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 );
					if ( uc.buttons & BUTTON_RS_BLOCK ) pressed = 1;
					if ( atk->client->ps.stats[STAT_RS_SWING] > 0 ) atk->client->ps.stats[STAT_RS_SWING] += 25;
					level.time += 25;
				}
				cnt += pressed;
			}
			printf( "bots nivel %d: caiu na finta em %d de 60\n", k, cnt );
			if ( k == 4 ) CHECK( cnt <= 24, "Grão-Mestre quase sempre percebe a finta (caiu %d de 60)", cnt );
			else CHECK( cnt >= 50, "Aprendiz cai na finta (%d de 60)", cnt );
		}

		/* postura alta no duelo: recua devagar e não ataca */
		rsParams.rs_botSkill = 3; DUEL_SETUP( 90 );
		def->client->ps.stats[STAT_RS_POSTURE] = 75;
		memset( &uc, 0, sizeof( uc ) ); uc.buttons = BUTTON_ATTACK; uc.forwardmove = 127;
		botFrame( def, &uc, 25 );
		CHECK( uc.forwardmove < 0 && ( uc.buttons & BUTTON_WALKING ) && !( uc.buttons & BUTTON_ATTACK ), "postura alta no duelo: recua na guarda pesada" );
		def->client->ps.stats[STAT_RS_POSTURE] = 0;

		/* rs_botDuel 0: o movimento e o ataque são do bot do JKA */
		rsParams.rs_botDuel = 0; DUEL_SETUP( 300 );
		memset( &uc, 0, sizeof( uc ) ); uc.buttons = BUTTON_ATTACK; uc.forwardmove = 127;
		botFrame( def, &uc, 25 );
		CHECK( uc.forwardmove == 127 && ( uc.buttons & BUTTON_ATTACK ), "rs_botDuel 0: movimento do JKA" );
		rsParams.rs_botDuel = 1;

		/* NPC: só a defesa, o movimento é da IA de Jedi */
		DUEL_SETUP( 300 ); def->r.svFlags = 0; def->s.eType = ET_NPC;
		memset( &uc, 0, sizeof( uc ) ); uc.forwardmove = 127;
		botFrame( def, &uc, 25 );
		CHECK( uc.forwardmove == 127, "NPC: movimento dele" );

		botEnemyStub = NULL;
		RS_UpdateParams();
		level.num_entities = 0;
#undef DUEL_SETUP
#undef DIST
	}

	/* chute: só derruba quem está exposto */
	scene( -1, 0 );
	CHECK( !RS_KickCanKnockdown( def ), "chute em quem está de pé e calmo: só empurra" );
	def->client->ps.stats[STAT_RS_GUARD] = 301;
	CHECK( !RS_KickCanKnockdown( def ), "chute em quem está na guarda: só empurra" );
	def->client->ps.stats[STAT_RS_BREAK] = 2000; def->client->ps.stats[STAT_RS_FLAGS] = RS_FLAG_BROKEN;
	CHECK( RS_KickCanKnockdown( def ), "postura quebrada: derruba" );
	def->client->ps.stats[STAT_RS_FLAGS] = RS_FLAG_EXPOSED;
	CHECK( RS_KickCanKnockdown( def ), "abertura de especial: derruba" );
	def->client->ps.stats[STAT_RS_BREAK] = 0; def->client->ps.stats[STAT_RS_FLAGS] = 0;
	def->client->ps.saberMove = LS_V1_BR;
	CHECK( RS_KickCanKnockdown( def ), "desequilibrado (braço jogado para trás): derruba" );
	def->client->ps.saberMove = LS_READY;
	def->client->ps.stats[STAT_RS_POSTURE] = 85;
	CHECK( RS_KickCanKnockdown( def ), "postura alta: derruba" );
	rsParams.rs_enable = 0;
	CHECK( RS_KickCanKnockdown( def ), "sem o mod: regra do JKA" );
	RS_UpdateParams();

	/* Força: Empurrão e Puxão derrubam só quem está com a barra alta */
	scene( -1, 79 );
	CHECK( RS_ForceCanKnockdown( def ) == 0, "postura 79: só empurra" );
	def->client->ps.stats[STAT_RS_POSTURE] = 80;
	CHECK( RS_ForceCanKnockdown( def ) == 1, "postura 80: derruba" );
	rsParams.rs_forceKnockPosture = 0;
	CHECK( RS_ForceCanKnockdown( def ) == -1, "rs_forceKnockPosture 0: regra do JKA" );
	RS_UpdateParams();
	rsParams.rs_enable = 0;
	CHECK( RS_ForceCanKnockdown( def ) == -1, "rs_enable 0: regra do JKA" );
	RS_UpdateParams();

	/* eventos do rs_debug para o próprio jogador (humano) */
	rs_debug.integer = 1;
	scene( -1, 50 );
	def->r.svFlags = 0;
	def->client->ps.stats[STAT_RS_GUARD] = -50;
	RS_ClientThink( def );
	lastPrint[0] = 0;
	def->client->ps.stats[STAT_RS_GUARD] = 1;
	def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_MASHLOCK;
	RS_ClientThink( def );
	CHECK( strstr( lastPrint, "ANTI-SPAM" ) != NULL, "aperto rápido avisa o anti-spam: %s", lastPrint );
	lastPrint[0] = 0;
	def->client->ps.stats[STAT_RS_GUARD] = -1;
	def->client->ps.stats[STAT_RS_POSTURE] = 99;
	RS_AddPosture( &def->client->ps, 10 );	/* o pmove quebrou a postura (especial) */
	RS_ClientThink( def );
	CHECK( strstr( lastPrint, "POSTURA QUEBRADA" ) != NULL, "quebra marcada pelo pmove avisa: %s", lastPrint );
	CHECK( def->client->ps.forceHandExtend != HANDEXTEND_KNOCKDOWN, "quebra marcada pelo pmove: aberto, sem queda (modo 0)" );
	lastPrint[0] = 0;
	RS_ClientThink( def );
	CHECK( lastPrint[0] == 0, "o aviso da quebra sai uma vez" );
	def->client->ps.stats[STAT_RS_BREAK] = 0;
	def->client->ps.stats[STAT_RS_FLAGS] = 0;
	RS_ClientThink( def );
	CHECK( strstr( lastPrint, "guarda livre" ) != NULL, "fim da quebra avisa: %s", lastPrint );
	lastPrint[0] = 0;
	def->client->ps.stats[STAT_RS_BREAK] = 1000;
	def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_EXPOSED;
	RS_ClientThink( def );
	CHECK( strstr( lastPrint, "ABERTURA" ) != NULL, "abertura de especial avisa: %s", lastPrint );
	lastPrint[0] = 0;
	def->r.svFlags = SVF_BOT;
	def->client->ps.stats[STAT_RS_BREAK] = 0;
	RS_ClientThink( def );
	CHECK( lastPrint[0] == 0, "eventos de bot não vão para o console" );

	// RESOLVE 1.0.4: morte por sabre (corte, empurrão) e cor livre
	{
		vec3_t vel; gclient_t *a = atk->client, *d = def->client; float sp, big;
		CHECK( RS_ValidRGB( "00FFC8" ) && RS_ValidRGB( "abcdef" ), "cor RGB válida recusada" );
		CHECK( !RS_ValidRGB( "" ) && !RS_ValidRGB( NULL ) && !RS_ValidRGB( "00FFC" ) && !RS_ValidRGB( "00FFC8\\" ) && !RS_ValidRGB( "GG0000" ) && !RS_ValidRGB( "00 FFC" ), "cor RGB inválida aceita" );
		rsParams.rs_dismember = 2; rsParams.rs_dismemberChance = 30; d->ps.stats[STAT_RS_FLAGS] = 0;
		CHECK( RS_DismemberChance( def ) == 30, "chance do corte: %d", RS_DismemberChance( def ) );
		d->ps.stats[STAT_RS_FLAGS] = RS_FLAG_DECISIVE; CHECK( RS_DismemberChance( def ) == 100, "golpe decisivo sempre corta" );
		CHECK( RS_DismemberAllowed( G2_MODELPART_HEAD ) && RS_DismemberAllowed( G2_MODELPART_RARM ), "completo corta tudo" );
		rsParams.rs_dismember = 1; CHECK( !RS_DismemberAllowed( G2_MODELPART_HEAD ) && !RS_DismemberAllowed( G2_MODELPART_WAIST ) && RS_DismemberAllowed( G2_MODELPART_LLEG ), "só membros" );
		rsParams.rs_dismember = 0; CHECK( RS_DismemberChance( def ) == 0 && !RS_DismemberAllowed( G2_MODELPART_LARM ), "desligado não corta" );
		rsParams.rs_dismember = 2;
		// lâmina parada na mão, ponta indo para y negativo: 20 unidades em 50 ms no meio da lâmina
		level.time = 50000; a->ps.weapon = WP_SABER; a->olderIsValid = qtrue; a->lastSaberStorageTime = level.time; a->rs.saberMs = 50; a->saber[0].blade[0].lengthMax = 40;
		VectorSet( a->olderSaberBase, 0, 0, 0 ); VectorSet( a->lastSaberBase_Always, 0, 0, 0 );
		VectorSet( a->rs.olderSaberDir, 1, 0, 0 ); VectorSet( a->lastSaberDir_Always, 0.6f, -0.8f, 0 );
		CHECK( RS_BladeVelocity( atk, vel ) && vel[1] < -300 && vel[1] > -450, "velocidade da lâmina: %.0f %.0f %.0f", vel[0], vel[1], vel[2] );
		VectorSet( atk->r.currentOrigin, 0, 0, 0 ); VectorSet( def->r.currentOrigin, 50, 0, 0 );
		rsParams.rs_deathPush = 160; d->ps.stats[STAT_RS_FLAGS] = 0; VectorClear( d->ps.velocity );
		RS_DeathPush( def, atk, MOD_SABER ); sp = sqrtf( d->ps.velocity[0] * d->ps.velocity[0] + d->ps.velocity[1] * d->ps.velocity[1] );
		CHECK( fabsf( sp - 160 ) < 1 && d->ps.velocity[0] > 30 && d->ps.velocity[1] < -60 && d->ps.velocity[2] > 60, "empurrão: %.0f %.0f %.0f", d->ps.velocity[0], d->ps.velocity[1], d->ps.velocity[2] );
		d->ps.stats[STAT_RS_FLAGS] = RS_FLAG_DECISIVE; VectorClear( d->ps.velocity ); RS_DeathPush( def, atk, MOD_SABER );
		big = sqrtf( d->ps.velocity[0] * d->ps.velocity[0] + d->ps.velocity[1] * d->ps.velocity[1] ); CHECK( fabsf( big - 240 ) < 1, "empurrão do decisivo: %.0f", big );
		VectorClear( d->ps.velocity ); RS_DeathPush( def, atk, MOD_ROCKET ); RS_DeathPush( def, def, MOD_SABER ); RS_DeathPush( def, NULL, MOD_SABER );
		rsParams.rs_deathPush = 0; RS_DeathPush( def, atk, MOD_SABER ); CHECK( VectorLength( d->ps.velocity ) == 0, "empurrão fora de hora" );
		rsParams.rs_deathPush = 160; level.time += 500; CHECK( !RS_BladeVelocity( atk, vel ), "medida velha da lâmina usada" );
		RS_DeathPush( def, atk, MOD_SABER ); CHECK( d->ps.velocity[0] > 200 && fabsf( d->ps.velocity[1] ) < 1, "sem medida, empurra para longe: %.0f %.0f", d->ps.velocity[0], d->ps.velocity[1] );
	}

	/* 1.2.0: tiro devolvido no tempo do perfeito volta mais forte */
	{
		gentity_t shot, *e;
		vec3_t f, rt, up;
		int i; float worst = 1.0f, sum = 0.0f;

		memset( &shot, 0, sizeof( shot ) ); shot.damage = 20; shot.splashDamage = 40;
		fakeImport.Trace = Fake_Trace;
		scene( 100, 0 ); RS_ShotReturned( def, &shot, 3 );
		CHECK( shot.damage == 30 && shot.splashDamage == 60, "perfeito: +50%% (%d, %d)", shot.damage, shot.splashDamage );
		e = findEv( RS_EV_PERFECT ); CHECK( e && ( e->s.constantLight & RS_EVF_SHOT ) && e->s.otherEntityNum == 0, "evento do tiro" );
		RS_ShotReturned( def, &shot, 3 ); RS_ShotReturned( def, &shot, 3 ); RS_ShotReturned( def, &shot, 3 );
		CHECK( shot.damage == 60, "ping-pong perfeito para em 300%% (%d)", shot.damage );
		shot.damage = 20; shot.rsShotDamage = 0;
		scene( 151, 0 ); RS_ShotReturned( def, &shot, 3 ); CHECK( shot.damage == 20 && !evCount, "fora da janela: dano normal" );
		scene( 100, 0 ); def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_MASHLOCK; RS_ShotReturned( def, &shot, 3 ); CHECK( shot.damage == 20, "anti-spam: dano normal" );
		scene( -1, 0 ); RS_ShotReturned( def, &shot, 3 ); CHECK( shot.damage == 20, "sem guarda (golpe que acertou o tiro): dano normal" );
		rsParams.rs_gunPerfectMult = 100; scene( 100, 0 ); RS_ShotReturned( def, &shot, 3 ); CHECK( shot.damage == 20, "rs_gunPerfectMult 100: desligado" ); rsParams.rs_gunPerfectMult = 150; fakeImport.Trace = NULL;

		/* 1.3.1: no perfeito o tiro vai para a mira; Defesa 3 sempre, 1 e 2 um por guarda */
		{
			void *before = (void *)fakeImport.Trace; vec3_t eye, f2, to, dir; playerState_t *p = &def->client->ps; int lvl, keep;

			fakeImport.Trace = Fake_WallTrace; wallX = 400;
#define AIM_SHOT( guard ) do { memset( &shot, 0, sizeof( shot ) ); shot.damage = 20; shot.r.ownerNum = 1; VectorSet( shot.r.currentOrigin, 22, 6, 30 ); VectorSet( shot.s.pos.trDelta, -2300, 0, 0 ); \
	keep = def->client->rs.shotAimed; scene( guard, 0 ); def->client->rs.shotAimed = keep; def->r.svFlags = 0; VectorClear( p->origin ); p->viewheight = 36; VectorSet( p->viewangles, -4, 20, 0 ); } while ( 0 )
			for ( lvl = 1; lvl <= 3; lvl++ ) {
				AIM_SHOT( 100 ); def->client->rs.shotAimed = 0; p->commandTime = 90000;
				CHECK( RS_ShotWillReturn( def, lvl ) && RS_ShotReturned( def, &shot, lvl ), "Defesa %d: o tiro do perfeito volta", lvl );
				VectorSet( eye, 0, 0, 36 ); AngleVectors( p->viewangles, f2, NULL, NULL ); VectorMA( eye, 400.0f / f2[0], f2, to ); VectorSubtract( to, shot.r.currentOrigin, to ); VectorNormalize( to );
				VectorCopy( shot.s.pos.trDelta, dir ); CHECK( fabsf( VectorNormalize( dir ) - 2300 ) < 2 && DotProduct( dir, to ) > 0.9999f, "Defesa %d: exatamente no ponto da mira (%.5f)", lvl, DotProduct( dir, to ) );
				CHECK( shot.damage == 30, "Defesa %d: com o dano extra (%d)", lvl, shot.damage );
				CHECK( findEv( RS_EV_PERFECT ) && ( findEv( RS_EV_PERFECT )->s.constantLight & RS_EVF_AIMED ), "aviso: na mira" );
				/* segundo tiro na mesma guarda */
				AIM_SHOT( 130 ); p->commandTime = 90030;
				if ( lvl == 1 ) CHECK( !RS_ShotWillReturn( def, 1 ) && !RS_ShotReturned( def, &shot, 1 ), "Defesa 1: o segundo some, como antes" );
				else { CHECK( RS_ShotReturned( def, &shot, lvl ), "volta" ); CHECK( ( shot.s.pos.trDelta[0] > 0 ) == ( lvl == 3 ), "Defesa %d: segundo tiro %s", lvl, lvl == 3 ? "também na mira" : "com o rumo do JKA" ); CHECK( shot.damage == 30, "dano extra igual a antes" ); }
				/* guarda nova: outro tiro na mira */
				AIM_SHOT( 60 ); p->commandTime = 92000; CHECK( RS_ShotReturned( def, &shot, lvl ) && shot.s.pos.trDelta[0] > 0, "Defesa %d: guarda nova, de novo na mira", lvl );
			}
			AIM_SHOT( 900 ); p->commandTime = 95000; CHECK( RS_ShotReturned( def, &shot, 3 ) && shot.s.pos.trDelta[0] < 0 && shot.damage == 20, "guarda comum: rumo e dano do JKA" );
			CHECK( !RS_ShotReturned( def, &shot, 1 ), "guarda comum com Defesa 1: some" );
			rsParams.rs_gunPerfectAim = 0; AIM_SHOT( 100 ); p->commandTime = 97000; CHECK( RS_ShotReturned( def, &shot, 3 ) && shot.s.pos.trDelta[0] < 0 && shot.damage == 30, "rs_gunPerfectAim 0: como na 1.3.0" ); rsParams.rs_gunPerfectAim = 1;
			scene( 100, 0 ); RS_ShotHit( atk, def ); CHECK( findEv( RS_EV_SHOTHIT ) && findEv( RS_EV_SHOTHIT )->s.otherEntityNum2 == 0, "tiro devolvido que acertou avisa quem devolveu" );
			fakeImport.Trace = before; def->client->rs.shotAimed = 0;
		}

		/* 1.3.1: a quebra empurra para o lado do golpe */
		{
			void *before = (void *)fakeImport.Trace; gclient_t *a = atk->client, *d = def->client; int k;

			for ( k = 0; k < 6; k++ ) {	/* 0 da esquerda para a direita de quem golpeia (y negativo), 1 o contrário, 2 de cima, 3 beira de buraco, 4 especial: a lâmina vai para y positivo, 5 especial sem medida */
				scene( 1000, RS_PostureMax() - 1 ); fakeImport.Trace = k == 3 ? Fake_VoidTrace : Fake_FloorTrace;
				VectorSet( a->ps.origin, 0, 0, 0 ); VectorSet( d->ps.origin, 50, 0, 0 ); VectorSet( d->ps.viewangles, 0, 180, 0 ); VectorClear( d->ps.velocity ); d->ps.pm_flags = 0; d->ps.groundEntityNum = ENTITYNUM_WORLD;
				def->health = 100; a->ps.weapon = WP_SABER; a->olderIsValid = k != 5; a->lastSaberStorageTime = level.time; a->rs.saberMs = 50; a->saber[0].blade[0].lengthMax = 40;
				VectorClear( a->olderSaberBase ); VectorClear( a->lastSaberBase_Always ); VectorSet( a->rs.olderSaberDir, 1, 0, 0 ); VectorSet( a->lastSaberDir_Always, 0.6f, k == 1 || k == 3 ? -0.8f : 0.8f, 0 );	/* no contato a lâmina ainda ia para o outro lado: não pode enganar */
				a->ps.saberMove = k == 1 ? LS_A_R2L : k == 2 ? LS_A_T2B : k >= 4 ? LS_A_LUNGE : LS_A_L2R; rs_debug.integer = 1; lastPrint[0] = 0; hit( 60, qfalse, NULL ); rs_debug.integer = 0;
				CHECK( RS_PostureBroken( &d->ps ), "quebrou" );
				if ( k == 3 ) { CHECK( VectorLength( d->ps.velocity ) == 0, "na beira de um buraco não empurra" ); continue; }
				CHECK( fabsf( VectorLength( d->ps.velocity ) - 200 ) < 1 && d->ps.velocity[0] > 0, "empurrão de 200, para longe (%.0f %.0f)", d->ps.velocity[0], d->ps.velocity[1] );
				if ( k < 2 || k == 4 ) CHECK( ( d->ps.velocity[1] > 100 ) == ( k != 0 ) && fabsf( d->ps.velocity[1] ) > 100, "para o lado aonde ia a lâmina (%.0f)", d->ps.velocity[1] );
				else CHECK( fabsf( d->ps.velocity[1] ) < 1, "de cima ou sem medida: para trás" );
				/* olhando para o atacante (180 graus), a direita dele é y positivo */
				CHECK( strstr( lastPrint, k == 0 ? "para a esquerda" : k == 1 || k == 4 ? "para a direita" : "para tr" ) != NULL, "o aviso diz o lado: %s", lastPrint );
			}
			rsParams.rs_breakPush = 0; scene( 1000, RS_PostureMax() - 1 ); VectorClear( d->ps.velocity ); hit( 60, qfalse, NULL ); CHECK( VectorLength( d->ps.velocity ) == 0, "rs_breakPush 0" ); rsParams.rs_breakPush = 200;
			fakeImport.Trace = before; VectorClear( d->ps.velocity );
		}

		/* 1.3.0: defender tiro custa Postura: 20% do dano; ruim, perfeito e guarda pesada na proporção dos golpes */
		{
			static const struct { int guard, heavy, dmg, want; const char *what; } s[] = {
				{ 1000, 0, 20, 4, "E-11, normal" }, { 2500, 0, 20, 11, "E-11, ruim" }, { 100, 0, 20, 1, "E-11, perfeito" },
				{ 1000, 1, 20, 2, "E-11, pesada" }, { 3500, 1, 20, 5, "E-11, pesada e ruim" },
				{ 1000, 0, 10, 2, "pistola, normal" }, { 2500, 0, 10, 5, "pistola, ruim" },
				{ 1000, 0, 14, 3, "Repeater" }, { 1000, 0, 100, 15, "Disruptor carregado: no máximo um golpe" }, { 2500, 0, 200, 40, "carregado no ruim: no máximo um golpe ruim" },
				{ -1, 0, 20, 0, "sem guarda" } };
			for ( i = 0; i < (int)ARRAY_LEN( s ); i++ ) {
				scene( s[i].guard, 0 ); atk->inuse = qtrue;
				if ( s[i].heavy ) def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_HEAVY;
				RS_ShotBlocked( def, atk, s[i].dmg, qfalse );
				CHECK( def->client->ps.stats[STAT_RS_POSTURE] == s[i].want, "tiro, %s: +%d (esperado %d)", s[i].what, def->client->ps.stats[STAT_RS_POSTURE], s[i].want );
				CHECK( atk->client->ps.stats[STAT_RS_POSTURE] == 0 && ( evCount > 0 ) == ( s[i].want > 0 ), "tiro: nada para quem atirou; aviso se cobrou" );
			}
			/* rajada do Repeater, um segundo: 10 tiros não passam de um golpe; no segundo seguinte cobra de novo */
			scene( 500, 0 ); def->client->rs.shotStart = 0;
			for ( i = 0; i < 10; i++ ) { RS_ShotBlocked( def, atk, 14, qtrue ); level.time += 100; }
			CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 15, "rajada de 1 s: %d", def->client->ps.stats[STAT_RS_POSTURE] );
			RS_ShotBlocked( def, atk, 14, qtrue );
			CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 18, "segundo seguinte: %d", def->client->ps.stats[STAT_RS_POSTURE] );
			/* encheu: quebra, com quem atirou como responsável */
			scene( 2500, 95 ); RS_ShotBlocked( def, atk, 20, qtrue );
			CHECK( RS_PostureBroken( &def->client->ps ) && findEv( RS_EV_BREAK ), "o tiro quebra a postura" );
			rsParams.rs_shotPosture = 0; scene( 1000, 0 ); RS_ShotBlocked( def, atk, 20, qtrue );
			CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 0 && !evCount, "rs_shotPosture 0: de graça" ); rsParams.rs_shotPosture = 20;
			/* torreta (sem cliente) também cobra */
			scene( 1000, 0 ); RS_ShotBlocked( def, NULL, 20, qtrue ); CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 4, "tiro sem dono" );
		}

		/* dispersão correndo: dentro do cone, espalhada, e nada parado */
		scene( -1, 0 ); def->client->ps.weapon = WP_BLASTER; def->client->ps.pm_type = PM_NORMAL; def->client->ps.groundEntityNum = 0;
		VectorSet( f, 1, 0, 0 ); VectorSet( rt, 0, -1, 0 ); VectorSet( up, 0, 0, 1 );
		RS_GunSpread( def, f, rt, up ); CHECK( f[0] == 1.0f, "parado: no centro" );
		VectorSet( def->client->ps.velocity, 250, 0, 0 );
		for ( i = 0; i < 2000; i++ ) {
			VectorSet( f, 1, 0, 0 ); VectorSet( rt, 0, -1, 0 ); VectorSet( up, 0, 0, 1 );
			RS_GunSpread( def, f, rt, up );
			if ( f[0] < worst ) worst = f[0];
			sum += f[0];
		}
		CHECK( worst >= cosf( DEG2RAD( 3.02f ) ) && worst < cosf( DEG2RAD( 2.8f ) ), "correndo: até 3 graus (%.2f)", RAD2DEG( acosf( worst ) ) );
		CHECK( sum / 2000 < 1.0f, "espalha" );
		def->client->ps.weapon = WP_THERMAL; VectorSet( f, 1, 0, 0 ); RS_GunSpread( def, f, rt, up ); CHECK( f[0] == 1.0f, "granada não" );

		/* bot com arma de fogo mira sozinho para atirar */
		{
			usercmd_t uc;
			scene( -1, 0 ); def->client->ps.weapon = WP_BLASTER; def->client->ps.pm_type = PM_NORMAL;
			memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc ); CHECK( !( uc.buttons & BUTTON_RS_BLOCK ), "bot sem atirar: arma baixa" );
			uc.buttons = BUTTON_ATTACK; RS_AIUserCmd( def, &uc ); CHECK( ( uc.buttons & BUTTON_RS_BLOCK ) && ( uc.buttons & BUTTON_ATTACK ), "bot atirando: na mira" );
			level.time += 1000; memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc ); CHECK( uc.buttons & BUTTON_RS_BLOCK, "segue na mira entre os tiros" );
			level.time += 1000; memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc ); CHECK( !( uc.buttons & BUTTON_RS_BLOCK ), "e abaixa depois" );
		}
	}

	/* 1.3.0: bots contra tiros, 60 s de fogo por nível e arma: quem é melhor defende mais e não deixa a Postura quebrar */
	{
		static const struct { const char *name; int every, speed, dmg; } gun[] = {
			{ "pistola", 675, 1920, 10 }, { "E-11", 350, 2300, 20 }, { "Repeater", 100, 1600, 14 } };
		int g, k, res[3][5][6];	/* breaks, hits, blocked, perfect, dodged, vermelho */

		for ( g = 0; g < 3; g++ ) for ( k = 1; k <= 4; k++ ) {
			int t, i, next = 1000, *r = res[g][k], wasGuard = 0, broken = 0, total = 0, maxP = 0, renew = 0;
			usercmd_t uc;

			srand( 7 + k );
			memset( r, 0, sizeof( res[0][0] ) );
			scene( -1, 0 ); RS_UpdateParams();
			rsParams.rs_botSkill = k; RS_AIReset( 0 );
			def->inuse = atk->inuse = qtrue; def->health = atk->health = 100; def->r.svFlags |= SVF_BOT;
			def->client->ps.groundEntityNum = 0; atk->client->ps.weapon = WP_BLASTER; atk->client->ps.saberMove = LS_NONE;
			def->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] = 3;
			VectorSet( atk->client->ps.origin, 700, 0, 0 );
			for ( i = 100; i < 140; i++ ) memset( &g_entities[i], 0, sizeof( gentity_t ) );
			level.num_entities = 140; botEnemyStub = NULL; emulateSwing = qfalse; level.time = 500000; def->client->rs.lastThink = level.time;
			for ( t = 0; t < 60000; t += 25 ) {
				playerState_t *p = &def->client->ps;
				int since, on;

				level.time += 25;
				if ( t >= next ) {
					for ( i = 100; i < 140 && g_entities[i].inuse; i++ );
					if ( i < 140 ) {
						gentity_t *m = &g_entities[i];
						memset( m, 0, sizeof( *m ) ); m->inuse = qtrue; m->s.number = i; m->s.eType = ET_MISSILE; m->s.weapon = WP_BLASTER;
						m->r.ownerNum = 1; m->damage = gun[g].dmg; m->s.pos.trType = TR_LINEAR; m->s.pos.trTime = level.time;
						VectorSet( m->s.pos.trDelta, -gun[g].speed, 0, 0 );
						VectorSet( m->r.currentOrigin, 700, p->origin[1] + Q_irand( -6, 6 ), 8 );	/* mira em onde o bot está agora */
						total++;
					}
					next += gun[g].every;
				}
				since = RS_MsSinceRelease( p );
				memset( &uc, 0, sizeof( uc ) ); uc.forwardmove = 127;
				if ( p->stats[STAT_RS_BREAK] > 0 ) {
					p->stats[STAT_RS_BREAK] -= 25;
					if ( p->stats[STAT_RS_BREAK] <= 0 ) { p->stats[STAT_RS_BREAK] = 0; p->stats[STAT_RS_FLAGS] &= ~RS_FLAG_BROKEN; p->stats[STAT_RS_POSTURE] = 0; }
				}
				botFrame( def, &uc, 25 );
				if ( p->stats[STAT_RS_BREAK] > 0 && p->stats[STAT_RS_GUARD] > 0 ) p->stats[STAT_RS_GUARD] = -1;
				on = RS_IsGuarding( p );
				if ( on && !wasGuard ) { if ( since < rsParams.rs_pbMashLock ) p->stats[STAT_RS_FLAGS] |= RS_FLAG_MASHLOCK; else p->stats[STAT_RS_FLAGS] &= ~RS_FLAG_MASHLOCK; renew++; }
				wasGuard = on;
				if ( uc.buttons & BUTTON_WALKING ) p->stats[STAT_RS_FLAGS] |= RS_FLAG_HEAVY; else p->stats[STAT_RS_FLAGS] &= ~RS_FLAG_HEAVY;
				if ( !on ) p->origin[1] -= uc.rightmove / 127.0f * 250.0f * 0.025f;
				p->saberBlocked = BLOCKED_NONE;
				for ( i = 100; i < 140; i++ ) {
					gentity_t *m = &g_entities[i];
					if ( !m->inuse ) continue;
					m->r.currentOrigin[0] -= gun[g].speed * 0.025f;
					if ( m->r.currentOrigin[0] > 15 ) continue;
					m->inuse = qfalse;
					if ( fabsf( m->r.currentOrigin[1] - p->origin[1] ) > 20 ) { r[4]++; continue; }
					if ( !RS_IsGuarding( p ) ) { r[1]++; continue; }
					r[2]++;
					if ( RS_GuardMs( p ) <= rsParams.rs_pbWindow && !( p->stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ) ) r[3]++;
					else if ( RS_GuardMs( p ) > ( ( p->stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY ) ? 3000 : 2000 ) ) r[5]++;
					RS_ShotBlocked( def, atk, m->damage, qtrue );
					if ( p->stats[STAT_RS_POSTURE] > maxP ) maxP = p->stats[STAT_RS_POSTURE];
				}
				RS_ClientThink( def );
				if ( RS_PostureBroken( p ) && !broken ) r[0]++;
				broken = RS_PostureBroken( p );
			}
			printf( "bots nivel %d x %-8s: %3d tiros | defendeu %3d (perfeitos %3d, no vermelho %3d) | desviou %3d | levou %3d | quebras %d | postura maxima %d\n",
				k, gun[g].name, total, r[2], r[3], r[5], r[4], r[1], r[0], maxP );
		}
		for ( g = 0; g < 3; g++ ) {
			CHECK( res[g][3][0] == 0 && res[g][4][0] == 0, "%s: Mestre e Grão-Mestre não quebram", gun[g].name );
			CHECK( res[g][2][0] == 0, "%s: Cavaleiro para antes de quebrar", gun[g].name );
			CHECK( res[g][4][1] < res[g][1][1], "%s: Grão-Mestre leva menos que o Aprendiz (%d, %d)", gun[g].name, res[g][4][1], res[g][1][1] );
			CHECK( res[g][4][5] <= res[g][2][5], "%s: o Grão-Mestre evita o vermelho", gun[g].name );
		}
		CHECK( res[1][1][0] > 0, "o Aprendiz deixa quebrar" );
		{	/* casos especiais: um tiro parado no ar, chegando em ~200 ms */
			usercmd_t uc; int t, held; gentity_t *m = &g_entities[100];
#define SHOT_SETUP( lvl, post, wpn, foeX ) do { scene( -1, 0 ); RS_UpdateParams(); rsParams.rs_botSkill = lvl; RS_AIReset( 0 ); level.time += 100000; \
	def->inuse = atk->inuse = qtrue; def->health = atk->health = 100; def->client->ps.groundEntityNum = 0; atk->client->ps.saberMove = LS_NONE; atk->client->ps.weapon = WP_BLASTER; \
	def->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] = 3; def->client->ps.stats[STAT_RS_POSTURE] = post; def->client->ps.stats[STAT_RS_GUARD] = -5000; \
	VectorSet( atk->client->ps.origin, foeX, 0, 0 ); memset( m, 0, sizeof( *m ) ); m->inuse = qtrue; m->s.number = 100; m->s.eType = ET_MISSILE; m->s.weapon = wpn; \
	m->r.ownerNum = 1; m->damage = 20; m->s.pos.trType = TR_LINEAR; m->s.pos.trTime = level.time; VectorSet( m->s.pos.trDelta, -1000, 0, 0 ); VectorSet( m->r.currentOrigin, 450, 0, 8 ); level.num_entities = 140; } while ( 0 )
#define SHOT_RUN() do { for ( t = 0, held = 0; t < 700; t += 25 ) { level.time += 25; memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 ); \
	if ( RS_IsGuarding( &def->client->ps ) ) held++; if ( t < 430 ) m->r.currentOrigin[0] -= 25; else m->inuse = qfalse; } } while ( 0 )
			SHOT_SETUP( 4, 0, WP_BLASTER, 700 ); SHOT_RUN(); CHECK( held > 0, "tiro vindo: ergue a guarda (%d quadros)", held );
			SHOT_SETUP( 4, 0, WP_BLASTER, 700 ); rsParams.rs_botShots = 0; SHOT_RUN(); CHECK( held == 0, "rs_botShots 0: não defende (%d)", held );
			SHOT_SETUP( 4, 0, WP_ROCKET_LAUNCHER, 700 ); SHOT_RUN(); CHECK( held == 0, "foguete: não tenta aparar (%d)", held );
			SHOT_SETUP( 4, RS_PostureMax() * 80 / 100, WP_BLASTER, 700 ); SHOT_RUN(); CHECK( held == 0, "Postura alta: não defende (%d)", held );
			SHOT_SETUP( 2, RS_PostureMax() - 2, WP_BLASTER, 700 ); SHOT_RUN(); CHECK( held == 0, "um tiro quebraria: Cavaleiro não defende (%d)", held );
			SHOT_SETUP( 4, 0, WP_BLASTER, 700 ); VectorSet( m->s.pos.trDelta, 1000, 0, 0 ); SHOT_RUN(); CHECK( held == 0, "tiro indo embora: ignora (%d)", held );
			SHOT_SETUP( 4, 0, WP_BLASTER, 700 ); m->r.currentOrigin[1] = 90; SHOT_RUN(); CHECK( held == 0, "tiro que passa longe: ignora (%d)", held );
			SHOT_SETUP( 4, 0, WP_BLASTER, 700 ); m->r.ownerNum = 0; SHOT_RUN(); CHECK( held == 0, "o próprio tiro devolvido: ignora (%d)", held );
			memset( m, 0, sizeof( *m ) );
		}
		level.num_entities = 0; RS_UpdateParams();
	}

	/* ---------------- 1.3.2 ---------------- */
	RS_UpdateParams();
	{	/* Relâmpago: Defesa 3, guarda ou swingblock, de frente, com Força */
		static const struct { int def, guard, swing, behind, broken, force, on; qboolean want; const char *what; } c[] = {
			{ 3, 1000, 0, 0, 0, 100, 3, qtrue, "Defesa 3 na guarda" }, { 2, 1000, 0, 0, 0, 100, 3, qfalse, "Defesa 2" }, { 2, 1000, 0, 0, 0, 100, 2, qtrue, "Defesa 2 com rs_lightningBlock 2" },
			{ 3, -1, 0, 0, 0, 100, 3, qfalse, "sem guarda" }, { 3, -1, 1, 0, 0, 100, 3, qtrue, "swingblock" }, { 3, 1000, 0, 1, 0, 100, 3, qfalse, "pelas costas" },
			{ 3, 1000, 0, 0, 1, 100, 3, qfalse, "Postura quebrada" }, { 3, 1000, 0, 0, 0, 0, 3, qfalse, "sem Força" }, { 3, 6000, 0, 0, 0, 100, 3, qtrue, "guarda velha também segura" }, { 3, 1000, 0, 0, 0, 100, 0, qfalse, "desligado" } };
		int k, i, n;
		for ( k = 0; k < (int)ARRAY_LEN( c ); k++ ) {
			playerState_t *t;
			scene( c[k].guard, 0 ); t = &def->client->ps; rsParams.rs_lightningBlock = c[k].on; t->fd.forcePowerLevel[FP_SABER_DEFENSE] = c[k].def; t->fd.forcePower = c[k].force; t->groundEntityNum = 0;
			if ( c[k].swing ) t->stats[STAT_RS_FLAGS2] |= RS_FLAG2_SWINGBLOCK;
			if ( c[k].behind ) VectorSet( atk->client->ps.origin, -200, 0, 0 );
			if ( c[k].broken ) { t->stats[STAT_RS_FLAGS] |= RS_FLAG_BROKEN; t->stats[STAT_RS_BREAK] = 1000; }
			CHECK( RS_GuardStopsLightning( atk, def, 50, qfalse ) == c[k].want, "relâmpago, %s", c[k].what );
			CHECK( t->stats[STAT_RS_POSTURE] == 0, "não mexe na Postura" );
		}
		/* gasta 10 de Força por segundo, sem voltar; 100 acabam em 10 s, e aí o raio passa. Com Absorver, de graça */
		RS_UpdateParams(); scene( 1000, 0 ); def->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] = 3; def->client->ps.fd.forcePower = 100;
		for ( i = 0; i < 20; i++ ) { RS_GuardStopsLightning( atk, def, 50, qfalse ); level.time += 50; }
		CHECK( def->client->ps.fd.forcePower == 90 && def->client->ps.fd.forcePowerRegenDebounceTime > level.time, "1 s: %d de Força", def->client->ps.fd.forcePower );
		for ( n = 20; n < 400 && RS_GuardStopsLightning( atk, def, 50, qfalse ); n++ ) level.time += 50;
		CHECK( n == 200 && def->client->ps.fd.forcePower == 0, "acaba em %d ms", n * 50 );
		def->client->ps.fd.forcePower = 50; for ( i = 0; i < 40; i++ ) RS_GuardStopsLightning( atk, def, 50, qtrue ); CHECK( def->client->ps.fd.forcePower == 50, "Absorver ligado: não cobra" );
	}
	{	/* bots e o Relâmpago: do Cavaleiro em diante quase sempre seguram, com Defesa 3; nunca largam no meio */
		int lvl, d, k, t; usercmd_t uc;
		for ( lvl = 1; lvl <= 4; lvl++ ) for ( d = 2; d <= 3; d++ ) {
			int safe = 0, total = 0;
			for ( k = 0; k < 40; k++ ) {
				scene( -1, 0 ); RS_UpdateParams(); rsParams.rs_botSkill = lvl; RS_AIReset( 0 ); level.time += 100000 + k * 5000; level.num_entities = 2;
				def->inuse = atk->inuse = qtrue; def->health = atk->health = 100; def->client->ps.groundEntityNum = 0; def->client->ps.fd.forcePower = 100; def->client->ps.fd.forcePowerLevel[FP_SABER_DEFENSE] = d;
				atk->client->ps.saberMove = LS_NONE; atk->client->ps.weapon = WP_MELEE; VectorSet( atk->client->ps.origin, 200, 0, 0 ); VectorSet( atk->client->ps.viewangles, 0, 180, 0 );
				atk->client->ps.fd.forcePowersActive = 1 << FP_LIGHTNING; atk->client->ps.fd.forcePowerLevel[FP_LIGHTNING] = 3;
				for ( t = 0; t < 2000; t += 25 ) { level.time += 25; memset( &uc, 0, sizeof( uc ) ); botFrame( def, &uc, 25 ); if ( t >= 700 ) { total++; if ( RS_GuardStopsLightning( atk, def, 25, qfalse ) ) safe++; } }
			}
			CHECK( d == 2 ? safe == 0 : safe * 100 >= total * ( lvl == 4 ? 95 : lvl == 3 ? 75 : lvl == 2 ? 55 : 35 ), "nível %d, Defesa %d: seguro em %d%% do tempo", lvl, d, safe * 100 / total );
		}
		level.num_entities = 0; RS_UpdateParams();
	}
	{	/* recuo com a Postura alta: contorna a parede; no canto, volta a lutar (relato do Dixxxie) */
		void *before = (void *)fakeImport.Trace; int k; usercmd_t uc;
		static const struct { float back, left, right; qboolean retreats; const char *what; } c[] = {
			{ 999, 999, 999, qtrue, "aberto" }, { 20, 999, 999, qtrue, "parede atrás" }, { 20, 20, 999, qtrue, "canto, livre de um lado" }, { 20, 999, 20, qtrue, "canto, livre do outro" }, { 20, 20, 20, qfalse, "encurralado" } };
		fakeImport.Trace = Room_Trace;
		for ( k = 0; k < (int)ARRAY_LEN( c ); k++ ) {
			int t; float x = 0, y = 0, moved = 0; int stuck = 0, attackOk = 0;
			scene( -1, RS_PostureMax() * 80 / 100 ); RS_UpdateParams(); rsParams.rs_botSkill = 3; rsParams.rs_botDuel = 0; RS_AIReset( 0 ); level.time += 200000 + k * 20000; level.num_entities = 1;
			def->inuse = qtrue; def->health = 100; def->client->ps.groundEntityNum = 0; VectorSet( def->client->ps.origin, 0, 0, 0 );
			room[0] = c[k].back; room[1] = c[k].left; room[2] = c[k].right;
			for ( t = 0; t < 3000; t += 25 ) {
				float fx, fy, l;
				level.time += 25; memset( &uc, 0, sizeof( uc ) ); uc.buttons = BUTTON_ATTACK; def->client->ps.stats[STAT_RS_POSTURE] = RS_PostureMax() * 80 / 100; botFrame( def, &uc, 25 );
				fx = uc.forwardmove; fy = -uc.rightmove; l = sqrtf( fx * fx + fy * fy ); if ( l > 0 ) { fx *= 6.0f / l; fy *= 6.0f / l; }	/* 240 por segundo */
				if ( x + fx < -c[k].back ) fx = -c[k].back - x;
				if ( y + fy > c[k].left ) fy = c[k].left - y;
				if ( y + fy < -c[k].right ) fy = -c[k].right - y;
				x += fx; y += fy; moved += sqrtf( fx * fx + fy * fy ); if ( l > 0 && fabsf( fx ) + fabsf( fy ) < 1.0f ) stuck++;
				VectorSet( def->client->ps.origin, x, y, 0 ); if ( uc.buttons & BUTTON_ATTACK ) attackOk++;
			}
			CHECK( c[k].retreats ? ( moved > 400 && stuck < 20 ) : attackOk > 60, "recuo, %s: andou %.0f, preso %d quadros, livre para atacar %d de 120", c[k].what, moved, stuck, attackOk );
		}
		fakeImport.Trace = before; level.num_entities = 0; RS_UpdateParams();
	}
	{	/* golpes na mesma direção: 15, 12, 9, 6; pesada 7, 6, 4, 3; ruim na mesma proporção */
		static const int want[4][5] = { { 15, 12, 9, 6, 6 }, { 7, 6, 4, 3, 3 }, { 40, 32, 24, 16, 16 }, { 20, 16, 12, 8, 8 } };
		int m, i;
		for ( m = 0; m < 4; m++ ) {
			scene( m >= 2 ? 3500 : 1000, 0 ); atk->client->ps.commandTime = 60000;
			for ( i = 0; i < 8; i++ ) {
				level.time += 700; atk->client->ps.commandTime += 700; atk->client->ps.stats[STAT_RS_SWING] = 300; atk->client->ps.saberBlocked = 0;
				if ( i == 5 ) atk->client->ps.saberMove = LS_A_R2L;		/* mudou a direção */
				if ( i == 7 ) { level.time += 3100; atk->client->ps.commandTime += 3100; }	/* 3 s sem golpear */
				def->client->ps.stats[STAT_RS_POSTURE] = 0; def->client->ps.stats[STAT_RS_GUARD] = m >= 2 ? 3501 : 1001;
				def->client->ps.stats[STAT_RS_FLAGS] = ( m & 1 ) ? RS_FLAG_HEAVY : 0;
				hit( 60, qfalse, NULL );
				CHECK( def->client->ps.stats[STAT_RS_POSTURE] == ( i < 5 ? want[m][i] : i == 6 ? want[m][1] : want[m][0] ), "modo %d, golpe %d: %d", m, i, def->client->ps.stats[STAT_RS_POSTURE] );
			}
		}
		/* o perfeito não muda */
		scene( 1000, 0 ); atk->client->ps.commandTime = 60000;
		for ( i = 0; i < 4; i++ ) { level.time += 700; atk->client->ps.commandTime += 700; atk->client->ps.stats[STAT_RS_SWING] = 300; atk->client->ps.saberMove = LS_A_TL2BR; atk->client->ps.saberBlocked = 0; atk->client->ps.stats[STAT_RS_POSTURE] = def->client->ps.stats[STAT_RS_POSTURE] = 0; def->client->ps.stats[STAT_RS_GUARD] = 51; hit( 60, qfalse, NULL ); }
		CHECK( atk->client->ps.stats[STAT_RS_POSTURE] == 20 && def->client->ps.stats[STAT_RS_POSTURE] == 3, "perfeito na 4a repetição: 20 e 3 (%d e %d)", atk->client->ps.stats[STAT_RS_POSTURE], def->client->ps.stats[STAT_RS_POSTURE] );
	}
	{	/* golpe depois da finta: +5 no primeiro, até 1 s, menos no perfeito */
		static const struct { int wait, guard, want; } c[] = { { 500, 1000, 20 }, { 1200, 1000, 15 }, { 500, 50, 3 } };
		int k;
		for ( k = 0; k < 3; k++ ) {
			scene( c[k].guard, 0 ); atk->client->ps.commandTime = 60000; atk->client->ps.saberMove = LS_READY; atk->client->rs.lastThink = level.time;
			atk->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_FEINTED; RS_ClientThink( atk );
			level.time += c[k].wait; atk->client->ps.commandTime += c[k].wait; atk->client->ps.saberMove = LS_A_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1; RS_ClientThink( atk );
			level.time += 200; atk->client->ps.commandTime += 200; atk->client->ps.stats[STAT_RS_SWING] = 201; RS_ClientThink( atk );
			hit( 60, qfalse, NULL );
			CHECK( def->client->ps.stats[STAT_RS_POSTURE] == c[k].want, "finta e golpe %d ms depois: %d (veio %d)", c[k].wait, c[k].want, def->client->ps.stats[STAT_RS_POSTURE] );
			if ( k ) continue;
			level.time += 700; atk->client->ps.commandTime += 700; atk->client->ps.saberMove = LS_A_R2L; atk->client->ps.stats[STAT_RS_SWING] = 1; RS_ClientThink( atk );
			level.time += 200; atk->client->ps.commandTime += 200; atk->client->ps.stats[STAT_RS_SWING] = 201; def->client->ps.stats[STAT_RS_POSTURE] = 0; def->client->ps.stats[STAT_RS_GUARD] = 1001; hit( 60, qfalse, NULL );
			CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 15, "o segundo golpe não ganha (%d)", def->client->ps.stats[STAT_RS_POSTURE] );
		}
	}
	/* a guarda que defendeu fica marcada; a do bloqueio ruim, não; o resto do mesmo golpe não marca de novo */
	scene( 50, 0 ); atk->client->ps.commandTime = 60000; atk->client->ps.stats[STAT_RS_SWING] = 200; hit( 60, qfalse, NULL );
	CHECK( RS_MemoGet( &def->client->ps, RS_MEMO_DEFENDED ), "perfeito: livre" );
	RS_MemoSet( &def->client->ps, RS_MEMO_DEFENDED, 0 ); def->client->ps.stats[STAT_RS_GUARD] = 1; hit( 60, qfalse, NULL );
	CHECK( !RS_MemoGet( &def->client->ps, RS_MEMO_DEFENDED ), "o resto do mesmo golpe não é defesa nova" );
	scene( 1000, 0 ); hit( 60, qfalse, NULL ); CHECK( RS_MemoGet( &def->client->ps, RS_MEMO_DEFENDED ), "normal: livre" );
	scene( 2500, 0 ); RS_MemoSet( &def->client->ps, RS_MEMO_DEFENDED, 1 ); hit( 60, qfalse, NULL ); CHECK( !RS_MemoGet( &def->client->ps, RS_MEMO_DEFENDED ), "ruim: punido" );
	scene( 1000, 0 ); RS_GuardStopsMelee( atk, def ); CHECK( !RS_MemoGet( &def->client->ps, RS_MEMO_DEFENDED ), "chute segurado não conta" );

	{	/* o chute: a tabela do plano */
		static const struct { const char *what; int move, brk, flags, posture, wantPosture; qboolean falls, breaks; } c[] = {
			{ "sem guarda", LS_READY, 0, 0, 20, 25, qfalse, qfalse },
			{ "depois do perfeito", LS_V1_BR, 0, 0, 20, 35, qtrue, qfalse },
			{ "abertura de especial", LS_READY, 500, RS_FLAG_EXPOSED, 20, 25, qtrue, qfalse },
			{ "Postura 80", LS_READY, 0, 0, 80, 85, qtrue, qfalse },
			{ "Postura 79", LS_READY, 0, 0, 74, 79, qfalse, qfalse },
			{ "já quebrada", LS_READY, 2000, RS_FLAG_BROKEN, 100, 100, qtrue, qfalse },
			{ "perfeito enche a barra", LS_V1_BR, 0, 0, 85, 100, qfalse, qtrue },
			{ "comum enche a barra", LS_READY, 0, 0, 96, 100, qfalse, qtrue },
		};
		static const vec3_t d = { 1, 0, 0 };
		int k;
		for ( k = 0; k < (int)ARRAY_LEN( c ); k++ ) {
			playerState_t *t;
			gentity_t *ev;
			scene( -1, c[k].posture ); def->health = 100; t = &def->client->ps; t->saberMove = c[k].move; t->weaponTime = c[k].move == LS_V1_BR ? 900 : 0;
			t->stats[STAT_RS_BREAK] = c[k].brk; t->stats[STAT_RS_FLAGS] = c[k].flags; atk->client->rs.counterUntil = level.time + 500;
			CHECK( RS_KickHit( atk, def, d, qfalse ), "%s: tratado", c[k].what );
			CHECK( t->stats[STAT_RS_POSTURE] == c[k].wantPosture, "%s: Postura %d (veio %d)", c[k].what, c[k].wantPosture, t->stats[STAT_RS_POSTURE] );
			CHECK( ( t->forceHandExtend == HANDEXTEND_KNOCKDOWN ) == c[k].falls, "%s: %s", c[k].what, c[k].falls ? "cai" : "não cai" );
			CHECK( RS_PostureBroken( t ) == ( c[k].breaks || ( c[k].flags & RS_FLAG_BROKEN ) ), "%s: quebra", c[k].what );
			CHECK( atk->client->rs.counterUntil == 0, "%s: o chute gasta o contra-ataque", c[k].what );
			CHECK( t->velocity[2] == 0, "%s: ninguém sobe", c[k].what );
			if ( !c[k].falls && !c[k].breaks ) CHECK( t->velocity[0] == 40, "%s: empurrão leve (%.0f)", c[k].what, t->velocity[0] );
			ev = findEv( RS_EV_KICK ); CHECK( ev && ( ( ev->s.constantLight & RS_EVF_FELL ) != 0 ) == c[k].falls, "%s: aviso", c[k].what );
		}
		/* quem já está no chão não cai de novo; levantar rolando não soma; desligado, regra do JKA */
		scene( -1, 85 ); def->health = 100; def->client->ps.legsAnim = BOTH_KNOCKDOWN1; RS_KickHit( atk, def, d, qfalse ); CHECK( def->client->ps.forceHandExtend == 0 && def->client->ps.stats[STAT_RS_POSTURE] == 90, "caído: não cai de novo" );
		scene( -1, 20 ); def->health = 100; RS_KickHit( atk, def, d, qtrue ); CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 20, "o chute de quem levanta não soma" );
		rsParams.rs_kick = 0; CHECK( !RS_KickHit( atk, def, d, qfalse ), "rs_kick 0" ); RS_UpdateParams();
		/* rolar: 400 ms, só com uma direção */
		scene( -1, 80 ); def->health = 100; def->r.svFlags = 0; RS_KickHit( atk, def, d, qfalse );
		def->client->pers.cmd.rightmove = 127; level.time += 390; CHECK( !RS_KickRollReady( def ), "390 ms: ainda não rola" );
		level.time += 10; CHECK( RS_KickRollReady( def ), "400 ms: rola" );
		def->client->pers.cmd.rightmove = 0; CHECK( !RS_KickRollReady( def ), "sem direção: fica caído" );
		scene( -1, 0 ); def->health = 100; def->client->pers.cmd.rightmove = 127; def->client->ps.forceHandExtend = HANDEXTEND_KNOCKDOWN; CHECK( !RS_KickRollReady( def ), "outras quedas: como antes" );
	}
	{	/* sair da quebra: 1 s e começa a cair 15 por segundo, com qualquer vida, correndo ou golpeando; atacado, trava por 3 s */
		playerState_t *t = &def->client->ps;
		int i, k, before;
		#define RUN( ms ) for ( i = 0; i < ( ms ) / 50; i++ ) { level.time += 50; RS_ClientThink( def ); }
		#define LEAVE_BREAK() { scene( -1, 100 ); def->health = 100; t->stats[STAT_HEALTH] = t->stats[STAT_MAX_HEALTH] = 100; t->stats[STAT_RS_SWING] = 0; t->groundEntityNum = 0; VectorClear( t->velocity ); \
			def->client->rs.breakWait = 0; def->client->rs.decayMilli = 0; t->stats[STAT_RS_BREAK] = 3000; t->stats[STAT_RS_FLAGS] = RS_FLAG_BROKEN; RS_ClientThink( def ); RUN( 3000 ); t->stats[STAT_RS_BREAK] = 0; t->stats[STAT_RS_FLAGS] = 0; }
		LEAVE_BREAK(); CHECK( t->stats[STAT_RS_POSTURE] == 100, "não cai durante a quebra (%d)", t->stats[STAT_RS_POSTURE] );
		RUN( 900 ); CHECK( t->stats[STAT_RS_POSTURE] == 100, "0,9 s: ainda cheia (%d)", t->stats[STAT_RS_POSTURE] );
		RUN( 2100 ); CHECK( abs( 70 - t->stats[STAT_RS_POSTURE] ) <= 1, "3 s: 2 s de queda, 30 pontos (%d)", t->stats[STAT_RS_POSTURE] );
		/* ferido e correndo: o mesmo ritmo; com rs_breakDecayFull 0, a vida e a corrida atrasam */
		for ( k = 0; k < 2; k++ ) {
			LEAVE_BREAK(); rsParams.rs_breakDecayFull = !k; t->stats[STAT_HEALTH] = def->health = 34; t->velocity[0] = 250; RUN( 3000 );
			CHECK( abs( ( k ? 92 : 70 ) - t->stats[STAT_RS_POSTURE] ) <= 1, "vida 34, correndo, rs_breakDecayFull %d: %d", !k, t->stats[STAT_RS_POSTURE] );
		}
		rsParams.rs_breakDecayFull = 1;
		/* golpear não trava, mas a queda cai pela metade */
		LEAVE_BREAK();
		for ( i = 0; i < 60; i++ ) { level.time += 50; t->stats[STAT_RS_SWING] = 1 + i * 50; RS_ClientThink( def ); } t->stats[STAT_RS_SWING] = 0;
		CHECK( abs( 85 - t->stats[STAT_RS_POSTURE] ) <= 1, "3 s golpeando: 15 pontos, a metade (%d)", t->stats[STAT_RS_POSTURE] );
		/* atacado: fica no valor em que estava, 3 s; cada ataque recomeça; depois segue a 15 por segundo */
		for ( k = 0; k < 2; k++ ) {
			LEAVE_BREAK(); RUN( k ? 500 : 3000 ); before = t->stats[STAT_RS_POSTURE]; RS_NoteAttacked( def );
			RUN( 2900 ); CHECK( t->stats[STAT_RS_POSTURE] == before, "atacado: fica em %d (%d)", before, t->stats[STAT_RS_POSTURE] );
			RS_NoteAttacked( def ); RUN( 2900 ); CHECK( t->stats[STAT_RS_POSTURE] == before, "de novo: fica em %d (%d)", before, t->stats[STAT_RS_POSTURE] );
			RUN( 2100 ); CHECK( abs( before - 30 - t->stats[STAT_RS_POSTURE] ) <= 1, "largado: volta a cair 15 por segundo (%d -> %d)", before, t->stats[STAT_RS_POSTURE] );
		}
		/* golpe de verdade, sem guarda e no perfeito */
		for ( k = 0; k < 2; k++ ) {
			LEAVE_BREAK(); RUN( 3000 ); before = t->stats[STAT_RS_POSTURE]; t->stats[STAT_RS_GUARD] = k ? 1 + 50 : -5000; hit( 20, qfalse, NULL );
			CHECK( def->client->rs.breakWait == 2 && def->client->rs.lastGain == level.time && t->stats[STAT_RS_POSTURE] == before + ( k ? 3 : 0 ), "golpe %s: trava em %d (%d)", k ? "no perfeito" : "no corpo", before, t->stats[STAT_RS_POSTURE] );
		}
		/* golpe próprio defendido: a barra de quem atacou, saído de uma quebra, trava também; no corpo de quem não defende, não */
		for ( k = 0; k < 4; k++ ) {
			static const struct { int guard, blocked; qboolean locks; } b[] = { { 500, 1, qtrue }, { 5000, 1, qtrue }, { -5000, 1, qfalse }, { 500, 0, qfalse } };
			LEAVE_BREAK(); RUN( 3000 ); scene( b[k].guard, 0 ); rsParams.rs_breakBlocked = b[k].blocked;
			atk->client->rs.breakWait = 1; atk->client->rs.lastGain = level.time - 5000; atk->client->ps.stats[STAT_RS_POSTURE] = 60;
			hit( 20, qfalse, NULL );
			CHECK( ( atk->client->rs.breakWait == 2 && atk->client->rs.lastGain == level.time ) == b[k].locks && atk->client->ps.stats[STAT_RS_POSTURE] == 60, "golpe defendido, caso %d: trava %d, Postura %d", k, atk->client->rs.breakWait == 2, atk->client->ps.stats[STAT_RS_POSTURE] );
			atk->client->rs.breakWait = 0; atk->client->ps.stats[STAT_RS_POSTURE] = 0;
		}
		rsParams.rs_breakBlocked = 1;
		/* esvaziou: a próxima barra cai na velocidade comum, e ser atacado não trava mais nada */
		LEAVE_BREAK(); RUN( 16000 ); CHECK( t->stats[STAT_RS_POSTURE] == 0, "esvazia (%d)", t->stats[STAT_RS_POSTURE] );
		RS_AddPosture( t, 50 ); RUN( 13000 ); CHECK( abs( 20 - t->stats[STAT_RS_POSTURE] ) <= 1, "barra nova: 3 por segundo (%d)", t->stats[STAT_RS_POSTURE] );
		before = t->stats[STAT_RS_POSTURE]; RS_NoteAttacked( def ); RUN( 2000 ); CHECK( t->stats[STAT_RS_POSTURE] < before, "fora da quebra, golpe no corpo não trava" );
	}
	{	/* o perfeito num tiro também não quebra; o normal quebra */
		static const struct { int posture, guard, safe; qboolean breaks; } c[] = { { 100, 50, 1, qfalse }, { 99, 50, 1, qfalse }, { 85, 50, 1, qfalse }, { 100, 50, 0, qtrue }, { 100, 1000, 1, qtrue } };
		int k;
		for ( k = 0; k < (int)ARRAY_LEN( c ); k++ ) {
			scene( c[k].guard, c[k].posture ); rsParams.rs_pbSafe = c[k].safe; level.time += 5000; RS_ShotBlocked( def, atk, 20, qfalse );
			CHECK( RS_PostureBroken( &def->client->ps ) == c[k].breaks, "tiro, Postura %d, guarda %d ms: %d", c[k].posture, c[k].guard, def->client->ps.stats[STAT_RS_POSTURE] );
		}
		RS_UpdateParams();
	}
	{	/* o perfeito não quebra quem o faz; o normal quebra */
		static const struct { int posture, guard, safe, want; qboolean breaks; } c[] = { { 100, 50, 1, 100, qfalse }, { 98, 50, 1, 99, qfalse }, { 90, 50, 1, 93, qfalse }, { 98, 50, 0, 100, qtrue }, { 100, 1000, 1, 100, qtrue }, { 84, 1000, 1, 99, qfalse } };
		int k;
		for ( k = 0; k < (int)ARRAY_LEN( c ); k++ ) {
			scene( c[k].guard, c[k].posture ); rsParams.rs_pbSafe = c[k].safe; hit( 60, qfalse, NULL );
			CHECK( def->client->ps.stats[STAT_RS_POSTURE] == c[k].want && RS_PostureBroken( &def->client->ps ) == c[k].breaks, "Postura %d, guarda %d ms: %d", c[k].posture, c[k].guard, def->client->ps.stats[STAT_RS_POSTURE] );
		}
		RS_UpdateParams();
	}
	{	/* bots: o chute depois do perfeito e o limite das fintas */
		int k, n, kicks;
		usercmd_t uc;
		level.num_entities = 2;
		for ( k = 1; k <= 4; k++ ) {
			rsParams.rs_botSkill = k; kicks = 0;
			for ( n = 0; n < 200; n++ ) {
				scene( 60, 0 ); def->inuse = atk->inuse = qtrue; def->health = atk->health = 100; RS_AIReset( 0 ); botEnemyStub = atk;
				VectorSet( atk->client->ps.viewangles, 0, 180, 0 );
				atk->client->ps.saberMove = LS_READY; memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc );
				atk->client->ps.saberMove = LS_A_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 440; memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc );
				level.time += 25; memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc );
				atk->client->ps.saberMove = LS_V1_BR; atk->client->ps.weaponTime = 1200; atk->client->ps.stats[STAT_RS_SWING] = 0; def->client->rs.counterUntil = level.time + 600;
				memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc );
				if ( uc.buttons & BUTTON_RS_KICK ) { kicks++; CHECK( uc.forwardmove > 0 && !uc.rightmove && !( uc.buttons & ( BUTTON_ATTACK | BUTTON_RS_BLOCK ) ), "chute limpo, para a frente" ); }
			}
			printf( "bots nivel %d: chute depois do perfeito em %d de 200\n", k, kicks );
			CHECK( k == 1 ? kicks == 0 : ( kicks > 20 && kicks < 160 ), "nível %d: escolhe entre golpe e chute (%d)", k, kicks );
		}
		level.num_entities = 0; botEnemyStub = NULL; RS_UpdateParams();
	}

	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
