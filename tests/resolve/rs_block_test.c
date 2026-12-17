/*
RESOLVE — testes da regra de bloqueio (rs_block.c) e dos estados do
jogador (rs_shared.c), compiláveis com gcc fora do jogo.

Cobre os limites exatos: 150, 151, 2000, 2001 ms, stamina zerada,
anti-spam, custos que zeram a stamina, cvars alteradas e as regras de
finta e de postura relaxada.
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#include "qcommon/q_shared.h"
#include "game/bg_public.h"
#include "game/rs_block.h"

static int failures = 0;
static int checks = 0;

#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

/* bg_panimate.c / bg_pmove.c não entram no teste: versões mínimas fiéis às originais */
qboolean PM_SaberInStart( int move ) { return ( move >= LS_S_TL2BR && move <= LS_S_T2B ) ? qtrue : qfalse; }
qboolean PM_SaberInTransition( int move ) { return ( move >= LS_T1_BR__R && move <= LS_T1_BL__L ) ? qtrue : qfalse; }
qboolean BG_SaberInAttack( int move ) { return ( ( move >= LS_A_TL2BR && move <= LS_A_T2B ) || move == LS_A_LUNGE ) ? qtrue : qfalse; }
qboolean BG_SaberInSpecial( int move ) { return ( move == LS_A_LUNGE ) ? qtrue : qfalse; }
qboolean BG_KickMove( int move ) { return ( move >= LS_KICK_F && move <= LS_KICK_L_AIR ) ? qtrue : qfalse; }
qboolean BG_SabersOff( playerState_t *ps ) { return ps->saberHolstered ? qtrue : qfalse; }

/* q_shared.c precisa destas duas (no jogo são ponteiros que o motor preenche) */
static void Test_Printf( const char *fmt, ... ) { va_list ap; va_start( ap, fmt ); vprintf( fmt, ap ); va_end( ap ); }
static NORETURN void Test_Error( int level, const char *fmt, ... ) { va_list ap; (void)level; va_start( ap, fmt ); vprintf( fmt, ap ); va_end( ap ); printf( "\n" ); exit( 2 ); }
NORETURN_PTR void (*Com_Error)( int level, const char *error, ... ) = Test_Error;
void (*Com_Printf)( const char *msg, ... ) = Test_Printf;

static const char *N( rsBlockResult_t r ) { return RS_ResultName( r ); }

#define EXPECT( guard, stam, mash, expected ) do { \
	rsBlockResult_t r_ = RS_ResolveBlock( guard, stam, mash, &p ); \
	CHECK( r_ == expected, "guarda %d ms, stamina %d, antispam %d: veio %s, esperado %s", guard, stam, mash, N( r_ ), N( expected ) ); \
} while ( 0 )

static void test_resolve( void ) {
	rsParams_t p;
	RS_ParamsDefault( &p );

	/* tecla solta */
	EXPECT( -1, 100, qfalse, RS_BLOCK_NONE );
	EXPECT( -500, 0, qfalse, RS_BLOCK_NONE );

	/* perfeito: 0 a 150 */
	EXPECT( 0, 100, qfalse, RS_BLOCK_PERFECT );
	EXPECT( 1, 100, qfalse, RS_BLOCK_PERFECT );
	EXPECT( 150, 100, qfalse, RS_BLOCK_PERFECT );
	EXPECT( 151, 100, qfalse, RS_BLOCK_NORMAL );

	/* normal: 151 a 2000 */
	EXPECT( 1000, 100, qfalse, RS_BLOCK_NORMAL );
	EXPECT( 2000, 100, qfalse, RS_BLOCK_NORMAL );
	EXPECT( 2001, 100, qfalse, RS_BLOCK_POOR );
	EXPECT( 30000, 100, qfalse, RS_BLOCK_POOR );

	/* anti-spam: perfeito vira normal, o resto não muda */
	EXPECT( 0, 100, qtrue, RS_BLOCK_NORMAL );
	EXPECT( 150, 100, qtrue, RS_BLOCK_NORMAL );
	EXPECT( 151, 100, qtrue, RS_BLOCK_NORMAL );
	EXPECT( 2001, 100, qtrue, RS_BLOCK_POOR );

	/* stamina zerada */
	EXPECT( 0, 0, qfalse, RS_BLOCK_BROKEN );
	EXPECT( 1000, 0, qfalse, RS_BLOCK_BROKEN );
	EXPECT( 1000, -5, qfalse, RS_BLOCK_BROKEN );

	/* perfeito com pouca stamina ainda vale (ele dá stamina) */
	EXPECT( 100, 1, qfalse, RS_BLOCK_PERFECT );

	/* custo que zera a stamina quebra a guarda: normal custa 15, ruim custa 40 */
	EXPECT( 1000, 15, qfalse, RS_BLOCK_BROKEN );
	EXPECT( 1000, 16, qfalse, RS_BLOCK_NORMAL );
	EXPECT( 3000, 40, qfalse, RS_BLOCK_BROKEN );
	EXPECT( 3000, 41, qfalse, RS_BLOCK_POOR );
	EXPECT( 100, 15, qtrue, RS_BLOCK_BROKEN );		/* anti-spam: virou normal e o custo zera */

	/* cvars alteradas */
	p.rs_pbWindow = 80;
	p.rs_blockNormalMax = 500;
	EXPECT( 80, 100, qfalse, RS_BLOCK_PERFECT );
	EXPECT( 81, 100, qfalse, RS_BLOCK_NORMAL );
	EXPECT( 500, 100, qfalse, RS_BLOCK_NORMAL );
	EXPECT( 501, 100, qfalse, RS_BLOCK_POOR );

	p.rs_pbWindow = 0;	/* perfeito só no mesmo milissegundo */
	EXPECT( 0, 100, qfalse, RS_BLOCK_PERFECT );
	EXPECT( 1, 100, qfalse, RS_BLOCK_NORMAL );

	p.rs_blockNormalCost = 0;	/* normal de graça nunca quebra */
	EXPECT( 300, 1, qfalse, RS_BLOCK_NORMAL );
}

static void test_outcome( void ) {
	rsParams_t p;
	rsBlockOutcome_t o;
	RS_ParamsDefault( &p );

	o = RS_BlockOutcome( RS_BLOCK_PERFECT, &p );
	CHECK( o.damagePercent == 0 && o.defenderStamina == 20 && o.attackerStamina == -20 && o.attackerStaggerMs == 400 && o.attackerBounce && o.defenderParry && !o.guardBreak,
		"perfeito: dano %d, def %+d, atk %+d, atraso %d", o.damagePercent, o.defenderStamina, o.attackerStamina, o.attackerStaggerMs );

	o = RS_BlockOutcome( RS_BLOCK_NORMAL, &p );
	CHECK( o.damagePercent == 0 && o.defenderStamina == -15 && o.attackerStamina == 0 && o.attackerStaggerMs == 0 && o.attackerBounce && !o.guardBreak,
		"normal: dano %d, def %+d", o.damagePercent, o.defenderStamina );

	o = RS_BlockOutcome( RS_BLOCK_POOR, &p );
	CHECK( o.damagePercent == 50 && o.defenderStamina == -40 && o.attackerStamina == 0 && !o.attackerBounce && o.defenderParry,
		"ruim: dano %d, def %+d", o.damagePercent, o.defenderStamina );

	o = RS_BlockOutcome( RS_BLOCK_NONE, &p );
	CHECK( o.damagePercent == 100 && o.defenderStamina == 0 && !o.attackerBounce && !o.defenderParry && !o.guardBreak, "sem bloqueio" );

	o = RS_BlockOutcome( RS_BLOCK_BROKEN, &p );
	CHECK( o.damagePercent == 100 && o.guardBreak && o.defenderStamina <= -100 && !o.defenderParry, "guarda quebrada" );

	p.rs_blockPoorDamage = 250;
	o = RS_BlockOutcome( RS_BLOCK_POOR, &p );
	CHECK( o.damagePercent == 100, "porcentagem acima de 100 deveria ser limitada" );
	p.rs_blockPoorDamage = -10;
	o = RS_BlockOutcome( RS_BLOCK_POOR, &p );
	CHECK( o.damagePercent == 0, "porcentagem negativa deveria virar 0" );
	p.rs_pbStagger = -50;
	o = RS_BlockOutcome( RS_BLOCK_PERFECT, &p );
	CHECK( o.attackerStaggerMs == 0, "atraso negativo deveria virar 0" );
}

static void test_state( void ) {
	playerState_t ps;

	RS_ParamsDefault( &rsParams );
	memset( &ps, 0, sizeof( ps ) );
	ps.weapon = WP_SABER;
	ps.saberMove = LS_READY;
	ps.stats[STAT_RS_STAMINA] = 100;

	/* guarda */
	ps.stats[STAT_RS_GUARD] = 0;
	CHECK( RS_GuardMs( &ps ) == -1, "guarda nunca usada deveria ser solta" );
	CHECK( RS_MsSinceRelease( &ps ) >= 30000, "nunca soltou = faz muito tempo" );
	ps.stats[STAT_RS_GUARD] = 1;
	CHECK( RS_GuardMs( &ps ) == 0 && RS_IsGuarding( &ps ), "acabou de apertar = 0 ms" );
	ps.stats[STAT_RS_GUARD] = 152;
	CHECK( RS_GuardMs( &ps ) == 151, "1 + 151 ms" );
	ps.stats[STAT_RS_GUARD] = -1;
	CHECK( RS_MsSinceRelease( &ps ) == 0 && !RS_IsGuarding( &ps ), "acabou de soltar = 0 ms" );
	ps.stats[STAT_RS_GUARD] = -401;
	CHECK( RS_MsSinceRelease( &ps ) == 400, "soltou há 400 ms" );

	/* guarda quebrada impede a guarda */
	ps.stats[STAT_RS_GUARD] = 10;
	ps.stats[STAT_RS_BREAK] = 300;
	CHECK( !RS_IsGuarding( &ps ), "guarda quebrada não pode bloquear" );
	ps.stats[STAT_RS_BREAK] = 0;

	/* mod desligado */
	rsParams.rs_enable = 0;
	CHECK( !RS_IsGuarding( &ps ) && !RS_SaberRelaxed( &ps ), "com rs_enable 0 nada do mod vale" );
	rsParams.rs_enable = 1;

	/* stamina e guarda quebrada */
	ps.stats[STAT_RS_STAMINA] = 10;
	ps.stats[STAT_RS_BREAK] = 0;
	RS_AddStamina( &ps, -3 );
	CHECK( ps.stats[STAT_RS_STAMINA] == 7 && ps.stats[STAT_RS_BREAK] == 0, "10 - 3 = 7, sem quebrar" );
	RS_AddStamina( &ps, -50 );
	CHECK( ps.stats[STAT_RS_STAMINA] == 0 && ps.stats[STAT_RS_BREAK] == 600, "zerou: stamina 0 e 600 ms de guarda quebrada (veio %d, %d)", ps.stats[STAT_RS_STAMINA], ps.stats[STAT_RS_BREAK] );
	ps.stats[STAT_RS_BREAK] = 100;
	RS_AddStamina( &ps, -5 );
	CHECK( ps.stats[STAT_RS_BREAK] == 100, "já zerada: gastar mais não reinicia a guarda quebrada" );
	RS_AddStamina( &ps, 500 );
	CHECK( ps.stats[STAT_RS_STAMINA] == 100, "não passa do máximo" );
	ps.stats[STAT_RS_BREAK] = 0;

	/* postura relaxada */
	ps.stats[STAT_RS_GUARD] = -1;
	ps.stats[STAT_RS_SWING] = 0;
	CHECK( RS_SaberRelaxed( &ps ), "parado, sem guarda e sem golpe = relaxado" );
	ps.stats[STAT_RS_GUARD] = 5;
	CHECK( !RS_SaberRelaxed( &ps ), "na guarda = prontidão" );
	ps.stats[STAT_RS_GUARD] = -1;
	ps.stats[STAT_RS_SWING] = -200;
	CHECK( !RS_SaberRelaxed( &ps ), "logo depois do golpe = prontidão" );
	ps.stats[STAT_RS_SWING] = 0;
	ps.saberBlocked = BLOCKED_TOP;
	CHECK( !RS_SaberRelaxed( &ps ), "aparando = prontidão" );
	ps.saberBlocked = 0;

	/* finta */
	ps.saberMove = LS_S_TL2BR;
	ps.stats[STAT_RS_SWING] = 1;
	CHECK( RS_CanFeint( &ps ), "início do golpe pode fintar" );
	ps.saberMove = LS_A_TL2BR;
	ps.stats[STAT_RS_SWING] = 601;	/* 600 ms */
	CHECK( RS_CanFeint( &ps ), "600 ms ainda pode fintar" );
	ps.stats[STAT_RS_SWING] = 602;	/* 601 ms */
	CHECK( !RS_CanFeint( &ps ), "601 ms já não pode fintar" );
	ps.stats[STAT_RS_SWING] = 50;
	ps.saberMove = LS_A_LUNGE;
	CHECK( !RS_CanFeint( &ps ), "golpe especial não pode fintar" );
	ps.saberMove = LS_READY;
	CHECK( !RS_CanFeint( &ps ), "parado não tem o que fintar" );
	ps.saberMove = LS_A_TL2BR;
	ps.saberHolstered = 2;
	CHECK( !RS_CanFeint( &ps ), "sabre desligado não finta" );
	ps.saberHolstered = 0;
	rsParams.rs_feintWindow = 0;
	CHECK( !RS_CanFeint( &ps ), "rs_feintWindow 0 desliga a finta" );
	RS_ParamsDefault( &rsParams );
}

static void test_info( void ) {
	rsParams_t p;

	RS_ParamsFromInfo( &p, "\\sv_cheats\\0\\rs_enable\\1\\rs_pbWindow\\90\\rs_botSkill\\3" );
	CHECK( p.rs_enable == 1 && p.rs_pbWindow == 90, "lê valores da configstring" );
	CHECK( p.rs_blockNormalMax == 2000, "valor ausente fica no padrão" );
	CHECK( p.rs_botSkill == 2, "cvar só do servidor não é lida do cliente" );

	RS_ParamsFromInfo( &p, "\\sv_cheats\\0\\g_gametype\\3" );
	CHECK( p.rs_enable == 0, "servidor sem RESOLVE desliga o combate no cliente" );
}

int main( void ) {
	test_resolve();
	test_outcome();
	test_state();
	test_info();
	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
