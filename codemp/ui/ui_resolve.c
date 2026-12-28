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
	trap->Cmd_ExecuteText( EXEC_APPEND, "vid_restart\n" );
}

/*
===========================================================================
Tela nas Configurações (1.3.1)

O motor divide a escolha em r_fullscreen, r_noborder, r_mode e o tamanho
personalizado. Aqui são duas linhas: ui_rsDisplay (0 tela cheia, 1 tela cheia
sem borda, 2 janela) e ui_rsRes ("desktop", "custom" ou LxA). Nada muda até o
botão Aplicar (vid_restart).
===========================================================================
*/

enum { RS_DISP_FULL, RS_DISP_BORDERLESS, RS_DISP_WINDOW };

static const char *rsResList[] = {	// as mesmas da lista em resolve-assets/gen_ui.py
	"1280x720", "1366x768", "1600x900", "1920x1080", "2560x1440", "3840x2160", "2560x1080", "3440x1440",
	"1280x800", "1680x1050", "1920x1200", "1024x768", "1280x1024", "1600x1200"
};

void UI_RsDisplayGet( void ) {
	// os tamanhos prontos do motor (r_mode 0 a 12)
	static const char *modes[] = { "320x240", "400x300", "512x384", "640x480", "800x600", "960x720", "1024x768",
		"1152x864", "1280x1024", "1600x1200", "2048x1536", "856x480", "2400x600" };
	const int	mode = (int)trap->Cvar_VariableValue( "r_mode" );
	const char	*res = "custom";
	char		now[32] = "";
	int			i;

	trap->Cvar_Set( "ui_rsDisplay", va( "%d", trap->Cvar_VariableValue( "r_fullscreen" ) ? RS_DISP_FULL
		: trap->Cvar_VariableValue( "r_noborder" ) ? RS_DISP_BORDERLESS : RS_DISP_WINDOW ) );
	if ( mode == -2 )
		res = "desktop";
	else {
		if ( mode >= 0 && mode < (int)ARRAY_LEN( modes ) )
			Q_strncpyz( now, modes[mode], sizeof( now ) );
		else if ( mode == -1 )
			Com_sprintf( now, sizeof( now ), "%dx%d", (int)trap->Cvar_VariableValue( "r_customwidth" ), (int)trap->Cvar_VariableValue( "r_customheight" ) );
		for ( i = 0; i < (int)ARRAY_LEN( rsResList ); i++ )
			if ( !strcmp( now, rsResList[i] ) )
				res = rsResList[i];
	}
	trap->Cvar_Set( "ui_rsRes", res );
}

void UI_RsDisplayRes( void ) {
	char	res[32];
	int		w, h;

	trap->Cvar_VariableStringBuffer( "ui_rsRes", res, sizeof( res ) );
	if ( !Q_stricmp( res, "desktop" ) )
		trap->Cvar_Set( "r_mode", "-2" );
	else {
		trap->Cvar_Set( "r_mode", "-1" );
		if ( sscanf( res, "%dx%d", &w, &h ) == 2 ) {	// "custom" fica com o tamanho que já estava
			trap->Cvar_Set( "r_customwidth", va( "%d", w ) );
			trap->Cvar_Set( "r_customheight", va( "%d", h ) );
		}
	}
}

void UI_RsDisplayMode( void ) {
	const int mode = (int)trap->Cvar_VariableValue( "ui_rsDisplay" );

	trap->Cvar_Set( "r_fullscreen", mode == RS_DISP_FULL ? "1" : "0" );
	trap->Cvar_Set( "r_noborder", mode == RS_DISP_BORDERLESS ? "1" : "0" );
	if ( mode == RS_DISP_BORDERLESS ) {	// do tamanho da área de trabalho, no canto dela
		trap->Cvar_Set( "r_centerWindow", "1" );
		trap->Cvar_Set( "ui_rsRes", "desktop" );
		UI_RsDisplayRes();
	}
}

/*
O motor manda as teclas para o menu e não roda o que está ligado a elas: com um
menu aberto, /bind F11 screenshot não fazia nada.
*/
qboolean Menu_RsTyping( void );

qboolean UI_RsScreenshotKey( int key, qboolean down ) {
	char bind[256];

	if ( key <= 0 || key >= MAX_KEYS || Menu_RsTyping() )
		return qfalse;
	bind[0] = 0;
	trap->Key_GetBindingBuf( key, bind, sizeof( bind ) );
	if ( Q_stricmpn( bind, "screenshot", 10 ) )
		return qfalse;
	if ( down )
		trap->Cmd_ExecuteText( EXEC_APPEND, va( "%s\n", bind ) );
	return qtrue;
}

/*
===========================================================================
Menu de opções do Resolve
===========================================================================
*/

#define RS_MENU_FILE	"ui/rs/resolve.menu"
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

static qboolean rsMenuFromGame;	// aberto direto do jogo (F7): ao fechar, volta ao jogo; senão, à lista do Esc

void UI_RsMenu_f( void ) {
	menuDef_t *menu;
	char arg[32];
	const qboolean direct = Menu_GetFocused() ? qfalse : qtrue;

	if ( !Menus_FindByName( RS_MENU_NAME ) )
		UI_RsLoadMenus();
	if ( !Menus_FindByName( RS_MENU_NAME ) ) {
		trap->Print( "^3RESOLVE^7 menu nao encontrado (" RS_MENU_FILE "): confira se o zz_resolve.pk3 esta na pasta resolve.\n" );
		return;
	}
	rsMenuFromGame = direct;
	Menus_CloseAll();
	arg[0] = 0;
	if ( trap->Cmd_Argc() > 1 )
		trap->Cmd_Argv( 1, arg, sizeof( arg ) );
	if ( !Q_stricmp( arg, "server" ) && Menus_FindByName( "rsserver" ) ) {	// 1.3.4: /rs_menu server
		Menus_ActivateByName( "rsserver" );
		trap->Key_SetCatcher( KEYCATCH_UI );
		return;
	}
	menu = Menus_ActivateByName( RS_MENU_NAME );
	if ( !menu )
		return;
	trap->Key_SetCatcher( KEYCATCH_UI );
	if ( trap->Cmd_Argc() > 1 ) {	// 1.1.1: /rs_menu crosshair abre direto na aba
		static const char *const tabs[] = { "rules", "combat", "hud", "crosshair", "guns", "pistol", "feel", "duel", "arena", "fx", "camera", "keys", "screen" };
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

// Esc no menu do Resolve: um passo para trás, de onde ele foi aberto
void UI_RsMenuClose( void ) {
	uiClientState_t	state;
	const qboolean	direct = rsMenuFromGame;

	trap->GetClientState( &state );
	rsMenuFromGame = qfalse;
	Menus_CloseAll();
	if ( state.connState < CA_ACTIVE )
		Menus_ActivateByName( "main" );
	else if ( !direct && Menus_FindByName( "ingame" ) )
		Menus_ActivateByName( "ingame" );
	else {
		trap->Key_SetCatcher( trap->Key_GetCatcher() & ~KEYCATCH_UI );
		trap->Key_ClearStates();
		trap->Cvar_Set( "cl_paused", "0" );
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
	char		bind[MAX_STRING_CHARS];
	int			i;
	qboolean	kick = qfalse;

	trap->Key_SetBinding( A_MOUSE2, "+rs_block" );
	trap->Key_SetBinding( A_MOUSE3, "+altattack" );
	trap->Key_SetBinding( A_CAP_G, "+rs_grapple" );	// RESOLVE 1.3.0
	// 1.3.2: chute no X, só se ele estiver livre e o chute ainda não tiver tecla
	for ( i = 0; i < MAX_KEYS && !kick; i++ ) {
		trap->Key_GetBindingBuf( i, bind, sizeof( bind ) );
		if ( !Q_stricmp( bind, "+rs_kick" ) )
			kick = qtrue;
	}
	if ( !kick ) {
		trap->Key_GetBindingBuf( A_CAP_X, bind, sizeof( bind ) );
		if ( !bind[0] )
			trap->Key_SetBinding( A_CAP_X, "+rs_kick" );
	}
	trap->Key_SetBinding( A_F7, "rs_menu" );
	trap->Key_SetBinding( A_F8, "rs_photo" );	// RESOLVE 1.0.4
	Controls_GetConfig();
	Com_Printf( "RESOLVE: bloqueio no botao direito, ataque alternativo na rodinha, gancho no G, chute no X (se livre), menu do Resolve no F7, Photo mode no F8.\n" );
}

/*
===========================================================================
Perfil (1.3.1): os números que o jogo contou (cvar rs_profile, escrita por
codemp/cgame/cg_resolve_profile.c), prontos para a aba Perfil e para o menu
principal. Só ficam no computador do jogador.
===========================================================================
*/

enum { PF_KILLS, PF_DEATHS, PF_PERFECT, PF_BLOCKS, PF_DECISIVE, PF_SHOTS, PF_DUELS_WON, PF_DUELS, PF_DUELS_CLEAN, PF_NUM };

extern qboolean ItemParse_asset_model_go( itemDef_t *item, const char *name, int *runTimeLength );
extern qboolean ItemParse_model_g2skin_go( itemDef_t *item, const char *skinName );
extern qboolean ItemParse_model_g2anim_go( itemDef_t *item, const char *animName );

static int Pf_Percent( int part, int total ) {
	return total > 0 ? (int)( 100.0f * part / total + 0.5f ) : 0;
}

// lê o texto da cvar: 9 números de pessoas, 9 de bots, 4 grupos de 3 sequências
static void Pf_Read( const char *text, int n[2][PF_NUM], int run[4][3] ) {
	char	*p = (char *)text, *end;
	int		i, count = 0;

	memset( n, 0, sizeof( int ) * 2 * PF_NUM );
	memset( run, 0, sizeof( int ) * 12 );
	if ( strtol( p, &p, 10 ) != 1 )
		return;
	for ( i = 0; i < 2 * PF_NUM + 12; i++ ) {
		const int v = (int)strtol( p, &end, 10 );
		if ( end == p )
			break;
		if ( count < 2 * PF_NUM )
			n[count / PF_NUM][count % PF_NUM] = v;
		else
			run[( count - 2 * PF_NUM ) / 3][( count - 2 * PF_NUM ) % 3] = v;
		count++;
		p = end;
	}
}

static void Pf_Set( const char *name, int value ) {
	trap->Cvar_Set( name, va( "%d", value ) );
}

// os quatro números grandes diminuem a letra para caber
static void Pf_FitBig( const char *menuName, int item, const char *cvar, float full ) {
	char		buf[32];
	menuDef_t	*menu = Menus_FindByName( menuName );
	itemDef_t	*it = menu ? (itemDef_t *)Menu_FindItemByName( menu, va( "pfv%d", item ) ) : NULL;
	int			len;

	if ( !it )
		return;
	trap->Cvar_VariableStringBuffer( cvar, buf, sizeof( buf ) );
	len = strlen( buf );
	it->textscale = len > 6 ? full * 6.0f / len : full;
}

// a cada quadro dos menus: só trabalha quando os números, o filtro ou o idioma mudam
void UI_RsProfileFrame( void ) {
	static char	last[MAX_CVAR_VALUE_STRING + 32] = "?";
	char		text[MAX_CVAR_VALUE_STRING], lang[8], now[MAX_CVAR_VALUE_STRING + 32];
	int			n[2][PF_NUM], run[4][3], v[PF_NUM], i, who;
	qboolean	pt;

	trap->Cvar_VariableStringBuffer( "rs_profile", text, sizeof( text ) );
	trap->Cvar_VariableStringBuffer( "ui_rsLang", lang, sizeof( lang ) );
	trap->Cvar_VariableStringBuffer( "ui_rsPfWho", now, sizeof( now ) );
	if ( !now[0] )
		trap->Cvar_Set( "ui_rsPfWho", "0" );	// para "Tudo" já aparecer marcado
	who = Com_Clampi( 0, 2, atoi( now ) );
	pt = ( lang[0] == 'p' ) ? qtrue : qfalse;
	Com_sprintf( now, sizeof( now ), "%d %d %d %s", who, pt, Menu_Count(), text );
	if ( !strcmp( now, last ) )
		return;
	Q_strncpyz( last, now, sizeof( last ) );

	Pf_Read( text, n, run );
	for ( i = 0; i < PF_NUM; i++ )
		v[i] = who == 1 ? n[0][i] : who == 2 ? n[1][i] : n[0][i] + n[1][i];

	// menu principal: sempre tudo
	Pf_Set( "ui_rsPfMainKills", n[0][PF_KILLS] + n[1][PF_KILLS] );
	trap->Cvar_Set( "ui_rsPfMainDuels", va( "%d/%d", n[0][PF_DUELS_WON] + n[1][PF_DUELS_WON], n[0][PF_DUELS] + n[1][PF_DUELS] ) );

	Pf_Set( "ui_rsPfKills", v[PF_KILLS] );
	trap->Cvar_Set( "ui_rsPfDuels", va( "%d/%d", v[PF_DUELS_WON], v[PF_DUELS] ) );
	Pf_Set( "ui_rsPfPerfect", v[PF_PERFECT] );
	Pf_Set( "ui_rsPfStreak", run[1][who] );
	Pf_Set( "ui_rsPfDeaths", v[PF_DEATHS] );
	Com_sprintf( text, sizeof( text ), "%.2f", (float)v[PF_KILLS] / ( v[PF_DEATHS] > 0 ? v[PF_DEATHS] : 1 ) );
	if ( pt && strchr( text, '.' ) )
		*strchr( text, '.' ) = ',';
	trap->Cvar_Set( "ui_rsPfKD", text );
	Pf_Set( "ui_rsPfDecisive", v[PF_DECISIVE] );
	Pf_Set( "ui_rsPfShots", v[PF_SHOTS] );
	Pf_Set( "ui_rsPfWon", v[PF_DUELS_WON] );
	Pf_Set( "ui_rsPfTotal", v[PF_DUELS] );
	Pf_Set( "ui_rsPfDuelStreak", run[3][who] );
	Pf_Set( "ui_rsPfClean", v[PF_DUELS_CLEAN] );
	trap->Cvar_Set( "ui_rsPfPerfectRate", v[PF_BLOCKS] ? va( "%d%%", Pf_Percent( v[PF_PERFECT], v[PF_BLOCKS] ) ) : "-" );
	trap->Cvar_Set( "ui_rsPfDuelsRate", v[PF_DUELS] ? va( "%d%%", Pf_Percent( v[PF_DUELS_WON], v[PF_DUELS] ) ) : "-" );

	for ( i = 0; i < 2; i++ ) {
		const char *menu = i ? "ingame_profile" : "playerProfile";
		Pf_FitBig( menu, 0, "ui_rsPfKills", 5.4f );
		Pf_FitBig( menu, 1, "ui_rsPfDuels", 5.4f );
		Pf_FitBig( menu, 2, "ui_rsPfPerfect", 5.4f );
		Pf_FitBig( menu, 3, "ui_rsPfStreak", 5.4f );
	}
}

// dentro do jogo, o próprio jogo percebe que a cvar mudou e recomeça do zero
void UI_RsProfileReset( void ) {
	trap->Cvar_Set( "rs_profile", "" );
}

// preset escolhido em Criar partida e Jogo rápido (ui_rsPreset 1 a 3): as mesmas regras de F7
void UI_RsApplyPreset( void ) {
	static const char *const files[] = { "treino", "padrao", "hardcore" };

	trap->Cmd_ExecuteText( EXEC_APPEND, va( "exec resolve_%s.cfg\n", files[Com_Clampi( 1, 3, (int)trap->Cvar_VariableValue( "ui_rsPreset" ) ) - 1] ) );
}

// o boneco da aba Perfil é o personagem que o jogador usa agora (cvar model: "pasta/skin" ou "pasta/cabeça|tronco|pernas")
void UI_RsProfileModel( void ) {
	char			model[MAX_QPATH], *skin, path[MAX_QPATH];
	menuDef_t		*menu = Menu_GetFocused();
	itemDef_t		*item = menu ? (itemDef_t *)Menu_FindItemByName( menu, "character" ) : NULL;
	fileHandle_t	f = 0;
	int				animRunLength;

	if ( !item )
		return;
	trap->Cvar_VariableStringBuffer( "model", model, sizeof( model ) );
	skin = strchr( model, '/' );
	if ( skin )
		*skin++ = 0;
	Com_sprintf( path, sizeof( path ), "models/players/%s/model.glm", model );
	if ( !model[0] || trap->FS_Open( path, &f, FS_READ ) <= 0 ) {	// personagem que não existe mais: o do JKA
		Q_strncpyz( model, "kyle", sizeof( model ) );
		skin = NULL;
		Com_sprintf( path, sizeof( path ), "models/players/%s/model.glm", model );
	}
	if ( f )
		trap->FS_Close( f );
	ItemParse_model_g2anim_go( item, "BOTH_STAND1" );
	ItemParse_asset_model_go( item, path, &animRunLength );
	if ( !item->ghoul2 )
		return;
	if ( skin && strchr( skin, '|' ) )
		Com_sprintf( path, sizeof( path ), "models/players/%s/|%s", model, skin );
	else
		Com_sprintf( path, sizeof( path ), "models/players/%s/model_%s.skin", model, ( skin && skin[0] ) ? skin : "default" );
	ItemParse_model_g2skin_go( item, path );
}
