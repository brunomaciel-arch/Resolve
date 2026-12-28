/*
===========================================================================
RESOLVE 1.1.1 — escolha da mira

A grade do F7 > Mira junta, nesta ordem:

  1. "sem mira";
  2. gfx/crosshairs/       miras que o jogador instalar, com qualquer nome;
  3. gfx/2d/crosshair?     as do jogo (a até i) e as que outros mods
                           acrescentam com mais letras. Os pacotes de mira do
                           JKHub, do EternalJK e do MB2 trocam essas imagens,
                           então já aparecem trocadas;
  4. gfx/rs/crosshair/     as do Resolve.

As nove do jogo continuam em cg_drawCrosshair (1 a 9), que outros mods também
leem. As outras ficam em rs_crosshair (caminho sem extensão) e valem no lugar
delas; cg_drawCrosshair 0 esconde qualquer uma.
===========================================================================
*/

#include <stdlib.h>
#include "ui_local.h"
#include "ui_rs.h"

#define RS_MAX_CROSS	256
#define RS_CROSSLIST	16384

typedef struct rsCross_s {
	char		path[MAX_QPATH];	// vazio = sem mira
	int			stock;				// 1 a 9: valor de cg_drawCrosshair
	qhandle_t	image;
} rsCross_t;

static rsCross_t	rsCross[RS_MAX_CROSS];
static int			rsCrossCount;

static void RS_AddCross( const char *path, int stock, qboolean warn ) {
	qhandle_t	image;
	int			i;

	if ( rsCrossCount >= RS_MAX_CROSS || strlen( path ) >= MAX_QPATH )
		return;
	for ( i = 0; i < rsCrossCount; i++ ) {
		if ( !Q_stricmp( rsCross[i].path, path ) )
			return;
	}
	image = trap->R_RegisterShaderNoMip( path );
	if ( !image ) {
		if ( warn )
			trap->Print( "^3RESOLVE^7 mira %s nao carregou. Use PNG ou TGA com lados de 32, 64, 128 ou 256.\n", path );
		return;
	}
	Q_strncpyz( rsCross[rsCrossCount].path, path, sizeof( rsCross[0].path ) );
	rsCross[rsCrossCount].stock = stock;
	rsCross[rsCrossCount++].image = image;
}

static int RS_SortCross( const void *a, const void *b ) {
	return Q_stricmp( ( (const rsCross_t *)a )->path, ( (const rsCross_t *)b )->path );
}

static void RS_AddCrossFolder( const char *folder, qboolean lettersOnly, qboolean warn ) {
	static const char *const ext[] = { "png", "tga", "jpg" };
	char	*list = (char *)malloc( RS_CROSSLIST ), *s;
	char	name[MAX_QPATH];
	size_t	e;
	int		i, n, first = rsCrossCount;

	if ( !list )
		return;
	for ( e = 0; e < ARRAY_LEN( ext ); e++ ) {
		n = trap->FS_GetFileList( folder, ext[e], list, RS_CROSSLIST );
		for ( i = 0, s = list; i < n; i++, s += strlen( s ) + 1 ) {
			if ( !s[0] || strlen( folder ) + 1 + strlen( s ) >= MAX_QPATH )
				continue;
			COM_StripExtension( s, name, sizeof( name ) );
			// em gfx/2d só "crosshair" e uma letra: o resto são imagens de veículo e de luneta
			if ( lettersOnly && ( Q_stricmpn( name, "crosshair", 9 ) || strlen( name ) != 10 || ( tolower( name[9] ) >= 'a' && tolower( name[9] ) < 'a' + NUM_CROSSHAIRS ) ) )
				continue;
			RS_AddCross( va( "%s/%s", folder, name ), 0, warn );
		}
	}
	free( list );
	// o motor lista na ordem do pk3
	qsort( rsCross + first, rsCrossCount - first, sizeof( rsCross[0] ), RS_SortCross );
}

void UI_RsBuildCrosshairs( void ) {
	int i;

	memset( rsCross, 0, sizeof( rsCross ) );
	rsCross[0].image = trap->R_RegisterShaderNoMip( "gfx/rs/crosshair_none" );
	rsCrossCount = 1;
	Q_strncpyz( rsCross[1].path, "gfx/2d/crosshaira", sizeof( rsCross[1].path ) );	// a do Resolve vem primeiro
	rsCross[1].stock = 1;
	rsCross[1].image = rsCross[0].image;
	rsCrossCount = 2;
	RS_AddCrossFolder( "gfx/crosshairs", qfalse, qtrue );
	for ( i = 1; i < NUM_CROSSHAIRS; i++ )
		RS_AddCross( va( "gfx/2d/crosshair%c", 'a' + i ), i + 1, qfalse );
	RS_AddCrossFolder( "gfx/2d", qtrue, qfalse );
	RS_AddCrossFolder( "gfx/rs/crosshair", qfalse, qfalse );
}

int UI_RsCrosshairCount( void ) {
	return rsCrossCount;
}

qhandle_t UI_RsCrosshairImage( int index ) {
	return ( index >= 0 && index < rsCrossCount ) ? rsCross[index].image : 0;
}

// A mira do Resolve é desenhada pelo código, nítida em qualquer tamanho (no lugar da primeira do jogo)
qboolean UI_RsCrosshairIsOwn( int index ) {
	return ( index >= 0 && index < rsCrossCount && rsCross[index].stock == 1 ) ? qtrue : qfalse;
}

// Posição da mira em uso, -1 se ela não está na lista (pacote removido)
int UI_RsCrosshairIndex( void ) {
	char	path[MAX_QPATH];
	int		draw = (int)trap->Cvar_VariableValue( "cg_drawCrosshair" ), i;

	if ( !draw )
		return 0;
	trap->Cvar_VariableStringBuffer( "rs_crosshair", path, sizeof( path ) );
	if ( path[0] && !strchr( path, '/' ) )
		Q_strncpyz( path, va( "gfx/crosshairs/%s", path ), sizeof( path ) );
	draw = Com_Clampi( 1, NUM_CROSSHAIRS, draw );
	for ( i = 1; i < rsCrossCount; i++ ) {
		if ( path[0] ? !Q_stricmp( rsCross[i].path, path ) : rsCross[i].stock == draw )
			return i;
	}
	return -1;
}

void UI_RsCrosshairSelect( int index ) {
	if ( index < 0 || index >= rsCrossCount )
		return;
	if ( !index ) {
		trap->Cvar_Set( "cg_drawCrosshair", "0" );
		return;
	}
	if ( rsCross[index].stock ) {
		trap->Cvar_Set( "rs_crosshair", "" );
		trap->Cvar_Set( "cg_drawCrosshair", va( "%i", rsCross[index].stock ) );
		return;
	}
	trap->Cvar_Set( "rs_crosshair", rsCross[index].path );
	if ( !(int)trap->Cvar_VariableValue( "cg_drawCrosshair" ) )
		trap->Cvar_Set( "cg_drawCrosshair", "1" );
}
