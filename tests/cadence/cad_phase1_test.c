/*
CADENCE — testes da Fase 1, compiláveis com gcc fora do jogo.

Verifica:
  - CAD_ToAscii converte acentos do português e não estoura o buffer;
  - as listas de cvars (servidor e cliente) estão bem formadas:
    prefixo cad_, sem nomes repetidos, padrão numérico válido,
    descrição presente e curta o bastante para uma linha do /cad_info;
  - os índices de ps.stats[] e o bit do botão cabem nos limites da rede.

Rodar: ver tests/cadence/run_tests.sh
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "qcommon/q_shared.h"
#include "game/bg_public.h"

static int failures = 0;
static int checks = 0;

#define CHECK( cond, ... ) do { checks++; if ( !( cond ) ) { failures++; printf( "FALHOU: " __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

/* --- CAD_ToAscii ------------------------------------------------------- */

static void test_ascii( const char *in, const char *expected ) {
	char buf[512];
	Q_strncpyz( buf, in, sizeof( buf ) );
	CAD_ToAscii( buf );
	CHECK( !strcmp( buf, expected ), "CAD_ToAscii(\"%s\") = \"%s\", esperado \"%s\"", in, buf, expected );
}

/* --- listas de cvars --------------------------------------------------- */

/* flags só precisam existir para a lista compilar */
typedef struct { const char *name, *defVal, *desc; int flags; } entry_t;

static const entry_t serverList[] = {
	#define CAD_CVAR( name, defVal, flags, desc ) { #name, defVal, desc, flags },
		#include "game/cad_cvars.h"
	#undef CAD_CVAR
};
static const entry_t clientList[] = {
	#define CAD_CVAR( name, defVal, flags, desc ) { #name, defVal, desc, flags },
		#include "cgame/cad_cg_cvars.h"
	#undef CAD_CVAR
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
		CHECK( !strncmp( e->name, "cad_", 4 ), "%s: '%s' sem prefixo cad_", label, e->name );
		CHECK( strlen( e->name ) <= 26, "%s: nome '%s' longo demais para a coluna do /cad_info", label, e->name );
		CHECK( e->desc && strlen( e->desc ) >= 10, "%s: '%s' sem descrição", label, e->name );
		CHECK( strlen( e->desc ) < 200, "%s: descrição de '%s' longa demais", label, e->name );
		if ( strcmp( e->name, "cad_version" ) )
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
	CHECK( !strcmp( find_default( "cad_pbWindow" ), "150" ), "cad_pbWindow padrão deve ser 150" );
	CHECK( !strcmp( find_default( "cad_blockNormalMax" ), "2000" ), "cad_blockNormalMax padrão deve ser 2000" );
	CHECK( !strcmp( find_default( "cad_pbGain" ), "20" ), "cad_pbGain padrão deve ser 20" );
	CHECK( !strcmp( find_default( "cad_pbDrain" ), "20" ), "cad_pbDrain padrão deve ser 20" );
	CHECK( !strcmp( find_default( "cad_pbStagger" ), "400" ), "cad_pbStagger padrão deve ser 400" );
	CHECK( !strcmp( find_default( "cad_blockNormalCost" ), "15" ), "cad_blockNormalCost padrão deve ser 15" );
	CHECK( !strcmp( find_default( "cad_blockPoorDamage" ), "50" ), "cad_blockPoorDamage padrão deve ser 50" );
	CHECK( !strcmp( find_default( "cad_blockPoorCost" ), "40" ), "cad_blockPoorCost padrão deve ser 40" );
	CHECK( !strcmp( find_default( "cad_staminaRegen" ), "3" ), "cad_staminaRegen padrão deve ser 3" );
	CHECK( !strcmp( find_default( "cad_staminaRegenInterval" ), "1500" ), "cad_staminaRegenInterval padrão deve ser 1500" );
	CHECK( !strcmp( find_default( "cad_guardBreakTime" ), "600" ), "cad_guardBreakTime padrão deve ser 600" );
	CHECK( !strcmp( find_default( "cad_pbMashLock" ), "400" ), "cad_pbMashLock padrão deve ser 400" );
	CHECK( !strcmp( find_default( "cad_blockEnterCost" ), "5" ), "cad_blockEnterCost padrão deve ser 5" );
	CHECK( !strcmp( find_default( "cad_attackCost" ), "3" ), "cad_attackCost padrão deve ser 3 (decisão do Bruno)" );

	/* limites de rede */
	CHECK( STAT_WEAPONS == 4, "STAT_WEAPONS mudou de índice" );
	CHECK( STAT_CAD_STAMINA == STAT_MAX_HEALTH + 1, "STAT_CAD_STAMINA fora de lugar" );
	CHECK( STAT_CAD_SWING < MAX_STATS, "STAT_CAD_SWING passa do limite de %d", MAX_STATS );
	CHECK( STAT_CAD_GUARD == STAT_CAD_STAMINA + 1 && STAT_CAD_SWING == STAT_CAD_STAMINA + 4, "slots do mod em sequência" );
	CHECK( BUTTON_CAD_FEINT == 8192 && !( BUTTON_CAD_FEINT & BUTTON_CAD_BLOCK ), "botão de finta é o bit 13" );
	CHECK( BUTTON_CAD_BLOCK == 4096, "BUTTON_CAD_BLOCK deve ser o bit 12 (4096)" );
	CHECK( !( BUTTON_CAD_BLOCK & ( BUTTON_ATTACK|BUTTON_TALK|BUTTON_USE_HOLDABLE|BUTTON_GESTURE|BUTTON_WALKING|BUTTON_USE|
		BUTTON_FORCEGRIP|BUTTON_ALT_ATTACK|BUTTON_ANY|BUTTON_FORCEPOWER|BUTTON_FORCE_LIGHTNING|BUTTON_FORCE_DRAIN ) ),
		"BUTTON_CAD_BLOCK colide com um botão do jogo base" );
	CHECK( BUTTON_CAD_BLOCK < ( 1 << 16 ), "BUTTON_CAD_BLOCK fora dos 16 bits enviados pela rede" );
	CHECK( CAD_STAT_MAXVALUE <= 32767, "CAD_STAT_MAXVALUE não cabe num short" );

	printf( "%d verificações, %d falhas\n", checks, failures );
	return failures ? 1 : 0;
}
