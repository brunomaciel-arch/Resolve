/*
RESOLVE — contato das lâminas (cg_resolve_contact.c), fora do jogo.

As contas: girar uma lâmina em volta do ombro até ela tocar a outra. O que se
confere é o resultado de verdade: aplica o giro e mede a distância. E as regras:
em que avisos vale, quanto o golpe para, e a faísca que não se perde.
O esqueleto (ossos, animação) só dá para conferir no motor: rs_contactDebug 1 a 3.
*/

#include "cg_local.h"
#include "cg_resolve.h"
#include "ghoul2/G2.h"
#include "cg_resolve_bones.h"

cg_t				cg;
cgs_t				cgs;
centity_t			cg_entities[MAX_GENTITIES];
rsParams_t			rsParams;
vmCvar_t			rs_contact, rs_contactStop, rs_contactBody, rs_contactDebug;
int					cg_saberFlashTime;
vec3_t				cg_saberFlashPos;
float				cg_saberFlashScale;
static cgameImport_t imp;
cgameImport_t		*trap = &imp;

static int fails, checks, played;
#define CHECK( c, ... ) do { checks++; if ( !( c ) ) { fails++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

qboolean BG_KickMove( int m ) { return m == LS_KICK_F ? qtrue : qfalse; }
qboolean BG_KickingAnim( int a ) { return qfalse; }
qboolean CG_RsSimulating( void ) { return qfalse; }
static int unseen = -1, blades;
sfxHandle_t CG_RsBladeSound( int kind, int attacker, int flags ) { return 88; }
qboolean CG_RsUnseen( int e ) { return e == unseen ? qtrue : qfalse; }
static void soundPlay( const vec3_t o, int e, int ch, sfxHandle_t s ) { if ( s == 88 ) blades++; }
qboolean CG_RsBladeMotion( int e, vec3_t tip, vec3_t vel ) { VectorSet( vel, 0, 900, 0 ); return qtrue; }
static void fxPlay( int id, const vec3_t o, const vec3_t d, int v, int r, qboolean p ) { played++; }
static void lightAdd( const vec3_t o, float i, float r, float g, float b ) {}
static int fxReg( const char *n ) { return 1; }

static float rnd( float a, float b ) { return a + ( b - a ) * ( rand() / (float)RAND_MAX ); }
static void rndDir( vec3_t v ) { do { VectorSet( v, rnd( -1, 1 ), rnd( -1, 1 ), rnd( -1, 1 ) ); } while ( VectorNormalize( v ) < 0.2f ); }

static void math( void ) {
	int		i, met = 0;
	float	worst = 0.0f;

	for ( i = 0; i < 20000; i++ ) {	// dois ombros, duas lâminas, um ponto: depois dos dois giros elas se cruzam nele
		vec3_t	S[2] = { { 0, -8, 45 }, { 55, 8, 45 } }, base[2], dir[2], at, from, to, v, mid;
		rsMat_t	m;
		float	t, a[2], gap;
		int		k;

		VectorSet( at, rnd( 15, 40 ), rnd( -20, 20 ), rnd( 25, 65 ) );
		for ( k = 0; k < 2; k++ ) {
			VectorSet( base[k], S[k][0] + rnd( -18, 18 ), S[k][1] + rnd( -18, 18 ), S[k][2] + rnd( -18, 18 ) );
			rndDir( dir[k] );
			t = 0.6f;
			a[k] = CG_RsBladeReach( S[k], base[k], dir[k], 40, at, &t, from, to );
			if ( a[k] < 0.0f || a[k] > DEG2RAD( 170 ) )
				break;
			CHECK( t >= 0.0f && t <= 1.0f, "ponto fora da lamina: %f", t );
			RsArc( from, to, m );
			VectorSubtract( base[k], S[k], v );
			RsTurn( m, v, base[k] );
			VectorAdd( base[k], S[k], base[k] );
			VectorCopy( dir[k], v );
			RsTurn( m, v, dir[k] );
		}
		if ( k < 2 )
			continue;
		met++;
		gap = CG_RsBladeGap( base[0], dir[0], 40, base[1], dir[1], 40, mid );
		if ( gap > worst )
			worst = gap;
	}
	CHECK( met > 3000, "poucos encontros: %d", met );
	CHECK( worst < 0.05f, "distancia depois dos giros: %f", worst );
	printf( "  %d encontros em 20000 sorteios, distancia maxima %.4f\n", met, worst );

	{	// distância entre lâminas: casos de resposta conhecida
		vec3_t a = { 0, 0, 0 }, x = { 1, 0, 0 }, b = { 5, 3, 0 }, z = { 0, 0, 1 }, far = { 50, 0, 0 }, mid;
		CHECK( fabsf( CG_RsBladeGap( a, x, 40, b, z, 40, mid ) - 3.0f ) < 0.001f, "cruzadas" );
		CHECK( fabsf( CG_RsBladeGap( a, x, 40, far, x, 40, mid ) - 10.0f ) < 0.001f, "em fila" );
		CHECK( fabsf( CG_RsBladeGap( a, x, 40, b, x, 40, mid ) - 3.0f ) < 0.001f, "paralelas" );
	}
}

static int waiting( void ) {	// a faísca saiu na hora (o JKA desenha), ou ficou esperando o contato?
	vec3_t o = { 0, 0, 0 }, d = { 0, 0, 1 };
	return CG_RsContactSpark( 2, o, d, 5, qtrue ) ? 1 : 0;
}

static void ready( int n ) {
	centity_t *e = &cg_entities[n];
	memset( e, 0, sizeof( *e ) );
	e->currentState.number = n;
	e->currentState.eType = ET_PLAYER;
	e->currentState.weapon = WP_SABER;
	e->ghoul2 = (void *)0x1000;
	e->currentValid = qtrue;
}

static int accepted( int kind, int flags ) {	// sem esqueleto: só se vê se o aviso virou um contato
	int ok;
	CG_RsContactReset();
	CG_RsContactEvent( kind, 1, 2, flags );
	cg_entities[1].ghoul2 = cg_entities[2].ghoul2 = NULL;	// RcPrepare desiste sem tocar no motor
	ok = CG_RsContactCount();
	ready( 1 );
	ready( 2 );
	return ok;
}

static void rules( void ) {
	rsParams.rs_enable = 0;
	CHECK( !waiting(), "servidor sem o mod: a faisca e o som do JKA" );
	rsParams.rs_enable = 1;
	rs_contact.integer = 1;
	rs_contactStop.value = 1.0f;
	imp.FX_PlayEffectID = fxPlay;
	imp.FX_RegisterEffect = fxReg;
	imp.S_StartSound = soundPlay;
	imp.R_AddLightToScene = lightAdd;
	cg.time = 5000;
	ready( 1 );
	ready( 2 );
	CHECK( accepted( RS_EV_PERFECT, 0 ) == 1, "perfeito" );
	CHECK( accepted( RS_EV_NORMAL, 0 ) == 1, "normal" );
	CHECK( accepted( RS_EV_POOR, 0 ) == 1, "ruim" );
	CHECK( accepted( RS_EV_CLASH, 0 ) == 1, "choque" );
	CHECK( accepted( RS_EV_NORMAL, RS_EVF_SHOT ) == 0, "tiro defendido" );
	unseen = 2;
	CHECK( accepted( RS_EV_NORMAL, 0 ) == 0, "golpe de quem esta invisivel: o meu braco nao denuncia a lamina" );
	unseen = -1;
	CHECK( accepted( RS_EV_BREAK, 0 ) == 0, "quebra" );
	CHECK( accepted( RS_EV_KICK, 0 ) == 0, "chute que acertou" );
	cg_entities[2].currentState.saberMove = LS_KICK_F;
	CHECK( accepted( RS_EV_NORMAL, 0 ) == 0, "chute defendido" );
	cg_entities[2].currentState.weapon = WP_MELEE;
	CHECK( accepted( RS_EV_NORMAL, 0 ) == 0, "soco defendido" );
	cg_entities[2].currentState.saberInFlight = qtrue;
	CHECK( accepted( RS_EV_NORMAL, 0 ) == 0, "sabre arremessado" );
	cg_entities[1].currentState.eFlags = EF_DEAD;
	CHECK( accepted( RS_EV_NORMAL, 0 ) == 0, "morto" );
	rs_contact.integer = 0;
	CHECK( accepted( RS_EV_PERFECT, 0 ) == 0, "desligado" );
	CG_RsContactReset(); played = blades = 0; waiting(); CG_RsContactFrame();
	CHECK( played == 1 && blades == 1, "desligado: faisca onde o servidor mandou, com o som das laminas (%d, %d)", played, blades );
	rs_contact.integer = 1;

	CHECK( CG_RsContactHold( RS_EV_PERFECT ) > CG_RsContactHold( RS_EV_NORMAL ) && CG_RsContactHold( RS_EV_NORMAL ) > CG_RsContactHold( RS_EV_POOR ), "ordem das paradas" );
	CHECK( CG_RsContactHold( RS_EV_PERFECT ) <= 120, "parada longa demais" );
	rs_contactStop.value = 9.0f;
	CHECK( CG_RsContactHold( RS_EV_PERFECT ) <= 240, "sem teto" );
	rs_contactStop.value = 0.0f;
	CHECK( CG_RsContactHold( RS_EV_PERFECT ) == 0, "desligada" );
	rs_contactStop.value = 1.0f;

	// faísca sem contato: sai no mesmo quadro, uma vez, onde o servidor mandou
	CG_RsContactReset();
	played = blades = 0;
	CHECK( waiting(), "espera o fim do quadro" );
	CG_RsContactFrame();
	CHECK( played == 1, "faisca perdida ou repetida: %d", played );
	CG_RsContactFrame();
	CHECK( played == 1, "faisca repetida: %d", played );
	CHECK( blades == 1, "sem contato, o som das laminas uma vez: %d", blades );

	// o choque já teve o som das lâminas: não toca outro por cima
	CG_RsContactReset();
	blades = 0;
	waiting();
	CG_RsContactSounded( 1, 2 );
	CG_RsContactFrame();
	CHECK( blades == 0, "dois sons no mesmo choque" );
	cg.time += 400;
	waiting();
	CG_RsContactFrame();
	CHECK( blades == 1, "o silencio dura so aquele choque: %d", blades );
}

int main( void ) {
	srand( 7 );
	math();
	rules();
	printf( "%d verificacoes, %d falhas\n", checks, fails );
	return fails ? 1 : 0;
}
