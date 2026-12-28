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

/* 1.3.4: quem administra (rs_admin.c) decide quem vê as regras */
static int access134 = 2, hidden134;
int RS_AdminRulesAccess( int n ) { (void)n; return access134; }
void RS_AdminRulesHidden( int n ) { (void)n; hidden134++; }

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
/* configuração salva de quem já jogou: um motor de mentira, com as cvars todas */
static struct { char name[40], v[1000]; } sv[400];
static int svCount;
static char *svOf( const char *n ) {
	int i;
	for ( i = 0; i < svCount; i++ ) if ( !strcmp( n, sv[i].name ) ) return sv[i].v;
	Q_strncpyz( sv[svCount].name, n, sizeof( sv[0].name ) ); return sv[svCount++].v;
}
static void svPut( const char *n, const char *v ) { Q_strncpyz( svOf( n ), v, sizeof( sv[0].v ) ); }
static void svLoad( vmCvar_t *cv, const char *v ) { Q_strncpyz( cv->string, v, sizeof( cv->string ) ); cv->integer = atoi( v ); cv->value = (float)atof( v ); }
static void Fake_RegSaved( vmCvar_t *cv, const char *name, const char *def, uint32_t flags ) { char *v = svOf( name ); (void)flags; if ( !v[0] ) Q_strncpyz( v, def, 1000 ); svLoad( cv, v ); }
static void Fake_SetSaved( const char *name, const char *v ) { svPut( name, v ); }
static void Fake_GetSaved( const char *name, char *buf, int len ) { Q_strncpyz( buf, svOf( name ), len ); }
static void Fake_UpdSaved( vmCvar_t *cv ) {
	#define RS_CVAR( n, defVal, flags, desc ) if ( cv == &n ) { svLoad( cv, svOf( #n ) ); return; }
		#include "game/rs_cvars.h"
	#undef RS_CVAR
	CHECK( 0, "cvar inesperada" );
}
static void svDefaults( void ) {
	svCount = 0;
	#define RS_CVAR( n, defVal, flags, desc ) svPut( #n, defVal ); svLoad( &n, defVal );
		#include "game/rs_cvars.h"
	#undef RS_CVAR
}
#define svSaved svOf( "rs_rulesSaved" )
static void savedInit( const char *rate, const char *speed, const char *mark ) {
	svPut( "rs_pistolRate", rate ); svPut( "rs_pistolSpeed", speed ); svPut( "rs_rulesSaved", mark );
	#define RS_CVAR( n, defVal, flags, desc ) svLoad( &n, svOf( #n ) );
		#include "game/rs_cvars.h"
	#undef RS_CVAR
	RS_Init();
}
static int Fake_NoFile( const char *p, fileHandle_t *f, fsMode_t m ) { (void)p; (void)m; *f = 0; return -1; }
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
	fakeImport.Cvar_Register = Fake_RegSaved; fakeImport.Cvar_Set = Fake_SetSaved; fakeImport.Cvar_Update = Fake_UpdSaved; fakeImport.Cvar_VariableStringBuffer = Fake_GetSaved; fakeImport.FS_Open = Fake_NoFile; svDefaults();
	savedInit( "120", "120", "0" ); CHECK( rsParams.rs_pistolRate == 130 && rsParams.rs_pistolSpeed == 130 && !strcmp( svSaved, "133" ), "padrão antigo salvo: passa para 130 (%d, %d, %s)", rsParams.rs_pistolRate, rsParams.rs_pistolSpeed, svSaved );
	savedInit( "150", "120", "0" ); CHECK( rsParams.rs_pistolRate == 150 && rsParams.rs_pistolSpeed == 130, "valor escolhido pela pessoa fica" );
	savedInit( "120", "120", "131" ); CHECK( rsParams.rs_pistolRate == 120 && rsParams.rs_pistolSpeed == 120, "escolheu 120 depois: fica" );
	savedInit( "130", "130", "0" ); CHECK( rsParams.rs_pistolRate == 130 && !strcmp( svSaved, "133" ), "instalação nova" );
	/* 350 salvo pelo primeiro pacote de teste da 1.3.2: vira 400 uma vez; escolha da pessoa e escolha posterior ficam */
	{
		static const struct { const char *roll, *mark; int want; } c[] = { { "350", "132", 400 }, { "350", "132.1", 350 }, { "500", "132", 500 }, { "400", "0", 400 }, { "350", "133", 350 } };
		int k;
		for ( k = 0; k < (int)ARRAY_LEN( c ); k++ ) {
			svPut( "rs_kickRoll", c[k].roll );
			savedInit( "130", "130", c[k].mark );
			CHECK( rsParams.rs_kickRoll == c[k].want && !strcmp( svSaved, "133" ), "rolar salvo %s (marca %s): %d, marca %s", c[k].roll, c[k].mark, rsParams.rs_kickRoll, svSaved );
		}
	}
	{	/* finta: 60 salvo pelos primeiros pacotes de teste vira 85; o que a pessoa escolheu fica */
		static const struct { const char *v, *mark; int want; } c[] = { { "60", "132", 85 }, { "60", "132.1", 85 }, { "60", "132.2", 60 }, { "80", "132.1", 80 }, { "0", "132", 0 } };
		int k;
		for ( k = 0; k < (int)ARRAY_LEN( c ); k++ ) {
			svPut( "rs_feintLimit", c[k].v );
			savedInit( "130", "130", c[k].mark );
			CHECK( rsParams.rs_feintLimit == c[k].want, "finta salva em %s (marca %s): %d", c[k].v, c[k].mark, rsParams.rs_feintLimit );
		}
	}
	/* 1.3.2: recuperação da Postura mais lenta: padrão antigo, par do Hardcore antigo e escolhas da pessoa */
	{
		static const struct { const char *delay, *decay, *mark; int wantDelay, wantDecay; } c[] = {
			{ "2000", "3", "131", 3000, 5 }, { "2500", "2", "131", 3500, 1 }, { "1500", "5", "0", 1500, 5 }, { "4000", "3", "131", 4000, 5 }, { "2500", "3", "131", 2500, 5 },
			{ "2000", "3", "132", 2000, 5 }, { "3000", "2", "132", 3000, 5 }, { "3000", "2", "132.2", 3000, 5 }, { "3000", "2", "132.3", 3000, 2 }, { "3000", "2", "0", 3000, 2 }, { "3500", "1", "132.2", 3500, 1 },
		};
		int k;
		for ( k = 0; k < (int)ARRAY_LEN( c ); k++ ) {
			svPut( "rs_postureDelay", c[k].delay ); svPut( "rs_postureDecay", c[k].decay );
			savedInit( "130", "130", c[k].mark );
			CHECK( rsParams.rs_postureDelay == c[k].wantDelay && rsParams.rs_postureDecay == c[k].wantDecay, "salvo %s e %s (marca %s): virou %d e %d", c[k].delay, c[k].decay, c[k].mark, rsParams.rs_postureDelay, rsParams.rs_postureDecay );
		}
	}
	{	/* tempo da quebra: 3000 salvo vira 1500 uma vez; escolha posterior fica */
		static const struct { const char *v, *mark; int want; } c[] = { { "3000", "131", 1500 }, { "3000", "132.2", 1500 }, { "3000", "132.3", 3000 }, { "2000", "131", 2000 } };
		int k;
		for ( k = 0; k < (int)ARRAY_LEN( c ); k++ ) { svPut( "rs_breakTime", c[k].v ); savedInit( "130", "130", c[k].mark ); CHECK( rsParams.rs_breakTime == c[k].want, "quebra salva %s (marca %s): %d", c[k].v, c[k].mark, rsParams.rs_breakTime ); }
	}
	{	/* regras salvas pela 0.3.x (o caso do Bruno, openjk.cfg de 27/12): tudo vai ao padrão. Sem os dois sinais juntos, são escolhas e ficam */
		static const char *old[][3] = { { "rs_blockArc", "180", "240" }, { "rs_postureDecayHeavy", "200", "150" }, { "rs_postureDecay", "10", "5" }, { "rs_postureDelay", "1000", "3000" },
			{ "rs_quickAttackCut", "50", "0" }, { "rs_breakTime", "1500", "1500" }, { "rs_botSkill", "2", "0" } };
		/* todo padrão que já saiu num pacote e mudou precisa de troca: aqui, o 8 do pacote de 27/12 */
		svPut( "rs_breakDecay", "8" ); savedInit( "130", "130", "132.2" ); CHECK( rsParams.rs_breakDecay == 15, "queda depois da quebra salva em 8: %d", rsParams.rs_breakDecay );
		svPut( "rs_breakDecay", "8" ); savedInit( "130", "130", "133" ); CHECK( rsParams.rs_breakDecay == 8, "escolheu 8 depois: fica" ); svPut( "rs_breakDecay", "15" );
		int k, m;
		svPut( "rs_feintLimit", "85" ); svPut( "rs_kickRoll", "400" );
		for ( m = 0; m < 3; m++ ) {
			for ( k = 0; k < (int)ARRAY_LEN( old ); k++ ) svPut( old[k][0], old[k][1] );
			if ( m == 1 ) svPut( "rs_blockArc", "240" );
			captured[0] = 0; savedInit( "130", "130", m == 2 ? "132.3" : "132.2" );
			for ( k = 1; k < (int)ARRAY_LEN( old ); k++ ) CHECK( !strcmp( svOf( old[k][0] ), old[k][m ? 1 : 2] ), "0.3.x, caso %d: %s ficou %s", m, old[k][0], svOf( old[k][0] ) );
			CHECK( !strstr( captured, "fora do padrao" ) == ( m == 0 ), "aviso de regras fora do padrão, caso %d: %s", m, captured );
			if ( m == 1 ) CHECK( strstr( captured, "rs_postureDecay 10" ) && !strstr( captured, "rs_blockArc" ), "o aviso diz quais: %s", captured );
		}
		for ( k = 0; k < (int)ARRAY_LEN( old ); k++ ) svPut( old[k][0], old[k][2] );
	}
	fakeImport.Cvar_Register = Fake_Cvar_Register;
	reset();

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

	/* 1.3.4: jogador comum, num servidor que esconde as regras: nada delas sai */
	access134 = 0; reset(); fakeArgc = 1;
	Cmd_RsInfo_f( &g_entities[3] );
	CHECK( hidden134 == 1 && !strstr( captured, "rs_pbWindow" ), "regras escondidas de quem não administra: %s", captured );
	reset(); fakeArgs[1] = "rs_pbWindow"; fakeArgc = 2;
	Cmd_RsInfo_f( &g_entities[3] );
	CHECK( hidden134 == 2 && !strstr( captured, "150" ), "nem perguntando por uma: %s", captured );
	access134 = 2;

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
