/*
===========================================================================
CADENCE — código do servidor que não pertence a uma função do jogo base:
inicialização do jogador e o comando /cad_info.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// CADENCE: arquivo novo do mod

#include "g_local.h"
#include "cad_main.h"

// CADENCE: conferências em tempo de compilação. Se alguma falhar, o build
// para com erro em vez de gerar um mod que quebra a rede.
typedef char cad_assert_stat_weapons[ ( STAT_WEAPONS == 4 ) ? 1 : -1 ];
typedef char cad_assert_stats_fit[ ( STAT_CAD_GUARD < MAX_STATS ) ? 1 : -1 ];
typedef char cad_assert_button_fits[ ( CAD_BLOCK_BUTTON_INDEX < 16 ) ? 1 : -1 ];

/*
===========================================================================
Tabela das cvars (nome, padrão e descrição), gerada a partir de cad_cvars.h
===========================================================================
*/

typedef struct cadCvarInfo_s {
	vmCvar_t	*cv;
	const char	*name;
	const char	*defVal;
	const char	*desc;
} cadCvarInfo_t;

static const cadCvarInfo_t cadCvars[] = {
	#define CAD_CVAR( name, defVal, flags, desc ) { & name, #name, defVal, desc },
		#include "cad_cvars.h"
	#undef CAD_CVAR
};
static const size_t cadNumCvars = ARRAY_LEN( cadCvars );

/*
===========================================================================
Saída de texto: junta as linhas em blocos para não estourar a fila de
comandos do cliente (um "print" por linha poderia derrubar a conexão).
===========================================================================
*/

#define CAD_OUT_CHUNK 900

typedef struct cadOut_s {
	int		clientNum;		// -1 = console do servidor
	char	buf[CAD_OUT_CHUNK + 256];
	size_t	len;
} cadOut_t;

static void CAD_OutFlush( cadOut_t *out ) {
	if ( !out->len )
		return;

	if ( out->clientNum < 0 )
		trap->Print( "%s", out->buf );
	else
		trap->SendServerCommand( out->clientNum, va( "print \"%s\"", out->buf ) );

	out->buf[0] = '\0';
	out->len = 0;
}

static void QDECL CAD_OutLine( cadOut_t *out, const char *fmt, ... ) {
	char	line[256];
	va_list	ap;
	size_t	n;
	char	*p;

	va_start( ap, fmt );
	Q_vsnprintf( line, sizeof( line ), fmt, ap );
	va_end( ap );

	CAD_ToAscii( line );

	// aspas quebrariam o comando "print" enviado ao cliente
	for ( p = line; *p; p++ ) {
		if ( *p == '"' )
			*p = '\'';
	}

	n = strlen( line );
	if ( out->len + n >= CAD_OUT_CHUNK )
		CAD_OutFlush( out );

	Q_strcat( out->buf, sizeof( out->buf ), line );
	out->len = strlen( out->buf );
}

static const cadCvarInfo_t *CAD_FindCvar( const char *name ) {
	size_t i;

	for ( i = 0; i < cadNumCvars; i++ ) {
		if ( !Q_stricmp( cadCvars[i].name, name ) )
			return &cadCvars[i];
	}
	return NULL;
}

/*
===========================================================================
/cad_info              versão e valores atuais de todas as cvars
/cad_info <cvar>       valor, padrão e descrição de uma cvar
/cad_info tudo         todas as cvars com descrição
===========================================================================
*/

static void CAD_PrintInfo( int clientNum, const char *arg ) {
	cadOut_t			out;
	size_t				i;
	const cadCvarInfo_t	*c;
	qboolean			verbose = qfalse;

	memset( &out, 0, sizeof( out ) );
	out.clientNum = clientNum;

	if ( arg && arg[0] ) {
		if ( !Q_stricmp( arg, "tudo" ) || !Q_stricmp( arg, "all" ) ) {
			verbose = qtrue;
		}
		else {
			c = CAD_FindCvar( arg );
			if ( !c ) {
				CAD_OutLine( &out, "^1CADENCE:^7 cvar '%s' não existe no servidor. Use /cad_info para ver a lista.\n", arg );
			}
			else {
				CAD_OutLine( &out, "^3%s^7 = ^5%s^7  (padrão %s)\n", c->name, c->cv->string, c->defVal );
				CAD_OutLine( &out, "  %s\n", c->desc );
			}
			CAD_OutFlush( &out );
			return;
		}
	}

	CAD_OutLine( &out, "^3%s^7 %s ^7- servidor\n", CAD_NAME, CAD_VERSION );
	CAD_OutLine( &out, "Combate do mod: %s\n", cad_enable.integer ? "^2LIGADO^7" : "^1DESLIGADO^7 (bloqueio automático do JKA)" );

	for ( i = 0; i < cadNumCvars; i++ ) {
		c = &cadCvars[i];
		if ( c->cv == &cad_version )
			continue;

		// asterisco amarelo = valor diferente do padrão
		CAD_OutLine( &out, "  %-26s %8s%s\n", c->name, c->cv->string,
			Q_stricmp( c->cv->string, c->defVal ) ? va( " ^3*^7 (padrão %s)", c->defVal ) : "" );
		if ( verbose )
			CAD_OutLine( &out, "      ^7%s\n", c->desc );
	}

	CAD_OutLine( &out, "^3*^7 = alterado. Detalhes: /cad_info <cvar>  |  descrições: /cad_info tudo\n" );
	CAD_OutFlush( &out );
}

void Cmd_CadInfo_f( gentity_t *ent ) {
	char arg[MAX_TOKEN_CHARS] = { 0 };

	if ( trap->Argc() > 1 )
		trap->Argv( 1, arg, sizeof( arg ) );

	CAD_PrintInfo( ent - g_entities, arg );
}

void Svcmd_CadInfo_f( void ) {
	char arg[MAX_TOKEN_CHARS] = { 0 };

	if ( trap->Argc() > 1 )
		trap->Argv( 1, arg, sizeof( arg ) );

	CAD_PrintInfo( -1, arg );
}

/*
===========================================================================
Inicialização
===========================================================================
*/

int CAD_StaminaMax( void ) {
	int max = cad_staminaMax.integer;

	if ( max < 1 )
		max = 1;
	if ( max > CAD_STAT_MAXVALUE )
		max = CAD_STAT_MAXVALUE;
	return max;
}

// Chamado em ClientSpawn: o jogador nasce com stamina cheia e guarda solta.
void CAD_ClientSpawn( gentity_t *ent ) {
	if ( !ent || !ent->client )
		return;

	ent->client->ps.stats[STAT_CAD_STAMINA] = CAD_StaminaMax();
	ent->client->ps.stats[STAT_CAD_GUARD] = 0;
}

// Chamado em G_InitGame, depois do registro das cvars.
void CAD_Init( void ) {
	trap->Print( "^3%s^7 %s carregado (combate %s). Digite /cad_info para ver os valores.\n",
		CAD_NAME, CAD_VERSION, cad_enable.integer ? "ligado" : "desligado" );
}
