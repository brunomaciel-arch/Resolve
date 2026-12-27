/*
RESOLVE — teste do /rs_info do servidor com o código real do mod
(rs_main.c + g_cvar.c), usando um "motor falso" mínimo no lugar do jogo.

Verifica que:
  - todas as cvars rs_* são registradas com o padrão certo;
  - /rs_info, /rs_info tudo e /rs_info <cvar> geram texto;
  - cada "print" enviado ao cliente cabe no limite do motor (1022 chars)
    e não tem aspas soltas que quebrariam o comando;
  - não sai nenhum byte fora do ASCII (acentos convertidos).
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/g_local.h"

/* globais que o jogo real define em g_main.c */
level_locals_t	level;
gentity_t		g_entities[MAX_GENTITIES];
gameImport_t	*trap = NULL;
static float botSkillStub = 3.0f;
float RS_BotSkillOf( int clientNum ) { (void)clientNum; return botSkillStub; }

static gameImport_t fakeImport;
static int failures = 0, checks = 0;
#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU: " __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

/* --- motor falso --------------------------------------------------------- */

static const char *fakeArgs[4];
static int fakeArgc;
static char captured[65536];
static int sentCommands;

static void Fake_Cvar_Register( vmCvar_t *vmCvar, const char *name, const char *def, uint32_t flags ) {
	(void)name; (void)flags;
	if ( !vmCvar ) return;
	Q_strncpyz( vmCvar->string, def, sizeof( vmCvar->string ) );
	vmCvar->integer = atoi( def );
	vmCvar->value = (float)atof( def );
}
/* configuração salva de quem já jogou */
static char svRate[16], svSpeed[16], svSaved[16], svDelay[16] = "2000", svDecay[16] = "3", svRoll[16] = "400", svFeint[16] = "85";
static char *svOf( const char *n ) { return !strcmp( n, "rs_pistolRate" ) ? svRate : !strcmp( n, "rs_pistolSpeed" ) ? svSpeed : !strcmp( n, "rs_postureDelay" ) ? svDelay : !strcmp( n, "rs_postureDecay" ) ? svDecay : !strcmp( n, "rs_kickRoll" ) ? svRoll : !strcmp( n, "rs_feintLimit" ) ? svFeint : svSaved; }
static void Fake_RegSaved( vmCvar_t *cv, const char *name, const char *def, uint32_t flags ) {
	(void)def;
	CHECK( !strcmp( name, "rs_rulesSaved" ) && ( flags & CVAR_ARCHIVE ), "só registra a marca, e salva" );
	Q_strncpyz( cv->string, svSaved, sizeof( cv->string ) ); cv->integer = atoi( svSaved ); cv->value = (float)atof( svSaved );
}
static void Fake_SetSaved( const char *name, const char *v ) { Q_strncpyz( svOf( name ), v, 16 ); }
static void Fake_UpdSaved( vmCvar_t *cv ) { Q_strncpyz( cv->string, cv == &rs_pistolRate ? svRate : cv == &rs_pistolSpeed ? svSpeed : cv == &rs_postureDelay ? svDelay : cv == &rs_kickRoll ? svRoll : cv == &rs_feintLimit ? svFeint : svDecay, sizeof( cv->string ) ); cv->integer = atoi( cv->string ); }
static void savedInit( const char *rate, const char *speed, const char *mark ) {
	Q_strncpyz( svRate, rate, 16 ); Q_strncpyz( svSpeed, speed, 16 ); Q_strncpyz( svSaved, mark, 16 );
	Fake_UpdSaved( &rs_pistolRate ); Fake_UpdSaved( &rs_pistolSpeed );
	RS_Init();
}
static int Fake_Argc( void ) { return fakeArgc; }
static void Fake_Argv( int n, char *buf, int len ) { Q_strncpyz( buf, n < fakeArgc ? fakeArgs[n] : "", len ); }
static void QDECL Fake_Print( const char *fmt, ... ) {
	char t[4096]; va_list ap;
	va_start( ap, fmt ); Q_vsnprintf( t, sizeof( t ), fmt, ap ); va_end( ap );
	Q_strcat( captured, sizeof( captured ), t );
}
static void Fake_SendServerCommand( int clientNum, const char *text ) {
	const char *body;
	size_t len = strlen( text ), i, quotes = 0;
	sentCommands++;
	CHECK( clientNum == 3, "comando foi para o cliente errado (%d)", clientNum );
	CHECK( len < 1022, "print longo demais: %zu chars", len );
	CHECK( !strncmp( text, "print \"", 7 ) && text[len - 1] == '"', "formato inválido: %.40s", text );
	for ( i = 0; i < len; i++ ) if ( text[i] == '"' ) quotes++;
	CHECK( quotes == 2, "print com aspas extras (%zu)", quotes );
	body = text + 7;
	Q_strcat( captured, sizeof( captured ), body );
	captured[strlen( captured ) - 1] = '\0'; /* tira a aspa final */
}

static void Fake_GetConfigstring( int n, char *buf, int size ) { (void)n; Q_strncpyz( buf, "0", size ); }
static void Fake_SetConfigstring( int n, const char *v ) { (void)n; (void)v; }
/* chamadas pelos callbacks de cvars do jogo base; aqui não fazem nada */
void BG_FixSaberMoveData( void ) {}
void BG_FixWeaponAttackAnim( void ) {}

static void reset( void ) { captured[0] = '\0'; sentCommands = 0; }

static void check_ascii( const char *what ) {
	const unsigned char *p;
	for ( p = (const unsigned char *)captured; *p; p++ ) {
		if ( *p >= 0x80 ) { CHECK( 0, "%s: byte não-ASCII 0x%02X na saída", what, *p ); return; }
	}
}

int main( int argc, char **argv ) {
	int verbose = argc > 1;

	fakeImport.Cvar_Register = Fake_Cvar_Register;
	fakeImport.Argc = Fake_Argc;
	fakeImport.Argv = Fake_Argv;
	fakeImport.Print = Fake_Print;
	fakeImport.SendServerCommand = Fake_SendServerCommand;
	fakeImport.GetConfigstring = Fake_GetConfigstring;
	fakeImport.SetConfigstring = Fake_SetConfigstring;
	trap = &fakeImport;

	G_RegisterCvars();
	RS_UpdateParams();

	CHECK( rs_enable.integer == 1, "rs_enable deveria nascer 1" );
	CHECK( rs_pbWindow.integer == 150, "rs_pbWindow deveria nascer 150" );
	CHECK( !strcmp( rs_version.string, RS_VERSION ), "rs_version errada: %s", rs_version.string );

	/* 1.3.1: padrão novo da pistola chega a quem tem o antigo salvo, uma vez só */
	CHECK( rs_pistolRate.integer == 130 && rs_pistolSpeed.integer == 130, "pistola do estilo: 130%% da comum" );
	fakeImport.Cvar_Register = Fake_RegSaved; fakeImport.Cvar_Set = Fake_SetSaved; fakeImport.Cvar_Update = Fake_UpdSaved;
	savedInit( "120", "120", "0" ); CHECK( rsParams.rs_pistolRate == 130 && rsParams.rs_pistolSpeed == 130 && !strcmp( svSaved, "132.2" ), "padrão antigo salvo: passa para 130 (%d, %d, %s)", rsParams.rs_pistolRate, rsParams.rs_pistolSpeed, svSaved );
	savedInit( "150", "120", "0" ); CHECK( rsParams.rs_pistolRate == 150 && rsParams.rs_pistolSpeed == 130, "valor escolhido pela pessoa fica" );
	savedInit( "120", "120", "131" ); CHECK( rsParams.rs_pistolRate == 120 && rsParams.rs_pistolSpeed == 120, "escolheu 120 depois: fica" );
	savedInit( "130", "130", "0" ); CHECK( rsParams.rs_pistolRate == 130 && !strcmp( svSaved, "132.2" ), "instalação nova" );
	/* 350 salvo pelo primeiro pacote de teste da 1.3.2: vira 400 uma vez; escolha da pessoa e escolha posterior ficam */
	{
		static const struct { const char *roll, *mark; int want; } c[] = { { "350", "132", 400 }, { "350", "132.1", 350 }, { "500", "132", 500 }, { "400", "0", 400 }, { "350", "133", 350 } };
		int k;
		for ( k = 0; k < (int)ARRAY_LEN( c ); k++ ) {
			Q_strncpyz( svRoll, c[k].roll, 16 ); Q_strncpyz( rs_kickRoll.string, c[k].roll, 16 ); rs_kickRoll.integer = atoi( c[k].roll );
			savedInit( "130", "130", c[k].mark );
			CHECK( rsParams.rs_kickRoll == c[k].want && !strcmp( svSaved, !strcmp( c[k].mark, "133" ) ? "133" : "132.2" ), "rolar salvo %s (marca %s): %d, marca %s", c[k].roll, c[k].mark, rsParams.rs_kickRoll, svSaved );
		}
	}
	{	/* finta: 60 salvo pelos primeiros pacotes de teste vira 85; o que a pessoa escolheu fica */
		static const struct { const char *v, *mark; int want; } c[] = { { "60", "132", 85 }, { "60", "132.1", 85 }, { "60", "132.2", 60 }, { "80", "132.1", 80 }, { "0", "132", 0 } };
		int k;
		for ( k = 0; k < (int)ARRAY_LEN( c ); k++ ) {
			Q_strncpyz( svFeint, c[k].v, 16 ); Q_strncpyz( rs_feintLimit.string, c[k].v, 16 ); rs_feintLimit.integer = atoi( c[k].v );
			savedInit( "130", "130", c[k].mark );
			CHECK( rsParams.rs_feintLimit == c[k].want, "finta salva em %s (marca %s): %d", c[k].v, c[k].mark, rsParams.rs_feintLimit );
		}
	}
	/* 1.3.2: recuperação da Postura mais lenta: padrão antigo, par do Hardcore antigo e escolhas da pessoa */
	{
		static const struct { const char *delay, *decay, *mark; int wantDelay, wantDecay; } c[] = {
			{ "2000", "3", "131", 3000, 2 }, { "2500", "2", "131", 3500, 1 }, { "1500", "5", "0", 1500, 5 }, { "4000", "3", "131", 4000, 2 },
			{ "2500", "3", "131", 2500, 2 }, { "2000", "3", "132", 2000, 3 }, { "2500", "2", "132", 2500, 2 }, { "3000", "2", "0", 3000, 2 },
		};
		int k;
		for ( k = 0; k < (int)ARRAY_LEN( c ); k++ ) {
			Q_strncpyz( svDelay, c[k].delay, 16 ); Q_strncpyz( svDecay, c[k].decay, 16 );
			Q_strncpyz( rs_postureDelay.string, c[k].delay, 16 ); rs_postureDelay.integer = atoi( c[k].delay );
			Q_strncpyz( rs_postureDecay.string, c[k].decay, 16 ); rs_postureDecay.integer = atoi( c[k].decay );
			savedInit( "130", "130", c[k].mark );
			CHECK( rsParams.rs_postureDelay == c[k].wantDelay && rsParams.rs_postureDecay == c[k].wantDecay, "salvo %s e %s (marca %s): virou %d e %d", c[k].delay, c[k].decay, c[k].mark, rsParams.rs_postureDelay, rsParams.rs_postureDecay );
		}
	}
	fakeImport.Cvar_Register = Fake_Cvar_Register;

	/* console do servidor */
	reset(); fakeArgs[0] = "rs_info"; fakeArgc = 1;
	Svcmd_RsInfo_f();
	CHECK( strstr( captured, "Resolve" ) && strstr( captured, RS_VERSION ), "cabeçalho sem nome/versão" );
	CHECK( strstr( captured, "rs_pbWindow" ) && strstr( captured, "150" ), "lista sem rs_pbWindow 150" );
	CHECK( strstr( captured, "LIGADO" ) != NULL, "não mostra o estado do combate" );
	check_ascii( "console" );
	if ( verbose ) printf( "---- /rs_info (servidor) ----\n%s", captured );

	/* cliente número 3, modo tudo */
	reset(); fakeArgs[0] = "rs_info"; fakeArgs[1] = "tudo"; fakeArgc = 2;
	Cmd_RsInfo_f( &g_entities[3] );
	CHECK( sentCommands >= 2, "esperava a saída dividida em blocos (veio %d)", sentCommands );
	CHECK( strstr( captured, "Janela do bloqueio perfeito" ) != NULL, "modo tudo sem descrições" );
	check_ascii( "cliente tudo" );
	if ( verbose ) printf( "---- /rs_info tudo (cliente, %d prints) ----\n%s", sentCommands, captured );

	/* cvar específica, com valor alterado */
	rs_pbWindow.integer = 120; Q_strncpyz( rs_pbWindow.string, "120", sizeof( rs_pbWindow.string ) );
	reset(); fakeArgs[1] = "RS_PBWINDOW"; fakeArgc = 2;
	Cmd_RsInfo_f( &g_entities[3] );
	CHECK( strstr( captured, "120" ) && strstr( captured, "padrao 150" ), "detalhe da cvar errado: %s", captured );
	if ( verbose ) printf( "---- /rs_info rs_pbWindow ----\n%s", captured );

	/* lista marca a alterada */
	reset(); fakeArgc = 1;
	Svcmd_RsInfo_f();
	CHECK( strstr( captured, "(padrao 150)" ) != NULL, "lista não marca cvar alterada" );

	/* cvar inexistente */
	reset(); fakeArgs[1] = "rs_naoexiste"; fakeArgc = 2;
	Svcmd_RsInfo_f();
	CHECK( strstr( captured, "nao existe" ) != NULL, "não avisou cvar inexistente" );

	/* nascimento */
	g_entities[3].client = (gclient_t *)calloc( 1, sizeof( gclient_t ) );
	g_entities[3].client->ps.stats[STAT_RS_POSTURE] = 70;
	g_entities[3].client->ps.stats[STAT_RS_GUARD] = 99;
	RS_ClientSpawn( &g_entities[3] );
	CHECK( g_entities[3].client->ps.stats[STAT_RS_POSTURE] == 0, "postura ao nascer deveria ser 0 (calmo)" );
	CHECK( g_entities[3].client->ps.stats[STAT_RS_GUARD] == -RS_STAT_MAXVALUE, "guarda ao nascer: solta há muito tempo" );
	CHECK( g_entities[3].client->ps.stats[STAT_RS_BREAK] == 0 && g_entities[3].client->ps.stats[STAT_RS_SWING] == 0, "nasce sem postura quebrada e sem golpe" );
	RS_ClientSpawn( NULL ); /* não pode travar */

	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
