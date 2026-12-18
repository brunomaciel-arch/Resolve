/*
===========================================================================
RESOLVE — /rs_tela: qualquer resolução de tela

O menu de vídeo do OpenJK só oferece resoluções 4:3 antigas. O próprio
OpenJK já sabe usar qualquer tamanho (r_mode -1 com r_customwidth e
r_customheight) e a resolução da área de trabalho (r_mode -2); só falta
um jeito fácil de pedir. Este comando fica no módulo de menus, então
funciona no menu principal e dentro do jogo.

  /rs_tela                 usa a resolução da área de trabalho
  /rs_tela 1920 1080       usa 1920x1080 (qualquer largura e altura)
  /rs_tela info            mostra o que está valendo

Também liga a correção de proporção do campo de visão (cg_fovAspectAdjust)
e das letras (r_aspectCorrectFonts), para nada ficar esticado em telas
largas. Depois reinicia o vídeo (vid_restart).

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "ui_local.h"

static void RS_TelaInfo( void ) {
	char mode[16], w[16], h[16];

	trap->Cvar_VariableStringBuffer( "r_mode", mode, sizeof( mode ) );
	trap->Cvar_VariableStringBuffer( "r_customwidth", w, sizeof( w ) );
	trap->Cvar_VariableStringBuffer( "r_customheight", h, sizeof( h ) );
	trap->Print( "^3RESOLVE^7 tela: r_mode %s", mode );
	if ( atoi( mode ) == -1 )
		trap->Print( " (%sx%s)", w, h );
	else if ( atoi( mode ) == -2 )
		trap->Print( " (resolucao da area de trabalho)" );
	trap->Print( "\n" );
	trap->Print( "  /rs_tela             usa a resolucao da area de trabalho\n" );
	trap->Print( "  /rs_tela 1920 1080   usa a largura e a altura que voce quiser\n" );
}

void UI_RsTela_f( void ) {
	char	a1[32], a2[32];
	int		argc = trap->Cmd_Argc();
	int		w, h;

	trap->Cmd_Argv( 1, a1, sizeof( a1 ) );
	trap->Cmd_Argv( 2, a2, sizeof( a2 ) );

	if ( argc == 2 && !Q_stricmp( a1, "info" ) ) {
		RS_TelaInfo();
		return;
	}

	if ( argc == 1 ) {
		trap->Cvar_Set( "r_mode", "-2" );
		trap->Print( "^3RESOLVE^7 tela: usando a resolucao da area de trabalho.\n" );
	}
	else if ( argc == 3 ) {
		w = atoi( a1 );
		h = atoi( a2 );
		if ( w < 640 || h < 480 || w > 16384 || h > 16384 ) {
			trap->Print( "^3RESOLVE^7 tela: tamanho invalido (%s x %s). Ex.: /rs_tela 1920 1080\n", a1, a2 );
			return;
		}
		trap->Cvar_Set( "r_customwidth", va( "%d", w ) );
		trap->Cvar_Set( "r_customheight", va( "%d", h ) );
		trap->Cvar_Set( "r_mode", "-1" );
		trap->Print( "^3RESOLVE^7 tela: %dx%d.\n", w, h );
	}
	else {
		RS_TelaInfo();
		return;
	}

	trap->Cvar_Set( "cg_fovAspectAdjust", "1" );
	trap->Cvar_Set( "r_aspectCorrectFonts", "1" );
	trap->Cmd_ExecuteText( EXEC_APPEND, "vid_restart\n" );
}
