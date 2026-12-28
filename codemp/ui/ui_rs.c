/*
===========================================================================
RESOLVE — interface nova dos menus (sistema de design no módulo ui)

Textos em dois idiomas, cor livre das lâminas, regras guardadas e a conversão das medidas
dos menus. O desenho fica em ui_rs_paint.c; os menus são gerados por resolve-assets/gen_ui.py.

  - Menus com a palavra-chave rsWide: desenhados para 1920x1080 e convertidos ao carregar
    para a tela virtual 640x480 do motor. A tela inteira cabe em qualquer proporção.
  - Idiomas: "@RS_..." e traduções dos textos do jogo em ui/rs/strings.txt, escolhidos por
    ui_rsLang (en/pt), na hora de desenhar.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: interface dos menus
#include "ui_local.h"
#include "ui_rs.h"
#include "rs_draw.h"
#include "../game/rs_public.h"
#include "../game/rs_saved.h"

// 1.3.2: as regras e as opções pessoais, com o padrão de cada uma (ver rs_saved.h)
static const rsSavedCvar_t rsRules[] = {
	#define RS_CVAR( name, defVal, flags, desc ) { #name, defVal, flags },
		#include "game/rs_cvars.h"
	#undef RS_CVAR
	{ NULL, NULL, 0 }
};
static const rsSavedCvar_t rsOptions[] = {
	#define RS_CVAR( name, defVal, flags, desc ) { #name, defVal, flags },
		#include "cgame/rs_cg_cvars.h"
	#undef RS_CVAR
	{ NULL, NULL, 0 }
};
// opções do cgame original que aparecem nos menus (mesmo padrão de cg_xcvar.h; tests/resolve/ui_check.py confere)
static const rsSavedCvar_t rsGameOptions[] = {
	{ "cg_autoSwitch", "1", CVAR_ARCHIVE },
	{ "cg_crosshairSize", "24", CVAR_ARCHIVE },
	{ "cg_drawFPS", "0", CVAR_ARCHIVE },
	{ "cg_drawRadar", "1", CVAR_ARCHIVE },
	{ "cg_drawTimer", "0", CVAR_ARCHIVE },
	{ "cg_dynamicCrosshair", "1", CVAR_ARCHIVE },
	{ "cg_footsteps", "3", CVAR_ARCHIVE },
	{ "cg_forceModel", "0", CVAR_ARCHIVE },
	{ "cg_fov", "80", CVAR_ARCHIVE },
	{ "cg_teamChatsOnly", "0", CVAR_ARCHIVE },
	{ "cg_thirdPerson", "0", CVAR_ARCHIVE },
	{ "cg_thirdPersonAngle", "0", CVAR_ARCHIVE },
	{ "cg_thirdPersonCameraDamp", "0.3", CVAR_NONE },
	{ "cg_thirdPersonHorzOffset", "0", CVAR_ARCHIVE },
	{ "cg_thirdPersonPitchOffset", "0", CVAR_ARCHIVE },
	{ "cg_thirdPersonRange", "80", CVAR_ARCHIVE },
	{ "cg_thirdPersonTargetDamp", "0.5", CVAR_ARCHIVE },
	{ "cg_thirdPersonVertOffset", "16", CVAR_ARCHIVE },
	{ NULL, NULL, 0 }
};
static const rsOldDefault_t rsOldOptions[] = {
	#define RS_OLD_OPTION( name, defVal ) { name, defVal },
		#include "game/rs_old_defaults.h"
	#undef RS_OLD_OPTION
	{ NULL, NULL }
};

// Estamos na nossa própria casa (menu principal ou partida nossa), e não no servidor de outra pessoa?
static qboolean RS_AtHome( void ) {
	uiClientState_t	cs;
	char			running[16];

	trap->Cvar_VariableStringBuffer( "sv_running", running, sizeof( running ) );
	if ( atoi( running ) )
		return qtrue;
	trap->GetClientState( &cs );
	return ( cs.connState <= CA_DISCONNECTED ) ? qtrue : qfalse;
}

/*
Uma vez por segundo, no menu e nas partidas próprias, guarda as regras da pessoa;
de volta do servidor de outra, devolve. O cgame marca a ida (CG_RsAway).
*/
static void RS_WatchRules( void ) {
	if ( !RS_AtHome() )
		return;
	if ( RS_MineAway() )
		RS_RestoreRules( rsRules );
	else
		RS_RememberRules( rsRules );
}

extern displayContextDef_t *DC;

// RESOLVE 1.0.4: cor livre das lâminas (ver RS_UI_RgbSync)
static const char *rsRgbCvars[2][3] = { { "ui_rsR1", "ui_rsG1", "ui_rsB1" }, { "ui_rsR2", "ui_rsG2", "ui_rsB2" } };
static const char *rsColorCvars[2] = { "ui_saber_color", "ui_saber2_color" };
static vmCvar_t ui_rsRgbShow;
static vmCvar_t ui_rsStyleShow;		// RESOLVE 1.1.0: linhas de estilo do menu do sabre
static vmCvar_t ui_rsLang;
static vmCvar_t ui_rsBgCycle;
static vmCvar_t ui_rsVersion;

// ---------------------------------------------------------------------------
// textos em dois idiomas (ui/rs/strings.txt: CHAVE<tab>inglês<tab>português, Latin-1)
// ---------------------------------------------------------------------------
#define RS_STR_BUF		(160 * 1024)
#define RS_STR_MAX		1500
#define RS_STR_HASH		2048
typedef struct { const char *key, *en, *pt; int next; } rsString_t;
static char rsStrBuf[RS_STR_BUF];
static rsString_t rsStr[RS_STR_MAX];
static int rsStrCount;
static int rsStrHash[RS_STR_HASH];
static qboolean (*rsOrigSE)( const char *text, char *buffer, int bufferLength );
static uiImport_t rsTrap;

static unsigned RS_Hash( const char *s ) {
	unsigned h = 2166136261u;
	for ( ; *s; s++ )
		h = ( h ^ (unsigned char)toupper( (unsigned char)*s ) ) * 16777619u;
	return h & ( RS_STR_HASH - 1 );
}

static void RS_LoadStrings( void ) {
	fileHandle_t f;
	int len, i;
	char *p, *end;

	rsStrCount = 0;
	for ( i = 0; i < RS_STR_HASH; i++ )
		rsStrHash[i] = -1;
	len = trap->FS_Open( "ui/rs/strings.txt", &f, FS_READ );
	if ( !f || len <= 0 )
		return;
	if ( len >= RS_STR_BUF )
		len = RS_STR_BUF - 1;
	trap->FS_Read( rsStrBuf, len, f );
	trap->FS_Close( f );
	rsStrBuf[len] = 0;

	p = rsStrBuf;
	end = rsStrBuf + len;
	while ( p < end && rsStrCount < RS_STR_MAX ) {
		char *line = p, *tab1, *tab2, *eol;
		eol = strchr( p, '\n' );
		if ( !eol )
			eol = end;
		*eol = 0;
		if ( eol > line && eol[-1] == '\r' )
			eol[-1] = 0;
		p = eol + 1;
		if ( !line[0] || line[0] == '#' )
			continue;
		tab1 = strchr( line, '\t' );
		if ( !tab1 )
			continue;
		*tab1 = 0;
		tab2 = strchr( tab1 + 1, '\t' );
		if ( tab2 )
			*tab2 = 0;
		rsStr[rsStrCount].key = line;
		rsStr[rsStrCount].en = tab1 + 1;
		rsStr[rsStrCount].pt = tab2 ? tab2 + 1 : "";
		{
			unsigned h = RS_Hash( line );
			rsStr[rsStrCount].next = rsStrHash[h];
			rsStrHash[h] = rsStrCount;
		}
		rsStrCount++;
	}
}

// texto da chave no idioma escolhido; NULL se a tabela não tem (o jogo resolve)
static const char *RS_Lookup( const char *key ) {
	int i;
	if ( !rsStrCount || !key )
		return NULL;
	for ( i = rsStrHash[RS_Hash( key )]; i >= 0; i = rsStr[i].next ) {
		if ( !Q_stricmp( rsStr[i].key, key ) ) {
			if ( ui_rsLang.string[0] == 'p' && rsStr[i].pt[0] )
				return rsStr[i].pt;
			return rsStr[i].en[0] ? rsStr[i].en : NULL;
		}
	}
	return NULL;
}

static qboolean RS_SE_Hook( const char *text, char *buffer, int bufferLength ) {
	const char *s = RS_Lookup( text );
	if ( s ) {
		Q_strncpyz( buffer, s, bufferLength );
		return qtrue;
	}
	return rsOrigSE( text, buffer, bufferLength );
}

// ---------------------------------------------------------------------------
// início
// ---------------------------------------------------------------------------
void RS_UI_ConsoleRemap( void );

/*
A marca do Resolve na abertura do jogo é a imagem menu/splash.jpg do pk3 (o motor a desenha em
R_Splash, antes de qualquer módulo). Até a 0.7.1 o ui gravava uma imagem do fundo do console na
pasta do usuário achando que era a abertura; não era, e isso saiu na 0.7.2.
*/

void RS_UI_Init( void ) {
	trap->Cvar_Register( &ui_rsLang, "ui_rsLang", "en", CVAR_ARCHIVE );
	trap->Cvar_Register( &ui_rsBgCycle, "ui_rsBgCycle", "24", CVAR_ARCHIVE );
	{
		vmCvar_t preset;	// preset de regras escolhido por último (os resolve_*.cfg gravam)
		trap->Cvar_Register( &preset, "ui_rsPreset", "2", CVAR_ARCHIVE );
		trap->Cvar_Register( &preset, "ui_rsCamPreset", "1", CVAR_ARCHIVE );	// RESOLVE 1.0.4: preset de câmera (resolve_cam_*.cfg)
	}
	{	// RESOLVE 1.0.4: cor livre das lâminas e opções do cgame (as mesmas cvars são registradas lá)
		vmCvar_t c;
		static const char *def[2][3] = { { "0", "255", "200" }, { "255", "60", "200" } };
		int n, i;
		// todas as opções pessoais do cgame: no menu principal, antes da primeira partida, elas ainda
		// não existiam, e as linhas de liga/desliga apareciam com o valor errado
		#define RS_CVAR( name, defVal, flags, desc ) trap->Cvar_Register( &c, #name, defVal, RS_NODEF( flags ) );
		#include "cgame/rs_cg_cvars.h"
		#undef RS_CVAR
		for ( i = 0; rsGameOptions[i].name; i++ )
			trap->Cvar_Register( &c, rsGameOptions[i].name, rsGameOptions[i].def, rsGameOptions[i].flags );
		// 1.3.2: as regras também. O que é igual ao padrão não fica salvo, então aqui elas podem não existir ainda
		for ( i = 0; rsRules[i].name; i++ )
			if ( rsRules[i].flags & CVAR_ARCHIVE )
				trap->Cvar_Register( &c, rsRules[i].name, rsRules[i].def, RS_FLAGS( rsRules[i].flags ) );
		RS_RegisterMine();
		trap->Cvar_Register( &c, "ui_rsSaved", "0", CVAR_ARCHIVE );
		RS_DropOldDefaults( rsOptions, c.integer < 133 ? rsOldOptions : NULL );
		if ( c.integer < 133 )
			trap->Cvar_Set( "ui_rsSaved", "133" );
		RS_WatchRules();
		for ( n = 0; n < 2; n++ )
			for ( i = 0; i < 3; i++ )
				trap->Cvar_Register( &c, rsRgbCvars[n][i], def[n][i], CVAR_ARCHIVE );
		trap->Cvar_Register( &c, "ui_rsDisplay", "0", CVAR_TEMP );	// RESOLVE 1.3.1
		trap->Cvar_Register( &c, "ui_rsRes", "desktop", CVAR_TEMP );
		trap->Cvar_Register( &ui_rsRgbShow, "ui_rsRgbShow", "0", CVAR_TEMP );
		trap->Cvar_Register( &ui_rsStyleShow, "ui_rsStyleShow", "0", CVAR_TEMP );
	}
	trap->Cvar_Register( &ui_rsVersion, "ui_rsVersion", RS_VERSION, CVAR_ROM );
	{	// 1.3.2: a versão no menu diz de qual pacote são os arquivos
		vmCvar_t mixed;
		trap->Cvar_Register( &mixed, "ui_rsMixed", "0", CVAR_TEMP );
		if ( RS_MixedFiles( "ui" ) || mixed.integer )
			trap->Cvar_Set( "ui_rsVersion", !Q_stricmp( ui_rsLang.string, "pt" ) ? RS_VERSION "  ^1ARQUIVOS MISTURADOS: COPIE O ZIP DE NOVO" : RS_VERSION "  ^1MIXED FILES: COPY THE ZIP AGAIN" );
		else
			trap->Cvar_Set( "ui_rsVersion", RS_BUILD[0] ? RS_VERSION "  " RS_BUILD : RS_VERSION );
	}

	// troca a tradução do jogo pela nossa primeiro (cópia da tabela de funções do motor)
	if ( trap != &rsTrap ) {
		rsTrap = *trap;
		rsOrigSE = rsTrap.SE_GetStringTextString;
		rsTrap.SE_GetStringTextString = RS_SE_Hook;
		trap = &rsTrap;
	}
	RS_LoadStrings();
	RS_UI_ConsoleRemap();

	// as fontes novas já vêm corrigidas para a proporção; a correção do motor apertaria de novo
	trap->Cvar_Set( "r_aspectCorrectFonts", "0" );
	// RESOLVE 1.1.0: no EternalJK é cl_ratioFix que aperta as letras; fica salvo só no config da pasta resolve
	if ( trap->Cvar_VariableValue( RS_ENGINE_CVAR ) != RS_ENGINE_OPENJK ) {
		const qboolean was = trap->Cvar_VariableValue( "cl_ratioFix" ) ? qtrue : qfalse;

		trap->Cvar_Set( "cl_ratioFix", "0" );
		// RESOLVE 1.3.1: no JoF o renderizador só vê a mudança ao reiniciar o vídeo; sem isso, na primeira
		// abertura as letras saíam estreitas. Uma vez só: o valor fica salvo (e o Resolve.exe já o passa)
		if ( was && trap->Cvar_VariableValue( RS_ENGINE_CVAR ) == RS_ENGINE_JOF )
			trap->Cmd_ExecuteText( EXEC_APPEND, "vid_restart\n" );
	}

	RS_UI_FindShots();
	RS_UI_ServerInit();	// 1.3.4
}

/*
===========================================================================
RESOLVE 1.0.4: cor livre (RGB) das lâminas

A tela do sabre trabalha com ui_saber_color / ui_saber2_color; "rgb" é a sétima
opção. As barras escrevem em ui_rsR1..ui_rsB2 (0 a 255). Ao aplicar, a cor vai
para rs_rgb1 / rs_rgb2 ("RRGGBB", enviadas ao servidor) e color1 / color2
guardam a cor comum mais parecida, para servidores e jogadores sem o Resolve.
===========================================================================
*/

static qboolean RS_UI_IsRgb( int n ) {
	char buf[32];
	trap->Cvar_VariableStringBuffer( rsColorCvars[n], buf, sizeof( buf ) );
	return Q_stricmp( buf, "rgb" ) ? qfalse : qtrue;
}

// cor das barras do sabre n (0 ou 1), de 0 a 1
void RS_UI_SliderRGB( int n, vec3_t rgb ) {
	int i;
	for ( i = 0; i < 3; i++ )
		rgb[i] = Com_Clamp( 0, 255, trap->Cvar_VariableValue( rsRgbCvars[n][i] ) ) / 255.0f;
}

// cor da lâmina na prévia 3D; qfalse = cor comum
qboolean RS_UI_BladeRGB( int n, vec3_t rgb ) {
	if ( !RS_UI_IsRgb( n ) )
		return qfalse;
	RS_UI_SliderRGB( n, rgb );
	return qtrue;
}

// a cor comum mais parecida, para quem não tem o Resolve
const char *RS_UI_NearestColor( const vec3_t rgb ) {
	static const struct { const char *name; float c[3]; } basic[] = {
		{ "red", { 1, 0.08f, 0.08f } }, { "orange", { 1, 0.45f, 0.05f } }, { "yellow", { 1, 0.9f, 0.1f } },
		{ "green", { 0.1f, 1, 0.1f } }, { "blue", { 0.1f, 0.35f, 1 } }, { "purple", { 0.7f, 0.1f, 1 } } };
	int i, k, best = 4;
	float m = rgb[0] > rgb[1] ? rgb[0] : rgb[1], bd = 1e9f;
	if ( rgb[2] > m )
		m = rgb[2];
	if ( m < 0.02f )
		return basic[4].name;
	for ( i = 0; i < 6; i++ ) {
		float d = 0;
		for ( k = 0; k < 3; k++ )
			d += ( rgb[k] / m - basic[i].c[k] ) * ( rgb[k] / m - basic[i].c[k] );
		if ( d < bd ) {
			bd = d;
			best = i;
		}
	}
	return basic[best].name;
}

// ao abrir a tela do sabre: cor livre em uso vira a opção "rgb" e enche as barras
void RS_UI_LoadRGB( void ) {
	int n, i, v[3];
	char hex[16];
	for ( n = 0; n < 2; n++ ) {
		trap->Cvar_VariableStringBuffer( n ? "rs_rgb2" : "rs_rgb1", hex, sizeof( hex ) );
		if ( strlen( hex ) != 6 || strspn( hex, "0123456789abcdefABCDEF" ) != 6 || sscanf( hex, "%2x%2x%2x", (unsigned *)&v[0], (unsigned *)&v[1], (unsigned *)&v[2] ) != 3 )
			continue;
		for ( i = 0; i < 3; i++ )
			trap->Cvar_Set( rsRgbCvars[n][i], va( "%i", v[i] ) );
		trap->Cvar_Set( rsColorCvars[n], "rgb" );
	}
}

// ao aplicar: devolve a cor comum que vai em color1 / color2
const char *RS_UI_ApplyRGB( int n, const char *color ) {
	vec3_t rgb;
	const char *cv = n ? "rs_rgb2" : "rs_rgb1";
	if ( Q_stricmp( color, "rgb" ) ) {
		trap->Cvar_Set( cv, "" );
		return color;
	}
	RS_UI_SliderRGB( n, rgb );
	trap->Cvar_Set( cv, va( "%02X%02X%02X", (int)( rgb[0] * 255 + 0.5f ), (int)( rgb[1] * 255 + 0.5f ), (int)( rgb[2] * 255 + 0.5f ) ) );
	return RS_UI_NearestColor( rgb );
}

// quais barras aparecem: s1 = um sabre; d1, d2, d12 = dois sabres
static void RS_UI_RgbSync( void ) {
	char type[32];
	const char *want = "0";
	qboolean one = RS_UI_IsRgb( 0 ), two = RS_UI_IsRgb( 1 );
	trap->Cvar_VariableStringBuffer( "ui_saber_type", type, sizeof( type ) );
	if ( Q_stricmp( type, "dual" ) )
		want = one ? "s1" : "0";
	else if ( one || two )
		want = one && two ? "d12" : one ? "d1" : "d2";
	if ( Q_stricmp( ui_rsRgbShow.string, want ) ) {
		trap->Cvar_Set( "ui_rsRgbShow", want );
		trap->Cvar_Update( &ui_rsRgbShow );
	}

	// RESOLVE 1.1.0: estilos de luta: 0 = dois sabres ou bastão (não aparece); 1 = clássico; 2 = Desann ou Tavion e mais um; 3 = Saber & Blaster Pistol
	want = Q_stricmp( type, "single" ) ? "0" : trap->Cvar_VariableValue( "rs_styleMain" ) == 6.0f ? "3" : trap->Cvar_VariableValue( "rs_styleMain" ) != 0.0f ? "2" : "1";
	if ( Q_stricmp( ui_rsStyleShow.string, want ) ) {
		trap->Cvar_Set( "ui_rsStyleShow", want );
		trap->Cvar_Update( &ui_rsStyleShow );
	}
}

void RS_UI_Frame( void ) {
	static int next = 0;
	int now = trap->Milliseconds();

	if ( now >= next || now < next - 5000 ) {	// 1.3.2
		next = now + 1000;
		RS_WatchRules();
	}
	RS_UI_ServerFrame();	// 1.3.4
	RS_UI_RgbSync();
	trap->Cvar_Update( &ui_rsLang );
	trap->Cvar_Update( &ui_rsBgCycle );
}

static qboolean rsInGame;

// conjunto de menus do Resolve: principal (ui/rs/menus.txt) e dentro do jogo (ui/rs/ingame.txt)
const char *RS_UI_MenuSet( qboolean ingame ) {
	rsInGame = ingame;
	return ingame ? "ui/rs/ingame.txt" : "ui/rs/menus.txt";
}

// ---------------------------------------------------------------------------
// menus desenhados para 1920x1080 (rsWide): as medidas viram a tela virtual do motor
// ---------------------------------------------------------------------------
static float RS_VirtualW( float w ) {
	float a = 0.0f, y = 0.0f, b = w;

	RSD_ToVirtual( &a, &y );
	y = 0.0f;
	RSD_ToVirtual( &b, &y );
	return b - a;
}

extern qboolean Item_EnableShowViaCvar( itemDef_t *item, int flag );

static float RS_VirtualH( float h ) {
	float a = 0.0f, x = 0.0f, b = h;

	RSD_ToVirtual( &x, &a );
	x = 0.0f;
	RSD_ToVirtual( &x, &b );
	return b - a;
}

void RS_UI_MenuPostParse( menuDef_t *menu ) {
	int i;

	if ( !menu || !menu->rsWide )
		return;
	RS_UI_Page();
	if ( rsInGame )
		menu->fullScreen = qfalse;	// dentro do jogo, a partida continua à vista atrás do menu
	menu->window.rect.x = 0;
	menu->window.rect.y = 0;
	menu->window.rect.w = 640;
	menu->window.rect.h = 480;
	menu->descX = -1000;	// a descrição vai no painel de detalhe, não no rodapé do jogo
	for ( i = 0; i < menu->itemCount; i++ ) {
		itemDef_t	*it = menu->items[i];
		rectDef_t	*r = &it->window.rectClient;	// o jogo calcula rect a partir de rectClient
		float		x1 = r->x + r->w, y1 = r->y + r->h;

		it->rsIndex = i;
		if ( it->rsStyle == RSS_BG || it->rsStyle == RSS_SCRIM ) {	// o fundo cobre a tela
			if ( rsInGame )
				it->rsStyle = RSS_SCRIM;
			r->x = r->y = 0;
			r->w = 640;
			r->h = 480;
			continue;
		}
		RSD_ToVirtual( &r->x, &r->y );
		RSD_ToVirtual( &x1, &y1 );
		r->w = x1 - r->x;
		r->h = y1 - r->y;
		if ( it->type == ITEM_TYPE_LISTBOX && it->typeData.listbox ) {
			listBoxDef_t *lb = it->typeData.listbox;

			lb->elementWidth = RS_VirtualW( lb->elementWidth );
			lb->elementHeight = RS_VirtualH( lb->elementHeight );
		}
	}
}

// linhas que o modo de jogo ou outra opção escondem não deixam buraco: as de baixo da mesma coluna sobem
void RS_UI_Flow( menuDef_t *menu ) {
	float	shift[RS_MAX_FLOW + 1] = { 0 };
	int		i;

	for ( i = 0; i < menu->itemCount; i++ ) {
		itemDef_t	*it = menu->items[i];
		qboolean	hidden;

		if ( it->rsFlow < 1 || it->rsFlow > RS_MAX_FLOW )
			continue;
		hidden = ( !( it->window.flags & WINDOW_VISIBLE ) || ( ( it->cvarFlags & ( CVAR_SHOW | CVAR_HIDE ) ) && !Item_EnableShowViaCvar( it, CVAR_SHOW ) ) ) ? qtrue : qfalse;
		if ( hidden )
			shift[it->rsFlow] += RS_VirtualH( it->rsFlowPitch );
		else if ( it->rsFlowShift != shift[it->rsFlow] ) {
			const float up = shift[it->rsFlow] - it->rsFlowShift;

			it->window.rectClient.y -= up;
			it->window.rect.y -= up;
			it->rsFlowShift = shift[it->rsFlow];
		}
	}
}

void RS_UI_MenuActivated( menuDef_t *menu ) {
	if ( menu && menu->rsWide )
		menu->rsOpenTime = DC->realTime;
}

// fundo do console do motor: o do jogo é trocado pelo do Resolve (vale até reiniciar o vídeo, quando a ui roda de novo)
void RS_UI_ConsoleRemap( void ) {
	trap->R_RemapShader( "console", "gfx/rs/console", "0" );
}
