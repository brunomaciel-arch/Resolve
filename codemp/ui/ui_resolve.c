/*
===========================================================================
RESOLVE — /rs_tela: qualquer resolução de tela

O menu de vídeo do OpenJK só oferece resoluções 4:3 antigas. O próprio
OpenJK já sabe usar qualquer tamanho (r_mode -1 com r_customwidth e
r_customheight) e a resolução da área de trabalho (r_mode -2); só falta
um jeito fácil de pedir. Este comando fica no módulo de menus, então
funciona no menu principal e dentro do jogo.

  /rs_tela                 usa a resolução da área de trabalho, tela cheia
  /rs_tela janela          resolução da área de trabalho numa janela sem
                           borda do tamanho da tela (sem troca de modo de
                           vídeo; costuma ficar mais nítido em notebooks)
  /rs_tela 1920 1080       usa 1920x1080 (qualquer largura e altura)
  /rs_tela nitida          texturas e filtros no máximo, antisserrilhado 4x
  /rs_tela info            mostra o que está valendo e o tamanho real em
                           que o jogo está desenhando

Também liga a correção de proporção do campo de visão (cg_fovAspectAdjust)
e das letras (r_aspectCorrectFonts), para nada ficar esticado em telas
largas. Depois reinicia o vídeo (vid_restart).

Também carrega e abre o menu de opções do Resolve (ui/jamp/resolve.menu,
dentro do pk3 do mod): /rs_menu.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "ui_local.h"
#include "ui_rs.h"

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
	trap->Print( ", %s\n", trap->Cvar_VariableValue( "r_fullscreen" ) ? "tela cheia" :
		( trap->Cvar_VariableValue( "r_noborder" ) ? "janela sem borda" : "janela" ) );
	trap->Print( "  desenhando em %dx%d, texturas: r_picmip %d, antisserrilhado %dx\n",
		uiInfo.uiDC.glconfig.vidWidth, uiInfo.uiDC.glconfig.vidHeight,
		(int)trap->Cvar_VariableValue( "r_picmip" ), (int)trap->Cvar_VariableValue( "r_ext_multisample" ) );
	trap->Print( "  Se a imagem estiver borrada e o tamanho acima for menor que o da sua\n" );
	trap->Print( "  tela, o Windows esta ampliando o jogo: use /rs_tela 1920 1080 (o tamanho\n" );
	trap->Print( "  real da sua tela) ou /rs_tela janela.\n" );
	trap->Print( "  /rs_tela             area de trabalho, tela cheia\n" );
	trap->Print( "  /rs_tela janela      area de trabalho, janela sem borda\n" );
	trap->Print( "  /rs_tela 1920 1080   a largura e a altura que voce quiser\n" );
	trap->Print( "  /rs_tela nitida      texturas e filtros no maximo\n" );
}

// Texturas e filtros no máximo (o menu de vídeo do JKA nem sempre chega lá).
static void RS_TelaNitida( void ) {
	trap->Cvar_Set( "r_picmip", "0" );								// texturas em tamanho cheio
	trap->Cvar_Set( "r_textureMode", "GL_LINEAR_MIPMAP_LINEAR" );	// filtro trilinear
	trap->Cvar_Set( "r_ext_texture_filter_anisotropic", "16" );	// nitidez de longe e em ângulo
	trap->Cvar_Set( "r_ext_compress_textures", "0" );				// sem compressão (que borra)
	trap->Cvar_Set( "r_texturebits", "32" );
	trap->Cvar_Set( "r_colorbits", "32" );
	trap->Cvar_Set( "r_ext_multisample", "4" );					// antisserrilhado 4x
	trap->Cvar_Set( "r_lodbias", "-2" );							// modelos sempre no detalhe máximo
	trap->Print( "^3RESOLVE^7 tela: texturas e filtros no maximo, antisserrilhado 4x.\n" );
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

	if ( argc == 2 && !Q_stricmp( a1, "nitida" ) ) {
		RS_TelaNitida();
		trap->Cmd_ExecuteText( EXEC_APPEND, "vid_restart\n" );
		return;
	}

	if ( argc == 1 ) {
		trap->Cvar_Set( "r_mode", "-2" );
		trap->Cvar_Set( "r_fullscreen", "1" );
		trap->Print( "^3RESOLVE^7 tela: usando a resolucao da area de trabalho, tela cheia.\n" );
	}
	else if ( argc == 2 && !Q_stricmp( a1, "janela" ) ) {
		trap->Cvar_Set( "r_mode", "-2" );
		trap->Cvar_Set( "r_fullscreen", "0" );
		trap->Cvar_Set( "r_noborder", "1" );
		trap->Cvar_Set( "r_centerWindow", "1" );
		trap->Print( "^3RESOLVE^7 tela: janela sem borda do tamanho da area de trabalho.\n" );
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
	// as fontes da interface nova já vêm corrigidas; a correção do motor só vale para as do jogo
	trap->Cvar_Set( "r_aspectCorrectFonts", RS_UI_ThemeOn() ? "0" : "1" );
	trap->Cmd_ExecuteText( EXEC_APPEND, "vid_restart\n" );
}

/*
===========================================================================
Menu de opções do Resolve
===========================================================================
*/

#define RS_MENU_FILE	"ui/jamp/resolve.menu"
#define RS_MENU_NAME	"resolve"

void UI_ParseMenu( const char *menuFile );

// Chamado no fim de UI_LoadMenus (menus do menu principal e do jogo).
void UI_RsLoadMenus( void ) {
	fileHandle_t f;
	int len = trap->FS_Open( RS_MENU_FILE, &f, FS_READ );

	if ( len <= 0 || !f )
		return;	// pk3 do Resolve não instalado
	trap->FS_Close( f );

	if ( Menus_FindByName( RS_MENU_NAME ) )
		return;	// já carregado neste conjunto
	UI_ParseMenu( RS_MENU_FILE );
}

// O cgame não sabe o nome da demo que está tocando, e o Photo mode precisa dele para voltar no tempo.
// Quem abre a demo pela interface deixa o nome em rs_demoNext; o cgame o recolhe ao carregar.
void UI_RsPlayDemo( const char *name ) {
	trap->Cvar_Set( "rs_demoNext", name );
	trap->Cmd_ExecuteText( EXEC_APPEND, va( "demo \"%s\"\n", name ) );
}

// /rs_demo nome: o mesmo que /demo, mas o Photo mode fica sabendo qual é
void UI_RsDemo_f( void ) {
	char name[MAX_QPATH];

	if ( trap->Cmd_Argc() < 2 ) {
		trap->Print( "^3RESOLVE^7 /rs_demo nome\n" );
		return;
	}
	trap->Cmd_Argv( 1, name, sizeof( name ) );
	UI_RsPlayDemo( name );
}

// Aberta por /demo no console: o EternalJK guarda o nome como "servidor" da conexão (o OpenJK perde o nome
// no caminho). Se nem isso houver, serve quando a pasta tem uma demo só.
void UI_RsDemoName_f( void ) {
	uiClientState_t cstate;
	char			list[4096];

	trap->GetClientState( &cstate );
	if ( cstate.servername[0] )
		trap->Cvar_Set( "rs_demoName", cstate.servername );
	else if ( trap->FS_GetFileList( "demos", "dm_26", list, sizeof( list ) ) == 1 )
		trap->Cvar_Set( "rs_demoName", list );
}

// /rs_menu: abre o menu de opções do Resolve (no menu principal ou no jogo)
extern void Menu_ShowItemByName( menuDef_t *menu, const char *p, qboolean bShow );	// ui_shared.c

void UI_RsMenu_f( void ) {
	menuDef_t *menu;

	if ( !Menus_FindByName( RS_MENU_NAME ) )
		UI_RsLoadMenus();
	if ( !Menus_FindByName( RS_MENU_NAME ) ) {
		trap->Print( "^3RESOLVE^7 menu nao encontrado (" RS_MENU_FILE "): confira se o zz_resolve.pk3 esta na pasta resolve.\n" );
		return;
	}
	Menus_CloseAll();
	menu = Menus_ActivateByName( RS_MENU_NAME );
	if ( !menu )
		return;
	trap->Key_SetCatcher( KEYCATCH_UI );
	if ( trap->Cmd_Argc() > 1 ) {	// 1.1.1: /rs_menu crosshair abre direto na aba
		static const char *const tabs[] = { "rules", "hud", "crosshair", "guns", "pistol", "duel", "fx", "camera", "keys", "screen" };
		char	tab[32];
		size_t	i;

		trap->Cmd_Argv( 1, tab, sizeof( tab ) );
		for ( i = 0; i < ARRAY_LEN( tabs ) && Q_stricmp( tab, tabs[i] ); i++ )
			;
		if ( i < ARRAY_LEN( tabs ) ) {
			size_t j;
			for ( j = 0; j < ARRAY_LEN( tabs ); j++ )
				Menu_ShowItemByName( menu, va( "rs_%s", tabs[j] ), j == i ? qtrue : qfalse );
		}
	}
}

/*
=================
UI_RsDefaultKeys

RESOLVE: botão "Usar teclas recomendadas" da aba RESOLVE do menu de teclas
(uiScript rs_defaultKeys). Faz o mesmo que o resolve_teclas.cfg e relê as
teclas do menu, senão o saveControls do fechamento gravaria as antigas por cima.
=================
*/
void Controls_GetConfig( void );
void UI_RsDefaultKeys( void ) {
	trap->Key_SetBinding( A_MOUSE2, "+rs_block" );
	trap->Key_SetBinding( A_MOUSE3, "+altattack" );
	trap->Key_SetBinding( A_CAP_G, "+rs_grapple" );	// RESOLVE 1.3.0
	trap->Key_SetBinding( A_F7, "rs_menu" );
	trap->Key_SetBinding( A_F8, "rs_photo" );	// RESOLVE 1.0.4
	Controls_GetConfig();
	Com_Printf( "RESOLVE: bloqueio no botao direito, ataque alternativo na rodinha, gancho no G, menu do Resolve no F7, Photo mode no F8.\n" );
}
