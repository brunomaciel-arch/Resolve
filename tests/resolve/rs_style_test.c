/* RESOLVE 1.1.0: conjuntos de estilo, tecla, comando, bots e limite de combo, com o código real do servidor */
#include <stdio.h>
#include "g_local.h"
#include "bg_resolve.h"
#include "rs_main.h"

static int checks, fails, skill = 4;
#define CHECK( c, ... ) do { checks++; if ( !( c ) ) { fails++; printf( "FALHOU: " __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

level_locals_t level;
gentity_t g_entities[MAX_GENTITIES];
static gclient_t cl[4];
static gameImport_t imp;
gameImport_t *trap = &imp;
static char argv1[64], said[256];

int RS_BotSkillLevel( int n ) { (void)n; return skill; }
static void F_Argv( int n, char *b, int l ) { (void)n; Q_strncpyz( b, argv1, l ); }
static void F_Say( int c, const char *t ) { (void)c; Q_strncpyz( said, t, sizeof( said ) ); }
qboolean WP_UseFirstValidSaberStyle( saberInfo_t *a, saberInfo_t *b, int h, int *s ) { (void)a; (void)b; (void)h; (void)s; return qfalse; }

static void kit( gentity_t *e, int main, int pair ) {
	char u[MAX_INFO_STRING] = "";
	Info_SetValueForKey( u, "rs_styleMain", va( "%i", main ) );
	Info_SetValueForKey( u, "rs_stylePair", va( "%i", pair ) );
	RS_StyleUserinfo( e, u );
}
static void key( gentity_t *e ) { RS_SetStyle( e, RS_StyleNext( e, e->client->ps.fd.saberAnimLevel ) ); }
static void cmd( gentity_t *e, const char *a ) { Q_strncpyz( argv1, a, sizeof( argv1 ) ); said[0] = 0; Cmd_RsStyle_f( e ); }

int main( void ) {
	gentity_t *e = &g_entities[0], *b = &g_entities[1];
	int i, st;

	imp.Argv = F_Argv; imp.SendServerCommand = F_Say;
	RS_ParamsDefault( &rsParams );
	for ( i = 0; i < 4; i++ ) {
		g_entities[i].s.number = i; g_entities[i].client = &cl[i]; g_entities[i].health = 100;
		cl[i].pers.connected = CON_CONNECTED; cl[i].ps.weapon = WP_SABER; cl[i].ps.fd.saberAnimLevel = SS_FAST;
		cl[i].ps.fd.forcePowerLevel[FP_SABER_OFFENSE] = 1;
	}
#define CUR	( e->client->ps.fd.saberAnimLevel )
	// clássico: os três, mesmo com Ataque de sabre nível 1
	kit( e, 0, 2 );
	CHECK( RS_StyleKit( e ) == 0xE, "conjunto clássico" );
	key( e ); CHECK( CUR == SS_MEDIUM, "tecla 1" ); key( e ); CHECK( CUR == SS_STRONG, "tecla 2" ); key( e ); CHECK( CUR == SS_FAST, "tecla 3" );
	// todos os pares: a tecla só passa pelos dois
	for ( i = 0; i < 6; i++ ) {
		int main = i < 3 ? SS_DESANN : SS_TAVION, pair = 1 + i % 3, n;
		kit( e, 0, 2 ); kit( e, main, pair );
		CHECK( CUR == main, "escolher já entra no estilo (%d+%d deu %d)", main, pair, CUR );
		for ( n = 0; n < 4; n++ ) { key( e ); CHECK( CUR == ( n % 2 ? main : pair ), "tecla no par %d+%d", main, pair ); }
	}
	// Desann e Tavion juntos não dá; valores estranhos viram clássico ou Médio
	kit( e, SS_DESANN, SS_TAVION ); CHECK( RS_StyleKit( e ) == ( ( 1 << SS_DESANN ) | ( 1 << SS_MEDIUM ) ), "Desann + Tavion" );
	kit( e, 7, 99 ); CHECK( RS_StyleKit( e ) == 0xE, "valor inválido" ); CHECK( CUR <= SS_STRONG, "volta para o clássico" );
	// Saber & Blaster Pistol (1.2.2): só um estilo, a tecla não troca, e só ele leva a pistola
	for ( i = 0; i < 2; i++ ) {
		int base = i ? SS_DESANN : SS_TAVION;
		char u[MAX_INFO_STRING] = "";
		e->client->ps.stats[STAT_HEALTH] = 100; e->client->ps.saberEntityNum = 1;
		kit( e, 0, 2 ); kit( e, SS_TAVION, SS_FAST ); key( e ); RS_PistolThink( e );
		CHECK( CUR == SS_FAST && !( e->client->ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_PISTOL ), "Tavion + 1 não leva a pistola" );
		Info_SetValueForKey( u, "rs_styleMain", "6" ); Info_SetValueForKey( u, "rs_stylePair", "1" ); Info_SetValueForKey( u, "rs_pistolStyle", va( "%i", base ) );
		RS_PistolUserinfo( e, u ); RS_StyleUserinfo( e, u ); RS_PistolThink( e );
		CHECK( RS_StyleKit( e ) == ( 1 << base ) && CUR == base, "Saber & Blaster Pistol com %d (deu %d)", base, CUR );
		CHECK( RS_PistolForm( &e->client->ps ), "leva a pistola" );
		key( e ); CHECK( CUR == base, "a tecla não sai dele" );
		cmd( e, "medio" ); CHECK( CUR == base && strstr( said, "conjunto" ), "nem o comando" );
		rsParams.rs_pistolRule = 0; RS_PistolThink( e ); key( e );
		CHECK( CUR == SS_FAST && !( e->client->ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_PISTOL ), "servidor sem a pistola: vale como %d + 1", base );
		rsParams.rs_pistolRule = 1;
	}
	kit( e, 0, 2 ); RS_PistolThink( e ); CHECK( RS_StyleKit( e ) == 0xE && !( e->client->ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_PISTOL ), "de volta ao clássico" );
	// no meio do golpe, a troca espera
	e->client->ps.weaponTime = 300; st = CUR; kit( e, SS_TAVION, SS_FAST );
	CHECK( CUR == st && e->client->saberCycleQueue == SS_TAVION, "troca no golpe entra na fila" );
	e->client->ps.weaponTime = 0; e->client->saberCycleQueue = 0; CUR = SS_TAVION;
	// comando direto
	cmd( e, "Rapido" ); CHECK( CUR == SS_FAST && !said[0], "/rs_style rapido" );
	cmd( e, "5" ); CHECK( CUR == SS_TAVION, "/rs_style 5" );
	cmd( e, "forte" ); CHECK( CUR == SS_TAVION && strstr( said, "conjunto" ), "/rs_style fora do conjunto" );
	cmd( e, "" ); CHECK( strstr( said, "Uso" ) != NULL, "/rs_style sem nome" );
	// renascer: estilo da sessão, se valer; senão o principal
	CHECK( RS_StyleFor( e, SS_FAST ) == SS_FAST && RS_StyleFor( e, SS_STRONG ) == SS_TAVION && RS_StyleFor( e, 0 ) == SS_TAVION, "renascer" );
	// cabo que proíbe o estilo
	e->client->saber[0].stylesForbidden = 1 << SS_TAVION; CHECK( RS_StyleKit( e ) == ( 1 << SS_FAST ), "cabo proíbe Tavion" );
	e->client->saber[0].stylesForbidden = ( 1 << SS_TAVION ) | ( 1 << SS_FAST ); CHECK( RS_StyleKit( e ) != 0, "cabo proíbe tudo" );
	e->client->saber[0].stylesForbidden = 0;
	// regra do JKA: dois sabres, bastão, Siege, cvar desligada, mod desligado
	strcpy( e->client->saber[1].model, "x" ); CHECK( !RS_StyleKit( e ), "dois sabres" ); e->client->saber[1].model[0] = 0;
	e->client->saber[0].saberFlags = SFL_TWO_HANDED; CHECK( !RS_StyleKit( e ), "bastão" ); e->client->saber[0].saberFlags = 0;
	level.gametype = GT_SIEGE; CHECK( !RS_StyleKit( e ), "Siege" ); level.gametype = GT_FFA;
	rsParams.rs_allStyles = 0; CHECK( !RS_StyleKit( e ) && RS_StyleFor( e, SS_DESANN ) == 1, "rs_allStyles 0 respeita o nível de Ataque" ); rsParams.rs_allStyles = 1;
	rsParams.rs_enable = 0; CHECK( !RS_StyleKit( e ) && !RS_ComboMax( SS_TAVION ), "rs_enable 0" ); rsParams.rs_enable = 1;
	// bots: Mestre e Grão-Mestre usam os novos; os outros, o clássico
	b->r.svFlags = SVF_BOT;
	skill = 2; CHECK( RS_StyleKit( b ) == 0xE, "bot Cavaleiro" );
	skill = 4; CHECK( RS_StyleKit( b ) == ( ( 1 << SS_DESANN ) | ( 1 << SS_FAST ) ), "bot 1: Desann e Rápido" );
	CHECK( RS_BotStyle( b, 2 ) && b->client->ps.fd.saberAnimLevel == SS_DESANN, "bot: mais forte" );
	CHECK( RS_BotStyle( b, 0 ) && b->client->ps.fd.saberAnimLevel == SS_FAST, "bot: mais rápido" );
	CHECK( RS_BotStyle( b, -1 ) && b->client->ps.fd.saberAnimLevel == SS_FAST, "bot: fica" );
	// combo
	{
		static const struct { int style, max; } c[] = { { SS_FAST, 5 }, { SS_TAVION, 5 }, { SS_DESANN, 4 }, { SS_DUAL, 5 }, { SS_STAFF, 5 } };
		playerState_t ps;
		memset( &ps, 0, sizeof( ps ) );
		for ( i = 0; i < 5; i++ ) {
			ps.fd.saberAnimLevel = c[i].style;
			ps.saberAttackChainCount = c[i].max - 1; CHECK( !RS_ComboDone( &ps ), "combo curto demais, estilo %d", c[i].style );
			ps.saberAttackChainCount = c[i].max; CHECK( RS_ComboDone( &ps ), "combo não acaba, estilo %d", c[i].style );
		}
		ps.fd.saberAnimLevel = SS_MEDIUM; ps.saberAttackChainCount = 16; CHECK( !RS_ComboDone( &ps ), "Médio é o do JKA" );
		rsParams.rs_comboTavion = 0; ps.fd.saberAnimLevel = SS_TAVION; CHECK( !RS_ComboDone( &ps ), "0 = sem limite" );
	}
	printf( "estilos: %d verificações, %d falhas\n", checks, fails );
	return fails != 0;
}
