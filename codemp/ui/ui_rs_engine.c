/*
===========================================================================
RESOLVE 1.1.0 — o mesmo mod no OpenJK e no EternalJK

O motor entrega ao menu uma tabela de funções. A do OpenJK e a do
EternalJK oficial são iguais. A do EternalJK do Jedi of Freedom (JoF), desde
março de 2026, tem quatro funções novas no meio (FS_*Async, depois de
FS_Write): tudo o que vem depois anda quatro posições, e um menu feito para
o OpenJK chamaria a função errada.

Aqui o mod descobre qual é a tabela e, se preciso, monta uma cópia com as
funções nas posições que ele conhece. O resto do código não muda.

Como descobre, sem depender de nome ou versão do motor: chama a posição de
Key_GetCatcher, que não recebe nada e só devolve um número, passando os
argumentos de Key_GetBindingBuf, que é quem ocupa essa posição na tabela
do JoF. No OpenJK os argumentos são ignorados; no JoF, o texto é escrito.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "ui_local.h"
#include "ui_rs.h"
#include "game/rs_public.h"

#define RS_SLOTS( type )			( sizeof( type ) / sizeof( void * ) )
#define RS_SLOT( type, member )		( offsetof( type, member ) / sizeof( void * ) )
#define RS_JOF_ASYNC				4	// FS_GetFileListAsync, FS_AsyncStatus, FS_AsyncRead, FS_AsyncFree

typedef int (*rsProbe_t)( int keynum, char *buf, int buflen );

// quantas posições a tabela do motor tem a mais depois de FS_Write (0 ou RS_JOF_ASYNC)
int RS_UI_ProbeShift( uiImport_t *import ) {
	char		buf[256];
	rsProbe_t	probe;

	buf[0] = '\x7f';
	buf[1] = 0;
	memcpy( &probe, (void **)import + RS_SLOT( uiImport_t, Key_GetCatcher ), sizeof( probe ) );
	probe( A_SPACE, buf, sizeof( buf ) );
	return buf[0] == '\x7f' ? 0 : RS_JOF_ASYNC;
}

uiImport_t *RS_UI_EngineTable( uiImport_t *import ) {
	static uiImport_t	table;
	const size_t		first = RS_SLOT( uiImport_t, GetClientState );
	char				size[16];
	int					shift, engine;

	shift = RS_UI_ProbeShift( import );
	memcpy( &table, import, first * sizeof( void * ) );
	memcpy( (void **)&table + first, (void **)import + first + shift, ( RS_SLOTS( uiImport_t ) - first ) * sizeof( void * ) );

	// o cgame carrega depois e lê esta cvar (cg_resolve_engine.c)
	table.Cvar_VariableStringBuffer( "cl_commandsize", size, sizeof( size ) );	// só o EternalJK registra
	engine = shift ? RS_ENGINE_JOF : size[0] ? RS_ENGINE_ETERNALJK : RS_ENGINE_OPENJK;
	table.Cvar_Create( RS_ENGINE_CVAR, "0", CVAR_TEMP );
	table.Cvar_Set( RS_ENGINE_CVAR, va( "%i", engine ) );

	return &table;
}

/*
===========================================================================
Ajuda das cvars no console do EternalJK

Os dois EternalJK chamam uma função a mais no fim da tabela do menu, sem
conferir se ela existe. O OpenJK não conhece essa posição e a ignora.
===========================================================================
*/

typedef struct rsUiHelp_s {
	const char *name, *desc;
} rsUiHelp_t;

static const rsUiHelp_t rsUiHelp[] = {
	#define RS_CVAR( name, defVal, flags, desc ) { #name, desc },
		#include "game/rs_cvars.h"
		#include "cgame/rs_cg_cvars.h"
	#undef RS_CVAR
};

static void RS_UI_CvarHelp( const char *cvarName, qboolean enter, char *helpBuffer, size_t helpBufferSize ) {
	size_t i;

	(void)enter;
	if ( !cvarName || !helpBuffer || !helpBufferSize )
		return;
	helpBuffer[0] = 0;	// vazio: o motor mostra a descrição dele
	for ( i = 0; i < ARRAY_LEN( rsUiHelp ); i++ ) {
		if ( !Q_stricmp( cvarName, rsUiHelp[i].name ) ) {
			Q_strncpyz( helpBuffer, rsUiHelp[i].desc, (int)helpBufferSize );
			RS_ToAscii( helpBuffer );
			return;
		}
	}
}

uiExport_t *RS_UI_EngineExport( const uiExport_t *exports ) {
	static struct {
		uiExport_t	base;
		void		(*CvarHelp)( const char *cvarName, qboolean enter, char *helpBuffer, size_t helpBufferSize );
		void		*spare[8];	// vazio: posições que motores mais novos possam ler
	} table;

	memset( &table, 0, sizeof( table ) );
	table.base = *exports;
	table.CvarHelp = RS_UI_CvarHelp;
	return &table.base;
}
