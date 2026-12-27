/*
RESOLVE — teste do código de movimento do mod (bg_resolve.c), quadro a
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
#include <math.h>

#include "qcommon/q_shared.h"
#include "game/bg_public.h"
#include "game/bg_local.h"
#include "game/bg_resolve.h"
#include "game/rs_block.h"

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
qboolean BG_SaberInSpecial( int move ) { return ( move == LS_A_LUNGE || move == LS_STABDOWN ) ? qtrue : qfalse; }
qboolean BG_KickMove( int move ) { return ( move >= LS_KICK_F && move <= LS_KICK_L_AIR ) ? qtrue : qfalse; }
qboolean BG_SabersOff( playerState_t *p ) { return p->saberHolstered ? qtrue : qfalse; }
qboolean PM_InKnockDown( playerState_t *p ) { (void)p; return qfalse; }
qboolean PM_InSaberAnim( int anim ) { (void)anim; return qfalse; }
static qboolean fakeKata, fakeRoll;	/* 1.2.2 */
qboolean BG_InRoll( playerState_t *p, int anim ) { (void)p; (void)anim; return fakeRoll; }
qboolean BG_InSpecialJump( int anim ) { (void)anim; return qfalse; }
qboolean BG_FlippingAnim( int anim ) { (void)anim; return qfalse; }
qboolean BG_KickingAnim( int anim ) { (void)anim; return qfalse; }
qboolean PM_CanDoKata( void ) { return ( fakeKata && ( pm->cmd.buttons & BUTTON_ATTACK ) && ( pm->cmd.buttons & BUTTON_ALT_ATTACK ) ) ? qtrue : qfalse; }
weaponData_t weaponData[WP_NUM_WEAPONS];
qboolean PM_SaberInParry( int move ) { return ( move >= LS_PARRY_UP && move <= LS_PARRY_LL ) ? qtrue : qfalse; }
qboolean PM_SaberInBrokenParry( int move ) { return ( move >= LS_V1_BR && move <= LS_H1_BL ) ? qtrue : qfalse; }
/* PM_SetAnim falso: troca a animação e põe um tempo curto (o real usa o tamanho da animação) */
static int setAnimCalls;
void PM_SetAnim( int parts, int anim, int flags ) {
	(void)flags;
	setAnimCalls++;
	if ( parts & SETANIM_TORSO ) { pm->ps->torsoAnim = anim; pm->ps->torsoTimer = 500; }
	if ( parts & SETANIM_LEGS ) { pm->ps->legsAnim = anim; pm->ps->legsTimer = 500; }
}

int PM_AnimLength( int index, animNumber_t anim ) { (void)index; (void)anim; return 700; }
/* igual ao real no que importa: troca o movimento e avisa o mod */
saberMoveData_t saberMoveData[LS_MOVE_MAX];	/* só o chain_attack interessa aqui */
void PM_SetSaberMove( short newMove ) {
	newMove = RS_RemapSaberMove( newMove );
	RS_OnSaberMove( pm->ps->saberMove, newMove );
	pm->ps->saberMove = newMove;
}

static void reset( void ) {
	saberMoveData[LS_S_T2B].chain_attack = LS_A_T2B;
	saberMoveData[LS_S_TL2BR].chain_attack = LS_A_TL2BR;
	RS_ParamsDefault( &rsParams );
	memset( &ps, 0, sizeof( ps ) );
	memset( &fakePm, 0, sizeof( fakePm ) );
	ps.weapon = WP_SABER;
	ps.saberMove = LS_READY;
	ps.saberEntityNum = 1;
	ps.stats[STAT_HEALTH] = 100;
	ps.stats[STAT_RS_POSTURE] = 0;
	ps.stats[STAT_RS_GUARD] = -RS_STAT_MAXVALUE;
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
	RS_PmoveFrame();
}

/* segura os botões por total ms, em quadros de step ms */
static void hold( int total, int step, int buttons ) {
	while ( total > 0 ) {
		int m = total < step ? total : step;
		frame( m, buttons );
		total -= m;
	}
}

#define B BUTTON_RS_BLOCK

static void test_guard_timing( void ) {
	reset();
	frame( 16, B );		/* aperta */
	CHECK( RS_GuardMs( &ps ) == 0, "no quadro do aperto a guarda tem 0 ms (veio %d)", RS_GuardMs( &ps ) );
	CHECK( ps.stats[STAT_RS_POSTURE] == 0, "erguer a guarda não enche a postura (veio %d)", ps.stats[STAT_RS_POSTURE] );
	CHECK( !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ), "primeiro aperto não tem anti-spam" );

	hold( 150, 10, B );
	CHECK( RS_GuardMs( &ps ) == 150, "depois de 150 ms segurando: %d", RS_GuardMs( &ps ) );
	CHECK( RS_ResolveBlock( RS_GuardMs( &ps ), qfalse, &rsParams ) == RS_BLOCK_PERFECT, "150 ms = perfeito" );
	frame( 1, B );
	CHECK( RS_ResolveBlock( RS_GuardMs( &ps ), qfalse, &rsParams ) == RS_BLOCK_NORMAL, "151 ms = normal" );

	/* quadros de tamanhos diferentes somam igual */
	reset();
	frame( 7, B ); hold( 993, 33, B );
	CHECK( RS_GuardMs( &ps ) == 993, "quadros irregulares: %d", RS_GuardMs( &ps ) );

	/* segurar além do limite não estoura o short da rede */
	reset();
	frame( 16, B ); hold( 40000, 200, B );
	CHECK( ps.stats[STAT_RS_GUARD] <= RS_STAT_MAXVALUE && RS_GuardMs( &ps ) > 2000, "guarda longa fica no teto: %d", ps.stats[STAT_RS_GUARD] );
	CHECK( !RS_SaberRelaxed( &ps ), "na guarda o sabre fica pronto" );

	/* soltar */
	frame( 16, 0 );
	CHECK( !RS_IsGuarding( &ps ) && RS_MsSinceRelease( &ps ) == 0, "soltou: guarda cai, 0 ms desde a soltura" );
	hold( 250, 25, 0 );
	CHECK( RS_MsSinceRelease( &ps ) == 250, "250 ms depois de soltar: %d", RS_MsSinceRelease( &ps ) );
	CHECK( RS_SaberRelaxed( &ps ), "solto e parado = relaxado" );
}

static void test_mashlock( void ) {
	/* solta e aperta em 399 ms: anti-spam */
	reset();
	frame( 16, B ); hold( 100, 20, B );
	frame( 1, 0 ); hold( 398, 10, 0 );		/* 1 + 398 = 399 ms solto */
	CHECK( RS_MsSinceRelease( &ps ) == 398, "398 ms registrados antes do aperto (veio %d)", RS_MsSinceRelease( &ps ) );
	frame( 1, B );							/* aperta no ms 399 */
	CHECK( ( ps.stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ), "399 ms: anti-spam ligado" );

	/* solta e aperta em 400 ms: livre */
	reset();
	frame( 16, B ); hold( 100, 20, B );
	frame( 1, 0 ); hold( 399, 10, 0 );
	frame( 1, B );
	CHECK( !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ), "400 ms: anti-spam desligado (ms desde soltura no aperto: 400)" );

	/* metralhar a tecla: não custa postura, mas fica no anti-spam */
	reset();
	{
		int i;
		for ( i = 0; i < 6; i++ ) {
			frame( 16, B );
			frame( 16, 0 );
		}
	}
	CHECK( ps.stats[STAT_RS_POSTURE] == 0, "apertos não enchem a postura (veio %d)", ps.stats[STAT_RS_POSTURE] );
	CHECK( ps.stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK, "apertos seguidos ficam no anti-spam" );
}

static void test_guard_break( void ) {
	/* a postura enche (no servidor, por um bloqueio) e quebra */
	reset();
	frame( 16, B );
	hold( 200, 20, B );
	ps.stats[STAT_RS_POSTURE] = 90;
	CHECK( RS_AddPosture( &ps, 15 ), "90 + 15 quebra" );
	CHECK( ps.stats[STAT_RS_BREAK] == 3000 && !RS_IsGuarding( &ps ), "postura quebrada: 3000 ms sem guarda (veio %d)", ps.stats[STAT_RS_BREAK] );

	hold( 700, 20, B );	/* segurando a tecla durante o cambaleio */
	CHECK( !RS_IsGuarding( &ps ), "segurar não ergue a guarda durante a quebra" );
	CHECK( ps.stats[STAT_RS_BREAK] == 2300, "faltam 2300 ms (veio %d)", ps.stats[STAT_RS_BREAK] );
	CHECK( ps.stats[STAT_RS_POSTURE] == 100 && RS_PostureBroken( &ps ), "barra cheia durante a quebra" );

	frame( 16, 0 );		/* soltou durante a quebra */
	hold( 2300, 20, 0 );
	ps.weaponTime = 0;	/* no jogo, o PM_Weapon desconta */
	CHECK( ps.stats[STAT_RS_BREAK] == 0 && !RS_PostureBroken( &ps ), "quebra acabou" );
	CHECK( ps.stats[STAT_RS_POSTURE] == 100, "1.3.2: a barra continua cheia depois da quebra (veio %d)", ps.stats[STAT_RS_POSTURE] );
	{ static const int c[][2] = { { 0, 0 }, { 50, 50 }, { 75, 75 }, { 100, 100 }, { 300, 100 } }; int k;
	  for ( k = 0; k < 5; k++ ) { playerState_t keep = ps; rsParams.rs_breakPosture = c[k][0]; ps.stats[STAT_RS_POSTURE] = 95; RS_AddPosture( &ps, 15 ); hold( 3100, 50, 0 );
		CHECK( ps.stats[STAT_RS_POSTURE] == c[k][1] && !RS_PostureBroken( &ps ), "rs_breakPosture %d: sai com %d (veio %d)", c[k][0], c[k][1], ps.stats[STAT_RS_POSTURE] ); ps = keep; }
	  rsParams.rs_breakPosture = 100; }
	frame( 16, B );
	CHECK( RS_IsGuarding( &ps ), "aperto novo ergue a guarda" );

	/* tecla segurada do começo ao fim da quebra: precisa soltar e apertar */
	reset();
	frame( 16, B );
	ps.stats[STAT_RS_POSTURE] = 99;
	RS_AddPosture( &ps, 40 );
	hold( 3100, 20, B );
	ps.weaponTime = 0;
	CHECK( ps.stats[STAT_RS_BREAK] == 0 && !RS_IsGuarding( &ps ), "segurando sem parar: não volta à guarda sozinho" );
	frame( 16, 0 ); frame( 16, B );
	CHECK( RS_IsGuarding( &ps ), "soltou e apertou: guarda" );
}

static void test_swing_and_feint( void ) {
	reset();
	/* aperta a guarda e começa um golpe: a guarda cai e o golpe é de graça */
	frame( 16, B );
	PM_SetSaberMove( LS_S_TL2BR );
	CHECK( ps.stats[STAT_RS_POSTURE] == 0, "golpe comum não enche a postura (veio %d)", ps.stats[STAT_RS_POSTURE] );
	CHECK( ps.stats[STAT_RS_SWING] == 1 && !RS_IsGuarding( &ps ), "golpe começou e a guarda caiu" );

	/* início -> ataque não paga de novo */
	frame( 50, B );
	PM_SetSaberMove( LS_A_TL2BR );
	CHECK( ps.stats[STAT_RS_POSTURE] == 0, "ataque também é de graça" );
	CHECK( !RS_IsGuarding( &ps ), "tecla segurada durante o golpe não ergue guarda" );

	/* ataque -> transição -> ataque novo: o relógio recomeça */
	frame( 100, 0 );
	PM_SetSaberMove( LS_T1_BR__R );
	frame( 50, 0 );
	CHECK( ps.stats[STAT_RS_SWING] == 1 + 50 + 100 + 50, "relógio do golpe: %d", ps.stats[STAT_RS_SWING] );
	PM_SetSaberMove( LS_A_BR2TL );
	CHECK( ps.stats[STAT_RS_POSTURE] == 0 && ps.stats[STAT_RS_SWING] == 1, "golpe encadeado: de graça e relógio zerado" );

	/* finta dentro da janela */
	frame( 70, 0 );
	CHECK( RS_CanFeint( &ps ), "70 ms de golpe encadeado: pode fintar" );
	ps.weaponTime = 500;
	frame( 16, BUTTON_RS_FEINT );
	CHECK( ps.saberMove == LS_READY, "finta voltou para a prontidão" );
	CHECK( ps.weaponTime == 100, "finta: pode atacar de novo em 100 ms (veio %d)", ps.weaponTime );
	CHECK( ps.stats[STAT_RS_POSTURE] == 4, "1.3.2: a primeira finta custa 4 (veio %d)", ps.stats[STAT_RS_POSTURE] );
	CHECK( ps.stats[STAT_RS_SWING] == -300, "postura pronta por 300 ms depois da finta (veio %d)", ps.stats[STAT_RS_SWING] );
	CHECK( ps.stats[STAT_RS_FLAGS] & RS_FLAG_FEINTED, "marca a finta para o rs_debug" );

	/* a postura pronta acaba e o sabre relaxa */
	hold( 299, 13, 0 );
	CHECK( !RS_SaberRelaxed( &ps ), "ainda pronto aos 299 ms" );
	frame( 1, 0 );
	CHECK( RS_SaberRelaxed( &ps ), "relaxado aos 300 ms" );

	/* finta fora da janela não faz nada */
	reset();
	PM_SetSaberMove( LS_S_T2B );
	PM_SetSaberMove( LS_A_T2B );
	hold( 600, 25, 0 );
	frame( 16, BUTTON_RS_FEINT );
	CHECK( ps.saberMove == LS_A_T2B, "616 ms de golpe: a tecla não cancela mais" );

	/* 1.3.2: até 60% do tempo que a lâmina leva para chegar */
	reset(); ps.fd.saberAnimLevel = SS_STRONG;
	PM_SetSaberMove( LS_S_T2B );
	PM_SetSaberMove( LS_A_T2B );
	hold( 340, 34, 0 );
	frame( 16, BUTTON_RS_FEINT );
	CHECK( ps.saberMove == LS_READY, "356 ms de golpe no Forte: ainda finta" );

	/* segurar o botão de finta não repete a finta */
	reset();
	PM_SetSaberMove( LS_S_T2B );
	frame( 16, BUTTON_RS_FEINT );
	CHECK( ps.saberMove == LS_READY, "primeira finta" );
	PM_SetSaberMove( LS_S_TL2BR );
	frame( 16, BUTTON_RS_FEINT );
	CHECK( ps.saberMove == LS_S_TL2BR, "botão ainda segurado: não finta de novo" );

	/* golpe termina sozinho: postura pronta e depois relaxa */
	reset();
	PM_SetSaberMove( LS_S_T2B );
	frame( 100, 0 );
	PM_SetSaberMove( LS_R_T2B );	/* volta */
	frame( 16, 0 );
	CHECK( ps.stats[STAT_RS_SWING] == -300, "na volta do golpe começa a postura pronta (veio %d)", ps.stats[STAT_RS_SWING] );
	frame( 16, B );
	CHECK( RS_IsGuarding( &ps ), "pode erguer a guarda na volta do golpe" );
}

static void test_stagger( void ) {
	reset();
	ps.weaponTime = 250;
	ps.saberBlocked = BLOCKED_ATK_BOUNCE;
	ps.stats[STAT_RS_FLAGS] |= RS_FLAG_STAGGER;
	frame( 16, 0 );
	CHECK( ps.weaponTime == 250, "espera o rebote começar antes de somar o atraso" );
	ps.saberBlocked = BLOCKED_NONE;	/* o rebote foi processado */
	frame( 16, 0 );
	CHECK( ps.weaponTime == 650, "rebote + 400 ms de atraso (veio %d)", ps.weaponTime );
	CHECK( !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_STAGGER ), "atraso aplicado só uma vez" );
	frame( 16, 0 );
	CHECK( ps.weaponTime == 650, "não soma de novo" );
}

static void test_disabled_and_no_saber( void ) {
	reset();
	rsParams.rs_enable = 0;
	frame( 16, B );
	CHECK( !RS_IsGuarding( &ps ) && ps.stats[STAT_RS_POSTURE] == 0, "rs_enable 0: nada acontece" );

	reset();
	ps.saberHolstered = 2;
	frame( 16, B );
	CHECK( !RS_IsGuarding( &ps ), "sabre desligado: sem guarda" );

	reset();
	ps.weapon = WP_BRYAR_PISTOL;
	frame( 16, B );
	CHECK( !RS_IsGuarding( &ps ), "sem sabre na mão: sem guarda" );

	reset();
	frame( 16, B );
	ps.saberHolstered = 2;	/* desligou com a guarda erguida */
	frame( 16, B );
	CHECK( !RS_IsGuarding( &ps ), "desligar o sabre derruba a guarda" );
}

static void test_special( void ) {
	reset();
	frame( 16, 0 );
	PM_SetSaberMove( LS_A_LUNGE );
	CHECK( ps.stats[STAT_RS_POSTURE] == 20, "especial enche 20 de quem usou (veio %d)", ps.stats[STAT_RS_POSTURE] );
	CHECK( !RS_CanFeint( &ps ), "especial não finta" );
	hold( 500, 25, 0 );
	PM_SetSaberMove( LS_READY );	/* o especial terminou */
	ps.weaponTime = 0;
	frame( 16, B );
	CHECK( ps.stats[STAT_RS_BREAK] > 900 && ( ps.stats[STAT_RS_FLAGS] & RS_FLAG_EXPOSED ), "abertura de 1 s depois do especial (veio %d)", ps.stats[STAT_RS_BREAK] );
	CHECK( ps.weaponTime >= 1000 - 16, "não ataca durante a abertura (weaponTime %d)", ps.weaponTime );
	CHECK( !RS_IsGuarding( &ps ), "não bloqueia durante a abertura" );
	hold( 1000, 25, B );
	CHECK( ps.stats[STAT_RS_BREAK] == 0 && !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_EXPOSED ), "abertura acabou" );
	frame( 16, 0 ); frame( 16, B );
	CHECK( RS_IsGuarding( &ps ), "depois da abertura, aperto novo ergue a guarda" );

	/* especial com a barra quase cheia: quebra a própria postura, sem abertura por cima */
	reset();
	ps.stats[STAT_RS_POSTURE] = 85;
	PM_SetSaberMove( LS_A_LUNGE );
	CHECK( RS_PostureBroken( &ps ) && ps.stats[STAT_RS_BREAK] == 3000, "85 + 20: quebrou (break %d)", ps.stats[STAT_RS_BREAK] );
	PM_SetSaberMove( LS_READY );
	frame( 16, 0 );
	CHECK( !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_EXPOSED ) && ps.stats[STAT_RS_BREAK] == 3000 - 16, "a quebra manda, não a abertura (break %d)", ps.stats[STAT_RS_BREAK] );

	/* chute não é especial: de graça e não abre a guarda */
	reset();
	PM_SetSaberMove( LS_KICK_F );
	CHECK( ps.stats[STAT_RS_POSTURE] == 0, "chute não enche a postura (veio %d)", ps.stats[STAT_RS_POSTURE] );
	PM_SetSaberMove( LS_READY );
	frame( 16, 0 );
	CHECK( ps.stats[STAT_RS_BREAK] == 0, "chute não deixa abertura" );
}

static void test_heavy( void ) {
	reset();
	pm->cmd.forwardmove = 0; pm->cmd.rightmove = 0;
	ps.groundEntityNum = 0;
	frame( 16, B );
	CHECK( !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY ), "1.3.2: parado na guarda não é mais a pesada" );
	rsParams.rs_heavyStill = 1; frame( 16, B );
	CHECK( ps.stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY, "rs_heavyStill 1: parado na guarda = pesada" );
	rsParams.rs_guardEnterPosture = 10;	/* se o servidor cobrar para erguer a guarda, a pesada paga metade */
	frame( 16, 0 ); frame( 16, B );
	CHECK( ps.stats[STAT_RS_POSTURE] == 5, "erguer a pesada com custo 10 = 5 (veio %d)", ps.stats[STAT_RS_POSTURE] );
	rsParams.rs_guardEnterPosture = 0;
	pm->cmd.forwardmove = 127;
	frame( 16, B );	/* correndo */
	CHECK( !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY ), "correndo na guarda = normal" );
	frame( 16, B | BUTTON_WALKING );	/* andando com a tecla de andar */
	CHECK( ps.stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY, "andando devagar = pesada" );
	ps.groundEntityNum = ENTITYNUM_NONE;
	frame( 16, B | BUTTON_WALKING );
	CHECK( !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY ), "no ar não é pesada" );
	pm->cmd.forwardmove = 0;
}

static void test_locomotion( void ) {
	reset();
	frame( 16, 0 );
	CHECK( RS_RelaxedLocomotion( BOTH_RUN2 ) == BOTH_RUN1, "relaxado: corre de desarmado" );
	CHECK( RS_RelaxedLocomotion( BOTH_WALKBACK_STAFF ) == BOTH_WALKBACK1, "relaxado: anda para trás de desarmado" );
	CHECK( RS_UseRelaxedStance(), "relaxado: pose parada de desarmado" );
	frame( 16, B );
	CHECK( RS_RelaxedLocomotion( BOTH_RUN2 ) == BOTH_RUN2, "na guarda: corrida de sabre" );
	CHECK( !RS_UseRelaxedStance(), "na guarda: pose de prontidão" );
	frame( 16, 0 );
	rsParams.rs_idleMove = 0;
	rsParams.rs_idleStance = 0;
	CHECK( RS_RelaxedLocomotion( BOTH_RUN2 ) == BOTH_RUN2 && !RS_UseRelaxedStance(), "cvars em 0 voltam ao JKA" );
}

static void test_break_pose( void ) {
	/* modo 0: sabre jogado para cima, pose segurada até o fim, parado */
	reset();
	frame( 16, 0 );
	ps.stats[STAT_RS_POSTURE] = 95;
	RS_AddPosture( &ps, 15 );
	setAnimCalls = 0;
	frame( 16, 0 );
	CHECK( ps.saberMove == RS_BREAK_SABERMOVE, "sabre jogado para cima (move %d)", ps.saberMove );
	CHECK( ps.torsoAnim == RS_BREAK_ANIM && ps.legsAnim == RS_BREAK_ANIM, "pose do corpo todo" );
	CHECK( ps.torsoTimer >= 3000 - 32 && ps.legsTimer >= 3000 - 32, "pose segurada a quebra toda (torso %d, pernas %d)", ps.torsoTimer, ps.legsTimer );
	CHECK( ps.weaponTime >= 3000 - 32, "sem atacar a quebra toda (%d)", ps.weaponTime );
	CHECK( ps.stats[STAT_RS_FLAGS] & RS_FLAG_BREAKPOSE, "pose marcada" );
	frame( 16, 0 );
	CHECK( setAnimCalls == 1, "a pose é posta uma vez só (chamadas %d)", setAnimCalls );

	/* parado: o comando de andar, pular, atacar e usar a Força é zerado */
	pm->cmd.forwardmove = 127; pm->cmd.rightmove = -127; pm->cmd.upmove = 127;
	pm->cmd.buttons = BUTTON_ATTACK | BUTTON_FORCEPOWER | BUTTON_RS_BLOCK;
	RS_FilterCmd();
	CHECK( !pm->cmd.forwardmove && !pm->cmd.rightmove && pm->cmd.upmove <= 0, "quebrado não anda nem pula" );
	CHECK( !( pm->cmd.buttons & ( BUTTON_ATTACK | BUTTON_FORCEPOWER ) ), "quebrado não ataca nem usa a Força" );
	pm->cmd.upmove = -127;
	RS_FilterCmd();
	CHECK( pm->cmd.upmove == -127, "agachar continua valendo" );

	/* 1.3.1: passado o empurrão, anda a 70% para fugir, com o tronco ainda aberto */
	hold( 640, 16, 0 );
	pm->cmd.forwardmove = 127; pm->cmd.rightmove = -127; pm->cmd.upmove = 127; pm->cmd.buttons = BUTTON_ATTACK | BUTTON_FORCEPOWER;
	RS_FilterCmd();
	CHECK( pm->cmd.forwardmove == 88 && pm->cmd.rightmove == -88 && pm->cmd.upmove == 0, "depois de rs_breakMove foge a 70%% (%d %d %d)", pm->cmd.forwardmove, pm->cmd.rightmove, pm->cmd.upmove );
	CHECK( !( pm->cmd.buttons & ( BUTTON_ATTACK | BUTTON_FORCEPOWER ) ), "fugindo ainda não ataca nem usa a Força" );
	frame( 16, 0 );
	CHECK( ps.legsTimer == 0 && ps.torsoTimer > 2000 && RS_PostureBroken( &ps ), "pernas soltas, braços abertos (%d, %d)", ps.legsTimer, ps.torsoTimer );
	rsParams.rs_breakMove = 0; pm->cmd.forwardmove = 127; RS_FilterCmd(); CHECK( !pm->cmd.forwardmove, "rs_breakMove 0: parado até o fim, como antes" ); rsParams.rs_breakMove = 600;

	/* acaba: pose some, a barra continua cheia (1.3.2) */
	hold( 3000, 25, 0 );
	CHECK( !RS_PostureBroken( &ps ) && !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_BREAKPOSE ) && ps.stats[STAT_RS_POSTURE] == 100, "fim da quebra" );
	pm->cmd.forwardmove = 127;
	RS_FilterCmd();
	CHECK( pm->cmd.forwardmove == 127, "depois da quebra anda de novo" );

	/* modo 2 (queda): o pmove não mexe na animação nem no comando */
	reset();
	rsParams.rs_breakMode = RS_BREAK_KNOCKDOWN;
	ps.stats[STAT_RS_POSTURE] = 99;
	RS_AddPosture( &ps, 5 );
	setAnimCalls = 0;
	frame( 16, 0 );
	CHECK( setAnimCalls == 0 && ps.saberMove != RS_BREAK_SABERMOVE, "modo de queda: sem a pose de braços para cima" );
	pm->cmd.forwardmove = 127;
	RS_FilterCmd();
	CHECK( pm->cmd.forwardmove == 127, "modo de queda: o comando fica com o JKA" );

	/* sem sabre na mão (desarmado): pose só no corpo */
	reset();
	ps.saberInFlight = qtrue;
	ps.stats[STAT_RS_POSTURE] = 99;
	RS_AddPosture( &ps, 5 );
	frame( 16, 0 );
	CHECK( ps.torsoAnim == RS_BREAK_ANIM && ps.saberMove != RS_BREAK_SABERMOVE, "desarmado: pose no corpo, sem mexer no sabre que voou" );
}

static void test_release_parry( void ) {
	/* aparando na guarda e soltou: ataca na hora */
	reset();
	frame( 16, B );
	ps.saberMove = LS_PARRY_UR;
	ps.weaponTime = 500;
	frame( 16, B );
	CHECK( ps.weaponTime > 0, "segurando: a aparada segura o ataque" );
	frame( 16, 0 );
	CHECK( ps.weaponTime == 0, "soltou: pode atacar na hora (veio %d)", ps.weaponTime );

	/* o atraso do perfeito sofrido não é apagado */
	reset();
	frame( 16, B );
	ps.saberMove = LS_PARRY_UR;
	ps.weaponTime = 500;
	ps.stats[STAT_RS_FLAGS] |= RS_FLAG_STAGGER;
	ps.saberBlocked = BLOCKED_ATK_BOUNCE;
	frame( 16, 0 );
	CHECK( ps.weaponTime > 0, "com atraso pendente, soltar não libera" );

	/* fora de aparada nada muda */
	reset();
	frame( 16, B );
	ps.weaponTime = 300;
	ps.saberMove = LS_READY;
	frame( 16, 0 );
	CHECK( ps.weaponTime > 0, "sem aparada, o weaponTime segue" );
}

#define A BUTTON_ATTACK

/* o PM_Weapon falso: com o ataque apertado e livre, começa um golpe (preparação de 400 ms) */
static void weapon( void ) {
	if ( ( pm->cmd.buttons & A ) && ps.weaponTime <= 0 && !RS_InSwingMove( ps.saberMove ) ) {
		PM_SetSaberMove( LS_S_T2B );
		ps.torsoTimer = ps.weaponTime = 400;
	}
}
/* quadro completo na ordem do PmoveSingle: filtro, movimento do mod, arma */
static void full( int msec, int buttons ) {
	serverTime += msec;
	pm->cmd.serverTime = serverTime;
	pm->cmd.buttons = buttons;
	pml.msec = msec;
	RS_FilterCmd();
	RS_PmoveFrame();
	weapon();
	if ( ps.weaponTime > 0 ) ps.weaponTime -= msec;
}

static void test_quick_attack( void ) {
	/* guarda + ataque: carrega, sem golpear, e a guarda continua */
	reset();
	full( 16, B );
	full( 16, B | A );
	CHECK( ( ps.stats[STAT_RS_FLAGS] & RS_FLAG_QUICKARMED ) && ps.saberMove == LS_READY, "carregado: sem golpe" );
	full( 300, B | A );
	CHECK( RS_IsGuarding( &ps ) && ps.saberMove == LS_READY, "carregado: a guarda continua" );

	/* solta o bloqueio com o ataque seguro: o golpe sai direto no swing (sem preparação) e custa 10 */
	full( 16, A );
	CHECK( ps.saberMove == LS_A_T2B && ps.stats[STAT_RS_POSTURE] == 10, "soltou: direto no golpe, custa 10 (move %d, postura %d)", ps.saberMove, ps.stats[STAT_RS_POSTURE] );
	CHECK( !RS_IsGuarding( &ps ) && ps.stats[STAT_RS_SWING] > 0, "a guarda caiu e o golpe conta" );
	full( 16, A );
	CHECK( !( ps.stats[STAT_RS_FLAGS] & ( RS_FLAG_QUICKARMED | RS_FLAG_QUICKGO | RS_FLAG_QUICKCUT ) ), "marcas limpas" );

	/* rs_quickAttackCut 60: preparação com 60% do tempo */
	reset();
	rsParams.rs_quickAttackCut = 60;
	full( 16, B );
	full( 16, B | A );
	full( 16, A );
	CHECK( ps.saberMove == LS_S_T2B, "corte de 60%%: preparação continua (move %d)", ps.saberMove );
	full( 16, A );
	CHECK( ps.weaponTime <= 240 && ps.weaponTime > 200, "preparação com 60%% (weaponTime %d)", ps.weaponTime );
	CHECK( ps.torsoTimer <= 240, "animação da preparação cortada (torsoTimer %d)", ps.torsoTimer );
	rsParams.rs_quickAttackCut = 0;

	/* ataque comum (sem guarda) não é cortado nem custa */
	reset();
	full( 16, A );
	full( 16, A );
	CHECK( ps.saberMove == LS_S_T2B && ps.weaponTime > 350 && ps.stats[STAT_RS_POSTURE] == 0, "golpe comum: com preparação inteira e de graça (weaponTime %d)", ps.weaponTime );

	/* soltou o ataque antes do bloqueio: desarma sem custo */
	reset();
	full( 16, B );
	full( 16, B | A );
	full( 16, B );
	CHECK( !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_QUICKARMED ), "soltou o ataque: desarmado" );
	full( 16, 0 );
	CHECK( ps.saberMove == LS_READY && ps.stats[STAT_RS_POSTURE] == 0, "sem golpe e sem custo" );

	/* depois de uma aparada: soltar o bloqueio com o ataque seguro golpeia na hora (contra-ataque) */
	reset();
	full( 16, B );
	full( 16, B | A );
	ps.saberMove = LS_PARRY_UL; ps.weaponTime = 500;
	full( 16, B | A );
	full( 16, A );
	CHECK( ps.saberMove == LS_A_T2B, "da aparada direto para o golpe (move %d)", ps.saberMove );

	/* postura quase cheia: o ataque rápido quebra a postura e não sai */
	reset();
	full( 16, B );
	full( 16, B | A );
	ps.stats[STAT_RS_POSTURE] = 95;
	full( 16, A );
	CHECK( RS_PostureBroken( &ps ) && !BG_SaberInAttack( ps.saberMove ) && ps.saberMove != LS_S_T2B, "95 + 10: quebrou, sem golpe (move %d)", ps.saberMove );

	/* rs_quickAttack 0: ataque na guarda é o do JKA */
	reset();
	rsParams.rs_quickAttack = 0;
	full( 16, B );
	full( 16, B | A );
	CHECK( ps.saberMove == LS_S_T2B && !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_QUICKARMED ), "desligado: golpeia na hora" );
}

/* 1.0.3: swingblock (como no MB2) e correr na guarda */
static void test_swingblock( void ) {
	reset();
	/* golpe com o bloqueio seguro no chão: a guarda sobe sozinha quando o golpe acaba */
	PM_SetSaberMove( LS_S_T2B );
	frame( 50, B );
	CHECK( ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_SWINGBLOCK, "bloqueio seguro no golpe: swingblock marcado" );
	CHECK( !RS_IsGuarding( &ps ), "durante o golpe ainda não há guarda" );
	PM_SetSaberMove( LS_A_T2B );
	frame( 100, B );
	PM_SetSaberMove( LS_R_T2B );	/* o golpe acabou (volta) */
	frame( 16, B );
	CHECK( RS_IsGuarding( &ps ), "golpe acabou com o bloqueio seguro: guarda sobe sem apertar de novo" );
	CHECK( !( ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_SWINGBLOCK ), "a guarda subiu: o swingblock sai" );
	CHECK( RS_GuardMs( &ps ) == 0, "o tempo de guarda começa no fim do golpe (veio %d)", RS_GuardMs( &ps ) );

	/* soltou no meio do golpe: no fim precisa apertar de novo */
	reset();
	PM_SetSaberMove( LS_S_T2B );
	frame( 50, B );
	frame( 50, 0 );
	CHECK( !( ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_SWINGBLOCK ), "soltou: sem swingblock" );
	frame( 50, B );	/* aperta de novo ainda no golpe */
	PM_SetSaberMove( LS_R_T2B );
	frame( 16, B );
	CHECK( RS_IsGuarding( &ps ), "apertou de novo no golpe: vale" );

	/* no ar não vale */
	reset();
	ps.groundEntityNum = ENTITYNUM_NONE;
	PM_SetSaberMove( LS_S_T2B );
	frame( 50, B );
	CHECK( !( ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_SWINGBLOCK ), "no ar: sem swingblock" );
	PM_SetSaberMove( LS_R_T2B );
	ps.groundEntityNum = 0;	/* aterrissou com a tecla segura */
	frame( 16, B );
	CHECK( !RS_IsGuarding( &ps ), "golpe no ar: a guarda não sobe sozinha ao aterrissar" );
	frame( 16, 0 ); frame( 16, B );
	CHECK( RS_IsGuarding( &ps ), "apertando de novo, sobe" );

	/* pulou no meio do golpe: desfaz */
	reset();
	PM_SetSaberMove( LS_S_T2B );
	frame( 50, B );
	ps.groundEntityNum = ENTITYNUM_NONE;
	frame( 16, B );
	CHECK( !( ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_SWINGBLOCK ), "pulou no meio do golpe: swingblock sai" );

	/* desequilíbrio de quem levou um perfeito: a guarda não sobe sozinha nele */
	reset();
	PM_SetSaberMove( LS_S_T2B );
	frame( 50, B );
	PM_SetSaberMove( LS_V1_BR );
	frame( 16, B );
	CHECK( !RS_IsGuarding( &ps ), "desequilíbrio: sem guarda automática" );
	PM_SetSaberMove( LS_READY );
	frame( 16, B );
	CHECK( RS_IsGuarding( &ps ), "acabou o desequilíbrio, ainda segurando: a guarda sobe" );

	/* rs_swingBlock 0: regra antiga (precisa apertar de novo) */
	reset();
	rsParams.rs_swingBlock = 0;
	PM_SetSaberMove( LS_S_T2B );
	frame( 50, B );
	PM_SetSaberMove( LS_R_T2B );
	frame( 16, B );
	CHECK( !RS_IsGuarding( &ps ), "rs_swingBlock 0: segurar no golpe não conta" );

	/* swingblock não encadeia o golpe seguinte (como no MB2): o ataque sai do comando */
	reset();
	PM_SetSaberMove( LS_S_T2B );
	pm->cmd.buttons = B | A;
	RS_FilterCmd();
	CHECK( !( pm->cmd.buttons & A ), "no swingblock o ataque não encadeia" );
	reset();
	PM_SetSaberMove( LS_S_T2B );
	pm->cmd.buttons = A;
	RS_FilterCmd();
	CHECK( pm->cmd.buttons & A, "sem o bloqueio, encadeia normal" );
	reset();
	ps.groundEntityNum = ENTITYNUM_NONE;
	PM_SetSaberMove( LS_S_T2B );
	pm->cmd.buttons = B | A;
	RS_FilterCmd();
	CHECK( pm->cmd.buttons & A, "no ar o bloqueio não segura o encadeamento" );
}

/* 1.3.0: quem levou um perfeito não bloqueia com o braço para trás; preparação do duelo */
static void test_off_balance( void ) {
	int i;

	reset();
	PM_SetSaberMove( LS_V1_BR );
	ps.weaponTime = 900;
	ps.stats[STAT_RS_FLAGS2] = 0;
	frame( 16, B );
	CHECK( !RS_IsGuarding( &ps ) && ( ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GUARDWAIT ), "aperto no desequilíbrio: sem guarda, fica na espera" );
	for ( i = 0; i < 10; i++ ) { frame( 16, 0 ); frame( 16, B ); }
	CHECK( !RS_IsGuarding( &ps ), "metralhar o bloqueio não adianta" );
	hold( 300, 16, B );
	ps.weaponTime = 0;	/* o braço voltou, tecla ainda segura */
	frame( 16, B );
	CHECK( RS_IsGuarding( &ps ) && ( ps.stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ), "braço voltou: guarda, sem direito a perfeito" );
	CHECK( !( ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GUARDWAIT ), "a espera acaba quando a guarda sobe" );

	reset();
	PM_SetSaberMove( LS_V1_BR );
	ps.weaponTime = 900;
	frame( 16, B ); frame( 16, 0 );
	ps.weaponTime = 0;
	frame( 500, 0 ); frame( 16, B );
	CHECK( RS_IsGuarding( &ps ) && !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ), "soltou e apertou depois: guarda normal, com perfeito" );

	/* guarda erguida quando o golpe é rebatido: cai */
	reset();
	frame( 16, B );
	ps.saberBlocked = BLOCKED_PARRY_BROKEN;
	CHECK( !RS_IsGuarding( &ps ), "rebatido: a guarda não vale mais" );
	frame( 16, B );
	CHECK( ps.stats[STAT_RS_GUARD] <= 0, "e cai" );

	reset();
	rsParams.rs_pbOpen = 0;
	PM_SetSaberMove( LS_V1_BR );
	ps.weaponTime = 900;
	frame( 16, B );
	CHECK( RS_IsGuarding( &ps ), "rs_pbOpen 0: como antes" );

	/* o braço para trás dura o mesmo em qualquer estilo e direção */
	{
		static const int style[] = { SS_FAST, SS_MEDIUM, SS_STRONG, SS_DUAL, SS_STAFF };
		int s, m, t;

		for ( s = 0; s < 5; s++ ) for ( m = LS_V1_BR; m <= LS_V1_B_; m++ ) {
			reset();
			ps.fd.saberAnimLevel = ps.fd.saberDrawAnimLevel = style[s];
			ps.saberMove = m; ps.saberBlocked = BLOCKED_NONE; ps.weaponTime = 100 + 90 * s;	/* o que sobrou da animação */
			ps.stats[STAT_RS_FLAGS] |= RS_FLAG_STAGGER;
			frame( 10, 0 );
			for ( t = 0; t < 3000 && RS_OffBalance( &ps ); t += 10 ) { frame( 10, 0 ); if ( ps.weaponTime > 0 ) ps.weaponTime -= 10; }
			if ( t < rsParams.rs_pbOpenTime - 30 || t > rsParams.rs_pbOpenTime + 30 ) CHECK( 0, "estilo %d, golpe %d: aberto %d ms", style[s], m, t );
		}
		CHECK( 1, "aberto pelo mesmo tempo" );
		reset(); rsParams.rs_pbOpenTime = 0;
		ps.saberMove = LS_V1_BR; ps.saberBlocked = BLOCKED_NONE; ps.weaponTime = 500; ps.stats[STAT_RS_FLAGS] |= RS_FLAG_STAGGER;
		frame( 10, 0 );
		CHECK( ps.weaponTime > 850 && ps.weaponTime <= 900, "rs_pbOpenTime 0: animação + rs_pbStagger (%d)", ps.weaponTime );
	}

	/* preparação do duelo */
	reset();
	ps.duelInProgress = qtrue;
	ps.duelTime = serverTime + 2000;
	pm->cmd.serverTime = serverTime;
	pm->cmd.buttons = BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCEPOWER | B | BUTTON_RS_GRAPPLE | BUTTON_WALKING;
	RS_FilterCmd();
	CHECK( pm->cmd.buttons == BUTTON_WALKING, "na contagem os botões de luta não valem (%d)", pm->cmd.buttons );
	pm->cmd.serverTime = serverTime + 2001;
	pm->cmd.buttons = BUTTON_ATTACK;
	RS_FilterCmd();
	CHECK( pm->cmd.buttons & BUTTON_ATTACK, "acabou a contagem: ataca" );
}

/* 1.3.0: gancho, quadro a quadro */
static int slides;
void PM_StepSlideMove( qboolean gravity ) { slides++; VectorMA( pm->ps->origin, pml.frametime, pm->ps->velocity, pm->ps->origin ); }
static qboolean pull( int msec, int buttons, int up ) {
	serverTime += msec;
	pm->cmd.serverTime = serverTime;
	pm->cmd.buttons = buttons;
	pm->cmd.upmove = up;
	pml.msec = msec;
	pml.frametime = msec * 0.001f;
	return RS_GrappleMove();
}
static void hang( void ) {
	reset();
	ps.pm_type = PM_NORMAL;
	ps.stats[STAT_RS_FLAGS2] |= RS_FLAG2_GRAPPLE;
	VectorSet( ps.lastHitLoc, 2000, 0, 600 );
	VectorSet( pml.forward, 1, 0, 0 );
}
static void test_grapple( void ) {
	int		t, step;
	float	top;
	const int G = BUTTON_RS_GRAPPLE;

	reset();
	CHECK( !pull( 8, G, 0 ), "sem gancho preso, o movimento é o normal" );

	for ( step = 4; step <= 32; step *= 2 ) {
		hang();
		top = 0;
		for ( t = 0; t < 6000; t += step ) {
			vec3_t d;
			CHECK( pull( step, G, 0 ), "puxando" );
			if ( VectorLength( ps.velocity ) > top ) top = VectorLength( ps.velocity );
			VectorSubtract( ps.lastHitLoc, ps.origin, d );
			if ( VectorLength( d ) < 40 ) break;
		}
		CHECK( t > 1500 && t < 3200, "2088 unidades em %d ms (quadros de %d ms)", t, step );
		CHECK( top <= rsParams.rs_grappleSpeed + 1, "velocidade máxima %.0f", top );
		for ( t = 0; t < 1000; t += step ) pull( step, G, 0 );
		CHECK( VectorLength( ps.velocity ) < 60, "chega e fica pendurado (%.0f, quadros de %d ms)", VectorLength( ps.velocity ), step );
	}

	hang();
	for ( t = 0; t < 600; t += 8 ) pull( 8, G, 0 );
	top = VectorLength( ps.velocity );
	CHECK( !pull( 8, 0, 0 ) && !RS_Grappling( &ps ) && VectorLength( ps.velocity ) == top, "soltou: o embalo continua" );

	hang();
	for ( t = 0; t < 600; t += 8 ) pull( 8, G, 0 );
	CHECK( !pull( 8, G | BUTTON_ATTACK, 0 ) && !RS_Grappling( &ps ) && VectorLength( ps.velocity ) <= 301, "atacar solta, devagar" );

	hang();
	for ( t = 0; t < 600; t += 8 ) pull( 8, G, 0 );
	CHECK( !pull( 8, G, 127 ) && !RS_Grappling( &ps ) && ps.velocity[2] >= 329, "pular solta com impulso (%.0f)", ps.velocity[2] );

	hang();
	rsParams.rs_grapple = 0;
	CHECK( !pull( 8, G, 0 ), "rs_grapple 0" );

	/* 1.3.1: pose de voo, puxado e depois de solto, até parar no chão */
	hang(); ps.groundEntityNum = ENTITYNUM_NONE; ps.legsAnim = BOTH_RUN1; ps.torsoAnim = BOTH_STAND1; ps.saberMove = LS_READY;
	RS_GrappleFly(); CHECK( ps.legsAnim == BOTH_RUN1, "sem ter saído do chão pelo gancho: nada" );
	pull( 8, G, 0 ); ps.torsoAnim = BOTH_FORCEGRIP_HOLD; RS_GrappleFly(); CHECK( ps.legsAnim == BOTH_FORCEINAIR1 && ps.torsoAnim == BOTH_FORCEGRIP_HOLD && ps.inAirAnim, "puxado: pernas voando, mãos na corda" );
	pull( 8, 0, 0 ); ps.legsAnim = BOTH_INAIR1; RS_GrappleFly(); CHECK( ps.legsAnim == BOTH_FORCEINAIR1 && ps.torsoAnim == BOTH_FORCEINAIR1, "solto: o corpo todo, e a pose encolhida do JKA não fica" );
	ps.torsoAnim = BOTH_A1_T__B_; ps.saberMove = LS_A_T2B; ps.weaponTime = 200; RS_GrappleFly(); CHECK( ps.torsoAnim == BOTH_A1_T__B_ && ps.legsAnim == BOTH_FORCEINAIR1, "golpe no ar: o tronco é dele" );
	ps.saberMove = LS_READY; ps.weaponTime = 0; ps.torsoAnim = BOTH_STAND1; ps.stats[STAT_RS_GUARD] = 5; RS_GrappleFly(); CHECK( ps.torsoAnim == BOTH_STAND1, "guarda no ar: idem" ); ps.stats[STAT_RS_GUARD] = 0;
	ps.groundEntityNum = 0; ps.legsAnim = BOTH_RUN1; ps.legsTimer = 0; VectorSet( ps.velocity, 400, 0, 0 ); RS_GrappleFly(); CHECK( ps.legsAnim == BOTH_RUN1, "raspou no chão: corre" );
	ps.groundEntityNum = ENTITYNUM_NONE; RS_GrappleFly(); CHECK( ps.legsAnim == BOTH_FORCEINAIR1, "e volta a voar na beirada" );
	ps.groundEntityNum = 0; ps.legsTimer = 0; VectorClear( ps.velocity ); RS_GrappleFly(); ps.groundEntityNum = ENTITYNUM_NONE; ps.legsAnim = BOTH_INAIR1; RS_GrappleFly(); CHECK( ps.legsAnim == BOTH_INAIR1, "parou no chão: daí em diante, o JKA" );
	hang(); ps.groundEntityNum = ENTITYNUM_NONE; pull( 8, G, 0 ); pull( 8, 0, 0 ); ps.groundEntityNum = 0; VectorSet( ps.velocity, 300, 0, 0 ); pm->cmd.upmove = 127; RS_GrappleFly(); pm->cmd.upmove = 0;
	ps.groundEntityNum = ENTITYNUM_NONE; ps.legsAnim = BOTH_JUMP1; RS_GrappleFly(); CHECK( ps.legsAnim == BOTH_JUMP1, "pulou do chão: a animação do pulo" );

	hang();
	ps.saberMove = LS_A_T2B;
	ps.weaponTime = 40;
	pml.msec = 16;
	CHECK( RS_GrappleWeapon() && ps.saberMove == LS_READY && ps.weaponTime == 24 && ps.torsoAnim == BOTH_FORCEGRIP_HOLD, "mãos na corda" );
}

static void test_guard_walk( void ) {
	/* correndo na guarda: anda, mas a guarda não é a pesada */
	reset();
	pm->cmd.forwardmove = 127; pm->cmd.rightmove = -127;
	frame( 16, B );	/* ergue a guarda */
	pm->cmd.buttons = B; pm->cmd.forwardmove = 127; pm->cmd.rightmove = -127;
	RS_FilterCmd();
	CHECK( pm->cmd.forwardmove == 64 && pm->cmd.rightmove == -64 && ( pm->cmd.buttons & BUTTON_WALKING ),
		"correndo na guarda: anda (frente %d, lado %d)", pm->cmd.forwardmove, pm->cmd.rightmove );
	CHECK( ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GUARDWALK, "marca a corrida reduzida" );
	RS_PmoveFrame();
	CHECK( !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY ), "andar pela guarda não dá a guarda pesada" );

	/* com a tecla de andar: pesada */
	pm->cmd.buttons = B | BUTTON_WALKING; pm->cmd.forwardmove = 64; pm->cmd.rightmove = 0;
	RS_FilterCmd();
	CHECK( !( ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GUARDWALK ), "tecla de andar: não é reduzida" );
	RS_PmoveFrame();
	CHECK( ps.stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY, "tecla de andar na guarda: pesada" );

	/* sem a guarda (só o golpe ou nada): corre */
	reset();
	pm->cmd.buttons = 0; pm->cmd.forwardmove = 127;
	RS_FilterCmd();
	CHECK( pm->cmd.forwardmove == 127, "sem a guarda: corre" );
	/* tecla apertada neste quadro, guarda ainda não erguida: corre neste quadro */
	pm->cmd.buttons = B; pm->cmd.forwardmove = 127;
	RS_FilterCmd();
	CHECK( pm->cmd.forwardmove == 127, "a guarda ainda não subiu: corre" );
	/* no ar: não mexe */
	reset();
	frame( 16, B );
	ps.groundEntityNum = ENTITYNUM_NONE;
	pm->cmd.buttons = B; pm->cmd.forwardmove = 127;
	RS_FilterCmd();
	CHECK( pm->cmd.forwardmove == 127, "no ar a guarda não freia" );
	/* rs_guardWalk 0 */
	reset();
	rsParams.rs_guardWalk = 0;
	frame( 16, B );
	pm->cmd.buttons = B; pm->cmd.forwardmove = 127;
	RS_FilterCmd();
	CHECK( pm->cmd.forwardmove == 127, "rs_guardWalk 0: corre na guarda" );
}

/* segurar a tecla do sabre (1.1.0): mãos vazias só entram na lista de armas enquanto o sabre está guardado */
static void ask( int weapon ) { pm->cmd.weapon = weapon; pm->cmd.serverTime = serverTime; pm->cmd.buttons = 0; RS_FilterCmd(); }
#define FISTS ( ps.stats[STAT_WEAPONS] & ( 1 << WP_MELEE ) )

static void test_fists( void ) {
	reset(); ps.stats[STAT_WEAPONS] = ( 1 << WP_SABER ) | ( 1 << WP_BLASTER );
	ask( WP_SABER ); CHECK( !FISTS, "com o sabre: sem mãos vazias na lista" );
	ask( WP_MELEE ); CHECK( FISTS, "pediu: entra na lista" );
	ps.weapon = WP_MELEE; ask( WP_MELEE ); CHECK( FISTS, "guardado: continua" );
	ask( WP_SABER ); CHECK( FISTS, "sacando: continua até a troca acabar" );
	ps.weapon = WP_SABER; ask( WP_SABER ); CHECK( !FISTS, "sacou: sai da lista" );
	ps.weapon = WP_BLASTER; ask( WP_MELEE ); CHECK( !FISTS, "com o blaster o pedido não vale" );

	ps.weapon = WP_SABER; ps.duelInProgress = qtrue; ask( WP_MELEE ); CHECK( !FISTS, "em duelo não guarda" );
	ps.duelInProgress = qfalse; ps.saberInFlight = qtrue; ask( WP_MELEE ); CHECK( !FISTS, "sabre arremessado não guarda" );
	ps.saberInFlight = qfalse; ps.saberEntityNum = 0; ask( WP_MELEE ); CHECK( !FISTS, "sabre arrancado não guarda" );
	ps.saberEntityNum = 1; rsParams.rs_fists = 0; ask( WP_MELEE ); CHECK( !FISTS, "rs_fists 0" );
	rsParams.rs_fists = 1; rsParams.rs_enable = 0; ask( WP_MELEE ); CHECK( !FISTS, "rs_enable 0" );
	rsParams.rs_enable = 1; ps.clientNum = MAX_CLIENTS + 5; ask( WP_MELEE ); CHECK( !FISTS, "NPC não" );
	/* quem não tem sabre, e o Siege, ficam como no jogo */
	reset(); ps.stats[STAT_WEAPONS] = 1 << WP_MELEE; ps.weapon = WP_MELEE; ask( WP_MELEE ); CHECK( FISTS, "sem sabre: não mexe" );
	reset(); ps.stats[STAT_WEAPONS] = ( 1 << WP_SABER ) | ( 1 << WP_MELEE ); pm->gametype = GT_SIEGE; ask( WP_SABER ); CHECK( FISTS, "Siege: não mexe" );
}

/* 1.1.1: chute com as mãos livres */
static void test_fists_kick( void ) {
	reset(); ps.weapon = WP_MELEE; CHECK( RS_FistsKick(), "mãos livres: chuta" );
	ps.weapon = WP_SABER; CHECK( !RS_FistsKick(), "com o sabre: o ataque alternativo não muda" );
	ps.weapon = WP_BLASTER; CHECK( !RS_FistsKick(), "com o blaster: não muda" );
	ps.weapon = WP_MELEE; rsParams.rs_fistsKick = 0; CHECK( !RS_FistsKick(), "rs_fistsKick 0: soco nos dois" );
	rsParams.rs_fistsKick = 1; rsParams.rs_enable = 0; CHECK( !RS_FistsKick(), "rs_enable 0" );
	rsParams.rs_enable = 1; pm->gametype = GT_SIEGE; CHECK( !RS_FistsKick(), "Siege não" );
	pm->gametype = GT_FFA; ps.clientNum = MAX_CLIENTS + 1; CHECK( !RS_FistsKick(), "NPC não" );
}

/* 1.2.0: arma de fogo só atira na mira; sem mirar, soco e chute */
static int		events, lastEvent;
void PM_AddEvent( int e ) { events++; lastEvent = e; }
int				WeaponReadyAnim[WP_NUM_WEAPONS] = { [WP_BRYAR_PISTOL] = TORSO_WEAPONREADY2, [WP_BLASTER] = TORSO_WEAPONREADY3, [WP_DISRUPTOR] = TORSO_WEAPONREADY3 };
#define F2 ps.stats[STAT_RS_FLAGS2]
static int gun( int buttons ) { pm->cmd.buttons = buttons; pm->cmd.weapon = ps.weapon; pm->cmd.serverTime = serverTime += 16; ps.commandTime = serverTime; RS_FilterCmd(); return pm->cmd.buttons & ( BUTTON_ATTACK | BUTTON_ALT_ATTACK ); }

static void test_guns( void ) {
	const int atk = BUTTON_ATTACK, alt = BUTTON_ALT_ATTACK, blk = BUTTON_RS_BLOCK;
	int w;

	reset(); ps.weapon = WP_BLASTER; ps.weaponstate = WEAPON_READY; ps.saberEntityNum = 0; ps.pm_type = PM_NORMAL;
	CHECK( gun( 0 ) == 0 && !( F2 & 0x3c ), "parado: nada" );
	CHECK( RS_GunTorsoAnim( &ps ) == TORSO_WEAPONIDLE3, "sem mirar: arma baixa" );
	CHECK( gun( atk ) == 0 && ( F2 & RS_FLAG2_GUNPUNCH ) && !( F2 & RS_FLAG2_GUNKICK ), "ataque sem mirar: soco, e não atira" );
	CHECK( gun( alt ) == 0 && ( F2 & RS_FLAG2_GUNKICK ) && !( F2 & RS_FLAG2_GUNPUNCH ), "alternativo sem mirar: chute, e não atira" );
	gun( 0 );
	CHECK( gun( blk ) == 0 && RS_GunAiming( &ps ), "bloqueio: na mira" );
	CHECK( RS_GunTorsoAnim( &ps ) == TORSO_WEAPONREADY3, "mirando: arma erguida" );
	CHECK( !RS_IsGuarding( &ps ), "mirar não é guarda de sabre" );
	CHECK( gun( blk | atk ) == atk && !( F2 & ( RS_FLAG2_GUNPUNCH | RS_FLAG2_GUNKICK ) ), "mirando: ataque atira" );
	CHECK( gun( blk | alt ) == alt && !( F2 & RS_FLAG2_GUNKICK ), "mirando: alternativo é o tiro especial" );
	/* soltar a mira com o gatilho apertado não vira soco até soltar */
	gun( blk | atk );
	CHECK( gun( atk ) == 0 && !( F2 & RS_FLAG2_GUNPUNCH ), "soltou a mira atirando: para, sem soco" );
	CHECK( gun( atk ) == 0 && !( F2 & RS_FLAG2_GUNPUNCH ), "e continua sem soco enquanto o botão está apertado" );
	gun( 0 ); gun( atk ); CHECK( F2 & RS_FLAG2_GUNPUNCH, "apertou de novo: soco" );
	/* tiro carregado */
	ps.weapon = WP_BRYAR_PISTOL; gun( 0 ); gun( blk | alt ); ps.weaponstate = WEAPON_CHARGING_ALT;
	CHECK( gun( alt ) == alt && RS_GunAiming( &ps ), "soltou a mira carregando: a carga continua" );
	CHECK( gun( 0 ) == 0 && RS_GunAiming( &ps ), "soltou o gatilho: o tiro sai ainda na mira" );
	ps.weaponstate = WEAPON_FIRING; gun( 0 ); CHECK( !RS_GunAiming( &ps ), "tiro saiu: arma abaixa" );
	CHECK( RS_GunTorsoAnim( &ps ) == TORSO_WEAPONIDLE2, "pistola baixa" );
	/* luneta do Disruptor */
	ps.weapon = WP_DISRUPTOR; ps.weaponstate = WEAPON_READY; gun( blk ); ps.zoomMode = 1; events = 0;
	gun( blk ); CHECK( ps.zoomMode == 1 && !events, "luneta fica enquanto mira" );
	gun( 0 ); CHECK( ps.zoomMode == 0 && events == 1 && lastEvent == EV_DISRUPTOR_ZOOMSOUND, "soltou a mira: a luneta sai" );
	ps.zoomMode = 2; gun( 0 ); CHECK( ps.zoomMode == 2, "binóculo não é a luneta" ); ps.zoomMode = 0;
	/* quem fica de fora */
	for ( w = WP_NONE; w < WP_NUM_WEAPONS; w++ ) {
		int out = ( w == WP_NONE || w == WP_STUN_BATON || w == WP_MELEE || w == WP_SABER || w == WP_THERMAL || w == WP_TRIP_MINE || w == WP_DET_PACK || w == WP_EMPLACED_GUN || w == WP_TURRET );
		CHECK( RS_IsFirearm( w ) == !out, "lista de armas de fogo" );
	}
	ps.weapon = WP_THERMAL; CHECK( gun( atk ) == atk, "granada: como no JKA" );
	ps.weapon = WP_BLASTER; ps.m_iVehicleNum = 7; CHECK( gun( atk ) == atk, "no veículo: como no JKA" ); ps.m_iVehicleNum = 0;
	ps.emplacedIndex = 7; CHECK( gun( atk ) == atk, "arma fixa" ); ps.emplacedIndex = 0;
	ps.clientNum = MAX_CLIENTS + 1; CHECK( gun( atk ) == atk && RS_GunTorsoAnim( &ps ) == TORSO_WEAPONREADY3, "NPC atira como sempre" ); ps.clientNum = 0;
	rsParams.rs_gunAim = 0; CHECK( gun( atk ) == atk && !( F2 & 0x3c ), "rs_gunAim 0: como no JKA" ); rsParams.rs_gunAim = 1;
	rsParams.rs_enable = 0; CHECK( gun( atk ) == atk, "rs_enable 0" ); rsParams.rs_enable = 1;
	/* mirar freia como a guarda */
	ps.groundEntityNum = 0; pm->cmd.forwardmove = 127; pm->cmd.rightmove = -127; gun( blk );
	CHECK( pm->cmd.forwardmove == 64 && pm->cmd.rightmove == -64 && ( pm->cmd.buttons & BUTTON_WALKING ), "correndo na mira: anda (%d, %d)", pm->cmd.forwardmove, pm->cmd.rightmove );
	pm->cmd.forwardmove = 127; pm->cmd.rightmove = 0; gun( blk | atk ); CHECK( pm->cmd.forwardmove == 64, "atirando também" );
	pm->cmd.forwardmove = 127; gun( 0 ); CHECK( pm->cmd.forwardmove == 127 && !( pm->cmd.buttons & BUTTON_WALKING ), "sem mirar: corre" );
	pm->cmd.forwardmove = 40; gun( blk ); CHECK( pm->cmd.forwardmove == 40, "devagar: não muda" );
	ps.groundEntityNum = ENTITYNUM_NONE; pm->cmd.forwardmove = 127; gun( blk ); CHECK( pm->cmd.forwardmove == 127, "no ar a mira não freia" ); ps.groundEntityNum = 0;
	rsParams.rs_gunWalk = 0; pm->cmd.forwardmove = 127; gun( blk ); CHECK( pm->cmd.forwardmove == 127, "rs_gunWalk 0: corre mirando" ); rsParams.rs_gunWalk = 1;
	gun( 0 ); pm->cmd.forwardmove = 0;
	/* firmeza do tiro */
	ps.groundEntityNum = 0; VectorSet( ps.velocity, 0, 0, 0 ); CHECK( RS_GunSteady( &ps ), "parado: firme" );
	VectorSet( ps.velocity, 125, 0, 0 ); CHECK( RS_GunSteady( &ps ), "andando: firme" );
	VectorSet( ps.velocity, 180, 180, 0 ); CHECK( !RS_GunSteady( &ps ), "correndo: abre" );
	VectorSet( ps.velocity, 0, 0, 0 ); ps.groundEntityNum = ENTITYNUM_NONE; CHECK( !RS_GunSteady( &ps ), "no ar: abre" );
}

/* 1.2.2: sabre e pistola. Um comando inteiro, na ordem do PmoveSingle; devolve os botões que chegaram ao sabre */
static int shots;
static qboolean pistolFrame;
static int pst( int msec, int buttons ) {
	int left, had = events;
	serverTime += msec; pm->cmd.serverTime = serverTime; pm->cmd.buttons = buttons; pml.msec = msec;
	RS_FilterCmd();
	left = pm->cmd.buttons & ( BUTTON_ATTACK | BUTTON_ALT_ATTACK );
	RS_PmoveFrame();
	pistolFrame = RS_PistolWeapon();
	if ( events > had && lastEvent == EV_RS_PISTOL ) shots++;
	return left;
}
static void pistolOn( int style ) {
	reset(); ps.fd.saberAnimLevel = style; ps.pm_type = PM_NORMAL; ps.groundEntityNum = 0; ps.stats[STAT_RS_FLAGS2] = RS_FLAG2_PISTOL;
	pm->cmd.forwardmove = 0; weaponData[WP_BRYAR_PISTOL].fireTime = 800; shots = 0; fakeKata = fakeRoll = qfalse;
}

static void test_pistol( void ) {
	const int atk = BUTTON_ATTACK, alt = BUTTON_ALT_ATTACK, blk = BUTTON_RS_BLOCK;
	entityState_t es; vec3_t start, dir, org = { 100, 200, 300 }, ang = { 0, 0, 0 };
	qboolean form, aim, pose2;
	int style, i;

	/* a forma só existe com Tavion e Desann, um sabre e a escolha do jogador */
	for ( style = SS_FAST; style < SS_NUM_SABER_STYLES; style++ ) {
		pistolOn( style );
		CHECK( RS_PistolForm( &ps ) == ( style == SS_TAVION || style == SS_DESANN ), "estilo %d", style );
	}
	pistolOn( SS_FAST ); CHECK( pst( 16, alt ) == alt && !pistolFrame, "outro estilo: o alternativo arremessa como sempre" );
	pistolOn( SS_TAVION ); ps.stats[STAT_RS_FLAGS2] = 0; CHECK( pst( 16, alt ) == alt, "sem levar a pistola: idem" );
	pistolOn( SS_TAVION ); rsParams.rs_pistolRule = 0; CHECK( pst( 16, alt ) == alt, "rs_pistolRule 0" );
	pistolOn( SS_TAVION ); ps.duelInProgress = qtrue; CHECK( !RS_PistolForm( &ps ), "duelo privado" );
	pistolOn( SS_TAVION ); ps.stats[STAT_HEALTH] = 0; CHECK( !RS_PistolForm( &ps ), "morto" );

	for ( i = 0; i < 2; i++ ) {
		pistolOn( i ? SS_DESANN : SS_TAVION );
		if ( i ) ps.stats[STAT_RS_FLAGS2] |= RS_FLAG2_PISTOLPOSE2;
		CHECK( pst( 16, atk ) == atk && !pistolFrame, "ataque continua sendo do sabre" );
		pst( 16, 0 );
		CHECK( pst( 10, alt ) == 0 && pistolFrame && RS_PistolAiming( &ps ), "alternativo: mira, e o sabre não é arremessado" );
		CHECK( ps.torsoAnim == ( i ? RS_PISTOL_ANIM2 : RS_PISTOL_ANIM1 ), "pose %d", i + 1 );
		CHECK( !RS_SaberRelaxed( &ps ) && !RS_IsGuarding( &ps ), "nem relaxado nem na guarda" );
		pst( 100, alt ); pst( 10, alt | atk ); CHECK( shots == 0, "ainda puxando: não atira" );
		pst( 40, alt | atk ); CHECK( shots == 1, "mão pronta: atira (%d)", shots );
		pst( 400, alt | atk ); CHECK( shots == 1, "ritmo da pistola" );
		pst( 400, alt | atk ); CHECK( shots == 2, "segurando, repete no ritmo (%d)", shots );
		/* soltar a mira atirando não vira golpe */
		CHECK( pst( 16, atk ) == 0 && !RS_PistolAiming( &ps ), "soltou a mira com o ataque: nada" );
		CHECK( pst( 16, atk ) == 0 && ps.weaponTime == 0, "e nada até soltar o ataque" );
		pst( 16, 0 ); CHECK( pst( 16, atk ) == atk, "apertou de novo: golpe" );
		CHECK( shots == 2, "sem tiro perdido" );
	}

	/* o bloqueio manda */
	pistolOn( SS_TAVION ); pst( 16, alt ); pst( 200, alt | atk ); pst( 0, alt );
	pst( 16, alt | blk ); CHECK( !RS_PistolAiming( &ps ) && RS_IsGuarding( &ps ) && RS_GuardMs( &ps ) == 0, "bloqueio na mira: guarda no mesmo quadro, com a janela do perfeito inteira" );
	pst( 100, alt | blk ); CHECK( !RS_PistolAiming( &ps ) && RS_IsGuarding( &ps ), "segurando os dois: guarda" );
	pst( 16, alt ); pst( 16, alt ); CHECK( RS_PistolAiming( &ps ), "soltou o bloqueio: volta a mirar (a guarda cai num quadro, a mira sobe no outro)" );
	/* espera o golpe acabar */
	pistolOn( SS_TAVION ); PM_SetSaberMove( LS_S_T2B ); ps.weaponTime = 300;
	CHECK( pst( 16, alt ) == 0 && !RS_PistolAiming( &ps ), "no meio do golpe não puxa, nem arremessa" );
	PM_SetSaberMove( LS_READY ); ps.weaponTime = 0; pst( 16, alt ); pst( 16, alt );
	CHECK( RS_PistolAiming( &ps ), "golpe acabou com a tecla segura: puxa" );
	/* o que derruba a mira */
	fakeRoll = qtrue; pst( 16, alt ); CHECK( !RS_PistolAiming( &ps ), "rolamento" ); fakeRoll = qfalse;
	pst( 16, alt ); ps.forceHandExtend = HANDEXTEND_FORCEPUSH; pst( 16, alt ); CHECK( !RS_PistolAiming( &ps ), "mão usando a Força" ); ps.forceHandExtend = HANDEXTEND_NONE;
	pst( 16, alt ); CHECK( RS_PistolAiming( &ps ), "voltou" );
	ps.stats[STAT_RS_BREAK] = 500; ps.stats[STAT_RS_FLAGS] |= RS_FLAG_BROKEN; pst( 16, alt | atk ); CHECK( !RS_PistolAiming( &ps ), "postura quebrada" );
	pistolOn( SS_TAVION ); pst( 16, alt ); ps.fd.saberAnimLevel = SS_MEDIUM; pst( 16, alt ); CHECK( !RS_PistolAiming( &ps ), "trocou de estilo" );
	/* 1.3.0: cadência do estilo: 30% a mais que a pistola comum */
	{
		int k, n[2];
		for ( k = 0; k < 2; k++ ) {
			int t;
			pistolOn( SS_TAVION ); rsParams.rs_pistolRate = k ? 130 : 100;
			for ( t = 0; t < 300; t++ ) pst( 1, alt );
			shots = 0;
			for ( t = 0; t < 24000; t++ ) pst( 1, alt | atk );
			n[k] = shots;
		}
		CHECK( n[0] >= 29 && n[0] <= 31 && n[1] >= 38 && n[1] <= 40, "em 24 s: %d tiros a 100%%, %d a 130%%", n[0], n[1] );
	}
	pistolOn( SS_TAVION ); pst( 16, alt ); ps.weapon = WP_BLASTER; pst( 16, 0 ); CHECK( !( ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_PISTOLAIM ), "trocou de arma" );
	/* 1.3.1: neste estilo o alternativo nunca vira o especial de Tavion ou Desann, em nenhuma ordem */
	for ( i = 0; i < 2; i++ ) {
		int k, leak = 0;
		pistolOn( i ? SS_DESANN : SS_TAVION ); fakeKata = qtrue;
		CHECK( pst( 16, alt | atk ) == atk && pistolFrame && RS_PistolAiming( &ps ), "juntos: mira, não especial" );
		pst( 200, alt | atk ); CHECK( shots == 1, "e atira (%d)", shots );
		pistolOn( i ? SS_DESANN : SS_TAVION ); fakeKata = qtrue; pst( 16, alt ); CHECK( pst( 16, alt | atk ) == atk && RS_PistolAiming( &ps ), "ataque logo depois da mira: continua mirando" );
		/* o caso do Bruno: golpe com o ataque seguro, e então o alternativo junto */
		pistolOn( i ? SS_DESANN : SS_TAVION ); fakeKata = qtrue; pst( 16, atk ); PM_SetSaberMove( LS_A_T2B ); ps.weaponTime = 300;
		for ( k = 0; k < 18; k++ ) leak |= pst( 16, alt | atk );
		CHECK( !leak && !RS_PistolAiming( &ps ), "no meio do golpe, com os dois: nem especial, nem outro golpe" );
		PM_SetSaberMove( LS_READY ); ps.weaponTime = 0; pst( 16, alt | atk ); pst( 16, alt | atk ); CHECK( RS_PistolAiming( &ps ), "golpe acabou: a pistola sobe" );
		pistolOn( i ? SS_DESANN : SS_TAVION ); fakeKata = qtrue; ps.brokenLimbs = 1 << BROKENLIMB_LARM; CHECK( pst( 16, alt | atk ) == atk, "braço esquerdo quebrado: sem mira, o sabre segue" ); ps.brokenLimbs = 0;
		pistolOn( i ? SS_DESANN : SS_TAVION ); fakeKata = qtrue; ps.duelInProgress = qtrue; CHECK( pst( 16, alt | atk ) == ( alt | atk ) && !RS_PistolAiming( &ps ), "duelo privado, os dois botões: o especial vale" );
		CHECK( pst( 16, alt ) == alt && !RS_PistolAiming( &ps ), "duelo privado, só o alternativo: arremesso, como antes" );
		ps.duelInProgress = qfalse; pst( 16, 0 ); CHECK( pst( 16, alt | atk ) == atk && RS_PistolAiming( &ps ), "acabou o duelo: volta a ser a mira" );
	}
	/* mirar freia */
	pistolOn( SS_TAVION ); pm->cmd.forwardmove = 127; pst( 16, alt ); CHECK( pm->cmd.forwardmove == 64, "correndo na mira: anda" );
	/* a linha do tiro: à esquerda dos olhos, na direção do olhar */
	RS_PistolLine( org, 36, ang, start, dir );
	CHECK( fabs( start[0] - 112 ) < 0.01 && fabs( start[1] - 208 ) < 0.01 && fabs( start[2] - 326 ) < 0.01 && dir[0] > 0.999, "saída do tiro (%.1f %.1f %.1f)", start[0], start[1], start[2] );
	/* os outros jogadores veem */
	pistolOn( SS_DESANN ); ps.stats[STAT_RS_FLAGS2] |= RS_FLAG2_PISTOLPOSE2; memset( &es, 0, sizeof( es ) );
	RS_PackPosture( &es, &ps ); RS_UnpackPistol( &es, &form, &aim, &pose2 ); CHECK( form && !aim && pose2, "coldre para os outros" );
	pst( 16, alt ); ps.stats[STAT_RS_POSTURE] = 50; RS_PackPosture( &es, &ps ); RS_UnpackPistol( &es, &form, &aim, &pose2 );
	CHECK( form && aim && pose2 && fabs( RS_UnpackPosture( &es ) - 0.5 ) < 0.01, "mira para os outros, sem mexer na postura" );
}

/* 1.3.2 ------------------------------------------------------------------- */

static void press( int ms, int step ) { hold( ms, step, B ); }

/* a memória em pedaços: cada campo guarda o seu, sem mexer nos outros, e sobrevive à rede */
static void test_memo( void ) {
	static const int bits[RS_MEMO_NUM] = { 8, 1, 1, 4, 5, 1, 6 };
	int f, g, v, want[RS_MEMO_NUM], bad = 0;
	playerState_t other;
	reset();
	for ( v = 0; v < 3000; v++ ) {
		for ( f = 0; f < RS_MEMO_NUM; f++ ) { want[f] = rand() & ( ( 1 << bits[f] ) - 1 ); RS_MemoSet( &ps, f, want[f] ); }
		/* a rede: stats como short com sinal, os 12 campos com 1 bit cada */
		memset( &other, 0, sizeof( other ) );
		other.stats[STAT_RS_MEMO] = (short)( ps.stats[STAT_RS_MEMO] & 0xffff );
		if ( other.stats[STAT_RS_MEMO] != ps.stats[STAT_RS_MEMO] ) bad++;
		#define NETBIT( fld ) { int b; memcpy( &b, &ps.fld, 4 ); if ( b & ~1 ) bad++; b &= 1; memcpy( &other.fld, &b, 4 ); }
		NETBIT( userInt1 ) NETBIT( userInt2 ) NETBIT( userInt3 ) NETBIT( userFloat1 ) NETBIT( userFloat2 ) NETBIT( userFloat3 )
		NETBIT( userVec1[0] ) NETBIT( userVec1[1] ) NETBIT( userVec1[2] ) NETBIT( userVec2[0] ) NETBIT( userVec2[1] ) NETBIT( userVec2[2] )
		for ( g = 0; g < RS_MEMO_NUM; g++ ) if ( RS_MemoGet( &other, g ) != want[g] ) bad++;
	}
	CHECK( !bad, "memória de rede: %d erros", bad );
	RS_MemoClear( &ps );
	for ( g = 0; g < RS_MEMO_NUM; g++ ) CHECK( RS_MemoGet( &ps, g ) == 0, "limpa" );
}

/* horas: vencem no tempo da cvar, com qualquer valor dela e em qualquer ponto do relógio */
static void test_memo_time( void ) {
	static const int cv[] = { 0, 200, 1000, 3000, 5000, 12000, 60000 };
	int i, k;
	for ( i = 0; i < (int)ARRAY_LEN( cv ); i++ )
		for ( k = 0; k < 40; k++ ) {
			int t, over = -1, foverAt = -1, start;
			reset(); rsParams.rs_kickWait = cv[i]; rsParams.rs_feintReset = cv[i];
			serverTime = start = 1000 + rand() % 5000000;
			RS_KickNote( &ps, start ); RS_FeintNote( &ps, start );
			for ( t = 0; t <= cv[i] * 3 + 100; t += 25 ) {
				RS_MemoExpire( &ps, start + t );
				if ( over < 0 && !RS_KickWaitMs( &ps, start + t ) ) over = t;
				if ( foverAt < 0 && !RS_MemoGet( &ps, RS_MEMO_FEINTS ) ) foverAt = t;
				if ( ( over >= 0 && RS_KickWaitMs( &ps, start + t ) ) || ( foverAt >= 0 && RS_MemoGet( &ps, RS_MEMO_FEINTS ) ) ) { CHECK( 0, "voltou sozinho (cvar %d, %d ms)", cv[i], t ); break; }
			}
			CHECK( over >= cv[i] - cv[i] / 50 - 2 && over <= cv[i] + cv[i] / 50 + 26, "chute: espera %d, liberou em %d", cv[i], over );
			CHECK( foverAt >= cv[i] - cv[i] / 20 - 2 && foverAt <= cv[i] + cv[i] / 20 + 26, "finta: volta em %d, voltou em %d", cv[i], foverAt );
		}
}

/* itens 1 e 4 */
static void test_guard_resume( void ) {
	reset(); frame( 10, B ); press( 1000, 10 ); frame( 10, 0 ); hold( 200, 10, 0 ); frame( 10, B );
	CHECK( RS_GuardMs( &ps ) >= 1000 && RS_GuardMs( &ps ) <= 1015, "guarda vazia, reaperto em 210 ms: continua de 1000 (veio %d)", RS_GuardMs( &ps ) );
	CHECK( RS_ResolveBlock( RS_GuardMs( &ps ), ps.stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK, &rsParams ) == RS_BLOCK_NORMAL, "normal, sem perfeito" );
	/* tocar a tecla não renova mais o bloqueio normal */
	{ int i; for ( i = 0; i < 12; i++ ) { press( 200, 10 ); frame( 10, 0 ); hold( 100, 10, 0 ); frame( 10, B ); } }
	CHECK( RS_ResolveBlock( RS_GuardMs( &ps ), qtrue, &rsParams ) == RS_BLOCK_POOR, "tocando a tecla sem defender, o bloqueio vira ruim (%d ms)", RS_GuardMs( &ps ) );
	/* esperou a trava: do zero, com perfeito */
	frame( 10, 0 ); hold( 400, 10, 0 ); frame( 10, B );
	CHECK( RS_GuardMs( &ps ) == 0 && !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ), "410 ms solto: do zero" );
	/* toque curtíssimo repetido: continua sem perfeito */
	reset(); frame( 10, B ); press( 30, 10 ); frame( 10, 0 ); hold( 60, 10, 0 ); frame( 10, B );
	CHECK( ( ps.stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ) && RS_GuardMs( &ps ) >= 30 && RS_GuardMs( &ps ) < 45, "toque: continua de 30 (%d)", RS_GuardMs( &ps ) );
	/* defendeu um golpe: livre na hora, uma vez */
	reset(); frame( 10, B ); press( 1500, 10 ); RS_MemoSet( &ps, RS_MEMO_DEFENDED, 1 ); press( 100, 10 ); frame( 10, 0 ); frame( 10, 0 ); frame( 10, B );
	CHECK( RS_GuardMs( &ps ) == 0 && !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ), "defendeu: reaperta do zero, com perfeito (%d)", RS_GuardMs( &ps ) );
	press( 100, 10 ); frame( 10, 0 ); frame( 10, 0 ); frame( 10, B );
	CHECK( ( ps.stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ) && RS_GuardMs( &ps ) >= 100, "a seguinte, vazia: trava" );
	/* golpear zera o relógio antigo: o swingblock não herda um bloqueio ruim */
	reset(); ps.groundEntityNum = 0; frame( 10, B ); press( 2500, 10 ); frame( 10, 0 );
	PM_SetSaberMove( LS_A_T2B ); hold( 200, 10, B ); PM_SetSaberMove( LS_READY ); frame( 10, B ); frame( 10, B );
	CHECK( RS_IsGuarding( &ps ) && RS_GuardMs( &ps ) < 30, "ataque rápido e swingblock: guarda nova (%d ms)", RS_GuardMs( &ps ) );
	/* a guarda caiu por outro motivo (mão usando a Força): sem tempo a continuar */
	reset(); frame( 10, B ); press( 2500, 10 ); ps.forceHandExtend = HANDEXTEND_FORCEPUSH; frame( 10, B ); ps.forceHandExtend = HANDEXTEND_NONE; frame( 10, 0 ); frame( 10, B );
	CHECK( RS_GuardMs( &ps ) == 0, "Força no meio da guarda: do zero (%d)", RS_GuardMs( &ps ) );
	/* desligadas, as regras de antes */
	reset(); rsParams.rs_guardResume = 0; frame( 10, B ); press( 1000, 10 ); frame( 10, 0 ); frame( 10, B );
	CHECK( RS_GuardMs( &ps ) == 0 && ( ps.stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK ), "rs_guardResume 0: como na 1.3.1" );
	reset(); rsParams.rs_guardFree = 0; frame( 10, B ); press( 50, 10 ); RS_MemoSet( &ps, RS_MEMO_DEFENDED, 1 ); frame( 10, 0 ); frame( 10, B );
	CHECK( ps.stats[STAT_RS_FLAGS] & RS_FLAG_MASHLOCK, "rs_guardFree 0: a trava vale sempre" );
}

/* item 3 */
static void test_feint_cost( void ) {
	static const struct { int style, whole, chain; } lim[] = { { SS_FAST, 369, 97 }, { SS_TAVION, 216, 131 }, { SS_MEDIUM, 344, 131 }, { SS_STRONG, 760, 191 }, { SS_DESANN, 531, 174 }, { SS_DUAL, 412, 153 }, { SS_STAFF, 403, 148 } };
	int i, want = 0;
	for ( i = 0; i < (int)ARRAY_LEN( lim ); i++ ) {
		int c;
		for ( c = 0; c < 2; c++ ) {
			const int l = c ? lim[i].chain : lim[i].whole;
			reset(); ps.fd.saberAnimLevel = lim[i].style;
			PM_SetSaberMove( c ? LS_A_T2B : LS_S_T2B );
			CHECK( RS_FeintLimit( &ps ) == l, "estilo %d %s: limite %d (veio %d)", lim[i].style, c ? "encadeado" : "inteiro", l, RS_FeintLimit( &ps ) );
			ps.stats[STAT_RS_SWING] = l + 1; CHECK( RS_CanFeint( &ps ), "no limite: finta" );
			ps.stats[STAT_RS_SWING] = l + 2; CHECK( !RS_CanFeint( &ps ), "depois: não" );
			ps.saberMove = LS_T1_BR__R; CHECK( RS_CanFeint( &ps ), "entre dois golpes: dá para cancelar" );
		}
	}
	reset(); ps.fd.saberAnimLevel = SS_MEDIUM;
	for ( i = 1; i <= 5; i++ ) {
		PM_SetSaberMove( LS_S_T2B ); frame( 100, 0 ); frame( 16, BUTTON_RS_FEINT ); frame( 200, 0 ); want += 4 * i;
		CHECK( ps.stats[STAT_RS_POSTURE] == want, "finta %d: %d (veio %d)", i, want, ps.stats[STAT_RS_POSTURE] );
	}
	hold( 2700, 50, 0 ); CHECK( RS_FeintCost( &ps ) == 24, "2,9 s depois: ainda conta (%d)", RS_FeintCost( &ps ) );
	hold( 300, 50, 0 ); CHECK( RS_FeintCost( &ps ) == 4, "3,2 s sem fintar: volta a 4 (%d)", RS_FeintCost( &ps ) );
	/* o custo pode quebrar a própria Postura */
	ps.stats[STAT_RS_POSTURE] = 97; PM_SetSaberMove( LS_S_T2B ); frame( 50, 0 ); frame( 16, BUTTON_RS_FEINT );
	CHECK( RS_PostureBroken( &ps ) && ps.weaponTime >= 2900, "finta com a Postura no limite: quebra (%d ms sem atacar)", ps.weaponTime );
	reset(); rsParams.rs_feintPosture = 0; PM_SetSaberMove( LS_S_T2B ); frame( 50, 0 ); frame( 16, BUTTON_RS_FEINT );
	CHECK( ps.stats[STAT_RS_POSTURE] == 0 && ps.saberMove == LS_READY, "rs_feintPosture 0: de graça" );
}

/* item 6, a parte da tecla (o chute em si é do bg_saber.c, testado no motor) */
static void test_kick_key( void ) {
	const int K = BUTTON_RS_KICK;
	#define CMD( b ) ( serverTime += 16, pm->cmd.serverTime = serverTime, pm->cmd.buttons = ( b ), RS_FilterCmd() )
	reset(); CMD( K ); CHECK( RS_KickWanted() && RS_StaffThrows( &ps ), "sabre na mão: pode chutar" );
	RS_KickNote( &ps, serverTime ); CMD( K ); CHECK( !RS_KickWanted() && RS_KickWaitMs( &ps, serverTime ) > 4800, "acabou de chutar: espera (%d)", RS_KickWaitMs( &ps, serverTime ) );
	serverTime += 5100; CMD( K ); RS_PmoveFrame(); CHECK( RS_KickWanted() && !RS_MemoGet( &ps, RS_MEMO_KICKON ), "5,1 s depois: pode" );
	ps.stats[STAT_RS_BREAK] = 500; CMD( K ); CHECK( !RS_KickWanted(), "Postura quebrada ou abertura: não" ); ps.stats[STAT_RS_BREAK] = 0;
	ps.duelInProgress = qtrue; ps.duelTime = serverTime + 1000; CMD( K ); CHECK( !( pm->cmd.buttons & K ), "contagem do duelo: não" ); ps.duelInProgress = qfalse;
	rsParams.rs_kick = 0; CMD( K ); CHECK( !RS_KickWanted() && !RS_StaffThrows( &ps ), "rs_kick 0: como no JKA" ); rsParams.rs_kick = 1;
	ps.clientNum = MAX_CLIENTS; CHECK( !RS_StaffThrows( &ps ), "NPC segue o JKA" ); ps.clientNum = 0;
	/* mãos livres e arma de fogo usam a mesma tecla e a mesma espera */
	ps.weapon = WP_MELEE; CMD( K | BUTTON_ATTACK ); CHECK( ( pm->cmd.buttons & ( BUTTON_ATTACK | BUTTON_ALT_ATTACK ) ) == BUTTON_ALT_ATTACK, "mãos livres: vira o chute" );
	ps.weapon = WP_BLASTER; CMD( K | B ); CHECK( ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GUNKICK, "arma de fogo, até na mira" );
	RS_KickNote( &ps, serverTime ); CMD( K | B ); CHECK( !( ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GUNKICK ) && ( ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GUNAIM ), "na espera: segue mirando" );
	/* o passo do chute: só na subida da perna, na direção dele, e só com a tecla própria */
	{
		static const struct { int anim, timer, f, r; } st[] = { { BOTH_A7_KICK_F, 600, 110, 0 }, { BOTH_A7_KICK_B, 600, -110, 0 }, { BOTH_A7_KICK_R, 600, 0, 110 }, { BOTH_A7_KICK_L, 600, 0, -110 }, { BOTH_A7_KICK_F, 390, 0, 0 }, { BOTH_A7_KICK_F_AIR, 600, 0, 0 } };
		int k;
		for ( k = 0; k < (int)ARRAY_LEN( st ); k++ ) {
			reset(); ps.groundEntityNum = 0; RS_KickNote( &ps, serverTime ); ps.legsAnim = st[k].anim; ps.legsTimer = st[k].timer; pm->cmd.forwardmove = pm->cmd.rightmove = 0;
			RS_KickStepCmd(); CHECK( pm->cmd.forwardmove == st[k].f && pm->cmd.rightmove == st[k].r, "passo %d: %d %d", k, pm->cmd.forwardmove, pm->cmd.rightmove );
		}
		reset(); ps.groundEntityNum = 0; ps.legsAnim = BOTH_A7_KICK_F; ps.legsTimer = 600; pm->cmd.forwardmove = 0; RS_KickStepCmd(); CHECK( pm->cmd.forwardmove == 0, "sem o chute da tecla: parado" );
	}
	/* golpe em quem está caído: sem custo nem abertura */
	reset(); RS_OnSaberMove( LS_READY, LS_STABDOWN ); CHECK( ps.stats[STAT_RS_POSTURE] == 0, "golpe no caído não custa Postura" );
	RS_OnSaberMove( LS_STABDOWN, LS_READY ); CHECK( !( ps.stats[STAT_RS_FLAGS] & RS_FLAG_OPENING ), "nem deixa abertura" );
	reset(); PM_SetSaberMove( LS_A_LUNGE ); CHECK( ps.stats[STAT_RS_POSTURE] == 20, "os outros especiais continuam custando" );
}

int main( void ) {
	test_pistol();
	test_guns();
	test_fists();
	test_fists_kick();
	test_guard_timing();
	test_mashlock();
	test_guard_break();
	test_swing_and_feint();
	test_stagger();
	test_disabled_and_no_saber();
	test_special();
	test_heavy();
	test_memo();
	test_memo_time();
	test_guard_resume();
	test_feint_cost();
	test_kick_key();
	test_locomotion();
	test_break_pose();
	test_release_parry();
	test_quick_attack();
	test_swingblock();
	test_guard_walk();
	test_off_balance();
	test_grapple();
	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
