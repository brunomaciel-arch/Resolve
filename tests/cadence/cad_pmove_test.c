/*
CADENCE — teste do código de movimento do mod (bg_cadence.c), quadro a
quadro, com um pmove falso no lugar do jogo.

Simula um jogador apertando e soltando o bloqueio e atacando, e confere:
tempo de guarda, anti-spam (399 e 400 ms), custo de entrar na guarda e de
atacar, guarda quebrada, aperto novo obrigatório, relógio do golpe,
postura relaxada, finta e o atraso do bloqueio perfeito.
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#include "qcommon/q_shared.h"
#include "game/bg_public.h"
#include "game/bg_local.h"
#include "game/bg_cadence.h"
#include "game/cad_block.h"

static int failures = 0, checks = 0;
#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

static void Test_Printf( const char *fmt, ... ) { va_list ap; va_start( ap, fmt ); vprintf( fmt, ap ); va_end( ap ); }
static NORETURN void Test_Error( int level, const char *fmt, ... ) { va_list ap; (void)level; va_start( ap, fmt ); vprintf( fmt, ap ); va_end( ap ); exit( 2 ); }
NORETURN_PTR void (*Com_Error)( int level, const char *error, ... ) = Test_Error;
void (*Com_Printf)( const char *msg, ... ) = Test_Printf;

/* --- pmove falso ---------------------------------------------------------- */

pmove_t	*pm;
pml_t	pml;

static pmove_t		fakePm;
static playerState_t ps;
static int			serverTime;

qboolean PM_SaberInStart( int move ) { return ( move >= LS_S_TL2BR && move <= LS_S_T2B ) ? qtrue : qfalse; }
qboolean PM_SaberInTransition( int move ) { return ( move >= LS_T1_BR__R && move <= LS_T1_BL__L ) ? qtrue : qfalse; }
qboolean BG_SaberInAttack( int move ) { return ( ( move >= LS_A_TL2BR && move <= LS_A_T2B ) || move == LS_A_LUNGE ) ? qtrue : qfalse; }
qboolean BG_SaberInSpecial( int move ) { return ( move == LS_A_LUNGE ) ? qtrue : qfalse; }
qboolean BG_KickMove( int move ) { return ( move >= LS_KICK_F && move <= LS_KICK_L_AIR ) ? qtrue : qfalse; }
qboolean BG_SabersOff( playerState_t *p ) { return p->saberHolstered ? qtrue : qfalse; }
qboolean PM_InKnockDown( playerState_t *p ) { (void)p; return qfalse; }
qboolean PM_InSaberAnim( int anim ) { (void)anim; return qfalse; }

/* igual ao real no que importa: troca o movimento e avisa o mod */
void PM_SetSaberMove( short newMove ) {
	CAD_OnSaberMove( pm->ps->saberMove, newMove );
	pm->ps->saberMove = newMove;
}

static void reset( void ) {
	CAD_ParamsDefault( &cadParams );
	memset( &ps, 0, sizeof( ps ) );
	memset( &fakePm, 0, sizeof( fakePm ) );
	ps.weapon = WP_SABER;
	ps.saberMove = LS_READY;
	ps.saberEntityNum = 1;
	ps.stats[STAT_HEALTH] = 100;
	ps.stats[STAT_CAD_STAMINA] = 100;
	ps.stats[STAT_CAD_GUARD] = -CAD_STAT_MAXVALUE;
	fakePm.ps = &ps;
	fakePm.cmd.forwardmove = 127;	/* correndo: guarda normal (a pesada tem teste próprio) */
	pm = &fakePm;
	serverTime = 1000;
}

/* um comando do jogador de msec milissegundos */
static void frame( int msec, int buttons ) {
	serverTime += msec;
	pm->cmd.serverTime = serverTime;
	pm->cmd.buttons = buttons;
	pml.msec = msec;
	CAD_PmoveFrame();
}

/* segura os botões por total ms, em quadros de step ms */
static void hold( int total, int step, int buttons ) {
	while ( total > 0 ) {
		int m = total < step ? total : step;
		frame( m, buttons );
		total -= m;
	}
}

#define B BUTTON_CAD_BLOCK

static void test_guard_timing( void ) {
	reset();
	frame( 16, B );		/* aperta */
	CHECK( CAD_GuardMs( &ps ) == 0, "no quadro do aperto a guarda tem 0 ms (veio %d)", CAD_GuardMs( &ps ) );
	CHECK( ps.stats[STAT_CAD_STAMINA] == 95, "entrar na guarda custa 5 (veio %d)", ps.stats[STAT_CAD_STAMINA] );
	CHECK( !( ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_MASHLOCK ), "primeiro aperto não tem anti-spam" );

	hold( 150, 10, B );
	CHECK( CAD_GuardMs( &ps ) == 150, "depois de 150 ms segurando: %d", CAD_GuardMs( &ps ) );
	CHECK( CAD_ResolveBlock( CAD_GuardMs( &ps ), ps.stats[STAT_CAD_STAMINA], qfalse, &cadParams ) == CAD_BLOCK_PERFECT, "150 ms = perfeito" );
	frame( 1, B );
	CHECK( CAD_ResolveBlock( CAD_GuardMs( &ps ), ps.stats[STAT_CAD_STAMINA], qfalse, &cadParams ) == CAD_BLOCK_NORMAL, "151 ms = normal" );

	/* quadros de tamanhos diferentes somam igual */
	reset();
	frame( 7, B ); hold( 993, 33, B );
	CHECK( CAD_GuardMs( &ps ) == 993, "quadros irregulares: %d", CAD_GuardMs( &ps ) );

	/* segurar além do limite não estoura o short da rede */
	reset();
	frame( 16, B ); hold( 40000, 200, B );
	CHECK( ps.stats[STAT_CAD_GUARD] <= CAD_STAT_MAXVALUE && CAD_GuardMs( &ps ) > 2000, "guarda longa fica no teto: %d", ps.stats[STAT_CAD_GUARD] );
	CHECK( !CAD_SaberRelaxed( &ps ), "na guarda o sabre fica pronto" );

	/* soltar */
	frame( 16, 0 );
	CHECK( !CAD_IsGuarding( &ps ) && CAD_MsSinceRelease( &ps ) == 0, "soltou: guarda cai, 0 ms desde a soltura" );
	hold( 250, 25, 0 );
	CHECK( CAD_MsSinceRelease( &ps ) == 250, "250 ms depois de soltar: %d", CAD_MsSinceRelease( &ps ) );
	CHECK( CAD_SaberRelaxed( &ps ), "solto e parado = relaxado" );
}

static void test_mashlock( void ) {
	/* solta e aperta em 399 ms: anti-spam */
	reset();
	frame( 16, B ); hold( 100, 20, B );
	frame( 1, 0 ); hold( 398, 10, 0 );		/* 1 + 398 = 399 ms solto */
	CHECK( CAD_MsSinceRelease( &ps ) == 398, "398 ms registrados antes do aperto (veio %d)", CAD_MsSinceRelease( &ps ) );
	frame( 1, B );							/* aperta no ms 399 */
	CHECK( ( ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_MASHLOCK ), "399 ms: anti-spam ligado" );

	/* solta e aperta em 400 ms: livre */
	reset();
	frame( 16, B ); hold( 100, 20, B );
	frame( 1, 0 ); hold( 399, 10, 0 );
	frame( 1, B );
	CHECK( !( ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_MASHLOCK ), "400 ms: anti-spam desligado (ms desde soltura no aperto: 400)" );

	/* metralhar a tecla: cada aperto custa 5 */
	reset();
	{
		int i;
		for ( i = 0; i < 6; i++ ) {
			frame( 16, B );
			frame( 16, 0 );
		}
	}
	CHECK( ps.stats[STAT_CAD_STAMINA] == 70, "6 apertos = 30 de stamina (veio %d)", ps.stats[STAT_CAD_STAMINA] );
	CHECK( ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_MASHLOCK, "apertos seguidos ficam no anti-spam" );
}

static void test_guard_break( void ) {
	reset();
	ps.stats[STAT_CAD_STAMINA] = 5;
	frame( 16, B );		/* custo de 5 zera a stamina */
	CHECK( ps.stats[STAT_CAD_STAMINA] == 0, "stamina zerada" );
	CHECK( ps.stats[STAT_CAD_BREAK] == 600, "guarda quebrada de 600 ms (veio %d)", ps.stats[STAT_CAD_BREAK] );
	CHECK( !CAD_IsGuarding( &ps ), "com a guarda quebrada não há guarda" );

	hold( 300, 20, B );	/* segurando a tecla durante a quebra */
	CHECK( !CAD_IsGuarding( &ps ), "segurar não ergue a guarda durante a quebra" );
	CHECK( ps.stats[STAT_CAD_BREAK] == 300, "faltam 300 ms (veio %d)", ps.stats[STAT_CAD_BREAK] );

	hold( 320, 20, B );	/* a quebra acaba, mas a tecla já estava apertada */
	CHECK( ps.stats[STAT_CAD_BREAK] == 0, "quebra acabou" );
	CHECK( !CAD_IsGuarding( &ps ), "precisa soltar e apertar de novo" );

	ps.stats[STAT_CAD_STAMINA] = 50;	/* regenerou (no servidor) */
	frame( 16, 0 );
	frame( 16, B );
	CHECK( CAD_IsGuarding( &ps ), "aperto novo ergue a guarda" );
}

static void test_swing_and_feint( void ) {
	reset();
	/* aperta a guarda e começa um golpe: a guarda cai e o golpe custa 3 */
	frame( 16, B );
	PM_SetSaberMove( LS_S_TL2BR );
	CHECK( ps.stats[STAT_CAD_STAMINA] == 92, "guarda 5 + golpe 3 = 92 (veio %d)", ps.stats[STAT_CAD_STAMINA] );
	CHECK( ps.stats[STAT_CAD_SWING] == 1 && !CAD_IsGuarding( &ps ), "golpe começou e a guarda caiu" );

	/* início -> ataque não paga de novo */
	frame( 50, B );
	PM_SetSaberMove( LS_A_TL2BR );
	CHECK( ps.stats[STAT_CAD_STAMINA] == 92, "o início já pagou o golpe" );
	CHECK( !CAD_IsGuarding( &ps ), "tecla segurada durante o golpe não ergue guarda" );

	/* ataque -> transição -> ataque novo: paga 3 e o relógio recomeça */
	frame( 100, 0 );
	PM_SetSaberMove( LS_T1_BR__R );
	frame( 50, 0 );
	CHECK( ps.stats[STAT_CAD_SWING] == 1 + 50 + 100 + 50, "relógio do golpe: %d", ps.stats[STAT_CAD_SWING] );
	PM_SetSaberMove( LS_A_BR2TL );
	CHECK( ps.stats[STAT_CAD_STAMINA] == 89 && ps.stats[STAT_CAD_SWING] == 1, "golpe encadeado custa 3 e zera o relógio" );

	/* finta dentro da janela */
	frame( 100, 0 );
	CHECK( CAD_CanFeint( &ps ), "100 ms de golpe: pode fintar" );
	ps.weaponTime = 500;
	frame( 16, BUTTON_CAD_FEINT );
	CHECK( ps.saberMove == LS_READY, "finta voltou para a prontidão" );
	CHECK( ps.weaponTime == 100, "finta: pode atacar de novo em 100 ms (veio %d)", ps.weaponTime );
	CHECK( ps.stats[STAT_CAD_STAMINA] == 89, "finta não devolve a stamina" );
	CHECK( ps.stats[STAT_CAD_SWING] == -300, "postura pronta por 300 ms depois da finta (veio %d)", ps.stats[STAT_CAD_SWING] );
	CHECK( ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_FEINTED, "marca a finta para o cad_debug" );

	/* a postura pronta acaba e o sabre relaxa */
	hold( 299, 13, 0 );
	CHECK( !CAD_SaberRelaxed( &ps ), "ainda pronto aos 299 ms" );
	frame( 1, 0 );
	CHECK( CAD_SaberRelaxed( &ps ), "relaxado aos 300 ms" );

	/* finta fora da janela não faz nada */
	reset();
	PM_SetSaberMove( LS_S_T2B );
	PM_SetSaberMove( LS_A_T2B );
	hold( 600, 25, 0 );
	frame( 16, BUTTON_CAD_FEINT );
	CHECK( ps.saberMove == LS_A_T2B, "616 ms de golpe: a tecla não cancela mais" );

	/* 590 ms ainda cancela */
	reset();
	PM_SetSaberMove( LS_S_T2B );
	PM_SetSaberMove( LS_A_T2B );
	hold( 574, 41, 0 );
	frame( 16, BUTTON_CAD_FEINT );
	CHECK( ps.saberMove == LS_READY, "590 ms de golpe: ainda finta" );

	/* segurar o botão de finta não repete a finta */
	reset();
	PM_SetSaberMove( LS_S_T2B );
	frame( 16, BUTTON_CAD_FEINT );
	CHECK( ps.saberMove == LS_READY, "primeira finta" );
	PM_SetSaberMove( LS_S_TL2BR );
	frame( 16, BUTTON_CAD_FEINT );
	CHECK( ps.saberMove == LS_S_TL2BR, "botão ainda segurado: não finta de novo" );

	/* golpe termina sozinho: postura pronta e depois relaxa */
	reset();
	PM_SetSaberMove( LS_S_T2B );
	frame( 100, 0 );
	PM_SetSaberMove( LS_R_T2B );	/* volta */
	frame( 16, 0 );
	CHECK( ps.stats[STAT_CAD_SWING] == -300, "na volta do golpe começa a postura pronta (veio %d)", ps.stats[STAT_CAD_SWING] );
	frame( 16, B );
	CHECK( CAD_IsGuarding( &ps ), "pode erguer a guarda na volta do golpe" );
}

static void test_stagger( void ) {
	reset();
	ps.weaponTime = 250;
	ps.saberBlocked = BLOCKED_ATK_BOUNCE;
	ps.stats[STAT_CAD_FLAGS] |= CAD_FLAG_STAGGER;
	frame( 16, 0 );
	CHECK( ps.weaponTime == 250, "espera o rebote começar antes de somar o atraso" );
	ps.saberBlocked = BLOCKED_NONE;	/* o rebote foi processado */
	frame( 16, 0 );
	CHECK( ps.weaponTime == 650, "rebote + 400 ms de atraso (veio %d)", ps.weaponTime );
	CHECK( !( ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_STAGGER ), "atraso aplicado só uma vez" );
	frame( 16, 0 );
	CHECK( ps.weaponTime == 650, "não soma de novo" );
}

static void test_disabled_and_no_saber( void ) {
	reset();
	cadParams.cad_enable = 0;
	frame( 16, B );
	CHECK( !CAD_IsGuarding( &ps ) && ps.stats[STAT_CAD_STAMINA] == 100, "cad_enable 0: nada acontece" );
	PM_SetSaberMove( LS_S_T2B );
	CHECK( ps.stats[STAT_CAD_STAMINA] == 100, "cad_enable 0: golpe não gasta" );

	reset();
	ps.saberHolstered = 2;
	frame( 16, B );
	CHECK( !CAD_IsGuarding( &ps ), "sabre desligado: sem guarda" );

	reset();
	ps.weapon = WP_BRYAR_PISTOL;
	frame( 16, B );
	CHECK( !CAD_IsGuarding( &ps ), "sem sabre na mão: sem guarda" );

	reset();
	frame( 16, B );
	ps.saberHolstered = 2;	/* desligou com a guarda erguida */
	frame( 16, B );
	CHECK( !CAD_IsGuarding( &ps ), "desligar o sabre derruba a guarda" );
}

static void test_special( void ) {
	reset();
	frame( 16, 0 );
	PM_SetSaberMove( LS_A_LUNGE );
	CHECK( ps.stats[STAT_CAD_STAMINA] == 80, "especial custa 20 (veio %d)", ps.stats[STAT_CAD_STAMINA] );
	CHECK( !CAD_CanFeint( &ps ), "especial não finta" );
	hold( 500, 25, 0 );
	PM_SetSaberMove( LS_READY );	/* o especial terminou */
	ps.weaponTime = 0;
	frame( 16, B );
	CHECK( ps.stats[STAT_CAD_BREAK] > 900 && ( ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_EXPOSED ), "abertura de 1 s depois do especial (veio %d)", ps.stats[STAT_CAD_BREAK] );
	CHECK( ps.weaponTime >= 1000 - 16, "não ataca durante a abertura (weaponTime %d)", ps.weaponTime );
	CHECK( !CAD_IsGuarding( &ps ), "não bloqueia durante a abertura" );
	hold( 1000, 25, B );
	CHECK( ps.stats[STAT_CAD_BREAK] == 0 && !( ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_EXPOSED ), "abertura acabou" );
	frame( 16, 0 ); frame( 16, B );
	CHECK( CAD_IsGuarding( &ps ), "depois da abertura, aperto novo ergue a guarda" );

	/* chute não é especial: custa 3 e não abre a guarda */
	reset();
	PM_SetSaberMove( LS_KICK_F );
	CHECK( ps.stats[STAT_CAD_STAMINA] == 97 || ps.stats[STAT_CAD_STAMINA] == 100, "chute custa no máximo um golpe comum (veio %d)", ps.stats[STAT_CAD_STAMINA] );
	PM_SetSaberMove( LS_READY );
	frame( 16, 0 );
	CHECK( ps.stats[STAT_CAD_BREAK] == 0, "chute não deixa abertura" );
}

static void test_heavy( void ) {
	reset();
	pm->cmd.forwardmove = 0; pm->cmd.rightmove = 0;
	ps.groundEntityNum = 0;
	frame( 16, B );	/* parado: pesada */
	CHECK( ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_HEAVY, "parado na guarda = pesada" );
	CHECK( ps.stats[STAT_CAD_STAMINA] == 98, "entrar na pesada custa metade (5 -> 2) (veio %d)", ps.stats[STAT_CAD_STAMINA] );
	pm->cmd.forwardmove = 127;
	frame( 16, B );	/* correndo */
	CHECK( !( ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_HEAVY ), "correndo na guarda = normal" );
	frame( 16, B | BUTTON_WALKING );	/* andando com a tecla de andar */
	CHECK( ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_HEAVY, "andando devagar = pesada" );
	ps.groundEntityNum = ENTITYNUM_NONE;
	frame( 16, B | BUTTON_WALKING );
	CHECK( !( ps.stats[STAT_CAD_FLAGS] & CAD_FLAG_HEAVY ), "no ar não é pesada" );
	pm->cmd.forwardmove = 0;
}

static void test_locomotion( void ) {
	reset();
	frame( 16, 0 );
	CHECK( CAD_RelaxedLocomotion( BOTH_RUN2 ) == BOTH_RUN1, "relaxado: corre de desarmado" );
	CHECK( CAD_RelaxedLocomotion( BOTH_WALKBACK_STAFF ) == BOTH_WALKBACK1, "relaxado: anda para trás de desarmado" );
	CHECK( CAD_UseRelaxedStance(), "relaxado: pose parada de desarmado" );
	frame( 16, B );
	CHECK( CAD_RelaxedLocomotion( BOTH_RUN2 ) == BOTH_RUN2, "na guarda: corrida de sabre" );
	CHECK( !CAD_UseRelaxedStance(), "na guarda: pose de prontidão" );
	frame( 16, 0 );
	cadParams.cad_idleMove = 0;
	cadParams.cad_idleStance = 0;
	CHECK( CAD_RelaxedLocomotion( BOTH_RUN2 ) == BOTH_RUN2 && !CAD_UseRelaxedStance(), "cvars em 0 voltam ao JKA" );
}

int main( void ) {
	test_guard_timing();
	test_mashlock();
	test_guard_break();
	test_swing_and_feint();
	test_stagger();
	test_disabled_and_no_saber();
	test_special();
	test_heavy();
	test_locomotion();
	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
