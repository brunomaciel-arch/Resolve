/*
===========================================================================
CADENCE — código do cliente (cgame) que não pertence a uma função do
jogo base: o comando de bloqueio e o /cad_info do lado do cliente.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// CADENCE: arquivo novo do mod

#include "cg_local.h"
#include "cg_cadence.h"

/*
===========================================================================
Tabela das cvars visuais, gerada a partir de cad_cg_cvars.h
===========================================================================
*/

typedef struct cadCgCvarInfo_s {
	vmCvar_t	*cv;
	const char	*name;
	const char	*defVal;
	const char	*desc;
} cadCgCvarInfo_t;

static const cadCgCvarInfo_t cadCgCvars[] = {
	#define CAD_CVAR( name, defVal, flags, desc ) { & name, #name, defVal, desc },
		#include "cad_cg_cvars.h"
	#undef CAD_CVAR
};
static const size_t cadCgNumCvars = ARRAY_LEN( cadCgCvars );

static void QDECL CAD_CgPrint( const char *fmt, ... ) {
	char	text[1024];
	va_list	ap;

	va_start( ap, fmt );
	Q_vsnprintf( text, sizeof( text ), fmt, ap );
	va_end( ap );

	CAD_ToAscii( text );
	trap->Print( "%s", text );
}

/*
===========================================================================
+cad_block / -cad_block

O motor só conhece +button0 a +button15. Estes comandos repassam a
pressão da tecla para +button12 (BUTTON_CAD_BLOCK), mantendo o número
da tecla e o horário que o motor anexa, para que soltar a tecla
funcione direito mesmo com duas teclas ligadas ao bloqueio.

Uso: bind mouse2 +cad_block
===========================================================================
*/

void CG_CadBlockDown_f( void ) {
	trap->SendConsoleCommand( va( "+button%i %s %s\n", CAD_BLOCK_BUTTON_INDEX, CG_Argv( 1 ), CG_Argv( 2 ) ) );
}

void CG_CadBlockUp_f( void ) {
	trap->SendConsoleCommand( va( "-button%i %s %s\n", CAD_BLOCK_BUTTON_INDEX, CG_Argv( 1 ), CG_Argv( 2 ) ) );
}

/*
===========================================================================
Parâmetros de combate vindos do servidor

O servidor manda as regras na configstring de sistema. O cliente usa os
mesmos números na previsão de movimento (bg_cadence.c), senão o jogador
veria a guarda e o golpe "tremendo" na tela.
===========================================================================
*/

void CG_CadParseParams( void ) {
	CAD_ParamsFromInfo( &cadParams, CG_ConfigString( CS_SYSTEMINFO ) );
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

qboolean CG_CadTryFeint( void ) {
	if ( !cadParams.cad_enable )
		return qfalse;
	if ( !CAD_CanFeint( &cg.predictedPlayerState ) )
		return qfalse;

	trap->SendConsoleCommand( va( "+button%i\n-button%i\n", CAD_FEINT_BUTTON_INDEX, CAD_FEINT_BUTTON_INDEX ) );
	return qtrue;
}

/*
===========================================================================
/cad_info no cliente

Mostra a versão do cliente, avisa se a do servidor for diferente, lista
as opções visuais e repassa o comando ao servidor, que responde com as
regras de combate.
===========================================================================
*/

void CG_CadInfo_f( void ) {
	const char	*arg = CG_Argv( 1 );
	const char	*serverVersion;
	size_t		i;
	qboolean	verbose;

	// /cad_info <cvar visual>: responde aqui mesmo
	if ( arg[0] && Q_stricmp( arg, "tudo" ) && Q_stricmp( arg, "all" ) ) {
		for ( i = 0; i < cadCgNumCvars; i++ ) {
			const cadCgCvarInfo_t *c = &cadCgCvars[i];
			if ( !Q_stricmp( c->name, arg ) ) {
				CAD_CgPrint( "^3%s^7 = ^5%s^7  (padrão %s)\n  %s\n", c->name, c->cv->string, c->defVal, c->desc );
				return;
			}
		}
		// não é visual: pergunta ao servidor
		trap->SendClientCommand( va( "cad_info %s", arg ) );
		return;
	}

	verbose = arg[0] ? qtrue : qfalse;

	serverVersion = Info_ValueForKey( CG_ConfigString( CS_SERVERINFO ), "cad_version" );

	CAD_CgPrint( "^3%s^7 %s ^7- cliente\n", CAD_NAME, CAD_VERSION );
	if ( !serverVersion[0] )
		CAD_CgPrint( "^1Aviso:^7 o servidor não está rodando o CADENCE. Abra o jogo com +set fs_game cadence.\n" );
	else if ( Q_stricmp( serverVersion, CAD_VERSION ) )
		CAD_CgPrint( "^1Aviso:^7 versão do servidor (%s) diferente da do cliente (%s). Atualize os dois.\n", serverVersion, CAD_VERSION );

	CAD_CgPrint( "Opções visuais:\n" );
	for ( i = 0; i < cadCgNumCvars; i++ ) {
		const cadCgCvarInfo_t *c = &cadCgCvars[i];
		CAD_CgPrint( "  %-26s %8s%s\n", c->name, c->cv->string,
			Q_stricmp( c->cv->string, c->defVal ) ? va( " ^3*^7 (padrão %s)", c->defVal ) : "" );
		if ( verbose )
			CAD_CgPrint( "      %s\n", c->desc );
	}

	if ( serverVersion[0] )
		trap->SendClientCommand( verbose ? "cad_info tudo" : "cad_info" );
}
