/*
===========================================================================
RESOLVE 1.1.0 — o mesmo mod no OpenJK e no EternalJK (lado do cgame)

Ver ui_rs_engine.c. No cgame, a tabela do EternalJK do JoF é igual à do
OpenJK até a última função do Ghoul2; a que mede texto com fração (ext)
andou, e é refeita aqui com a função comum. Versões do JoF de 23/03 a
04/04/2026 tinham uma função no meio (GetRadialMenuState), antes de
Key_GetCatcher: a mesma pergunta do menu descobre isso.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"

#define RS_SLOTS( type )			( sizeof( type ) / sizeof( void * ) )
#define RS_SLOT( type, member )		( offsetof( type, member ) / sizeof( void * ) )

typedef int (*rsProbe_t)( int *active, float *x, float *y );

static int (*rsStrLenPixels)( const char *text, const int iFontIndex, const float scale );

// largura com fração, tirada da função inteira: mede 64 vezes maior e divide
static float RS_StrLenFloat( const char *text, const int iFontIndex, const float scale ) {
	return rsStrLenPixels( text, iFontIndex, scale * 64.0f ) / 64.0f;
}

int CG_RsProbeShift( cgameImport_t *import ) {
	int			active = 0x5253;
	float		x = -5253.0f, y = -5253.0f;
	rsProbe_t	probe;

	memcpy( &probe, (void **)import + RS_SLOT( cgameImport_t, Key_GetCatcher ), sizeof( probe ) );
	probe( &active, &x, &y );
	return ( active == 0x5253 && x == -5253.0f && y == -5253.0f ) ? 0 : 1;
}

cgameImport_t *CG_RsEngineTable( cgameImport_t *import ) {
	static cgameImport_t	table;
	const size_t			first = RS_SLOT( cgameImport_t, Key_GetCatcher );
	const size_t			last = RS_SLOT( cgameImport_t, ext );
	int						shift = CG_RsProbeShift( import );
	char					engine[16];

	import->Cvar_VariableStringBuffer( RS_ENGINE_CVAR, engine, sizeof( engine ) );
	if ( !shift && atoi( engine ) != RS_ENGINE_JOF )
		return import;	// OpenJK e EternalJK oficial: a tabela já é a nossa

	memset( &table, 0, sizeof( table ) );
	memcpy( &table, import, first * sizeof( void * ) );
	memcpy( (void **)&table + first, (void **)import + first + shift, ( last - first ) * sizeof( void * ) );
	rsStrLenPixels = table.R_Font_StrLenPixels;
	table.ext.R_Font_StrLenPixels = RS_StrLenFloat;
	return &table;
}

/*
===========================================================================
Quantos comandos do jogador o motor guarda

O OpenJK guarda 64. O EternalJK guarda até 512 (cl_commandsize) e o jogador
pode aumentar para jogar com muitos quadros por segundo. A previsão de
movimento precisa do mesmo número, senão trava nas conexões mais lentas.
===========================================================================
*/

int CG_RsCmdBackup( int current ) {
	char		value[16];
	int			size;
	usercmd_t	cmd;

	trap->Cvar_VariableStringBuffer( "cl_commandsize", value, sizeof( value ) );
	size = atoi( value );
	if ( size < 4 || size > 512 )
		return CMD_BACKUP;
	// o OpenJK pode ter essa cvar perdida num config: ele nega qualquer comando além dos 64
	if ( size > CMD_BACKUP && !trap->GetUserCmd( current - CMD_BACKUP, &cmd ) )
		return CMD_BACKUP;
	return size;
}

/*
===========================================================================
Tabela que o cgame devolve ao motor

O JoF chama uma função a mais no fim (LastWhisperer: quem mandou a última
mensagem privada, para o comando de responder), sem conferir se existe.
===========================================================================
*/

static int CG_RsLastWhisperer( void ) {
	return -1;	// ninguém: o Resolve não guarda isso
}

cgameExport_t *CG_RsEngineExport( const cgameExport_t *exports ) {
	static struct {
		cgameExport_t	base;
		int				(*LastWhisperer)( void );
		void			*spare[8];
	} table;

	memset( &table, 0, sizeof( table ) );
	table.base = *exports;
	table.LastWhisperer = CG_RsLastWhisperer;
	return &table.base;
}
