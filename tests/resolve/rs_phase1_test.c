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
		CHECK( !strncmp( e->name, "rs_", 4 ), "%s: '%s' sem prefixo rs_", label, e->name );
		CHECK( strlen( e->name ) <= 26, "%s: nome '%s' longo demais para a coluna do /rs_info", label, e->name );
		CHECK( e->desc && strlen( e->desc ) >= 10, "%s: '%s' sem descrição", label, e->name );
		CHECK( strlen( e->desc ) < 200, "%s: descrição de '%s' longa demais", label, e->name );
		if ( strcmp( e->name, "rs_version" ) )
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

	/* valores da especificação */
	CHECK( !strcmp( find_default( "rs_pbWindow" ), "150" ), "rs_pbWindow padrão deve ser 150" );
	CHECK( !strcmp( find_default( "rs_blockNormalMax" ), "2000" ), "rs_blockNormalMax padrão deve ser 2000" );
	CHECK( !strcmp( find_default( "rs_pbGain" ), "20" ), "rs_pbGain padrão deve ser 20" );
	CHECK( !strcmp( find_default( "rs_pbDrain" ), "20" ), "rs_pbDrain padrão deve ser 20" );
	CHECK( !strcmp( find_default( "rs_pbStagger" ), "400" ), "rs_pbStagger padrão deve ser 400" );
	CHECK( !strcmp( find_default( "rs_blockNormalCost" ), "15" ), "rs_blockNormalCost padrão deve ser 15" );
	CHECK( !strcmp( find_default( "rs_blockPoorDamage" ), "50" ), "rs_blockPoorDamage padrão deve ser 50" );
	CHECK( !strcmp( find_default( "rs_blockPoorCost" ), "40" ), "rs_blockPoorCost padrão deve ser 40" );
	CHECK( !strcmp( find_default( "rs_staminaRegen" ), "3" ), "rs_staminaRegen padrão deve ser 3" );
	CHECK( !strcmp( find_default( "rs_staminaRegenInterval" ), "1500" ), "rs_staminaRegenInterval padrão deve ser 1500" );
	CHECK( !strcmp( find_default( "rs_guardBreakTime" ), "600" ), "rs_guardBreakTime padrão deve ser 600" );
	CHECK( !strcmp( find_default( "rs_pbMashLock" ), "400" ), "rs_pbMashLock padrão deve ser 400" );
	CHECK( !strcmp( find_default( "rs_blockEnterCost" ), "5" ), "rs_blockEnterCost padrão deve ser 5" );
	CHECK( !strcmp( find_default( "rs_attackCost" ), "3" ), "rs_attackCost padrão deve ser 3 (decisão do Bruno)" );

	/* limites de rede */
	CHECK( STAT_WEAPONS == 4, "STAT_WEAPONS mudou de índice" );
	CHECK( STAT_RS_STAMINA == STAT_MAX_HEALTH + 1, "STAT_RS_STAMINA fora de lugar" );
	CHECK( STAT_RS_SWING < MAX_STATS, "STAT_RS_SWING passa do limite de %d", MAX_STATS );
	CHECK( STAT_RS_GUARD == STAT_RS_STAMINA + 1 && STAT_RS_SWING == STAT_RS_STAMINA + 4, "slots do mod em sequência" );
	CHECK( BUTTON_RS_FEINT == 8192 && !( BUTTON_RS_FEINT & BUTTON_RS_BLOCK ), "botão de finta é o bit 13" );
	CHECK( BUTTON_RS_BLOCK == 4096, "BUTTON_RS_BLOCK deve ser o bit 12 (4096)" );
	CHECK( !( BUTTON_RS_BLOCK & ( BUTTON_ATTACK|BUTTON_TALK|BUTTON_USE_HOLDABLE|BUTTON_GESTURE|BUTTON_WALKING|BUTTON_USE|
		BUTTON_FORCEGRIP|BUTTON_ALT_ATTACK|BUTTON_ANY|BUTTON_FORCEPOWER|BUTTON_FORCE_LIGHTNING|BUTTON_FORCE_DRAIN ) ),
		"BUTTON_RS_BLOCK colide com um botão do jogo base" );
	CHECK( BUTTON_RS_BLOCK < ( 1 << 16 ), "BUTTON_RS_BLOCK fora dos 16 bits enviados pela rede" );
	CHECK( RS_STAT_MAXVALUE <= 32767, "RS_STAT_MAXVALUE não cabe num short" );

	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
