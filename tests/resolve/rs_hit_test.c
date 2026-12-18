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

level_locals_t	level;
gentity_t		g_entities[MAX_GENTITIES];
gameImport_t	*trap = NULL;
static float botSkillStub = 3.0f;
float RS_BotSkillOf( int clientNum ) { (void)clientNum; return botSkillStub; }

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
	CHECK( atk->client->ps.saberAttackWound == level.time + 300, "mesmo golpe espera 300 ms" );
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
	level.time += 400; atk->client->ps.stats[STAT_RS_SWING] = 520; evCount = 0;
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NORMAL && dmg == 0 && def->client->ps.stats[STAT_RS_POSTURE] == 15 && evCount == 0, "mesmo golpe: defendido de graça (postura %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	atk->client->ps.stats[STAT_RS_SWING] = 1;	/* golpe novo */
	r = hit( 60, qfalse, &dmg );
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 30, "golpe novo: cobra de novo (%d)", def->client->ps.stats[STAT_RS_POSTURE] );
	atk->client->ps.stats[STAT_RS_SWING] = 900;
	def->client->ps.stats[STAT_RS_GUARD] = -50;	/* soltou a guarda */
	r = hit( 60, qfalse, &dmg );
	CHECK( r == RS_BLOCK_NONE && dmg == 60, "sem a guarda, o mesmo golpe acerta" );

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
	CHECK( r == RS_BLOCK_POOR && dmg == 30, "ruim: metade do dano (veio %d)", dmg );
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
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 100 && def->client->ps.stats[STAT_RS_BREAK] == 3000 && RS_PostureBroken( &def->client->ps ),
		"barra cheia e 3000 ms de quebra (%d, %d)", def->client->ps.stats[STAT_RS_POSTURE], def->client->ps.stats[STAT_RS_BREAK] );
	CHECK( def->client->ps.forceHandExtend != HANDEXTEND_KNOCKDOWN && disarmCalls == 0, "modo 0: nem queda nem desarme" );
	CHECK( parryCalls == 0, "quem quebrou não apara" );
	CHECK( !RS_IsGuarding( &def->client->ps ) && def->client->ps.stats[STAT_RS_GUARD] < 0, "a guarda cai" );
	CHECK( def->client->ps.weaponTime >= 3000, "não ataca a quebra toda" );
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
	CHECK( def->client->ps.forceHandExtend == HANDEXTEND_KNOCKDOWN && def->client->ps.forceHandExtendTime == level.time + 1500, "modo 2: queda como o Empurrão nível 3" );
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
	scene( 100, 50 );
	CHECK( hit( 1, qfalse, NULL ) == -1, "toque parado (dano 1) fica com o JKA" );
	rsParams.rs_enable = 0;
	CHECK( hit( 60, qfalse, NULL ) == -1, "rs_enable 0 fica com o JKA" );
	RS_UpdateParams();

	/* rs_debug */
	rs_debug.integer = 1;
	scene( 112, 50 );
	lastPrint[0] = 0;
	hit( 60, qfalse, NULL );
	CHECK( strstr( lastPrint, "PERFEITO" ) && strstr( lastPrint, "112 ms" ) && strstr( lastPrint, "atraso 400 ms" ) && strstr( lastPrint, "postura 0 -> 20" ),
		"rs_debug mostra resultado, tempo e postura: %s", lastPrint );
	scene( 50, 50 ); def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_MASHLOCK;
	hit( 60, qfalse, NULL );
	CHECK( strstr( lastPrint, "anti-spam" ) != NULL, "rs_debug explica o anti-spam: %s", lastPrint );
	printf( "exemplo de rs_debug: %s", lastPrint );
	scene( 1000, 95 );
	hit( 60, qfalse, NULL );
	CHECK( strstr( lastPrint, "POSTURA QUEBRADA" ) != NULL, "rs_debug avisa a quebra: %s", lastPrint );
	rs_debug.integer = 0;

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
	CHECK( r == RS_BLOCK_POOR && dmg == 15 && def->client->ps.stats[STAT_RS_POSTURE] == 70, "pesada: ruim passa 25%% e enche 20 (dano %d, postura %d)", dmg, def->client->ps.stats[STAT_RS_POSTURE] );
	scene( 100, 50 );
	def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_HEAVY;
	CHECK( hit( 60, qfalse, NULL ) == RS_BLOCK_PERFECT && atk->client->ps.stats[STAT_RS_POSTURE] == 20, "pesada não muda a janela do perfeito nem o +20 do atacante" );
	scene( 2500, 50 );
	CHECK( hit( 60, qfalse, NULL ) == RS_BLOCK_POOR, "sem a pesada, 2,5 s é ruim" );

	/* a barra esvazia com o tempo (RS_ClientThink), depois de 2 s sem subir */
	scene( -1, 50 );
	level.time = 20000;
	RS_ClientThink( def );		/* primeiro quadro: marca o relógio */
	{
		int i;
		for ( i = 0; i < 39; i++ ) { level.time += 50; RS_ClientThink( def ); }	/* 1,95 s */
	}
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] == 50, "nos 2 primeiros segundos depois de subir não cai (veio %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	{
		int i;
		for ( i = 0; i < 41; i++ ) { level.time += 50; RS_ClientThink( def ); }	/* chega aos 4 s: 2 s caindo */
	}
	CHECK( def->client->ps.stats[STAT_RS_POSTURE] >= 43 && def->client->ps.stats[STAT_RS_POSTURE] <= 45, "parado: cai 3 por segundo (veio %d)", def->client->ps.stats[STAT_RS_POSTURE] );
	{
		int before = def->client->ps.stats[STAT_RS_POSTURE], i;
		def->client->ps.stats[STAT_RS_GUARD] = 1;
		def->client->ps.stats[STAT_RS_FLAGS] |= RS_FLAG_HEAVY;
		for ( i = 0; i < 40; i++ ) { level.time += 50; RS_ClientThink( def ); }
		CHECK( before - def->client->ps.stats[STAT_RS_POSTURE] >= 8 && before - def->client->ps.stats[STAT_RS_POSTURE] <= 10,
			"guarda pesada: cai 4,5 por segundo (%d -> %d em 2 s)", before, def->client->ps.stats[STAT_RS_POSTURE] );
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
		blade->length = 40.0f;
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
		int			skills[3] = { 1, 2, 3 }, k;

		for ( k = 0; k < 3; k++ ) {
			char skillStr[4];
			rsParams.rs_botSkill = skills[k];
			rsParams.rs_botEarlyChance = 0;
			perfect = sum = 0; minG = 99999; maxG = -99999;
			for ( trial = 0; trial < 300; trial++ ) {
				scene( -1, 0 );
				level.num_entities = 2;
				def->inuse = atk->inuse = qtrue; def->health = atk->health = 100;
				VectorSet( atk->client->ps.viewangles, 0, 180, 0 );
				atk->client->ps.fd.saberAnimLevel = SS_MEDIUM;	/* tabela: 450 ms até o contato */
				atk->client->ps.saberMove = LS_A_TL2BR;
				atk->client->ps.stats[STAT_RS_SWING] = 1;
				RS_AIReset( 0 );
				pressT = releaseT = -1;
				for ( t = 0; t <= 1200; t += 25 ) {
					memset( &uc, 0, sizeof( uc ) );
					uc.buttons = BUTTON_ATTACK;
					RS_AIUserCmd( def, &uc );
					if ( pressT < 0 && ( uc.buttons & BUTTON_RS_BLOCK ) ) pressT = t;
					if ( pressT >= 0 && releaseT < 0 && !( uc.buttons & BUTTON_RS_BLOCK ) ) releaseT = t;
					if ( t < 450 && ( uc.buttons & BUTTON_ATTACK ) ) { CHECK( 0, "nível %d: atacou enquanto esperava para defender (t %d)", skills[k], t ); break; }
					level.time += 25;
					atk->client->ps.stats[STAT_RS_SWING] += 25;
				}
				if ( pressT < 0 ) { CHECK( 0, "nível %d: não apertou o bloqueio", skills[k] ); continue; }
				{
					int g = 449 - pressT;	/* guarda no contato (o golpe chega em 449 ms do relógio dele) */
					sum += g;
					if ( g <= 150 ) perfect++;
					if ( g < minG ) minG = g;
					if ( g > maxG ) maxG = g;
				}
				if ( trial == 0 )
					CHECK( releaseT > 449 && releaseT <= 449 + 300 + 50, "nível %d: solta logo depois do golpe (solta em %d ms)", skills[k], releaseT );
			}
			printf( "bots nivel %d: guarda no contato %d a %d ms (media %d), perfeito em %d de 300\n", skills[k], minG, maxG, sum / 300, perfect );
			CHECK( minG > 0, "nível %d: nunca aperta tarde (mínimo %d)", skills[k], minG );
			if ( skills[k] == 1 ) CHECK( perfect < 60 && sum / 300 > 300, "Aprendiz quase nunca faz perfeito (%d de 300, média %d)", perfect, sum / 300 );
			if ( skills[k] == 2 ) CHECK( perfect > 30 && perfect < 250, "Cavaleiro mistura normal e perfeito (%d de 300)", perfect );
			if ( skills[k] == 3 ) CHECK( perfect > 180, "Mestre faz perfeito com frequência (%d de 300)", perfect );
			Com_sprintf( skillStr, sizeof( skillStr ), "%d", skills[k] );
		}

		/* nível pelo /addbot quando rs_botSkill 0; NPC pela Defesa de sabre */
		rsParams.rs_botSkill = 0;
		rs_debug.integer = 2;
		{
			float addbot[3] = { 2.0f, 3.0f, 5.0f };
			const char *want[3] = { "nivel 1", "nivel 2", "nivel 3" };
			for ( k = 0; k < 3; k++ ) {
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
		rsParams.rs_botEarlyChance = 1;
		atk->client->ps.saberMove = LS_A_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1;
		RS_AIReset( 0 );
		pressT = releaseT = -1;
		for ( t = 0; t <= 3500; t += 25 ) {
			memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc );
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
		for ( t = 0; t < 500; t += 25 ) { memset( &uc, 0, sizeof( uc ) ); RS_AIUserCmd( def, &uc ); level.time += 25; atk->client->ps.stats[STAT_RS_SWING] += 25; }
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
			atk->client->rs.blockedSwing = 0;
			def->client->ps.stats[STAT_RS_GUARD] = 1001; def->client->ps.stats[STAT_RS_POSTURE] = 0;
			level.time += 2000;
			hit( 60, qfalse, NULL );
		}
		rs_debug.integer = 2; rsParams.rs_botSkill = 3;
		atk->client->ps.saberMove = LS_A_TL2BR; atk->client->ps.stats[STAT_RS_SWING] = 1;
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

	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
