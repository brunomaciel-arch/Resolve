/*
===========================================================================
RESOLVE — código do cliente (cgame) que não pertence a uma função do
jogo base: o comando de bloqueio e o /rs_info do lado do cliente.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"
#include "game/rs_saved.h"

/*
===========================================================================
Tabela das cvars visuais, gerada a partir de rs_cg_cvars.h
===========================================================================
*/

typedef struct rsCgCvarInfo_s {
	vmCvar_t	*cv;
	const char	*name;
	const char	*defVal;
	const char	*desc;
} rsCgCvarInfo_t;

static const rsCgCvarInfo_t rsCgCvars[] = {
	#define RS_CVAR( name, defVal, flags, desc ) { & name, #name, defVal, desc },
		#include "rs_cg_cvars.h"
	#undef RS_CVAR
};
static const size_t rsCgNumCvars = ARRAY_LEN( rsCgCvars );

static void QDECL RS_CgPrint( const char *fmt, ... ) {
	char	text[1024];
	va_list	ap;

	va_start( ap, fmt );
	Q_vsnprintf( text, sizeof( text ), fmt, ap );
	va_end( ap );

	RS_ToAscii( text );
	trap->Print( "%s", text );
}

/*
===========================================================================
+rs_block / -rs_block

O motor só conhece +button0 a +button15. Estes comandos repassam a
pressão da tecla para +button12 (BUTTON_RS_BLOCK), mantendo o número
da tecla e o horário que o motor anexa, para que soltar a tecla
funcione direito mesmo com duas teclas ligadas ao bloqueio.

Uso: bind mouse2 +rs_block
===========================================================================
*/

void CG_RsBlockDown_f( void ) {
	CG_RsStowDraw();	// 1.1.0: com o sabre guardado, bloquear saca
	trap->SendConsoleCommand( va( "+button%i %s %s\n", RS_BLOCK_BUTTON_INDEX, CG_Argv( 1 ), CG_Argv( 2 ) ) );
}

void CG_RsBlockUp_f( void ) {
	trap->SendConsoleCommand( va( "-button%i %s %s\n", RS_BLOCK_BUTTON_INDEX, CG_Argv( 1 ), CG_Argv( 2 ) ) );
}

/*
===========================================================================
Parâmetros de combate vindos do servidor

O servidor manda as regras em CS_RS_RULES (até a 1.3.3, na configstring de
sistema: ainda vale para servidores e demos dessa época). O cliente usa os
mesmos números na previsão de movimento (bg_resolve.c), senão o jogador
veria a guarda e o golpe "tremendo" na tela.
===========================================================================
*/

void CG_RsParseParams( void ) {
	if ( !RS_ParamsUnpack( &rsParams, CG_ConfigString( CS_RS_RULES ) ) )
		RS_ParamsFromInfo( &rsParams, CG_ConfigString( CS_SYSTEMINFO ) );
}

// 1.3.2, em CG_Init: no servidor de outra pessoa o motor já gravou as regras dela por cima das nossas.
// Marca a ida, e na volta o ui (ou a nossa próxima partida) devolve as nossas (game/rs_saved.h).
void CG_RsAway( void ) {
	char running[16];

	RS_MixedFiles( "cgame" );
	trap->Cvar_VariableStringBuffer( "sv_running", running, sizeof( running ) );
	if ( !atoi( running ) )
		trap->Cvar_Set( "rs_mineAway", "1" );
}

/*
===========================================================================
Finta

A tecla de ligar/desligar o sabre (comando "weapon 1") só funciona fora
de golpe. No começo de um golpe ela passa a cancelar o ataque: o cliente
dá um toque no botão 13, que o pmove lê no servidor e na previsão.
Devolve qtrue quando a tecla virou finta.
===========================================================================
*/

qboolean CG_RsTryFeint( void ) {
	if ( !rsParams.rs_enable )
		return qfalse;
	if ( !RS_CanFeint( &cg.predictedPlayerState ) )
		return qfalse;

	trap->SendConsoleCommand( va( "+button%i\n-button%i\n", RS_FEINT_BUTTON_INDEX, RS_FEINT_BUTTON_INDEX ) );
	return qtrue;
}

/*
===========================================================================
/rs_info no cliente

Mostra a versão do cliente, avisa se a do servidor for diferente, lista
as opções visuais e repassa o comando ao servidor, que responde com as
regras de combate.
===========================================================================
*/

void CG_RsInfo_f( void ) {
	const char	*arg = CG_Argv( 1 );
	const char	*serverVersion;
	size_t		i;
	qboolean	verbose;

	// /rs_info <cvar visual>: responde aqui mesmo
	if ( arg[0] && Q_stricmp( arg, "tudo" ) && Q_stricmp( arg, "all" ) ) {
		for ( i = 0; i < rsCgNumCvars; i++ ) {
			const rsCgCvarInfo_t *c = &rsCgCvars[i];
			if ( !Q_stricmp( c->name, arg ) ) {
				RS_CgPrint( "^3%s^7 = ^5%s^7  (padrão %s)\n  %s\n", c->name, c->cv->string, c->defVal, c->desc );
				return;
			}
		}
		// não é visual: pergunta ao servidor
		trap->SendClientCommand( va( "rs_info %s", arg ) );
		return;
	}

	verbose = arg[0] ? qtrue : qfalse;

	serverVersion = Info_ValueForKey( CG_ConfigString( CS_SERVERINFO ), "rs_version" );

	RS_CgPrint( "^3%s^7 %s ^7- cliente\n", RS_NAME, RS_VERSION );
	if ( !serverVersion[0] )
		RS_CgPrint( "^1Aviso:^7 o servidor não está rodando o RESOLVE. Abra o jogo com +set fs_game resolve.\n" );
	else if ( Q_stricmp( serverVersion, RS_VERSION ) && Q_stricmp( serverVersion, RS_NET_VERSION ) )	// 1.3.5: as duas jogam juntas
		RS_CgPrint( "^1Aviso:^7 versão do servidor (%s) diferente da do cliente (%s). Atualize os dois.\n", serverVersion, RS_VERSION );

	RS_CgPrint( "Opções visuais:\n" );
	for ( i = 0; i < rsCgNumCvars; i++ ) {
		const rsCgCvarInfo_t *c = &rsCgCvars[i];
		RS_CgPrint( "  %-26s %8s%s\n", c->name, c->cv->string,
			Q_stricmp( c->cv->string, c->defVal ) ? va( " ^3*^7 (padrão %s)", c->defVal ) : "" );
		if ( verbose )
			RS_CgPrint( "      %s\n", c->desc );
	}

	if ( serverVersion[0] )
		trap->SendClientCommand( verbose ? "rs_info tudo" : "rs_info" );
}
