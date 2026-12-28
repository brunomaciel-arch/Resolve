/*
RESOLVE — testes da Fase 1, compiláveis com gcc fora do jogo.

Verifica:
  - RS_ToAscii converte acentos do português e não estoura o buffer;
  - as listas de cvars (servidor e cliente) estão bem formadas:
    prefixo rs_, sem nomes repetidos, padrão numérico válido,
    descrição presente e curta o bastante para uma linha do /rs_info;
  - os índices de ps.stats[] e o bit do botão cabem nos limites da rede.

Rodar: ver tests/resolve/run_tests.sh
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "qcommon/q_shared.h"
#include "game/bg_public.h"

static int failures = 0;
static int checks = 0;

#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU: " __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

/* --- RS_ToAscii ------------------------------------------------------- */

static void test_ascii( const char *in, const char *expected ) {
	char buf[512];
	Q_strncpyz( buf, in, sizeof( buf ) );
	RS_ToAscii( buf );
	CHECK( !strcmp( buf, expected ), "RS_ToAscii(\"%s\") = \"%s\", esperado \"%s\"", in, buf, expected );
}

/* --- listas de cvars --------------------------------------------------- */

/* flags só precisam existir para a lista compilar */
typedef struct { const char *name, *defVal, *desc; int flags; } entry_t;

static const entry_t serverList[] = {
	#define RS_CVAR( name, defVal, flags, desc ) { #name, defVal, desc, flags },
		#include "game/rs_cvars.h"
	#undef RS_CVAR
};
static const entry_t clientList[] = {
	#define RS_CVAR( name, defVal, flags, desc ) { #name, defVal, desc, flags },
		#include "cgame/rs_cg_cvars.h"
	#undef RS_CVAR
};

static int is_number( const char *s ) {
	char *end;
	if ( !*s ) return 0;
	strtod( s, &end );
	return *end == '\0';
}

static void test_list( const entry_t *list, size_t n, const char *label ) {
	size_t i, j;
	for ( i = 0; i < n; i++ ) {
		const entry_t *e = &list[i];
		CHECK( !strncmp( e->name, "rs_", 3 ), "%s: '%s' sem prefixo rs_", label, e->name );
		CHECK( strlen( e->name ) <= 26, "%s: nome '%s' longo demais para a coluna do /rs_info", label, e->name );
		CHECK( e->desc && strlen( e->desc ) >= 10, "%s: '%s' sem descrição", label, e->name );
		CHECK( strlen( e->desc ) < 200, "%s: descrição de '%s' longa demais", label, e->name );
		if ( !strcmp( e->name, "rs_rgb1" ) || !strcmp( e->name, "rs_rgb2" ) || !strcmp( e->name, "rs_crosshair" ) || !strcmp( e->name, "rs_profile" ) || !strcmp( e->name, "rs_public" )
			|| ( !strncmp( e->name, "rs_msg", 6 ) && strcmp( e->name, "rs_msgDuelTo" ) ) )	// cor livre, mira e mensagens: vazias de fábrica
			CHECK( !e->defVal[0], "%s: %s deveria nascer vazia", label, e->name );
		else if ( strcmp( e->name, "rs_version" ) && strcmp( e->name, "rs_welcome" ) && strcmp( e->name, "rs_lang" ) && strcmp( e->name, "rs_client" ) && strcmp( e->name, "rs_clang" ) )
			CHECK( is_number( e->defVal ), "%s: padrão de '%s' não é número: '%s'", label, e->name, e->defVal );
		CHECK( !strchr( e->desc, '"' ), "%s: descrição de '%s' tem aspas (quebraria o print)", label, e->name );
		for ( j = i + 1; j < n; j++ )
			CHECK( Q_stricmp( e->name, list[j].name ), "%s: '%s' repetida", label, e->name );
	}
}

static const char *find_default( const char *name ) {
	size_t i;
	for ( i = 0; i < ARRAY_LEN( serverList ); i++ )
		if ( !strcmp( serverList[i].name, name ) ) return serverList[i].defVal;
	return NULL;
}

int main( void ) {
	size_t i, j;

	/* acentos */
	test_ascii( "Versão", "Versao" );
	test_ascii( "guarda quebrada: não há ação", "guarda quebrada: nao ha acao" );
	test_ascii( "ÁÉÍÓÚ àâêô ç Ç", "AEIOU aaeo c C" );
	test_ascii( "a — b", "a - b" );
	test_ascii( "sem acento", "sem acento" );
	test_ascii( "", "" );
	test_ascii( "fim com byte solto \xC3", "fim com byte solto ?" );
	test_ascii( "emoji \xF0\x9F\x98\x80 ok", "emoji ? ok" );

	/* listas */
	test_list( serverList, ARRAY_LEN( serverList ), "servidor" );
	test_list( clientList, ARRAY_LEN( clientList ), "cliente" );
	for ( i = 0; i < ARRAY_LEN( serverList ); i++ )
		for ( j = 0; j < ARRAY_LEN( clientList ); j++ )
			CHECK( Q_stricmp( serverList[i].name, clientList[j].name ), "'%s' existe no servidor e no cliente", serverList[i].name );

	/* valores da especificação (modelo de Postura, estilo Sekiro) */
	{
		static const char *spec[][2] = {
			{ "rs_pbWindow", "150" }, { "rs_blockNormalMax", "2000" }, { "rs_pbStagger", "400" },
			{ "rs_pbMashLock", "400" }, { "rs_pbSelf", "3" }, { "rs_pbAttacker", "20" },
			{ "rs_blockNormalPosture", "15" }, { "rs_blockPoorPosture", "40" }, { "rs_blockPoorDamage", "25" }, { "rs_heavyPoorDamage", "12.5" },
			{ "rs_attackPosture", "0" }, { "rs_postureMax", "100" }, { "rs_breakTime", "1500" }, { "rs_breakMode", "0" },
			{ "rs_breakDelay", "1000" }, { "rs_breakDecay", "15" }, { "rs_breakDecaySwing", "50" }, { "rs_breakBlocked", "1" }, { "rs_breakPosture", "100" }, { "rs_postureDecay", "5" }, { "rs_postureDelay", "3000" }, { "rs_clashPosture", "10" },
			{ "rs_autoParry", "1" }, { "rs_quickAttack", "1" }, { "rs_quickAttackPosture", "10" }, { "rs_quickAttackCut", "0" }, { "rs_blockArc", "240" },
			{ "rs_specialPosture", "20" }, { "rs_specialOpening", "1000" }, { "rs_feintLimit", "85" }, { "rs_feintPosture", "4" }, { "rs_kickWait", "5000" }, { "rs_kickPerfect", "15" }, { "rs_kickPosture", "5" }, { "rs_kickRoll", "400" }, { "rs_heavyStill", "0" },
			{ "rs_counterWindow", "600" }, { "rs_counterBonus", "25" }, { "rs_disarmPosture", "80" },
			{ "rs_forceKnockPosture", "80" },
		};
		for ( i = 0; i < ARRAY_LEN( spec ); i++ ) {
			const char *d = find_default( spec[i][0] );
			CHECK( d && !strcmp( d, spec[i][1] ), "%s padrão deve ser %s (é %s)", spec[i][0], spec[i][1], d ? d : "inexistente" );
		}
		/* nada de stamina sobrando */
		for ( i = 0; i < ARRAY_LEN( serverList ); i++ )
			CHECK( !Q_stristr( serverList[i].name, "stamina" ) && !Q_stristr( serverList[i].desc, "stamina" ),
				"'%s' ainda fala de stamina", serverList[i].name );
		for ( i = 0; i < ARRAY_LEN( clientList ); i++ )
			CHECK( !Q_stristr( clientList[i].name, "stamina" ) && !Q_stristr( clientList[i].desc, "stamina" ),
				"'%s' ainda fala de stamina", clientList[i].name );
	}

	/* limites de rede */
	CHECK( STAT_WEAPONS == 4, "STAT_WEAPONS mudou de índice" );
	CHECK( STAT_RS_POSTURE == STAT_MAX_HEALTH + 1, "STAT_RS_POSTURE fora de lugar" );
	CHECK( STAT_RS_SWING < MAX_STATS, "STAT_RS_SWING passa do limite de %d", MAX_STATS );
	CHECK( STAT_RS_GUARD == STAT_RS_POSTURE + 1 && STAT_RS_SWING == STAT_RS_POSTURE + 4, "slots do mod em sequência" );
	CHECK( BUTTON_RS_FEINT == 8192 && !( BUTTON_RS_FEINT & BUTTON_RS_BLOCK ), "botão de finta é o bit 13" );
	CHECK( STAT_RS_MEMO == 15 && STAT_RS_MEMO < MAX_STATS, "STAT_RS_MEMO é o último slot" );
	CHECK( BUTTON_RS_KICK == 32768, "chute é o bit 15, o último que a rede leva" );
	CHECK( BUTTON_RS_BLOCK == 4096, "BUTTON_RS_BLOCK deve ser o bit 12 (4096)" );
	CHECK( !( BUTTON_RS_BLOCK & ( BUTTON_ATTACK|BUTTON_TALK|BUTTON_USE_HOLDABLE|BUTTON_GESTURE|BUTTON_WALKING|BUTTON_USE|
		BUTTON_FORCEGRIP|BUTTON_ALT_ATTACK|BUTTON_ANY|BUTTON_FORCEPOWER|BUTTON_FORCE_LIGHTNING|BUTTON_FORCE_DRAIN ) ),
		"BUTTON_RS_BLOCK colide com um botão do jogo base" );
	CHECK( BUTTON_RS_BLOCK < ( 1 << 16 ), "BUTTON_RS_BLOCK fora dos 16 bits enviados pela rede" );
	CHECK( RS_STAT_MAXVALUE <= 32767, "RS_STAT_MAXVALUE não cabe num short" );
	CHECK( EV_RS_PISTOL < 256 && EV_RS_PISTOL == EV_NUM_ENTITY_EVENTS - 1 && EV_RS_COMBAT == EV_RS_PISTOL - 1, "os eventos do mod precisam caber em 8 bits e ser os últimos" );
	CHECK( RS_EV_NUM <= 256, "tipos de evento cabem no eventParm (8 bits)" );
	CHECK( (int)RS_EV_PERFECT == (int)RS_BLOCK_PERFECT && (int)RS_EV_NORMAL == (int)RS_BLOCK_NORMAL && (int)RS_EV_POOR == (int)RS_BLOCK_POOR,
		"tipos de evento de bloqueio iguais aos resultados" );

	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
