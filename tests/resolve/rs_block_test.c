/*
RESOLVE — testes da regra de bloqueio (rs_block.c) e dos estados do
jogador (rs_shared.c), compiláveis com gcc fora do jogo.

Cobre os limites exatos: 150, 151, 2000, 2001 ms, anti-spam, guarda
pesada, quanto cada lado ganha de Postura, a barra enchendo e quebrando,
a queda da barra com o tempo, cvars alteradas e as regras de finta e de
sabre relaxado.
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

#define EXPECT( guard, mash, expected ) do { \
	rsBlockResult_t r_ = RS_ResolveBlock( guard, mash, &p ); \
	CHECK( r_ == expected, "guarda %d ms, antispam %d: veio %s, esperado %s", guard, mash, N( r_ ), N( expected ) ); \
} while ( 0 )

static void test_resolve( void ) {
	rsParams_t p;
	RS_ParamsDefault( &p );

	/* tecla solta */
	EXPECT( -1, qfalse, RS_BLOCK_NONE );
	EXPECT( -500, qfalse, RS_BLOCK_NONE );

	/* perfeito: 0 a 150 */
	EXPECT( 0, qfalse, RS_BLOCK_PERFECT );
	EXPECT( 1, qfalse, RS_BLOCK_PERFECT );
	EXPECT( 150, qfalse, RS_BLOCK_PERFECT );
	EXPECT( 151, qfalse, RS_BLOCK_NORMAL );

	/* normal: 151 a 2000 */
	EXPECT( 1000, qfalse, RS_BLOCK_NORMAL );
	EXPECT( 2000, qfalse, RS_BLOCK_NORMAL );
	EXPECT( 2001, qfalse, RS_BLOCK_POOR );
	EXPECT( 30000, qfalse, RS_BLOCK_POOR );

	/* anti-spam: perfeito vira normal, o resto não muda */
	EXPECT( 0, qtrue, RS_BLOCK_NORMAL );
	EXPECT( 150, qtrue, RS_BLOCK_NORMAL );
	EXPECT( 151, qtrue, RS_BLOCK_NORMAL );
	EXPECT( 2001, qtrue, RS_BLOCK_POOR );

	/* cvars alteradas */
	p.rs_pbWindow = 80;
	p.rs_blockNormalMax = 500;
	EXPECT( 80, qfalse, RS_BLOCK_PERFECT );
	EXPECT( 81, qfalse, RS_BLOCK_NORMAL );
	EXPECT( 500, qfalse, RS_BLOCK_NORMAL );
	EXPECT( 501, qfalse, RS_BLOCK_POOR );

	p.rs_pbWindow = 0;	/* perfeito só no mesmo milissegundo */
	EXPECT( 0, qfalse, RS_BLOCK_PERFECT );
	EXPECT( 1, qfalse, RS_BLOCK_NORMAL );

	/* guarda pesada: o normal vai até 3000 ms */
	RS_ParamsDefault( &p );
	RS_HeavyParams( &p );
	EXPECT( 2500, qfalse, RS_BLOCK_NORMAL );
	EXPECT( 3000, qfalse, RS_BLOCK_NORMAL );
	EXPECT( 3001, qfalse, RS_BLOCK_POOR );
}

static void test_outcome( void ) {
	rsParams_t p;
	rsBlockOutcome_t o;
	RS_ParamsDefault( &p );

	/* modelo Sekiro: só quem defende enche a barra; no perfeito, quem atacou */
	o = RS_BlockOutcome( RS_BLOCK_PERFECT, &p );
	CHECK( o.damagePass == 0 && o.defenderPosture == 3 && o.attackerPosture == 20 && o.attackerStaggerMs == 400 && o.attackerBounce && o.defenderParry,
		"perfeito: dano %d, def %+d, atk %+d, atraso %d", o.damagePass, o.defenderPosture, o.attackerPosture, o.attackerStaggerMs );

	o = RS_BlockOutcome( RS_BLOCK_NORMAL, &p );
	CHECK( o.damagePass == 0 && o.defenderPosture == 15 && o.attackerPosture == 0 && o.attackerStaggerMs == 0 && o.attackerBounce,
		"normal: dano %d, def %+d, atk %+d", o.damagePass, o.defenderPosture, o.attackerPosture );

	o = RS_BlockOutcome( RS_BLOCK_POOR, &p );
	CHECK( o.damagePass == 250 && o.defenderPosture == 40 && o.attackerPosture == 0 && !o.attackerBounce && o.defenderParry,
		"ruim: dano %d, def %+d, atk %+d", o.damagePass, o.defenderPosture, o.attackerPosture );

	o = RS_BlockOutcome( RS_BLOCK_NONE, &p );
	CHECK( o.damagePass == 1000 && o.defenderPosture == 0 && o.attackerPosture == 0 && !o.attackerBounce && !o.defenderParry,
		"golpe no corpo: dano normal e nenhuma barra se mexe" );

	/* guarda pesada: metade da postura */
	RS_HeavyParams( &p );
	o = RS_BlockOutcome( RS_BLOCK_NORMAL, &p );
	CHECK( o.defenderPosture == 7, "pesada normal: 15 * 50%% = 7 (veio %d)", o.defenderPosture );
	o = RS_BlockOutcome( RS_BLOCK_POOR, &p );
	CHECK( o.defenderPosture == 20 && o.damagePass == 125, "pesada ruim: +20 e 12,5%% de dano (veio %d, %d)", o.defenderPosture, o.damagePass );
	o = RS_BlockOutcome( RS_BLOCK_PERFECT, &p );
	CHECK( o.attackerPosture == 20, "pesada não muda o que o atacante ganha no perfeito" );

	/* os décimos: do texto da cvar e do que o servidor manda ao cliente */
	CHECK( RS_ParamValue( "rs_heavyPoorDamage", "12.5" ) == 125 && RS_ParamValue( "rs_heavyPoorDamage", "12" ) == 120 && RS_ParamValue( "rs_pbWindow", "150" ) == 150, "décimos só no dano do ruim" );
	RS_ParamsFromInfo( &p, "\\rs_enable\\1\\rs_heavyPoorDamage\\7.5" );
	CHECK( p.rs_blockPoorDamage == 250, "comum: 25%%" );
	RS_ParamsDefault( &p );
	p.rs_blockPoorDamage = RS_ParamValue( "rs_blockPoorDamage", "250" );
	o = RS_BlockOutcome( RS_BLOCK_POOR, &p );
	CHECK( o.damagePass == 1000, "porcentagem acima de 100 deveria ser limitada" );
	p.rs_blockPoorDamage = RS_ParamValue( "rs_blockPoorDamage", "-10" );
	o = RS_BlockOutcome( RS_BLOCK_POOR, &p );
	CHECK( o.damagePass == 0, "porcentagem negativa deveria virar 0" );
	p.rs_pbStagger = -50;
	o = RS_BlockOutcome( RS_BLOCK_PERFECT, &p );
	CHECK( o.attackerStaggerMs == 0, "atraso negativo deveria virar 0" );
}

static void test_decay( void ) {
	rsParams_t p;
	RS_ParamsDefault( &p );

	CHECK( RS_PostureDecay( 1000, qfalse, qfalse, 100, 100, &p ) == 5000, "padrão: 5/s" );
	/* as contas, com 2 pontos por segundo, parado, vida cheia: 2000 milésimos */
	p.rs_postureDecay = 2;
	CHECK( RS_PostureDecay( 1000, qfalse, qfalse, 100, 100, &p ) == 2000, "parado: 2/s (veio %d)", RS_PostureDecay( 1000, qfalse, qfalse, 100, 100, &p ) );
	CHECK( RS_PostureDecay( 1000, qtrue, qfalse, 100, 100, &p ) == 3000, "guarda pesada: 150%%" );
	CHECK( RS_PostureDecay( 1000, qfalse, qtrue, 100, 100, &p ) == 1000, "correndo ou atacando: metade" );
	CHECK( RS_PostureDecay( 1000, qfalse, qfalse, 0, 100, &p ) == 600, "sem vida: 30%%" );
	CHECK( RS_PostureDecay( 1000, qfalse, qfalse, 50, 100, &p ) == 1300, "meia vida: 65%% (veio %d)", RS_PostureDecay( 1000, qfalse, qfalse, 50, 100, &p ) );
	CHECK( RS_PostureDecay( 50, qfalse, qfalse, 100, 100, &p ) == 100, "um quadro de 50 ms = 0,1 ponto" );
	CHECK( RS_PostureDecay( 0, qfalse, qfalse, 100, 100, &p ) == 0, "0 ms não cai nada" );
	CHECK( RS_PostureDecay( 1000, qfalse, qfalse, 500, 100, &p ) == 2000, "vida acima do máximo conta como cheia" );
	CHECK( RS_PostureDecay( 1000, qfalse, qfalse, 100, 0, &p ) == 2000, "vida máxima 0 não divide por zero" );
	{
		int a = RS_PostureDecay( 1000, qfalse, qfalse, 100, 100, &p );
		int b = RS_PostureDecay( 1000, qfalse, qfalse, 70, 100, &p );
		int c = RS_PostureDecay( 1000, qfalse, qfalse, 20, 100, &p );
		CHECK( a > b && b > c, "quanto mais vida, mais rápido cai (%d, %d, %d)", a, b, c );
	}
	p.rs_postureDecay = 0;
	CHECK( RS_PostureDecay( 1000, qtrue, qfalse, 100, 100, &p ) == 0, "rs_postureDecay 0 trava a barra" );
}

static void test_state( void ) {
	playerState_t ps;

	RS_ParamsDefault( &rsParams );
	memset( &ps, 0, sizeof( ps ) );
	ps.weapon = WP_SABER;
	ps.saberMove = LS_READY;
	ps.stats[STAT_RS_POSTURE] = 0;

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

	/* postura quebrada impede a guarda */
	ps.stats[STAT_RS_GUARD] = 10;
	ps.stats[STAT_RS_BREAK] = 300;
	ps.stats[STAT_RS_FLAGS] = RS_FLAG_BROKEN;
	CHECK( !RS_IsGuarding( &ps ), "postura quebrada não pode bloquear" );
	ps.stats[STAT_RS_BREAK] = 0;
	ps.stats[STAT_RS_FLAGS] = 0;

	/* mod desligado */
	rsParams.rs_enable = 0;
	CHECK( !RS_IsGuarding( &ps ) && !RS_SaberRelaxed( &ps ), "com rs_enable 0 nada do mod vale" );
	rsParams.rs_enable = 1;

	/* postura e quebra */
	ps.stats[STAT_RS_POSTURE] = 0;
	ps.stats[STAT_RS_BREAK] = 0;
	ps.stats[STAT_RS_FLAGS] = 0;
	ps.weaponTime = 0;
	CHECK( !RS_AddPosture( &ps, 15 ) && ps.stats[STAT_RS_POSTURE] == 15, "0 + 15 = 15, sem quebrar" );
	CHECK( !RS_AddPosture( &ps, -40 ) && ps.stats[STAT_RS_POSTURE] == 0, "não fica negativa" );
	ps.stats[STAT_RS_POSTURE] = 99;
	ps.stats[STAT_RS_GUARD] = 500;
	ps.stats[STAT_RS_FLAGS] = RS_FLAG_EXPOSED;
	CHECK( RS_AddPosture( &ps, 15 ), "99 + 15 quebra a postura" );
	CHECK( ps.stats[STAT_RS_POSTURE] == 100 && ps.stats[STAT_RS_BREAK] == 1500 && RS_PostureBroken( &ps ),
		"quebrada: barra 100 e 1500 ms (veio %d, %d)", ps.stats[STAT_RS_POSTURE], ps.stats[STAT_RS_BREAK] );
	CHECK( ( ps.stats[STAT_RS_FLAGS] & RS_FLAG_BREAKNEW ) && !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_EXPOSED ), "marca quebra nova e limpa a abertura" );
	CHECK( !RS_IsGuarding( &ps ) && ps.weaponTime >= 1500, "quebrada: sem guarda e sem atacar" );
	ps.stats[STAT_RS_BREAK] = 700;
	CHECK( !RS_AddPosture( &ps, 40 ) && ps.stats[STAT_RS_BREAK] == 700, "já quebrada: encher mais não reinicia o tempo" );
	RS_AddPosture( &ps, 500 );
	CHECK( ps.stats[STAT_RS_POSTURE] == 100, "não passa do máximo" );
	ps.stats[STAT_RS_BREAK] = 0;
	ps.stats[STAT_RS_FLAGS] = 0;
	ps.stats[STAT_RS_POSTURE] = 50;
	CHECK( !RS_AddPosture( &ps, 0 ) && ps.stats[STAT_RS_POSTURE] == 50, "+0 não muda nada" );
	rsParams.rs_postureMax = 60;
	CHECK( RS_AddPosture( &ps, 10 ), "rs_postureMax 60: 50 + 10 quebra" );
	RS_ParamsDefault( &rsParams );
	ps.stats[STAT_RS_BREAK] = 0;
	ps.stats[STAT_RS_FLAGS] = 0;
	ps.stats[STAT_RS_POSTURE] = 0;
	ps.weaponTime = 0;

	/* guarda pesada: só custos positivos encolhem */
	CHECK( RS_ScaleCost( 20, qtrue ) == 10 && RS_ScaleCost( 20, qfalse ) == 20 && RS_ScaleCost( -5, qtrue ) == -5, "RS_ScaleCost" );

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
	ps.fd.saberAnimLevel = SS_MEDIUM;
	ps.stats[STAT_RS_SWING] = 345;	/* 344 ms: 85% de 405 */
	CHECK( RS_CanFeint( &ps ), "344 ms ainda pode fintar" );
	ps.stats[STAT_RS_SWING] = 346;	/* 345 ms */
	CHECK( !RS_CanFeint( &ps ), "345 ms já não pode fintar" );
	ps.stats[STAT_RS_SWING] = 50;
	ps.saberMove = LS_A_LUNGE;
	CHECK( !RS_CanFeint( &ps ), "golpe especial não pode fintar" );
	ps.saberMove = LS_READY;
	CHECK( !RS_CanFeint( &ps ), "parado não tem o que fintar" );
	ps.saberMove = LS_A_TL2BR;
	ps.saberHolstered = 2;
	CHECK( !RS_CanFeint( &ps ), "sabre desligado não finta" );
	ps.saberHolstered = 0;
	rsParams.rs_feintLimit = 0;
	CHECK( !RS_CanFeint( &ps ), "rs_feintLimit 0 desliga a finta" );
	RS_ParamsDefault( &rsParams );
}

static void test_pack( void ) {
	playerState_t	ps;
	entityState_t	es;
	int				v, worst = 0;

	RS_ParamsDefault( &rsParams );
	memset( &ps, 0, sizeof( ps ) );
	for ( v = 0; v <= 100; v++ ) {
		int got;
		memset( &es, 0xAB, sizeof( es ) );	/* lixo nos outros campos não pode atrapalhar */
		ps.stats[STAT_RS_POSTURE] = v;
		RS_PackPosture( &es, &ps );
		got = (int)( RS_UnpackPosture( &es ) * 100.0f + 0.5f );
		if ( abs( got - v ) > worst ) worst = abs( got - v );
		CHECK( !( es.userInt2 & ~1 ) && !( es.userInt3 & ~1 ), "campos da rede com 1 bit só usam o bit 0" );
	}
	CHECK( worst <= 1, "postura dos outros pela rede com erro de no máximo 1 ponto (pior %d)", worst );
	{	/* só o bit mais baixo de cada campo viaja: simula a rede */
		entityState_t net;
		int k, *src = (int *)&es, *dst = (int *)&net;
		ps.stats[STAT_RS_POSTURE] = 73;
		RS_PackPosture( &es, &ps );
		memcpy( &net, &es, sizeof( net ) );
		for ( k = 0; k < (int)( sizeof( es ) / sizeof( int ) ); k++ ) (void)src;
		dst = (int *)&net.userFloat1; *dst &= 1;
		dst = (int *)&net.userFloat2; *dst &= 1;
		dst = (int *)&net.userFloat3; *dst &= 1;
		dst = (int *)&net.userVec1[0]; *dst &= 1;
		dst = (int *)&net.userVec1[1]; *dst &= 1;
		net.userInt2 &= 1; net.userInt3 &= 1;
		CHECK( abs( (int)( RS_UnpackPosture( &net ) * 100.0f + 0.5f ) - 73 ) <= 1, "73 passa pela rede" );
	}
	rsParams.rs_enable = 0;
	ps.stats[STAT_RS_POSTURE] = 90;
	RS_PackPosture( &es, &ps );
	CHECK( RS_UnpackPosture( &es ) == 0.0f, "sem o mod: zero" );
	RS_ParamsDefault( &rsParams );
}

static void test_info( void ) {
	rsParams_t p;

	RS_ParamsFromInfo( &p, "\\sv_cheats\\0\\rs_enable\\1\\rs_pbWindow\\90\\rs_botSkill\\3" );
	CHECK( p.rs_enable == 1 && p.rs_pbWindow == 90, "lê valores da configstring" );
	CHECK( p.rs_blockNormalMax == 2000, "valor ausente fica no padrão" );

	RS_ParamsFromInfo( &p, "\\sv_cheats\\0\\g_gametype\\3" );
	CHECK( p.rs_enable == 0, "servidor sem Resolve desliga o combate no cliente" );

	// 1.3.4: as regras que os clientes precisam saber viajam sem nome; as outras não saem do servidor
	{
		rsParams_t	a, b;
		char		text[1024];

		RS_ParamsDefault( &a );
		a.rs_pbWindow = 95;
		a.rs_pistolRate = 141;
		a.rs_banIpHours = 7;
		RS_ParamsPack( &a, text, sizeof( text ) );
		CHECK( strlen( text ) < 900 && !strstr( text, "rs_pb" ), "pacote das regras: curto e sem nomes (%d letras)", (int)strlen( text ) );
		CHECK( RS_ParamsUnpack( &b, text ), "o cliente entende o pacote" );
		#define RS_CVAR( name, defVal, flags, desc ) \
			if ( ( flags ) & RS_WIRE ) CHECK( a.name == b.name, "%s: %g no servidor, %g no cliente", #name, (double)a.name, (double)b.name );
			#include "game/rs_cvars.h"
		#undef RS_CVAR
		CHECK( b.rs_banIpHours == 24, "o que é só do servidor não viaja" );
		CHECK( !RS_ParamsUnpack( &b, "" ) && !RS_ParamsUnpack( &b, "lixo" ), "servidor antigo: não é pacote" );
	}
}

int main( void ) {
	test_resolve();
	test_outcome();
	test_decay();
	test_pack();
	test_state();
	test_info();
	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
