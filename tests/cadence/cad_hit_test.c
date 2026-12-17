/*
CADENCE — teste de CAD_SaberHit (cad_main.c): o que acontece com o
defensor e o atacante em cada resultado, com o código real do servidor e
um motor falso.

Confere dano que passa, stamina dos dois, guarda quebrada, rebote e
atraso do atacante, animação de aparar, arco frontal, golpes especiais,
anti-spam, condições que derrubam a guarda e a espera entre resoluções.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "game/g_local.h"
#include "game/cad_block.h"

level_locals_t	level;
gentity_t		g_entities[MAX_GENTITIES];
gameImport_t	*trap = NULL;

static gameImport_t fakeImport;
static int failures = 0, checks = 0;
#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

/* --- motor falso e funções do jogo base que CAD_SaberHit usa -------------- */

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
void WP_SaberBlockNonRandom( gentity_t *self, vec3_t hitloc, qboolean missileBlock ) { (void)hitloc; (void)missileBlock; parryCalls++; self->client->ps.saberBlocked = BLOCKED_TOP; }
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

static void scene( int guardMs, int defStamina ) {
	memset( clients, 0, sizeof( clients ) );
	def = &g_entities[0]; atk = &g_entities[1];
	memset( def, 0, sizeof( *def ) ); memset( atk, 0, sizeof( *atk ) );
	def->client = &clients[0]; atk->client = &clients[1];
	def->s.number = 0; atk->s.number = 1;
	def->r.svFlags = atk->r.svFlags = SVF_BOT;	/* sem humanos: cad_debug vai para o console */
	Q_strncpyz( def->client->pers.netname, "Defensor", sizeof( def->client->pers.netname ) );
	Q_strncpyz( atk->client->pers.netname, "Atacante", sizeof( atk->client->pers.netname ) );

	def->client->ps.weapon = atk->client->ps.weapon = WP_SABER;
	def->client->ps.saberEntityNum = atk->client->ps.saberEntityNum = 5;
	def->client->ps.saberMove = LS_READY;
	atk->client->ps.saberMove = LS_A_TL2BR;
	VectorSet( def->client->ps.origin, 0, 0, 0 );
	VectorSet( def->client->ps.viewangles, 0, 0, 0 );	/* olhando +X */
	VectorSet( atk->client->ps.origin, 40, 0, 0 );		/* à frente */

	def->client->ps.stats[STAT_CAD_STAMINA] = defStamina;
	atk->client->ps.stats[STAT_CAD_STAMINA] = 100;
	def->client->ps.stats[STAT_CAD_GUARD] = guardMs >= 0 ? guardMs + 1 : -5000;
	parryCalls = 0;
	disarmCalls = 0;
	disarmWorks = qtrue;
	level.time = 10000;
}

static int hit( int baseDmg, qboolean unblockable, int *outDmg ) {
	int dmg = baseDmg;
	int r = CAD_SaberHit( atk, def, hitPoint, &dmg, unblockable );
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
	CAD_UpdateParams();

	/* perfeito */
	scene( 100, 50 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == CAD_BLOCK_PERFECT && dmg == 0, "perfeito sem dano (r %d, dano %d)", r, dmg );
	CHECK( def->client->ps.stats[STAT_CAD_STAMINA] == 70, "defensor +20 (veio %d)", def->client->ps.stats[STAT_CAD_STAMINA] );
	CHECK( atk->client->ps.stats[STAT_CAD_STAMINA] == 80, "atacante -20 (veio %d)", atk->client->ps.stats[STAT_CAD_STAMINA] );
	CHECK( atk->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN && atk->client->ps.saberMove == LS_V1_BR, "perfeito: atacante em desequilíbrio (cad_pbReaction 1)" );
	CHECK( atk->client->ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_STAGGER, "atacante recebe o atraso" );
	CHECK( parryCalls == 1, "defensor apara" );
	CHECK( atk->client->ps.saberAttackWound == level.time + 300, "mesmo golpe espera 300 ms" );

	/* perfeito com a reação curta do JKA */
	cadParams.cad_pbReaction = 0;
	scene( 100, 50 );
	hit( 60, qfalse, NULL );
	CHECK( atk->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE && atk->client->ps.saberMove == LS_A_TL2BR, "cad_pbReaction 0: quique curto" );
	CAD_UpdateParams();

	/* normal */
	scene( 1000, 50 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == CAD_BLOCK_NORMAL && dmg == 0, "normal sem dano" );
	CHECK( def->client->ps.stats[STAT_CAD_STAMINA] == 35 && atk->client->ps.stats[STAT_CAD_STAMINA] == 100, "normal: defensor -15, atacante igual" );
	CHECK( atk->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE && !( atk->client->ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_STAGGER ), "normal: quica sem atraso" );

	/* ruim */
	scene( 2500, 50 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == CAD_BLOCK_POOR && dmg == 30, "ruim: metade do dano (veio %d)", dmg );
	CHECK( def->client->ps.stats[STAT_CAD_STAMINA] == 10, "ruim: -40" );
	CHECK( atk->client->ps.saberBlocked == BLOCKED_NONE, "ruim: o golpe não quica" );
	CHECK( parryCalls == 1, "ruim: defensor ainda apara" );

	/* sem guarda */
	scene( -1, 50 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == CAD_BLOCK_NONE && dmg == 60, "sem guarda: dano inteiro" );
	CHECK( def->client->ps.stats[STAT_CAD_STAMINA] == 50 && parryCalls == 0, "sem guarda: nada muda no defensor" );
	CHECK( atk->client->ps.saberAttackWound == 0, "sem guarda: a espera é a do JKA" );

	/* guarda quebrada pelo custo */
	scene( 1000, 10 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == CAD_BLOCK_BROKEN && dmg == 60, "custo zera: dano inteiro" );
	CHECK( def->client->ps.stats[STAT_CAD_STAMINA] == 0 && def->client->ps.stats[STAT_CAD_BREAK] == 600, "stamina 0 e 600 ms de quebra" );
	CHECK( def->client->ps.stats[STAT_CAD_GUARD] < 0, "a guarda cai" );
	CHECK( !CAD_IsGuarding( &def->client->ps ), "não pode bloquear durante a quebra" );

	/* pelas costas */
	scene( 100, 50 );
	VectorSet( atk->client->ps.origin, -40, 0, 0 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == CAD_BLOCK_NONE && dmg == 60, "golpe pelas costas não é bloqueado" );
	VectorSet( atk->client->ps.origin, 0, 40, 0 );	/* exatamente de lado (90 graus) */
	r = hit( 60, qfalse, &dmg );
	CHECK( r == CAD_BLOCK_NONE, "de lado (fora dos 180 graus) não bloqueia" );
	VectorSet( atk->client->ps.origin, 10, 40, 0 );	/* lado, um pouco à frente */
	r = hit( 60, qfalse, &dmg );
	CHECK( r == CAD_BLOCK_PERFECT, "lado à frente bloqueia" );
	cadParams.cad_blockArc = 360;
	VectorSet( atk->client->ps.origin, -40, 0, 0 );
	scene( 100, 50 ); VectorSet( atk->client->ps.origin, -40, 0, 0 );
	r = hit( 60, qfalse, &dmg );
	CHECK( r == CAD_BLOCK_PERFECT, "cad_blockArc 360 bloqueia pelas costas" );
	CAD_UpdateParams();

	/* especiais: imbloqueáveis por padrão */
	scene( 100, 50 );
	atk->client->ps.saberMove = LS_A_LUNGE;
	r = hit( 90, qtrue, &dmg );
	CHECK( r == CAD_BLOCK_NONE && dmg == 90, "especial passa pela guarda (padrão)" );
	CHECK( def->client->ps.stats[STAT_CAD_STAMINA] == 50, "especial não mexe na stamina do defensor" );
	cadParams.cad_specialsBlockable = 1;
	scene( 100, 50 ); atk->client->ps.saberMove = LS_A_LUNGE;
	r = hit( 90, qtrue, &dmg );
	CHECK( r == CAD_BLOCK_PERFECT && dmg == 0, "cad_specialsBlockable 1: especial bloqueável" );
	CHECK( atk->client->ps.saberBlocked == BLOCKED_NONE, "especial não quica" );
	CHECK( atk->client->ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_STAGGER, "especial perfeito ainda atrasa" );
	CAD_UpdateParams();

	/* anti-spam */
	scene( 50, 50 );
	def->client->ps.stats[STAT_CAD_FLAGS] |= CAD_FLAG_MASHLOCK;
	r = hit( 60, qfalse, &dmg );
	CHECK( r == CAD_BLOCK_NORMAL, "anti-spam rebaixa o perfeito" );

	/* condições que derrubam a guarda */
	scene( 100, 50 ); def->client->ps.saberHolstered = 2;
	CHECK( hit( 60, qfalse, NULL ) == CAD_BLOCK_NONE, "sabre desligado" );
	scene( 100, 50 ); def->client->ps.legsAnim = BOTH_KNOCKDOWN1;
	CHECK( hit( 60, qfalse, NULL ) == CAD_BLOCK_NONE, "caído" );
	scene( 100, 50 ); def->client->ps.forceHandExtend = HANDEXTEND_FORCEPUSH;
	CHECK( hit( 60, qfalse, NULL ) == CAD_BLOCK_NONE, "usando a Força" );
	scene( 100, 50 ); def->client->ps.stats[STAT_CAD_BREAK] = 100;
	CHECK( hit( 60, qfalse, NULL ) == CAD_BLOCK_NONE, "guarda quebrada" );

	/* não é do mod resolver */
	scene( 100, 50 );
	CHECK( hit( 1, qfalse, NULL ) == -1, "toque parado (dano 1) fica com o JKA" );
	cadParams.cad_enable = 0;
	CHECK( hit( 60, qfalse, NULL ) == -1, "cad_enable 0 fica com o JKA" );
	CAD_UpdateParams();

	/* cad_debug */
	cad_debug.integer = 1;
	scene( 112, 50 );
	lastPrint[0] = 0;
	hit( 60, qfalse, NULL );
	CHECK( strstr( lastPrint, "PERFEITO" ) && strstr( lastPrint, "112 ms" ) && strstr( lastPrint, "atraso 400 ms" ), "cad_debug mostra resultado e tempo: %s", lastPrint );
	scene( 50, 50 ); def->client->ps.stats[STAT_CAD_FLAGS] |= CAD_FLAG_MASHLOCK;
	hit( 60, qfalse, NULL );
	CHECK( strstr( lastPrint, "anti-spam" ) != NULL, "cad_debug explica o anti-spam: %s", lastPrint );
	printf( "exemplo de cad_debug: %s", lastPrint );

	/* --- decisões de 17/12: contra-ataque, desarme, tropeço, interrupção, choque, guarda pesada */
	cad_debug.integer = 0;

	/* contra-ataque: depois do perfeito, o golpe de quem defendeu tira +25% por 600 ms */
	scene( 100, 50 );
	hit( 60, qfalse, NULL );
	CHECK( def->client->cad.counterUntil == level.time + 600, "perfeito abre 600 ms de contra-ataque" );
	{	/* agora o defensor golpeia o atacante, que não está na guarda */
		gentity_t *t = def; def = atk; atk = t;
		def->client->ps.stats[STAT_CAD_GUARD] = -5000;
		level.time += 500;
		r = hit( 40, qfalse, &dmg );
		CHECK( r == CAD_BLOCK_NONE && dmg == 50, "contra-ataque: 40 + 25%% = 50 (veio %d)", dmg );
		CHECK( atk->client->cad.counterUntil == 0, "contra-ataque vale um golpe só" );
		r = hit( 40, qfalse, &dmg );
		CHECK( dmg == 40, "segundo golpe sem bônus (veio %d)", dmg );
		t = def; def = atk; atk = t;
	}
	scene( 100, 50 );
	hit( 60, qfalse, NULL );
	{
		gentity_t *t = def; def = atk; atk = t;
		def->client->ps.stats[STAT_CAD_GUARD] = -5000;
		level.time += 601;
		hit( 40, qfalse, &dmg );
		CHECK( dmg == 40, "depois de 600 ms não há bônus (veio %d)", dmg );
		t = def; def = atk; atk = t;
	}

	/* desarme: perfeito contra atacante com menos de 20 de stamina */
	scene( 100, 50 );
	atk->client->ps.stats[STAT_CAD_STAMINA] = 19;
	r = hit( 60, qfalse, NULL );
	CHECK( r == CAD_BLOCK_PERFECT && disarmCalls == 1 && atk->client->ps.saberInFlight, "19 de stamina: desarmado" );
	CHECK( atk->client->ps.saberBlocked != BLOCKED_PARRY_BROKEN, "desarmado não entra também no desequilíbrio" );
	scene( 100, 50 );
	atk->client->ps.stats[STAT_CAD_STAMINA] = 20;
	hit( 60, qfalse, NULL );
	CHECK( disarmCalls == 0 && atk->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN, "20 de stamina: só desequilíbrio" );
	scene( 1000, 50 );
	atk->client->ps.stats[STAT_CAD_STAMINA] = 5;
	hit( 60, qfalse, NULL );
	CHECK( disarmCalls == 0, "bloqueio normal nunca desarma" );
	scene( 100, 50 );
	atk->client->ps.stats[STAT_CAD_STAMINA] = 5;
	disarmWorks = qfalse;	/* sabre que não pode ser desarmado */
	hit( 60, qfalse, NULL );
	CHECK( disarmCalls == 1 && atk->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN, "se o desarme falha, fica o desequilíbrio" );

	/* tropeço na guarda quebrada */
	scene( 1000, 10 );
	r = hit( 60, qfalse, NULL );
	CHECK( r == CAD_BLOCK_BROKEN && def->client->ps.saberBlocked == BLOCKED_PARRY_BROKEN && def->client->ps.saberMove == LS_H1_T_, "guarda quebrada: tropeço (move %d)", def->client->ps.saberMove );
	cadParams.cad_breakStumble = 0;
	scene( 1000, 10 );
	hit( 60, qfalse, NULL );
	CHECK( def->client->ps.saberMove == LS_READY, "cad_breakStumble 0: sem tropeço" );
	CAD_UpdateParams();

	/* interrupção: acertado no meio do próprio golpe */
	scene( -1, 50 );
	def->client->ps.saberMove = LS_A_TL2BR;
	r = hit( 60, qfalse, &dmg );
	CHECK( r == CAD_BLOCK_NONE && dmg == 60 && def->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE, "golpe do defensor interrompido" );
	scene( -1, 50 );
	def->client->ps.saberMove = LS_A_LUNGE;
	hit( 60, qfalse, NULL );
	CHECK( def->client->ps.saberBlocked == BLOCKED_NONE, "especial não é interrompido" );
	cadParams.cad_interrupt = 0;
	scene( -1, 50 );
	def->client->ps.saberMove = LS_A_TL2BR;
	hit( 60, qfalse, NULL );
	CHECK( def->client->ps.saberBlocked == BLOCKED_NONE, "cad_interrupt 0: sem interrupção" );
	CAD_UpdateParams();

	/* choque de golpes */
	scene( -1, 50 );
	def->client->ps.saberMove = LS_A_BR2TL;
	CHECK( CAD_SaberClash( atk, def ), "choque tratado" );
	CHECK( atk->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE && def->client->ps.saberBlocked == BLOCKED_ATK_BOUNCE, "os dois golpes se cancelam" );
	CHECK( atk->client->ps.saberAttackWound > level.time && def->client->ps.saberAttackWound > level.time, "o choque não se repete no mesmo golpe" );
	scene( -1, 50 );
	def->client->ps.saberMove = LS_A_LUNGE;
	CHECK( !CAD_SaberClash( atk, def ), "choque com especial fica com o JKA" );

	/* guarda pesada */
	scene( 1000, 50 );
	def->client->ps.stats[STAT_CAD_FLAGS] |= CAD_FLAG_HEAVY;
	r = hit( 60, qfalse, NULL );
	CHECK( r == CAD_BLOCK_NORMAL && def->client->ps.stats[STAT_CAD_STAMINA] == 50 - 7, "pesada: normal custa metade de 15 = 7 (veio %d)", def->client->ps.stats[STAT_CAD_STAMINA] );
	scene( 2500, 50 );
	def->client->ps.stats[STAT_CAD_FLAGS] |= CAD_FLAG_HEAVY;
	r = hit( 60, qfalse, &dmg );
	CHECK( r == CAD_BLOCK_NORMAL && dmg == 0, "pesada: 2,5 s ainda é normal" );
	scene( 3500, 50 );
	def->client->ps.stats[STAT_CAD_FLAGS] |= CAD_FLAG_HEAVY;
	r = hit( 60, qfalse, &dmg );
	CHECK( r == CAD_BLOCK_POOR && dmg == 15 && def->client->ps.stats[STAT_CAD_STAMINA] == 30, "pesada: ruim passa 25%% e custa 20 (dano %d, stamina %d)", dmg, def->client->ps.stats[STAT_CAD_STAMINA] );
	scene( 100, 50 );
	def->client->ps.stats[STAT_CAD_FLAGS] |= CAD_FLAG_HEAVY;
	CHECK( hit( 60, qfalse, NULL ) == CAD_BLOCK_PERFECT, "pesada não muda a janela do perfeito" );
	scene( 2500, 50 );
	CHECK( hit( 60, qfalse, NULL ) == CAD_BLOCK_POOR, "sem a pesada, 2,5 s é ruim" );
	cad_debug.integer = 1;

	/* eventos do cad_debug para o próprio jogador (humano) */
	scene( -1, 50 );
	def->r.svFlags = 0;
	def->client->ps.stats[STAT_HEALTH] = 100;
	def->client->ps.stats[STAT_CAD_GUARD] = -50;
	CAD_ClientThink( def );
	lastPrint[0] = 0;
	def->client->ps.stats[STAT_CAD_GUARD] = 1;
	def->client->ps.stats[STAT_CAD_FLAGS] |= CAD_FLAG_MASHLOCK;
	CAD_ClientThink( def );
	CHECK( strstr( lastPrint, "ANTI-SPAM" ) != NULL, "aperto rápido avisa o anti-spam: %s", lastPrint );
	lastPrint[0] = 0;
	def->client->ps.stats[STAT_CAD_BREAK] = 600;
	CAD_ClientThink( def );
	CHECK( strstr( lastPrint, "GUARDA QUEBRADA" ) != NULL, "quebra por stamina avisa: %s", lastPrint );
	lastPrint[0] = 0;
	def->client->ps.stats[STAT_CAD_BREAK] = 0;
	CAD_ClientThink( def );
	CHECK( strstr( lastPrint, "guarda livre" ) != NULL, "fim da quebra avisa: %s", lastPrint );
	lastPrint[0] = 0;
	def->client->ps.stats[STAT_CAD_BREAK] = 1000;
	def->client->ps.stats[STAT_CAD_FLAGS] |= CAD_FLAG_EXPOSED;
	CAD_ClientThink( def );
	CHECK( strstr( lastPrint, "ABERTURA" ) != NULL, "abertura de especial avisa: %s", lastPrint );
	lastPrint[0] = 0;
	def->r.svFlags = SVF_BOT;
	def->client->ps.stats[STAT_CAD_BREAK] = 0;
	CAD_ClientThink( def );
	CHECK( lastPrint[0] == 0, "eventos de bot não vão para o console" );

	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
