/*
CADENCE — teste do /cad_info do servidor com o código real do mod
(cad_main.c + g_cvar.c), usando um "motor falso" mínimo no lugar do jogo.

Verifica que:
  - todas as cvars cad_* são registradas com o padrão certo;
  - /cad_info, /cad_info tudo e /cad_info <cvar> geram texto;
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
	CAD_UpdateParams();

	CHECK( cad_enable.integer == 1, "cad_enable deveria nascer 1" );
	CHECK( cad_pbWindow.integer == 150, "cad_pbWindow deveria nascer 150" );
	CHECK( !strcmp( cad_version.string, CAD_VERSION ), "cad_version errada: %s", cad_version.string );

	/* console do servidor */
	reset(); fakeArgs[0] = "cad_info"; fakeArgc = 1;
	Svcmd_CadInfo_f();
	CHECK( strstr( captured, "CADENCE" ) && strstr( captured, CAD_VERSION ), "cabeçalho sem nome/versão" );
	CHECK( strstr( captured, "cad_pbWindow" ) && strstr( captured, "150" ), "lista sem cad_pbWindow 150" );
	CHECK( strstr( captured, "LIGADO" ) != NULL, "não mostra o estado do combate" );
	check_ascii( "console" );
	if ( verbose ) printf( "---- /cad_info (servidor) ----\n%s", captured );

	/* cliente número 3, modo tudo */
	reset(); fakeArgs[0] = "cad_info"; fakeArgs[1] = "tudo"; fakeArgc = 2;
	Cmd_CadInfo_f( &g_entities[3] );
	CHECK( sentCommands >= 2, "esperava a saída dividida em blocos (veio %d)", sentCommands );
	CHECK( strstr( captured, "Janela do bloqueio perfeito" ) != NULL, "modo tudo sem descrições" );
	check_ascii( "cliente tudo" );
	if ( verbose ) printf( "---- /cad_info tudo (cliente, %d prints) ----\n%s", sentCommands, captured );

	/* cvar específica, com valor alterado */
	cad_pbWindow.integer = 120; Q_strncpyz( cad_pbWindow.string, "120", sizeof( cad_pbWindow.string ) );
	reset(); fakeArgs[1] = "CAD_PBWINDOW"; fakeArgc = 2;
	Cmd_CadInfo_f( &g_entities[3] );
	CHECK( strstr( captured, "120" ) && strstr( captured, "padrao 150" ), "detalhe da cvar errado: %s", captured );
	if ( verbose ) printf( "---- /cad_info cad_pbWindow ----\n%s", captured );

	/* lista marca a alterada */
	reset(); fakeArgc = 1;
	Svcmd_CadInfo_f();
	CHECK( strstr( captured, "(padrao 150)" ) != NULL, "lista não marca cvar alterada" );

	/* cvar inexistente */
	reset(); fakeArgs[1] = "cad_naoexiste"; fakeArgc = 2;
	Svcmd_CadInfo_f();
	CHECK( strstr( captured, "nao existe" ) != NULL, "não avisou cvar inexistente" );

	/* nascimento */
	g_entities[3].client = (gclient_t *)calloc( 1, sizeof( gclient_t ) );
	g_entities[3].client->ps.stats[STAT_CAD_STAMINA] = 7;
	g_entities[3].client->ps.stats[STAT_CAD_GUARD] = 99;
	CAD_ClientSpawn( &g_entities[3] );
	CHECK( g_entities[3].client->ps.stats[STAT_CAD_STAMINA] == 100, "stamina ao nascer deveria ser 100" );
	CHECK( g_entities[3].client->ps.stats[STAT_CAD_GUARD] == -CAD_STAT_MAXVALUE, "guarda ao nascer: solta há muito tempo" );
	CHECK( g_entities[3].client->ps.stats[STAT_CAD_BREAK] == 0 && g_entities[3].client->ps.stats[STAT_CAD_SWING] == 0, "nasce sem guarda quebrada e sem golpe" );
	CAD_ClientSpawn( NULL ); /* não pode travar */

	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
