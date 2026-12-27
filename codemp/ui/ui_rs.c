/*
===========================================================================
RESOLVE — interface nova dos menus (sistema de design no módulo ui)

Tudo o que desenha os menus novos fica aqui, como uma biblioteca de
componentes: navegação, abas, linhas de ajuste, botões, cartões, painel
de detalhe, dicas de tecla, fundo. Os arquivos .menu só dizem onde fica
cada coisa e o que ela faz.

  - Menus "largos" (palavra-chave rsWide): desenhados para 854x480 (16:9)
    e convertidos ao carregar para a tela virtual 640x480 do jogo, com cada
    item preso à esquerda, ao centro, à direita ou esticado (rsAnchor).
    Assim nada fica esticado em tela larga.
  - Fontes próprias, nítidas e já corrigidas para a proporção da tela
    (resolve-assets/gen_fonts.py).
  - Linhas e retângulos alinhados aos pixels da tela.
  - Idiomas: "@RS_..." e traduções dos textos do jogo em ui/rs/strings.txt,
    escolhidos por ui_rsLang (en/pt), na hora de desenhar.
  - ui_rsTheme 1: menus novos (ui/rs/*.txt) e tema nos menus que ainda são
    os originais (cores, fontes, imagens). 0: menus originais do jogo.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: interface dos menus
#include "ui_local.h"
#include "ui_rs.h"
#include "rs_fontpick.h"	// e rs_fonts.h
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
extern const char *Item_Multi_Setting( itemDef_t *item );

#define RS_MIN( a, b ) ( ( a ) < ( b ) ? ( a ) : ( b ) )
#define RS_MAX( a, b ) ( ( a ) > ( b ) ? ( a ) : ( b ) )

// ---------------------------------------------------------------------------
// paleta (a mesma da HUD: cgame/rs_hud.h)
// ---------------------------------------------------------------------------
static const vec4_t RS_INK		= { 0.043f, 0.059f, 0.078f, 1.0f };	// #0B0F14
static const vec4_t RS_DEEP		= { 0.024f, 0.039f, 0.078f, 1.0f };	// #060A14
static const vec4_t RS_CYAN		= { 0.247f, 0.878f, 1.000f, 1.0f };	// #3FE0FF
static const vec4_t RS_WHITE	= { 0.949f, 0.965f, 0.980f, 1.0f };	// #F2F6FA
static const vec4_t RS_AMBER	= { 1.000f, 0.690f, 0.125f, 1.0f };	// #FFB020
static const vec4_t RS_RED		= { 1.000f, 0.231f, 0.306f, 1.0f };	// #FF3B4E

#define RS_DESIGN_W		854.0f		// largura de desenho dos menus largos (16:9 em 480 de altura)
#define RS_HOVER_MS		110.0f		// tempo do realce de foco
#define RS_APPEAR_MS	260.0f		// entrada dos itens ao abrir o menu
#define RS_APPEAR_STEP	14.0f		// atraso entre itens na entrada (até o 30º: menus grandes não ficam esperando)

static vmCvar_t ui_rsTheme;
// RESOLVE 1.0.4: cor livre das lâminas (ver RS_UI_RgbSync)
static const char *rsRgbCvars[2][3] = { { "ui_rsR1", "ui_rsG1", "ui_rsB1" }, { "ui_rsR2", "ui_rsG2", "ui_rsB2" } };
static const char *rsColorCvars[2] = { "ui_saber_color", "ui_saber2_color" };
static vmCvar_t ui_rsRgbShow;
static vmCvar_t ui_rsStyleShow;		// RESOLVE 1.1.0: linhas de estilo do menu do sabre
static vmCvar_t ui_rsLang;
static vmCvar_t ui_rsBgCycle;
static vmCvar_t ui_rsVersion;

static rsFontSet_t rsFonts[RS_FONT_LAST - RS_FONT_FIRST + 1];
static float rsXs = 0.75f;			// unidades de altura -> unidades x da tela virtual (640/largura virtual)
static float rsVW = 853.333f;		// largura virtual da tela em unidades de altura
static float rsSx = 3.0f, rsSy = 2.25f;	// tela virtual -> pixels

typedef struct {
	qhandle_t white, diamond, diamondLine, triBR, triTL, arrowR, arrowD, gradH, gradV, vignette, cursor, ink;
	qhandle_t kyber, kyberLight, kyberRgb, saberGlow;	// RESOLVE 1.0.4: cristais da tela do sabre
} rsShaders_t;
static rsShaders_t rsSh;

// fundo: fotos dos mapas que existem nesta instalação
#define RS_MAX_SHOTS 24
static qhandle_t rsShots[RS_MAX_SHOTS];
static int rsShotCount;
static int rsShotIndex;
static int rsShotStart;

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

// maiúsculas também nos acentos do Latin-1 (Q_strupr só mexe no ASCII)
static void RS_Upper( char *s ) {
	for ( ; *s; s++ ) {
		unsigned char c = (unsigned char)*s;
		if ( ( c >= 'a' && c <= 'z' ) || ( c >= 0xE0 && c <= 0xFE && c != 0xF7 ) )
			*s = (char)( c - 32 );
	}
}

// "@CHAVE" -> texto; outros textos voltam como estão
static const char *RS_Tr( const char *s, char *buf, int size ) {
	if ( !s )
		return "";
	if ( s[0] == '@' ) {
		trap->SE_GetStringTextString( s + 1, buf, size );
		return buf;
	}
	if ( s[0] == '*' ) {	// valor de cvar
		DC->getCVarString( s + 1, buf, size );
		return buf;
	}
	return s;
}

// ---------------------------------------------------------------------------
// início
// ---------------------------------------------------------------------------
static void RS_ChooseScreen( void ) {
	float aspect = 4.0f / 3.0f;
	if ( DC->glconfig.vidWidth > 0 && DC->glconfig.vidHeight > 0 )
		aspect = (float)DC->glconfig.vidWidth / (float)DC->glconfig.vidHeight;
	rsVW = 480.0f * aspect;
	rsXs = 640.0f / rsVW;
	rsSx = DC->glconfig.vidWidth > 0 ? DC->glconfig.vidWidth / 640.0f : 1.0f;
	rsSy = DC->glconfig.vidHeight > 0 ? DC->glconfig.vidHeight / 480.0f : 1.0f;
}

static void RS_RegisterFonts( void ) {
	int i, best = 0;
	float want = 100.0f * rsXs;

	for ( i = 1; i < RS_FONT_BUCKETS; i++ ) {
		if ( fabs( rsFontBuckets[i] - want ) < fabs( rsFontBuckets[best] - want ) )
			best = i;
	}
	for ( i = 0; i <= RS_FONT_LAST - RS_FONT_FIRST; i++ )
		RS_FontLoad( &rsFonts[i], &rsFontInfo[i], rsFontBuckets[best] );
}

static void RS_FindShots( void ) {
	static const char *maps[] = {
		"ffa1", "ffa2", "ffa3", "ffa4", "ffa5", "duel1", "duel2", "duel3", "duel4", "duel5", "duel6",
		"duel7", "duel8", "duel9", "duel10", "ctf1", "ctf2", "ctf3", "ctf4", "ctf5", "siege_hoth",
		"siege_desert", "siege_korriban"
	};
	static const char *ext[] = { "jpg", "tga", "png" };
	int i, e;

	rsShotCount = 0;
	for ( i = 0; i < (int)ARRAY_LEN( maps ) && rsShotCount < RS_MAX_SHOTS; i++ ) {
		for ( e = 0; e < 3; e++ ) {
			fileHandle_t f;
			int len = trap->FS_Open( va( "levelshots/mp/%s.%s", maps[i], ext[e] ), &f, FS_READ );
			if ( f )
				trap->FS_Close( f );
			if ( len > 0 ) {
				rsShots[rsShotCount++] = trap->R_RegisterShaderNoMip( va( "levelshots/mp/%s", maps[i] ) );
				break;
			}
		}
	}
	rsShotIndex = rsShotCount ? ( trap->Milliseconds() / 7 ) % rsShotCount : 0;
	rsShotStart = 0;	// começa no primeiro quadro desenhado (relógio do menu)
}

void RS_UI_ConsoleRemap( void );

/*
A marca do Resolve na abertura do jogo é a imagem menu/splash.jpg do pk3 (o motor a desenha em
R_Splash, antes de qualquer módulo). Até a 0.7.1 o ui gravava uma imagem do fundo do console na
pasta do usuário achando que era a abertura; não era, e isso saiu na 0.7.2.
*/

void RS_UI_Init( void ) {
	trap->Cvar_Register( &ui_rsTheme, "ui_rsTheme", "1", CVAR_ARCHIVE );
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
		// 1.3.2: as regras também. O que é igual ao padrão não fica salvo, então aqui elas podem não existir ainda
		for ( i = 0; rsRules[i].name; i++ )
			if ( rsRules[i].flags & CVAR_ARCHIVE )
				trap->Cvar_Register( &c, rsRules[i].name, rsRules[i].def, rsRules[i].flags );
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
	RS_ChooseScreen();
	RS_UI_ConsoleRemap();

	if ( !ui_rsTheme.integer )
		return;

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

	RS_RegisterFonts();
	rsSh.white = DC->whiteShader;
	rsSh.ink = trap->R_RegisterShaderNoMip( "gfx/rs/ink" );
	rsSh.diamond = trap->R_RegisterShaderNoMip( "gfx/rs/diamond" );
	rsSh.diamondLine = trap->R_RegisterShaderNoMip( "gfx/rs/diamond_line" );
	rsSh.triBR = trap->R_RegisterShaderNoMip( "gfx/rs/tri_br" );
	rsSh.triTL = trap->R_RegisterShaderNoMip( "gfx/rs/tri_tl" );
	rsSh.arrowR = trap->R_RegisterShaderNoMip( "gfx/rs/arrow_r" );
	rsSh.arrowD = trap->R_RegisterShaderNoMip( "gfx/rs/arrow_d" );
	rsSh.gradH = trap->R_RegisterShaderNoMip( "gfx/rs/grad_h" );
	rsSh.gradV = trap->R_RegisterShaderNoMip( "gfx/rs/grad_v" );
	rsSh.vignette = trap->R_RegisterShaderNoMip( "gfx/rs/vignette" );
	rsSh.cursor = trap->R_RegisterShaderNoMip( "gfx/rs/cursor" );
	rsSh.kyber = trap->R_RegisterShaderNoMip( "gfx/rs/kyber" );
	rsSh.kyberLight = trap->R_RegisterShaderNoMip( "gfx/rs/kyber_light" );
	rsSh.kyberRgb = trap->R_RegisterShaderNoMip( "gfx/rs/kyber_rgb" );
	rsSh.saberGlow = trap->R_RegisterShaderNoMip( "gfx/rs/saber_glow" );
	RS_FindShots();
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
	RS_UI_RgbSync();
	trap->Cvar_Update( &ui_rsTheme );
	trap->Cvar_Update( &ui_rsLang );
	trap->Cvar_Update( &ui_rsBgCycle );
}

qboolean RS_UI_ThemeOn( void ) {
	return ui_rsTheme.integer ? qtrue : qfalse;
}

// conjunto de menus: os novos (ui/rs/menus.txt e ui/rs/ingame.txt) ou os do jogo
const char *RS_UI_MenuSet( const char *def, qboolean ingame ) {
	if ( !ui_rsTheme.integer )
		return def;
	return ingame ? "ui/rs/ingame.txt" : "ui/rs/menus.txt";
}

// ---------------------------------------------------------------------------
// fontes
// ---------------------------------------------------------------------------
// menus novos usam 5..10; com o tema ligado, os menus originais (1..4) também
// passam para as fontes novas, num tamanho parecido com o das fontes do jogo
static int RS_Pick( int font, float *scale ) {
	const int k = font - RS_FONT_FIRST;
	return RS_FontPick( &rsFonts[k], &rsFontInfo[k], scale, rsSy, trap->Cvar_VariableValue( "r_fontSharpness" ) );
}

static qhandle_t RS_PickHandle( int font, float *scale ) {
	return rsFonts[font - RS_FONT_FIRST].h[RS_Pick( font, scale )];
}

int RS_UI_FontHandle( int iMenuFont, float *scale ) {
	if ( !ui_rsTheme.integer || !rsFonts[0].h[0] )
		return 0;
	if ( iMenuFont >= RS_FONT_FIRST && iMenuFont <= RS_FONT_LAST )
		return RS_PickHandle( iMenuFont, scale );
	switch ( iMenuFont ) {
	case FONT_SMALL:	*scale *= 1.05f; return RS_PickHandle( RS_FONT_TEXT, scale );
	case FONT_MEDIUM:	*scale *= 1.10f; return RS_PickHandle( RS_FONT_TEXT, scale );
	case FONT_LARGE:	*scale *= 0.92f; return RS_PickHandle( RS_FONT_DISP, scale );
	case FONT_SMALL2:	*scale *= 0.95f; return RS_PickHandle( RS_FONT_TEXT, scale );
	}
	return 0;
}

static const rsFontInfo_t *RS_FontInfo( int font ) {
	return &rsFontInfo[font - RS_FONT_FIRST];
}

// largura (unidades x da tela virtual) do texto numa fonte nova, em "em" de altura
static float RS_StrLen( const char *text, int menuFont, float scale ) {
	const qhandle_t font = RS_PickHandle( menuFont, &scale );
	if ( trap->ext.R_Font_StrLenPixels )	// largura com fração (OpenJK)
		return trap->ext.R_Font_StrLenPixels( text, font, scale );
	return (float)trap->R_Font_StrLenPixels( text, font, scale );
}

static float RS_TextW( const char *text, int font, float em ) {
	float scale = em / RS_FontInfo( font )->em;
	if ( !text || !text[0] )
		return 0;
	return RS_StrLen( text, font, scale );
}

// desenha texto: y é a linha de base; align 0 esquerda, 1 centro, 2 direita
static float RS_Text( float x, float y, int font, float em, const vec4_t color, const char *text, int align ) {
	const rsFontInfo_t *fi = RS_FontInfo( font );
	float scale = em / fi->em;
	float w;
	int n;

	if ( !text || !text[0] )
		return 0;
	w = RS_StrLen( text, font, scale );
	n = RS_Pick( font, &scale );
	if ( align == 1 )
		x -= w * 0.5f;
	else if ( align == 2 )
		x -= w;
	trap->R_Font_DrawString( (int)floorf( x + 0.5f ), (int)floorf( y - fi->voff[n] * scale + 0.5f ), text, color,
		rsFonts[font - RS_FONT_FIRST].h[n], -1, scale );
	return w;
}

// texto cortado com "..." para caber em maxW
static float RS_TextFit( float x, float y, int font, float em, const vec4_t color, const char *text, int align, float maxW ) {
	char buf[256];
	int n;
	if ( RS_TextW( text, font, em ) <= maxW )
		return RS_Text( x, y, font, em, color, text, align );
	Q_strncpyz( buf, text, sizeof( buf ) - 4 );
	for ( n = strlen( buf ); n > 0; n-- ) {
		buf[n] = 0;
		Q_strcat( buf, sizeof( buf ), "..." );
		if ( RS_TextW( buf, font, em ) <= maxW )
			break;
		buf[n] = 0;
	}
	return RS_Text( x, y, font, em, color, buf, align );
}

// quebra de linha simples por palavras; devolve quantas linhas desenhou
static int RS_TextWrap( float x, float y, float w, float lineH, int font, float em, const vec4_t color, const char *text, int maxLines ) {
	char line[256];
	const char *p = text;
	int lines = 0;

	while ( *p && lines < maxLines ) {
		const char *best = NULL, *q = p;
		while ( *q == ' ' )
			q++;
		p = q;
		// cresce palavra por palavra
		for ( ;; ) {
			const char *e = q;
			int n;
			while ( *e && *e != ' ' && *e != '\n' )
				e++;
			n = e - p;
			if ( n >= (int)sizeof( line ) - 1 )
				n = sizeof( line ) - 1;
			Q_strncpyz( line, p, n + 1 );
			if ( RS_TextW( line, font, em ) > w && best )
				break;
			best = e;
			if ( !*e || *e == '\n' )
				break;
			q = e + 1;
		}
		if ( !best )
			break;
		{
			int n = best - p;
			if ( n >= (int)sizeof( line ) - 1 )
				n = sizeof( line ) - 1;
			Q_strncpyz( line, p, n + 1 );
		}
		RS_Text( x, y + lines * lineH, font, em, color, line, 0 );
		lines++;
		p = best;
		if ( *p == '\n' || *p == ' ' )
			p++;
	}
	return lines;
}

// ---------------------------------------------------------------------------
// primitivas
// ---------------------------------------------------------------------------
static const char *RS_Str( const char *key, char *buf, int size ) {
	trap->SE_GetStringTextString( key, buf, size );
	return buf;
}

static void RS_Color( const vec4_t c, float a, vec4_t out ) {
	out[0] = c[0]; out[1] = c[1]; out[2] = c[2]; out[3] = c[3] * a;
}

// retângulo alinhado aos pixels da tela
static void RS_Fill( float x, float y, float w, float h, const vec4_t c, float a ) {
	vec4_t col;
	float x0 = floorf( x * rsSx + 0.5f ), y0 = floorf( y * rsSy + 0.5f );
	float x1 = floorf( ( x + w ) * rsSx + 0.5f ), y1 = floorf( ( y + h ) * rsSy + 0.5f );
	if ( x1 <= x0 ) x1 = x0 + 1;
	if ( y1 <= y0 ) y1 = y0 + 1;
	RS_Color( c, a, col );
	trap->R_SetColor( col );
	trap->R_DrawStretchPic( x0 / rsSx, y0 / rsSy, ( x1 - x0 ) / rsSx, ( y1 - y0 ) / rsSy, 0, 0, 0, 0, rsSh.white );
	trap->R_SetColor( NULL );
}

// linhas de exatamente 1 pixel da tela
static void RS_HLine( float x, float y, float w, const vec4_t c, float a ) {
	vec4_t col;
	float x0 = floorf( x * rsSx + 0.5f ), x1 = floorf( ( x + w ) * rsSx + 0.5f ), y0 = floorf( y * rsSy );
	RS_Color( c, a, col );
	trap->R_SetColor( col );
	trap->R_DrawStretchPic( x0 / rsSx, y0 / rsSy, ( x1 - x0 ) / rsSx, 1.0f / rsSy, 0, 0, 0, 0, rsSh.white );
	trap->R_SetColor( NULL );
}

static void RS_VLine( float x, float y, float h, const vec4_t c, float a ) {
	vec4_t col;
	float x0 = floorf( x * rsSx ), y0 = floorf( y * rsSy + 0.5f ), y1 = floorf( ( y + h ) * rsSy + 0.5f );
	RS_Color( c, a, col );
	trap->R_SetColor( col );
	trap->R_DrawStretchPic( x0 / rsSx, y0 / rsSy, 1.0f / rsSx, ( y1 - y0 ) / rsSy, 0, 0, 0, 0, rsSh.white );
	trap->R_SetColor( NULL );
}

static void RS_Frame( float x, float y, float w, float h, const vec4_t c, float a ) {
	RS_HLine( x, y, w, c, a );
	RS_HLine( x, y + h - 1.0f / rsSy, w, c, a );
	RS_VLine( x, y + 1.0f / rsSy, h - 2.0f / rsSy, c, a );
	RS_VLine( x + w - 1.0f / rsSx, y + 1.0f / rsSy, h - 2.0f / rsSy, c, a );
}

static void RS_Pic( float x, float y, float w, float h, const vec4_t c, float a, qhandle_t sh, float s0, float t0, float s1, float t1 ) {
	vec4_t col;
	RS_Color( c, a, col );
	trap->R_SetColor( col );
	trap->R_DrawStretchPic( x, y, w, h, s0, t0, s1, t1, sh );
	trap->R_SetColor( NULL );
}

// losango centrado em (cx, cy); r em unidades de altura
static void RS_Diamond( float cx, float cy, float r, const vec4_t c, float a, qboolean line ) {
	RS_Pic( cx - r * rsXs, cy - r, 2 * r * rsXs, 2 * r, c, a, line ? rsSh.diamondLine : rsSh.diamond, 0, 0, 1, 1 );
}

// lâmina inclinada da HUD (paralelogramo deitado para a direita); w em x, h e slant em altura
static void RS_Blade( float x, float y, float w, float h, const vec4_t c, float a, float slant ) {
	float s = slant * rsXs;
	if ( w <= 0 )
		return;
	if ( w < 2 * s )
		s = w * 0.5f;
	RS_Pic( x, y, s, h, c, a, rsSh.triBR, 0, 0, 1, 1 );
	if ( w > 2 * s )
		RS_Pic( x + s, y, w - 2 * s, h, c, a, rsSh.white, 0, 0, 0, 0 );
	RS_Pic( x + w - s, y, s, h, c, a, rsSh.triTL, 0, 0, 1, 1 );
}

// seta (triângulo) apontando: 0 direita, 1 esquerda, 2 baixo, 3 cima; r em altura
static void RS_Arrow( float cx, float cy, float r, int dir, const vec4_t c, float a ) {
	float w = 2 * r * rsXs, h = 2 * r;
	if ( dir == 0 )
		RS_Pic( cx - w / 2, cy - h / 2, w, h, c, a, rsSh.arrowR, 0, 0, 1, 1 );
	else if ( dir == 1 )
		RS_Pic( cx - w / 2, cy - h / 2, w, h, c, a, rsSh.arrowR, 1, 0, 0, 1 );
	else if ( dir == 2 )
		RS_Pic( cx - w / 2, cy - h / 2, w, h, c, a, rsSh.arrowD, 0, 0, 1, 1 );
	else
		RS_Pic( cx - w / 2, cy - h / 2, w, h, c, a, rsSh.arrowD, 0, 1, 1, 0 );
}

// caixa de tecla: devolve a largura (x)
static float RS_KeyCap( float x, float y, float h, const char *label, const vec4_t border, float a, float minW ) {
	float w, em = h * 0.47f;
	int arrow = -1;

	if ( !Q_stricmp( label, "UP" ) ) arrow = 3;
	else if ( !Q_stricmp( label, "DOWN" ) ) arrow = 2;
	else if ( !Q_stricmp( label, "LEFT" ) ) arrow = 1;
	else if ( !Q_stricmp( label, "RIGHT" ) ) arrow = 0;

	w = arrow >= 0 ? h * rsXs : RS_TextW( label, RS_FONT_MONO, em ) + h * 0.7f * rsXs;
	if ( w < minW )
		w = minW;
	if ( w < h * rsXs )
		w = h * rsXs;
	RS_Fill( x, y, w, h, RS_INK, 0.65f * a );
	RS_Frame( x, y, w, h, border, 0.45f * a );
	if ( arrow >= 0 )
		RS_Arrow( x + w / 2, y + h / 2, h * 0.2f, arrow, RS_WHITE, 0.9f * a );
	else
		RS_Text( x + w / 2, y + h * 0.5f + em * 0.36f, RS_FONT_MONO, em, RS_WHITE, label, 1 );
	return w;
}

// ---------------------------------------------------------------------------
// tema dos menus originais
// ---------------------------------------------------------------------------
// véu entre as telas novas e uma tela antiga aberta por cima delas (Menu_PaintAll)
void RS_UI_DrawScrim( void ) {
	RS_Fill( 0, 0, 640, 480, RS_INK, 0.9f );
}

void RS_UI_ThemeColor( float *c, qboolean text ) {
	float r = c[0], g = c[1], b = c[2], a = c[3];
	const float *to = NULL;
	float na = a;

	if ( !ui_rsTheme.integer )
		return;
	if ( r > 0.75f && g > 0.4f && g < 0.75f && b < 0.3f ) {			// amarelo do JKA
		to = text ? RS_WHITE : RS_AMBER;
		na = text ? a * 0.72f : a;
	} else if ( r > 0.7f && g < 0.35f && b < 0.35f ) {				// vermelho
		to = RS_RED;
	} else if ( r > 0.5f && r < 0.85f && g > 0.3f && g < 0.7f && b < 0.3f ) {	// laranja/ouro
		to = RS_AMBER;
	} else if ( b > 0.85f && r > 0.45f && r < 0.8f && g > 0.45f && g < 0.8f ) {	// lilás das linhas
		to = RS_WHITE;
		na = a * 0.88f;
	} else if ( b > 0.85f && r > 0.4f && r < 0.7f && g > 0.75f ) {	// azul-claro
		to = RS_CYAN;
	} else if ( b > r + 0.15f && b > g + 0.1f ) {					// fundos azuis
		to = text ? RS_WHITE : RS_INK;
		na = text ? a * 0.8f : ( a < 0.5f ? 0.55f : 0.85f ) * ( a > 0 ? 1.0f : 0.0f );
	} else if ( r > 0.9f && g > 0.9f && b < 0.2f ) {				// amarelo puro
		to = RS_AMBER;
	}
	if ( to ) {
		c[0] = to[0]; c[1] = to[1]; c[2] = to[2]; c[3] = na;
	}
}

const char *RS_UI_ThemeShader( const char *name ) {
	static const char *map[][2] = {
		{ "gfx/menus/menu_buttonback",		"gfx/rs/hl_row" },
		{ "gfx/menus/menu_blendbox",		"gfx/rs/hl_row" },
		{ "gfx/menus/menu_blendbox2",		"gfx/rs/hl_row" },
		{ "gfx/menus/menu_blendbox3",		"gfx/rs/hl_row" },
		{ "gfx/2d/select",					"gfx/rs/hl_row" },
		{ "gfx/menus/menu_box_ingame",		"gfx/rs/panel" },
		{ "gfx/menus/menu_side_text",		"gfx/rs/empty" },
		{ "gfx/menus/menu_side_text_right",	"gfx/rs/empty" },
		{ "gfx/menus/menu_boxes_left",		"gfx/rs/empty" },
		{ "gfx/menus/menu_boxes_right",		"gfx/rs/empty" },
		{ "gfx/menus/main_centerblue",		"gfx/rs/empty" },
		{ "gfx/menus/main_background",		"gfx/rs/bg_classic" },
		{ "gfx/menus/jediacademy",			"gfx/rs/wordmark" },
		{ "gfx/menus/menu_boxred",			"gfx/rs/hl_red" },
	};
	int i;
	if ( !ui_rsTheme.integer || !name )
		return name;
	for ( i = 0; i < (int)ARRAY_LEN( map ); i++ ) {
		if ( !Q_stricmp( name, map[i][0] ) )
			return map[i][1];
	}
	return name;
}

// ---------------------------------------------------------------------------
// menus largos: conversão de 854x480 para a tela virtual
// ---------------------------------------------------------------------------
static void RS_WideRect( rectDef_t *r, float anchor ) {
	float x = r->x, w = r->w;
	if ( anchor >= 2.0f ) {			// esticado: acompanha a largura da tela
		w += rsVW - RS_DESIGN_W;
	} else {
		x += ( rsVW - RS_DESIGN_W ) * anchor;
	}
	r->x = x * rsXs;
	r->w = w * rsXs;
}

void RS_UI_MenuPostParse( menuDef_t *menu ) {
	int i, j;

	if ( !menu || !menu->rsWide )
		return;
	RS_ChooseScreen();
	menu->window.rect.x = 0;
	menu->window.rect.y = 0;
	menu->window.rect.w = 640;
	menu->window.rect.h = 480;
	menu->descX = -1000;	// a descrição vai no painel de detalhe, não no rodapé do jogo
	for ( i = 0; i < menu->itemCount; i++ ) {
		itemDef_t *it = menu->items[i];
		RS_WideRect( &it->window.rectClient, it->rsAnchor );	// o jogo calcula rect a partir de rectClient
		it->textalignx *= rsXs;
		it->text2alignx *= rsXs;
		it->rsIndex = i;
		if ( it->type == ITEM_TYPE_LISTBOX && it->typeData.listbox ) {
			listBoxDef_t *lb = it->typeData.listbox;
			if ( lb->elementStyle == LISTBOX_IMAGE || ( it->window.flags & WINDOW_HORIZONTAL ) )
				lb->elementWidth *= rsXs;
			for ( j = 0; j < lb->numColumns; j++ ) {
				lb->columnInfo[j].pos *= rsXs;
				lb->columnInfo[j].width *= rsXs;
			}
		}
	}
}

void RS_UI_MenuActivated( menuDef_t *menu ) {
	if ( menu && menu->rsWide )
		menu->rsOpenTime = DC->realTime;
}

// ---------------------------------------------------------------------------
// estado do item: entrada, foco, seleção
// ---------------------------------------------------------------------------
static float RS_Appear( itemDef_t *item ) {
	menuDef_t *m = (menuDef_t *)item->parent;
	float t;
	if ( !m || !m->rsOpenTime )
		return 1.0f;
	t = ( DC->realTime - m->rsOpenTime - Q_min( item->rsIndex, 30 ) * RS_APPEAR_STEP ) / RS_APPEAR_MS;
	if ( t <= 0 ) return 0;
	if ( t >= 1 ) return 1;
	return 1.0f - ( 1.0f - t ) * ( 1.0f - t ) * ( 1.0f - t );	// sai rápido, chega devagar
}

static float RS_Hover( itemDef_t *item ) {
	float target = ( item->window.flags & WINDOW_HASFOCUS ) ? 1.0f : 0.0f;
	float step = DC->frameTime > 0 ? DC->frameTime / RS_HOVER_MS : 0.1f;
	if ( item->disabled || ( item->window.flags & WINDOW_DECORATION ) )
		target = 0;
	if ( item->rsHover < target )
		item->rsHover = RS_MIN( target, item->rsHover + step );
	else
		item->rsHover = RS_MAX( target, item->rsHover - step );
	return item->rsHover * item->rsHover * ( 3 - 2 * item->rsHover );
}

static qboolean RS_Selected( itemDef_t *item ) {
	menuDef_t *m = (menuDef_t *)item->parent;
	if ( item->rsSelCvar ) {
		char buf[256];
		DC->getCVarString( item->rsSelCvar, buf, sizeof( buf ) );
		if ( !Q_stricmp( buf, item->rsSelValue ? item->rsSelValue : "" ) )
			return qtrue;
		if ( buf[0] && item->rsSelValue && item->rsSelValue[0] && atof( buf ) == atof( item->rsSelValue )
			&& ( isdigit( (unsigned char)buf[0] ) || buf[0] == '-' ) )
			return qtrue;
		return qfalse;
	}
	if ( item->rsGroupSel && m ) {
		int i;
		for ( i = 0; i < m->itemCount; i++ ) {
			itemDef_t *o = m->items[i];
			if ( o->window.group && !Q_stricmp( o->window.group, item->rsGroupSel ) && ( o->window.flags & WINDOW_VISIBLE ) )
				return qtrue;
		}
	}
	return qfalse;
}

extern qboolean Item_EnableShowViaCvar( itemDef_t *item, int flag );
static qboolean RS_Disabled( itemDef_t *item ) {
	if ( item->disabled )
		return qtrue;
	if ( item->enableCvar && *item->enableCvar && item->cvarTest && *item->cvarTest
		&& ( item->cvarFlags & ( CVAR_ENABLE | CVAR_DISABLE ) ) && !Item_EnableShowViaCvar( item, CVAR_ENABLE ) )
		return qtrue;
	return qfalse;
}

static const float *RS_Accent( itemDef_t *item ) {
	return item->rsHasColor ? (const float *)item->rsColor : RS_CYAN;
}

static void RS_Label( itemDef_t *item, char *buf, int size ) {
	const char *s;
	char tmp[256];
	s = RS_Tr( item->text, tmp, sizeof( tmp ) );
	Q_strncpyz( buf, s, size );
}

// ---------------------------------------------------------------------------
// componentes
// ---------------------------------------------------------------------------
static void RS_PaintNav( itemDef_t *item, float a, float h ) {
	rectDef_t *r = &item->window.rect;
	char label[128];
	float k = item->textscale > 0 ? item->textscale / 0.55f : 1.0f;
	float em = ( 17.0f + 2.2f * h ) * k, base = r->y + r->h * 0.72f, w;
	qboolean danger = item->rsHasColor && item->rsColor[0] > 0.9f && item->rsColor[1] < 0.4f;
	const float *col = danger ? RS_RED : RS_WHITE;

	RS_Label( item, label, sizeof( label ) );
	if ( RS_Disabled( item ) ) {
		a *= 0.3f;
		h = 0;
	}
	if ( h > 0.01f ) {
		RS_Diamond( r->x - 13.0f * rsXs, base - em * 0.33f, 3.6f * h, danger ? RS_RED : RS_CYAN, a * h, qfalse );
	}
	{
		vec4_t c;
		RS_Color( col, a * ( ( danger ? 0.85f : 0.62f ) + 0.38f * h ), c );
		w = RS_Text( r->x + 4.0f * rsXs * h, base, h > 0.5f ? RS_FONT_DISPB : RS_FONT_DISP, em, c, label, 0 );
	}
	if ( h > 0.01f )
		RS_Blade( r->x + 4.0f * rsXs * h, base + 5.0f, ( w + 14.0f * rsXs ) * h, 1.8f, danger ? RS_RED : RS_CYAN, a, 1.8f );
}

static void RS_PaintTab( itemDef_t *item, float a, float h ) {
	rectDef_t *r = &item->window.rect;
	char label[128];
	qboolean sel = RS_Selected( item );
	vec4_t c;
	float em = 7.6f, w, base = r->y + r->h * 0.62f;

	RS_Label( item, label, sizeof( label ) );
	RS_Upper( label );
	RS_Color( sel ? RS_AMBER : RS_WHITE, a * ( sel ? 1.0f : 0.5f + 0.4f * h ), c );
	w = RS_Text( r->x, base, RS_FONT_CAPS, em, c, label, 0 );
	if ( sel )
		RS_Blade( r->x, base + 4.0f, w + 4.0f * rsXs, 1.4f, RS_AMBER, a, 1.4f );
}

static void RS_PaintCat( itemDef_t *item, float a, float h ) {
	rectDef_t *r = &item->window.rect;
	char label[128];
	qboolean sel = RS_Selected( item );
	vec4_t c;
	float base = r->y + r->h * 0.68f;

	RS_Label( item, label, sizeof( label ) );
	if ( sel )
		RS_Fill( r->x - 12.0f * rsXs, r->y + r->h * 0.18f, 1.4f * rsXs, r->h * 0.64f, RS_CYAN, a );
	else if ( h > 0.01f )
		RS_Fill( r->x - 12.0f * rsXs, r->y + r->h * 0.3f, 1.4f * rsXs, r->h * 0.4f, RS_WHITE, a * 0.35f * h );
	RS_Color( RS_WHITE, a * ( sel ? 1.0f : 0.55f + 0.35f * h ), c );
	RS_Text( r->x, base, sel ? RS_FONT_DISPB : RS_FONT_DISP, 10.7f, c, label, 0 );
}

static void RS_ValueBind( itemDef_t *item, float right, float y, float hh, float a, float h ) {
	int k[2];
	char name[2][32];
	float x = right, cw = 40.0f * rsXs;
	int i;
	qboolean waiting = RS_IsBinding( item );

	RS_GetBindKeys( item->cvar, &k[0], &k[1] );
	for ( i = 1; i >= 0; i-- ) {
		vec4_t border, txt;
		float bx = x - cw;
		name[i][0] = 0;
		if ( k[i] >= 0 )
			DC->keynumToStringBuf( k[i], name[i], sizeof( name[i] ) );
		if ( waiting && i == 0 ) {
			float p = 0.55f + 0.45f * sinf( DC->realTime / 120.0f );
			RS_Fill( bx, y, cw, hh, RS_AMBER, 0.14f * a );
			RS_Frame( bx, y, cw, hh, RS_AMBER, 0.9f * a );
			RS_Color( RS_AMBER, a * p, txt );
			RS_Text( bx + cw / 2, y + hh * 0.5f + 2.4f, RS_FONT_MONO, 6.6f, txt, "...", 1 );
		} else if ( name[i][0] ) {
			RS_Fill( bx, y, cw, hh, RS_INK, 0.7f * a );
			RS_Color( h > 0.5f ? RS_CYAN : RS_WHITE, a * ( 0.4f + 0.4f * h ), border );
			RS_Frame( bx, y, cw, hh, border, 1.0f );
			RS_Color( RS_WHITE, a, txt );
			RS_TextFit( bx + cw / 2, y + hh * 0.5f + 2.4f, RS_FONT_MONO, 6.6f, txt, name[i], 1, cw - 4.0f * rsXs );
		} else {
			RS_Frame( bx, y, cw, hh, RS_WHITE, 0.15f * a );
			RS_Color( RS_WHITE, 0.3f * a, txt );
			RS_Text( bx + cw / 2, y + hh * 0.5f + 2.4f, RS_FONT_MONO, 6.6f, txt, "-", 1 );
		}
		x = bx - 4.0f * rsXs;
	}
}

static void RS_ValueYesNo( itemDef_t *item, float right, float cy, float a, float h ) {
	float on = ( item->cvar ? DC->getCVarValue( item->cvar ) : 0 ) != 0 ? 1.0f : 0.0f;
	float tw = 20.0f * rsXs, th = 9.0f, x = right - tw, y = cy - th / 2;
	char txt[32];
	vec4_t c;
	if ( item->invertYesNo )
		on = 1.0f - on;
	// animação da chave
	{
		float step = DC->frameTime > 0 ? DC->frameTime / RS_HOVER_MS : 0.1f;
		if ( item->rsAnim < on ) item->rsAnim = RS_MIN( on, item->rsAnim + step );
		else item->rsAnim = RS_MAX( on, item->rsAnim - step );
	}
	if ( on > 0.5f ) {
		RS_Fill( x, y, tw, th, RS_CYAN, 0.9f * a );
	} else {
		RS_Fill( x, y, tw, th, RS_INK, 0.6f * a );
		RS_Frame( x, y, tw, th, RS_WHITE, ( 0.3f + 0.3f * h ) * a );
	}
	RS_Fill( x + 1.6f * rsXs + item->rsAnim * ( tw - th * rsXs ), y + 1.6f, ( th - 3.2f ) * rsXs, th - 3.2f,
		on > 0.5f ? RS_INK : RS_WHITE, ( on > 0.5f ? 1.0f : 0.7f ) * a );
	trap->SE_GetStringTextString( on > 0.5f ? "RS_ON" : "RS_OFF", txt, sizeof( txt ) );
	RS_Color( RS_WHITE, a * ( 0.45f + 0.3f * h ), c );
	RS_Text( x - 6.0f * rsXs, cy + 3.0f, RS_FONT_TEXT, 7.0f, c, txt, 2 );
}

static void RS_ValueMulti( itemDef_t *item, float right, float cy, float a, float h ) {
	char buf[256];
	const char *v = RS_Tr( Item_Multi_Setting( item ), buf, sizeof( buf ) );
	vec4_t c, ac;
	float w;
	RS_Color( RS_WHITE, a, c );
	RS_Color( h > 0.5f ? RS_CYAN : RS_WHITE, a * ( 0.4f + 0.5f * h ), ac );
	RS_Arrow( right - 3.0f * rsXs, cy, 2.6f, 0, ac, 1.0f );
	w = RS_TextFit( right - 10.0f * rsXs, cy + 3.0f, RS_FONT_TEXTB, 7.4f, c, v, 2, 150.0f * rsXs );
	RS_Arrow( right - 17.0f * rsXs - w, cy, 2.6f, 1, ac, 1.0f );
}

// medidas do deslizante de uma linha: trilho entre o rótulo e o número
#define RS_SLIDER_W		120.0f
#define RS_SLIDER_VAL	34.0f
qboolean RS_UI_SliderGeom( itemDef_t *item, float *x, float *w ) {
	menuDef_t *m = item ? (menuDef_t *)item->parent : NULL;
	if ( !m || !m->rsWide || item->rsStyle != RSS_ROW )
		return qfalse;
	*w = RS_SLIDER_W * rsXs;
	if ( item->rsHasColor )		// RESOLVE 1.0.4: barras de cor (RGB) ocupam a linha toda, larga ou estreita
		*w = item->window.rect.w - ( 12.0f + RS_SLIDER_VAL + ( item->window.rect.w > 200.0f * rsXs ? 78.0f : 34.0f ) ) * rsXs;
	*x = item->window.rect.x + item->window.rect.w - ( 12.0f + RS_SLIDER_VAL ) * rsXs - *w;
	return qtrue;
}

static void RS_ValueSlider( itemDef_t *item, float cy, float a, float h ) {
	editFieldDef_t *ed = item->typeData.edit;
	float x = item->window.rect.x, w = RS_SLIDER_W * rsXs, v = 0, f = 0;
	char num[32];
	vec4_t c;

	RS_UI_SliderGeom( item, &x, &w );
	if ( ed && item->cvar ) {
		v = DC->getCVarValue( item->cvar );
		f = ( ed->maxVal > ed->minVal ) ? ( v - ed->minVal ) / ( ed->maxVal - ed->minVal ) : 0;
		if ( f < 0 ) f = 0;
		if ( f > 1 ) f = 1;
	}
	RS_HLine( x, cy, w, RS_WHITE, 0.2f * a );
	RS_Blade( x, cy - 1.8f, w * f, 3.6f, RS_Accent( item ), a, 3.6f );
	RS_Diamond( x + w * f, cy, 3.6f + 0.8f * h, RS_WHITE, a, qfalse );
	if ( ed && ed->maxVal <= 1.0f )
		Com_sprintf( num, sizeof( num ), "%d%%", (int)( f * 100 + 0.5f ) );
	else if ( ed && ed->maxVal - ed->minVal < 10 )
		Com_sprintf( num, sizeof( num ), "%.1f", v );
	else
		Com_sprintf( num, sizeof( num ), "%d", (int)( v + 0.5f ) );
	if ( item->rsUnit ) {
		Q_strcat( num, sizeof( num ), " " );
		Q_strcat( num, sizeof( num ), item->rsUnit );
	}
	RS_Color( RS_WHITE, a, c );
	RS_Text( item->window.rect.x + item->window.rect.w - 12.0f * rsXs, cy + 2.6f, RS_FONT_MONO, 6.8f, c, num, 2 );
}

static void RS_ValueField( itemDef_t *item, float right, float cy, float a, float h ) {
	char buf[256], shown[256];
	editFieldDef_t *ed = item->typeData.edit;
	qboolean editing = RS_IsEditing( item );
	float fw = 150.0f * rsXs, x = right - fw;
	vec4_t c;
	int start = 0, len;

	buf[0] = 0;
	if ( item->cvar )
		DC->getCVarString( item->cvar, buf, sizeof( buf ) );
	len = strlen( buf );
	// mostra o fim do texto se não couber
	while ( start < len && RS_TextW( buf + start, RS_FONT_TEXT, 7.4f ) > fw - 4.0f * rsXs )
		start++;
	Q_strncpyz( shown, buf + start, sizeof( shown ) );
	RS_HLine( x, cy + 6.0f, fw, editing ? RS_CYAN : RS_WHITE, ( editing ? 0.9f : 0.25f + 0.25f * h ) * a );
	RS_Color( RS_WHITE, a, c );
	RS_Text( x, cy + 3.0f, RS_FONT_TEXT, 7.4f, c, shown, 0 );
	if ( editing && ( ( DC->realTime / 500 ) & 1 ) == 0 ) {
		char pre[256];
		int cp = item->cursorPos - start;
		if ( cp < 0 ) cp = 0;
		Q_strncpyz( pre, shown, RS_MIN( cp + 1, (int)sizeof( pre ) ) );
		RS_Fill( x + RS_TextW( pre, RS_FONT_TEXT, 7.4f ) + 0.5f * rsXs, cy - 4.0f, 0.8f * rsXs, 9.0f, RS_CYAN, a );
	}
	(void)ed;
}

// navegador de servidores: nome do modo de jogo pela numeração do jogo (GT_*)
static const char *RS_GametypeName( int gt, char *buf, int size ) {
	static const char *names[] = { "FFA", "HOLOCRON", "JEDIMASTER", "DUEL", "POWERDUEL", "SINGLE", "TEAM", "SIEGE", "CTF", "CTY" };
	if ( gt < 0 || gt >= (int)ARRAY_LEN( names ) )
		return RS_Str( "RS_SB_ALL", buf, size );
	return RS_Str( va( "RS_GT_%s", names[gt] ), buf, size );
}

// valor de um ownerdraw do navegador (fonte, filtro, modo), desenhado como uma lista de opções
static void RS_ValueOwnerDraw( itemDef_t *item, float right, float cy, float a, float h ) {
	char buf[256];
	const char *v = buf;
	vec4_t c, ac;
	float w;
	int num;

	buf[0] = 0;
	switch ( item->window.ownerDraw ) {
	case UI_NETSOURCE:
		switch ( UI_RsNetSource( &num ) ) {
		case 1:
			RS_Str( "RS_SB_SRC_NET", buf, sizeof( buf ) );
			if ( num > 1 )
				Q_strcat( buf, sizeof( buf ), va( " %d", num ) );
			break;
		case 2:		RS_Str( "RS_SB_SRC_FAV", buf, sizeof( buf ) ); break;
		default:	RS_Str( "RS_SB_SRC_LAN", buf, sizeof( buf ) ); break;
		}
		break;
	case UI_NETFILTER:
		v = UI_RsNetFilter();
		if ( !v )
			v = RS_Str( "RS_SB_ALL", buf, sizeof( buf ) );
		break;
	case UI_JOINGAMETYPE:
		RS_GametypeName( UI_RsJoinGametype(), buf, sizeof( buf ) );
		break;
	case UI_NETGAMETYPE:
	case UI_GAMETYPE:
		UI_RsOwnerDrawInfo( item->window.ownerDraw, &num );
		RS_GametypeName( num, buf, sizeof( buf ) );
		break;
	case UI_SKILL:
	case UI_BOTSKILL:
		UI_RsOwnerDrawInfo( item->window.ownerDraw, &num );
		RS_Str( va( "RS_SKILL_%d", num ), buf, sizeof( buf ) );
		break;
	case UI_BOTNAME:
	case UI_FORCE_MASTERY_SET:
	case UI_FORCE_RANK:
		v = UI_RsOwnerDrawInfo( item->window.ownerDraw, &num );
		if ( !v )
			v = "";
		break;
	case UI_REDBLUE:
		UI_RsOwnerDrawInfo( item->window.ownerDraw, &num );
		RS_Str( num == TEAM_RED ? "RS_TC_RED" : "RS_TC_BLUE", buf, sizeof( buf ) );
		break;
	case UI_FORCE_SIDE:
		UI_RsOwnerDrawInfo( item->window.ownerDraw, &num );
		RS_Str( num == FORCE_DARKSIDE ? "RS_FC_DARK" : "RS_FC_LIGHT", buf, sizeof( buf ) );
		break;
	case UI_JEDI_NONJEDI:
		if ( UI_RsOwnerDrawInfo( item->window.ownerDraw, &num ) )
			return;		// modo Jedi x não-Jedi desligado no servidor
		RS_Str( num == 1 ? "RS_FC_JEDI" : "RS_FC_NONJEDI", buf, sizeof( buf ) );
		break;
	case UI_FORCE_POINTS:
		UI_RsOwnerDrawInfo( item->window.ownerDraw, &num );
		Com_sprintf( buf, sizeof( buf ), "%d", num );
		break;
	case UI_SKIN_COLOR:
		UI_RsOwnerDrawInfo( item->window.ownerDraw, &num );
		RS_Str( num == TEAM_RED ? "RS_TC_RED" : num == TEAM_BLUE ? "RS_TC_BLUE" : "RS_TC_DEFAULT", buf, sizeof( buf ) );
		break;
	case UI_ALLMAPS_SELECTION:
		v = UI_RsOwnerDrawInfo( item->window.ownerDraw, &num );
		if ( !v )
			v = "";
		break;
	default: {
		const char *bot;
		if ( item->window.ownerDraw >= UI_FORCE_RANK_HEAL && item->window.ownerDraw <= UI_FORCE_RANK_SABERTHROW ) {
			// posto do poder: três marcadores; apagado quando não dá para comprar
			const char *st = UI_RsOwnerDrawInfo( item->window.ownerDraw, &num );
			float pw = 7.0f * rsXs, gap = 4.0f * rsXs, px = right - 12.0f * rsXs - 3 * pw - 2 * gap;
			int k;
			if ( st )
				a *= 0.35f;
			RS_Color( h > 0.5f ? RS_CYAN : RS_WHITE, a * ( 0.4f + 0.5f * h ), ac );
			RS_Arrow( right - 3.0f * rsXs, cy, 2.6f, 0, ac, 1.0f );
			RS_Arrow( px - 7.0f * rsXs, cy, 2.6f, 1, ac, 1.0f );
			for ( k = 0; k < 3; k++ ) {
				float bx = px + k * ( pw + gap );
				if ( k < num ) {
					RS_Fill( bx, cy - 3.0f, pw, 6.0f, RS_CYAN, a );
				} else {
					RS_Fill( bx, cy - 3.0f, pw, 6.0f, RS_WHITE, 0.10f * a );
					RS_Fill( bx, cy - 3.0f, pw, 0.6f, RS_WHITE, 0.25f * a );
				}
			}
			return;
		}
		// vagas de jogador (criar partida): fechada, humano ou o nome do bot
		bot = UI_RsOwnerDrawInfo( item->window.ownerDraw, &num );
		if ( num == 0 && !bot )
			return;
		if ( bot )
			v = bot;
		else
			RS_Str( num < 0 ? "RS_CG_CLOSED" : "RS_CG_HUMAN", buf, sizeof( buf ) );
		if ( num < 0 )
			a *= 0.45f;
		break;
		}
	}
	RS_Color( RS_WHITE, a, c );
	RS_Color( h > 0.5f ? RS_CYAN : RS_WHITE, a * ( 0.4f + 0.5f * h ), ac );
	RS_Arrow( right - 3.0f * rsXs, cy, 2.6f, 0, ac, 1.0f );
	w = RS_TextFit( right - 10.0f * rsXs, cy + 3.0f, RS_FONT_TEXTB, 7.4f, c, v, 2, item->window.rect.w * 0.5f );
	RS_Arrow( right - 17.0f * rsXs - w, cy, 2.6f, 1, ac, 1.0f );
}

static void RS_PaintRow( itemDef_t *item, float a, float h ) {
	rectDef_t *r = &item->window.rect;
	char label[128];
	vec4_t c;
	float cy = r->y + r->h * 0.5f, right = r->x + r->w - 10.0f * rsXs;
	size_t n;

	if ( h > 0.01f ) {
		RS_Fill( r->x, r->y, r->w, r->h, RS_WHITE, 0.055f * h * a );
		RS_Fill( r->x, r->y, 1.4f * rsXs, r->h, RS_CYAN, h * a );
	}
	RS_Label( item, label, sizeof( label ) );
	n = strlen( label );
	if ( n && label[n - 1] == ':' )	// textos do jogo terminam com ':'
		label[n - 1] = 0;
	RS_Color( RS_WHITE, a * ( 0.8f + 0.2f * h ), c );
	RS_TextFit( r->x + 11.0f * rsXs, cy + 3.1f, h > 0.5f ? RS_FONT_TEXTB : RS_FONT_TEXT, 8.2f, c, label, 0,
		r->w * ( item->type == ITEM_TYPE_SLIDER ? 0.42f : 0.55f ) );

	switch ( item->type ) {
	case ITEM_TYPE_BIND:		RS_ValueBind( item, right, cy - 7.0f, 14.0f, a, h ); break;
	case ITEM_TYPE_YESNO:		RS_ValueYesNo( item, right, cy, a, h ); break;
	case ITEM_TYPE_MULTI:		RS_ValueMulti( item, right, cy, a, h ); break;
	case ITEM_TYPE_SLIDER:		RS_ValueSlider( item, cy, a, h ); break;
	case ITEM_TYPE_EDITFIELD:
	case ITEM_TYPE_NUMERICFIELD:	RS_ValueField( item, right, cy, a, h ); break;
	case ITEM_TYPE_OWNERDRAW:	RS_ValueOwnerDraw( item, right, cy, a, h ); break;
	default:
		if ( item->cvar ) {		// texto com valor de cvar
			char buf[128];
			DC->getCVarString( item->cvar, buf, sizeof( buf ) );
			RS_Color( RS_WHITE, a * 0.85f, c );
			RS_TextFit( right, cy + 3.0f, RS_FONT_TEXT, 7.4f, c, buf, 2, r->w * 0.4f );
		} else if ( item->type == ITEM_TYPE_BUTTON ) {
			RS_Color( h > 0.5f ? RS_CYAN : RS_WHITE, a * ( 0.35f + 0.6f * h ), c );
			RS_Arrow( right - 2.0f * rsXs, cy, 2.6f, 0, c, 1.0f );
		}
		break;
	}
}

static void RS_PaintButton( itemDef_t *item, float a, float h, qboolean primary ) {
	rectDef_t *r = &item->window.rect;
	char label[128];
	const float *acc = RS_Accent( item );
	vec4_t c;
	float base = r->y + r->h * 0.5f + 3.2f;
	qboolean disabled = RS_Disabled( item );

	RS_Label( item, label, sizeof( label ) );
	if ( disabled )
		a *= 0.35f;
	if ( primary ) {
		vec4_t fill;
		fill[0] = acc[0] + ( 1 - acc[0] ) * 0.25f * h;
		fill[1] = acc[1] + ( 1 - acc[1] ) * 0.25f * h;
		fill[2] = acc[2] + ( 1 - acc[2] ) * 0.25f * h;
		fill[3] = 1;
		RS_Blade( r->x, r->y, r->w, r->h, fill, a, r->h * 0.32f );
		RS_Upper( label );
		RS_Color( RS_INK, a, c );
		RS_Text( r->x + r->w / 2, base, RS_FONT_CAPS, 8.0f, c, label, 1 );
	} else {
		RS_Fill( r->x, r->y, r->w, r->h, acc, ( 0.04f + 0.1f * h ) * a );
		RS_Frame( r->x, r->y, r->w, r->h, h > 0.5f ? acc : ( item->rsHasColor ? acc : RS_WHITE ), ( 0.3f + 0.5f * h ) * a );
		RS_Color( item->rsHasColor ? acc : RS_WHITE, a * ( 0.85f + 0.15f * h ), c );
		if ( item->rsSub ) {	// botão com detalhe à direita (ex.: teclas recomendadas)
			char sub[128];
			vec4_t sc;
			RS_Diamond( r->x + 10.0f * rsXs, r->y + r->h / 2, 2.8f, acc, a, qfalse );
			RS_Text( r->x + 20.0f * rsXs, base, RS_FONT_TEXTB, 8.0f, c, label, 0 );
			RS_Color( RS_WHITE, a * 0.45f, sc );
			RS_Text( r->x + r->w - 10.0f * rsXs, base - 0.2f, RS_FONT_MONO, 6.4f, sc, RS_Tr( item->rsSub, sub, sizeof( sub ) ), 2 );
		} else {
			RS_Text( r->x + r->w / 2, base, RS_FONT_TEXTB, 8.0f, c, label, 1 );
		}
	}
}

static void RS_PaintSection( itemDef_t *item, float a ) {
	rectDef_t *r = &item->window.rect;
	char label[128];
	vec4_t c;
	float w, base = r->y + r->h * 0.7f;
	RS_Label( item, label, sizeof( label ) );
	RS_Upper( label );
	RS_Color( item->rsHasColor ? (const float *)item->rsColor : RS_WHITE, a * 0.75f, c );
	w = RS_Text( r->x, base, RS_FONT_CAPS, 7.4f, c, label, 0 );
	RS_HLine( r->x + w + 8.0f * rsXs, base - 2.6f, r->w - w - 8.0f * rsXs, RS_WHITE, 0.14f * a );
}

static void RS_PaintText( itemDef_t *item, float a ) {
	rectDef_t *r = &item->window.rect;
	char label[512];
	vec4_t c;
	int font = item->iMenuFont >= RS_FONT_FIRST ? item->iMenuFont : RS_FONT_TEXT;
	float em = item->textscale * 10.0f;
	float x = r->x;

	if ( ( !item->text || !item->text[0] ) && item->cvar )	// texto vindo de uma cvar (mensagem de erro, achados)
		DC->getCVarString( item->cvar, label, sizeof( label ) );
	else
		RS_Label( item, label, sizeof( label ) );
	RS_Color( item->window.foreColor, a, c );
	if ( item->textalignment == ITEM_ALIGN_CENTER )
		x = r->x + r->w / 2;
	else if ( item->textalignment == ITEM_ALIGN_RIGHT )
		x = r->x + r->w;
	if ( item->window.flags & WINDOW_AUTOWRAPPED )
		RS_TextWrap( r->x, r->y + em, r->w, em * 1.5f, font, em, c, label, 12 );
	else
		RS_TextFit( x, r->y + r->h * 0.5f + em * 0.36f, font, em, c, label, item->textalignment, r->w );
}

static void RS_PaintPanel( itemDef_t *item, float a ) {
	rectDef_t *r = &item->window.rect;
	RS_Fill( r->x, r->y, r->w, r->h, RS_INK, 0.72f * a );
	RS_Fill( r->x, r->y, r->w, 0.9f, RS_Accent( item ), 0.9f * a );
}

static void RS_PaintEmblem( float cx, float cy, float rr, float a ) {
	RS_Diamond( cx, cy, rr, RS_CYAN, a, qtrue );
	RS_Diamond( cx, cy, rr * 0.6f, RS_RED, a, qfalse );
	RS_Blade( cx - rr * 1.15f * rsXs, cy - 1.2f, rr * 2.3f * rsXs, 2.4f, RS_WHITE, a, 2.4f );
}

static void RS_PaintWordmark( itemDef_t *item, float a ) {
	rectDef_t *r = &item->window.rect;
	char sub[128];
	vec4_t c;
	float x = r->x + 26.0f * rsXs;
	RS_PaintEmblem( r->x + 10.0f * rsXs, r->y + 16.0f, 12.0f, a );
	// RESOLVE em destaque; o jogo base fica pequeno em cima
	RS_Color( RS_WHITE, 0.6f * a, c );
	RS_Text( x, r->y + 8.0f, RS_FONT_CAPS, 6.6f, c, "STAR WARS  \xb7  JEDI ACADEMY", 0 );
	RS_Color( RS_WHITE, a, c );
	RS_Text( x - 0.5f * rsXs, r->y + 25.0f, RS_FONT_DISPB, 19.0f, c, "RESOLVE", 0 );
	RS_Color( RS_CYAN, 0.9f * a, c );
	trap->SE_GetStringTextString( "RS_TAGLINE", sub, sizeof( sub ) );
	RS_Upper( sub );
	RS_Text( x, r->y + 36.0f, RS_FONT_CAPS, 6.2f, c, sub, 0 );
}

static void RS_PaintBackground( itemDef_t *item, float a, qboolean live ) {
	float vw = 640.0f, t;

	if ( !live ) {
		RS_Fill( 0, 0, 640, 480, RS_DEEP, 1.0f );
		if ( rsShotCount ) {
			int cycle = RS_MAX( 8, ui_rsBgCycle.integer ) * 1000;
			int el;
			if ( !rsShotStart || DC->realTime < rsShotStart )
				rsShotStart = DC->realTime;
			el = DC->realTime - rsShotStart;
			int idx, next;
			float k, fade = 0;
			if ( el >= cycle ) {
				rsShotStart = DC->realTime;
				rsShotIndex = ( rsShotIndex + 1 ) % rsShotCount;
				el = 0;
			}
			idx = rsShotIndex;
			next = ( idx + 1 ) % rsShotCount;
			k = el / (float)cycle;
			if ( el > cycle - 1800 )
				fade = ( el - ( cycle - 1800 ) ) / 1800.0f;
			{
				// foto 4:3 cobrindo a tela, com zoom e deslocamento lentos
				float zoom = 1.06f + 0.06f * k, hh = 480.0f * zoom * ( rsVW / 640.0f ), ww = vw * zoom;
				float ox = -( ww - vw ) * ( 0.25f + 0.5f * k ), oy = -( hh - 480.0f ) * 0.45f;
				RS_Pic( ox, oy, ww, hh, RS_WHITE, 0.85f * a * ( 1 - fade ), rsShots[idx], 0, 0, 1, 1 );
				if ( fade > 0 ) {
					zoom = 1.06f;
					hh = 480.0f * zoom * ( rsVW / 640.0f );
					ww = vw * zoom;
					RS_Pic( -( ww - vw ) * 0.25f, -( hh - 480.0f ) * 0.45f, ww, hh, RS_WHITE, 0.85f * a * fade, rsShots[next], 0, 0, 1, 1 );
				}
			}
		}
		RS_Fill( 0, 0, 640, 480, RS_DEEP, 0.38f * a );
	} else {
		RS_Fill( 0, 0, 640, 480, RS_INK, 0.28f * a );
	}
	// sombras: esquerda forte (onde fica a navegação), direita leve, base e vinheta
	t = live ? 0.88f : 0.92f;
	RS_Pic( 0, 0, 640 * 0.62f, 480, RS_INK, t * a, rsSh.gradH, 0, 0, 1, 1 );
	RS_Pic( 640 * 0.6f, 0, 640 * 0.4f, 480, RS_INK, 0.75f * a, rsSh.gradH, 1, 0, 0, 1 );
	RS_Pic( 0, 480 * 0.7f, 640, 480 * 0.3f, RS_INK, 0.8f * a, rsSh.gradV, 0, 0, 1, 1 );
	RS_Pic( 0, 0, 640, 480, RS_WHITE, 0.9f * a, rsSh.vignette, 0, 0, 1, 1 );
	(void)t;
}

// dicas de tecla: "UP DOWN:escolher|ENTER:abrir" alinhadas pela direita do retângulo
static void RS_PaintHints( itemDef_t *item, float a ) {
	rectDef_t *r = &item->window.rect;
	char buf[512], *entries[8];
	int n = 0, i;
	float x = r->x + r->w, kh = 13.0f, base = r->y + r->h / 2;
	char *p;
	vec4_t c;

	{
		char tmp[512];
		Q_strncpyz( buf, RS_Tr( item->text, tmp, sizeof( tmp ) ), sizeof( buf ) );
	}
	for ( p = buf; *p && n < 8; ) {
		entries[n++] = p;
		p = strchr( p, '|' );
		if ( !p )
			break;
		*p++ = 0;
	}
	RS_Color( RS_WHITE, 0.55f * a, c );
	for ( i = n - 1; i >= 0; i-- ) {
		char *label = strchr( entries[i], ':' ), *keys[4];
		int nk = 0, k;
		if ( !label )
			continue;
		*label++ = 0;
		x -= RS_TextW( label, RS_FONT_TEXT, 7.2f );
		RS_Text( x, base + 2.6f, RS_FONT_TEXT, 7.2f, c, label, 0 );
		x -= 5.0f * rsXs;
		for ( p = entries[i]; *p && nk < 4; ) {
			while ( *p == ' ' ) p++;
			if ( !*p ) break;
			keys[nk++] = p;
			while ( *p && *p != ' ' ) p++;
			if ( *p ) *p++ = 0;
		}
		for ( k = nk - 1; k >= 0; k-- ) {
			float kw = !Q_stricmp( keys[k], "UP" ) || !Q_stricmp( keys[k], "DOWN" ) || !Q_stricmp( keys[k], "LEFT" ) || !Q_stricmp( keys[k], "RIGHT" )
				? kh * rsXs : RS_TextW( keys[k], RS_FONT_MONO, kh * 0.47f ) + kh * 0.7f * rsXs;
			x -= kw;
			RS_KeyCap( x, base - kh / 2, kh, keys[k], RS_WHITE, a, 0 );
			x -= 2.6f * rsXs;
		}
		x -= 14.0f * rsXs;
	}
}

static void RS_PaintCard( itemDef_t *item, float a, float h ) {
	rectDef_t *r = &item->window.rect;
	qboolean sel = RS_Selected( item );
	const float *acc = item->rsHasColor ? (const float *)item->rsColor : RS_AMBER;
	char label[128], sub[128];
	vec4_t c;

	RS_Label( item, label, sizeof( label ) );
	if ( sel ) {
		RS_Fill( r->x, r->y, r->w, r->h, acc, 0.12f * a );
		RS_Frame( r->x, r->y, r->w, r->h, acc, 0.9f * a );
		RS_Blade( r->x, r->y, 18.0f * rsXs, 1.8f, acc, a, 1.8f );
	} else {
		RS_Fill( r->x, r->y, r->w, r->h, RS_WHITE, 0.05f * h * a );
		RS_Frame( r->x, r->y, r->w, r->h, RS_WHITE, ( 0.22f + 0.3f * h ) * a );
	}
	RS_Color( sel ? acc : RS_WHITE, a * ( sel ? 1.0f : 0.8f + 0.2f * h ), c );
	RS_Text( r->x + 10.0f * rsXs, r->y + r->h * 0.48f, sel ? RS_FONT_DISPB : RS_FONT_DISP, 11.5f, c, label, 0 );
	if ( item->rsSub ) {
		RS_Color( RS_WHITE, 0.5f * a, c );
		RS_Text( r->x + 10.0f * rsXs, r->y + r->h * 0.78f, RS_FONT_TEXT, 6.2f, c, RS_Tr( item->rsSub, sub, sizeof( sub ) ), 0 );
	}
}

static void RS_PaintSegment( itemDef_t *item, float a, float h ) {
	rectDef_t *r = &item->window.rect;
	qboolean sel = RS_Selected( item );
	const float *acc = RS_Accent( item );
	char label[128];
	vec4_t c;
	RS_Label( item, label, sizeof( label ) );
	if ( sel ) {
		RS_Fill( r->x, r->y, r->w, r->h, acc, 0.15f * a );
		RS_Frame( r->x, r->y, r->w, r->h, acc, 0.9f * a );
	} else {
		RS_Fill( r->x, r->y, r->w, r->h, RS_WHITE, 0.05f * h * a );
		RS_Frame( r->x, r->y, r->w, r->h, RS_WHITE, ( 0.2f + 0.3f * h ) * a );
	}
	RS_Color( sel ? acc : RS_WHITE, a * ( sel ? 1.0f : 0.65f + 0.3f * h ), c );
	RS_Text( r->x + r->w / 2, r->y + r->h / 2 + 2.6f, RS_FONT_TEXTB, 7.0f, c, label, 1 );
}

// item em foco do menu (ou o último que esteve)
static itemDef_t *RS_FocusItem( menuDef_t *m ) {
	int i;
	for ( i = 0; i < m->itemCount; i++ ) {
		itemDef_t *it = m->items[i];
		if ( ( it->window.flags & WINDOW_HASFOCUS ) && ( it->window.flags & WINDOW_VISIBLE ) && !( it->window.flags & WINDOW_DECORATION ) ) {
			m->rsLastFocus = it;
			return it;
		}
	}
	if ( m->rsLastFocus && ( m->rsLastFocus->window.flags & WINDOW_VISIBLE ) )
		return m->rsLastFocus;
	return NULL;
}

static void RS_PaintDetail( itemDef_t *item, float a ) {
	rectDef_t *r = &item->window.rect;
	menuDef_t *m = (menuDef_t *)item->parent;
	itemDef_t *f = m ? RS_FocusItem( m ) : NULL;
	char title[128], body[1024], meta[128], tmp[64];
	vec4_t c;
	float y, pad = 12.0f * rsXs;
	size_t n;

	RS_Fill( r->x, r->y, r->w, r->h, RS_INK, 0.72f * a );
	RS_Fill( r->x, r->y, r->w, 0.9f, RS_Accent( item ), 0.9f * a );
	if ( !f || ( !f->descText && !f->text ) ) {
		RS_Color( RS_WHITE, 0.4f * a, c );
		RS_TextWrap( r->x + pad, r->y + 20.0f, r->w - 2 * pad, 11.0f, RS_FONT_TEXT, 7.0f, c,
			RS_Tr( item->rsSub ? item->rsSub : "@RS_DETAIL_EMPTY", body, sizeof( body ) ), 8 );
		return;
	}
	RS_Label( f, title, sizeof( title ) );
	n = strlen( title );
	if ( n && title[n - 1] == ':' )
		title[n - 1] = 0;
	RS_Diamond( r->x + pad + 5.0f * rsXs, r->y + 21.0f, 6.0f, RS_CYAN, a, qtrue );
	RS_Blade( r->x + pad - 2.0f * rsXs, r->y + 20.0f, 14.0f * rsXs, 2.0f, RS_WHITE, a, 2.0f );
	RS_Color( RS_WHITE, a, c );
	{
		int tl = RS_TextWrap( r->x + pad + 17.0f * rsXs, r->y + 26.0f, r->w - 2 * pad - 17.0f * rsXs, 13.0f,
			RS_FONT_DISPB, 12.0f, c, title, 2 );
		y = r->y + 46.0f + ( tl > 1 ? 13.0f : 0 );
	}
	if ( f->descText ) {
		RS_Color( RS_WHITE, 0.75f * a, c );
		y += 11.0f * RS_TextWrap( r->x + pad, y, r->w - 2 * pad, 11.0f, RS_FONT_TEXT, 7.1f, c,
			RS_Tr( f->descText, body, sizeof( body ) ), 9 );
	}
	y += 10.0f;
	// linhas de informação
	if ( f->type == ITEM_TYPE_BIND && f->cvar ) {
		int k1, k2;
		char kn[64];
		RS_GetBindKeys( f->cvar, &k1, &k2 );
		kn[0] = 0;
		if ( k1 >= 0 ) DC->keynumToStringBuf( k1, kn, sizeof( kn ) );
		if ( k2 >= 0 ) {
			char k2n[32];
			DC->keynumToStringBuf( k2, k2n, sizeof( k2n ) );
			Q_strcat( kn, sizeof( kn ), " / " );
			Q_strcat( kn, sizeof( kn ), k2n );
		}
		trap->SE_GetStringTextString( "RS_KEYS", tmp, sizeof( tmp ) );
		RS_Color( RS_WHITE, 0.45f * a, c );
		RS_Text( r->x + pad, y, RS_FONT_TEXT, 6.8f, c, tmp, 0 );
		RS_Color( RS_WHITE, 0.9f * a, c );
		RS_Text( r->x + pad + 54.0f * rsXs, y, RS_FONT_MONO, 6.6f, c, kn[0] ? kn : "-", 0 );
		y += 15.0f;
	}
	if ( f->cvar && f->type != ITEM_TYPE_BUTTON && Q_stricmp( f->cvar, "ui_rsDisplay" ) && Q_stricmp( f->cvar, "ui_rsRes" ) ) {
		trap->SE_GetStringTextString( "RS_CONSOLE", tmp, sizeof( tmp ) );
		RS_Color( RS_WHITE, 0.45f * a, c );
		RS_Text( r->x + pad, y, RS_FONT_TEXT, 6.8f, c, tmp, 0 );
		Q_strncpyz( meta, f->cvar, sizeof( meta ) );
		RS_Color( RS_CYAN, 0.9f * a, c );
		RS_TextFit( r->x + pad + 54.0f * rsXs, y, RS_FONT_MONO, 6.6f, c, meta, 0, r->w - 2 * pad - 54.0f * rsXs );
	}
}

static void RS_PaintCaption( itemDef_t *item, float a ) {
	rectDef_t *r = &item->window.rect;
	menuDef_t *m = (menuDef_t *)item->parent;
	itemDef_t *f = m ? RS_FocusItem( m ) : NULL;
	char body[512];
	vec4_t c;
	if ( !f || !f->descText )
		return;
	RS_Color( RS_WHITE, 0.55f * a, c );
	RS_TextWrap( r->x, r->y + 8.0f, r->w, 11.0f, RS_FONT_TEXT, 7.4f, c, RS_Tr( f->descText, body, sizeof( body ) ), 3 );
}

static void RS_PaintKV( itemDef_t *item, float a ) {
	rectDef_t *r = &item->window.rect;
	char label[128], val[256];
	const char *v = NULL;
	vec4_t c;
	float base = r->y + r->h * 0.62f;

	RS_Label( item, label, sizeof( label ) );
	if ( item->type == ITEM_TYPE_MULTI && item->typeData.multi && item->cvar ) {
		char raw[64];
		DC->getCVarString( item->cvar, raw, sizeof( raw ) );
		v = raw[0] ? RS_Tr( Item_Multi_Setting( item ), val, sizeof( val ) ) : "-";
	} else if ( item->cvar ) {
		DC->getCVarString( item->cvar, val, sizeof( val ) );
		if ( !val[0] )
			Q_strncpyz( val, "-", sizeof( val ) );
		else if ( item->rsUnit ) {
			Q_strcat( val, sizeof( val ), " " );
			Q_strcat( val, sizeof( val ), item->rsUnit );
		}
		v = val;
	}
	RS_Color( RS_WHITE, 0.5f * a, c );
	RS_Text( r->x, base, RS_FONT_TEXT, 7.6f, c, label, 0 );
	RS_Color( item->rsHasColor ? (const float *)item->rsColor : RS_WHITE, 0.95f * a, c );
	RS_TextFit( r->x + r->w, base, RS_FONT_TEXTB, 7.6f, c, v ? v : "-", 2, r->w * 0.55f );
	RS_HLine( r->x, r->y + r->h - 1.0f, r->w, RS_WHITE, 0.07f * a );
}

static const float *RS_CardHover( float a ) {
	static vec4_t c;
	RS_Color( RS_CYAN, 0.12f * a, c );
	return c;
}
static void RS_PaintPlayerCard( itemDef_t *item, float a ) {
	rectDef_t *r = &item->window.rect;
	char name[64], clean[64], model[64], line[128], ini[2];
	vec4_t c;
	float cx = r->x + 14.0f * rsXs, cy = r->y + r->h / 2;
	char *slash;

	DC->getCVarString( "name", name, sizeof( name ) );
	Q_strncpyz( clean, name, sizeof( clean ) );
	Q_StripColor( clean );
	DC->getCVarString( "model", model, sizeof( model ) );
	slash = strchr( model, '/' );
	if ( slash ) *slash = 0;
	if ( model[0] ) model[0] = toupper( (unsigned char)model[0] );
	ini[0] = clean[0] ? toupper( (unsigned char)clean[0] ) : '?';
	ini[1] = 0;
	if ( !( item->window.flags & WINDOW_DECORATION ) )	// 1.3.1: no menu principal, o cartão abre o Perfil
		DC->fillRect( r->x - 6.0f * rsXs, r->y - 3.0f, r->w + 6.0f * rsXs, r->h + 6.0f, RS_CardHover( RS_Hover( item ) * a ) );
	RS_Diamond( cx, cy, 14.0f, RS_WHITE, 0.12f * a, qfalse );
	RS_Diamond( cx, cy, 14.0f, RS_CYAN, 0.9f * a, qtrue );
	RS_Color( RS_WHITE, a, c );
	RS_Text( cx, cy + 5.0f, RS_FONT_DISPB, 13.0f, c, ini, 1 );
	RS_TextFit( r->x + 34.0f * rsXs, cy - 1.0f, RS_FONT_DISPB, 10.0f, c, name, 0, r->w - 36.0f * rsXs );
	RS_Color( RS_WHITE, 0.5f * a, c );
	Com_sprintf( line, sizeof( line ), "%s", model );
	RS_TextFit( r->x + 34.0f * rsXs, cy + 10.0f, RS_FONT_TEXT, 6.6f, c, line, 0, r->w - 36.0f * rsXs );
}

static void RS_PaintServerInfo( itemDef_t *item, float a ) {
	static const char *gt[] = { "FFA", "Holocron FFA", "Jedi Master", "Duel", "Power Duel", "Single Player", "Team FFA", "Siege", "CTF", "CTY" };
	rectDef_t *r = &item->window.rect;
	char info[MAX_INFO_STRING], sys[BIG_INFO_STRING], line[256], lab[64], host[128], map[64];
	int g;
	vec4_t c;
	float y = r->y;

	trap->GetConfigString( CS_SERVERINFO, info, sizeof( info ) );
	trap->GetConfigString( CS_SYSTEMINFO, sys, sizeof( sys ) );
	Q_strncpyz( host, Info_ValueForKey( info, "sv_hostname" ), sizeof( host ) );
	Q_strncpyz( map, Info_ValueForKey( info, "mapname" ), sizeof( map ) );
	g = atoi( Info_ValueForKey( info, "g_gametype" ) );
	RS_Color( RS_WHITE, a, c );
	RS_TextFit( r->x, y + 14.0f, RS_FONT_DISPB, 14.0f, c, host[0] ? host : "Jedi Academy", 0, r->w );
	Com_sprintf( line, sizeof( line ), "%s  \xb7  %s", map, ( g >= 0 && g < (int)ARRAY_LEN( gt ) ) ? gt[g] : "?" );
	RS_Color( RS_WHITE, 0.5f * a, c );
	RS_Text( r->x, y + 27.0f, RS_FONT_TEXT, 7.2f, c, line, 0 );
	RS_HLine( r->x, y + 36.0f, r->w, RS_WHITE, 0.14f * a );
	y += 50.0f;
	{
		static const char *rows[][3] = {
			{ "RS_SI_PERFECT", "rs_pbWindow", "ms" },
			{ "RS_SI_NORMAL", "rs_blockNormalMax", "ms" },
			{ "RS_SI_DECAY", "rs_postureDecay", "/ s" },
			{ "RS_SI_BREAK", "rs_breakTime", "ms" },
		};
		int i;
		const char *en = Info_ValueForKey( sys, "rs_enable" );
		trap->SE_GetStringTextString( "RS_SI_RULES", lab, sizeof( lab ) );
		RS_Upper( lab );
		RS_Color( RS_WHITE, 0.75f * a, c );
		RS_Text( r->x, y, RS_FONT_CAPS, 7.2f, c, lab, 0 );
		RS_HLine( r->x + RS_TextW( lab, RS_FONT_CAPS, 7.2f ) + 8.0f * rsXs, y - 2.6f, r->w - RS_TextW( lab, RS_FONT_CAPS, 7.2f ) - 8.0f * rsXs, RS_WHITE, 0.14f * a );
		y += 18.0f;
		if ( !en[0] || !atoi( en ) ) {
			trap->SE_GetStringTextString( "RS_SI_OFF", line, sizeof( line ) );
			RS_Color( RS_AMBER, 0.9f * a, c );
			RS_Text( r->x, y, RS_FONT_TEXT, 7.4f, c, line, 0 );
			return;
		}
		for ( i = 0; i < (int)ARRAY_LEN( rows ); i++ ) {
			const char *v = Info_ValueForKey( sys, rows[i][1] );
			trap->SE_GetStringTextString( rows[i][0], lab, sizeof( lab ) );
			RS_Color( RS_WHITE, 0.5f * a, c );
			RS_Text( r->x, y, RS_FONT_TEXT, 7.4f, c, lab, 0 );
			Com_sprintf( line, sizeof( line ), "%s %s", v[0] ? v : "-", rows[i][2] );
			RS_Color( RS_WHITE, 0.95f * a, c );
			RS_Text( r->x + r->w, y, RS_FONT_MONO, 7.0f, c, line, 2 );
			y += 17.0f;
		}
	}
}

static void RS_PaintTitle( itemDef_t *item, float a ) {
	rectDef_t *r = &item->window.rect;
	char back[64], title[128], sub[128];
	vec4_t c;
	float kw, x;
	RS_Tr( item->rsSub ? item->rsSub : "@RS_BACK", back, sizeof( back ) );
	RS_Label( item, title, sizeof( title ) );
	kw = RS_KeyCap( r->x, r->y + 4.0f, 13.0f, "Esc", RS_WHITE, a, 0 );
	RS_Color( RS_WHITE, 0.55f * a, c );
	x = r->x + kw + 5.0f * rsXs;
	x += RS_Text( x, r->y + 13.0f, RS_FONT_TEXT, 7.2f, c, back, 0 ) + 18.0f * rsXs;
	RS_Color( RS_WHITE, a, c );
	x += RS_Text( x, r->y + 16.0f, RS_FONT_DISPB, 20.0f, c, title, 0 ) + 10.0f * rsXs;
	if ( item->descText ) {
		RS_Color( RS_WHITE, 0.45f * a, c );
		RS_Text( x, r->y + 15.0f, RS_FONT_TEXT, 7.6f, c, RS_Tr( item->descText, sub, sizeof( sub ) ), 0 );
	}
}

// ---------------------------------------------------------------------------
// listas, cabeçalhos de coluna e o cartão do servidor (navegador de servidores)
// ---------------------------------------------------------------------------
extern int Item_ListBox_ThumbDrawPosition( itemDef_t *item );
extern int Item_ListBox_ThumbPosition( itemDef_t *item );
extern void Item_RunScript( itemDef_t *item, const char *s );

static qboolean RS_IsNumber( const char *s ) {
	if ( !s || !*s )
		return qfalse;
	for ( ; *s; s++ ) {
		if ( !( isdigit( (unsigned char)*s ) || *s == ' ' || *s == '(' || *s == ')' || *s == '/' || *s == '.' ) )
			return qfalse;
	}
	return qtrue;
}

// mesma geometria e mesma contagem (endPos/drawPadding) do Item_ListBox_Paint vertical, para o
// mouse e as teclas continuarem acertando as linhas
static void RS_PaintList( itemDef_t *item, float a ) {
	listBoxDef_t *lp = item->typeData.listbox;
	rectDef_t *r = &item->window.rect;
	float eh, sizeH, sbX, rowW, em;
	int count, i, j;
	vec4_t c;

	if ( !lp )
		return;
	count = DC->feederCount( item->special );
	if ( lp->startPos > ( count ? count - 1 : count ) )
		lp->startPos = 0;
	if ( item->cursorPos > ( count ? count - 1 : count ) ) {
		item->cursorPos = count ? count - 1 : count;
		DC->feederSelection( item->special, item->cursorPos, NULL );
	}
	eh = lp->elementHeight;
	sbX = r->x + r->w - SCROLLBAR_SIZE - 1;
	rowW = r->w - SCROLLBAR_SIZE - 3;
	em = RS_MIN( 8.0f, eh * 0.5f );

	RS_Fill( r->x, r->y, r->w, r->h, RS_INK, 0.55f * a );
	RS_Frame( r->x, r->y, r->w, r->h, RS_WHITE, 0.07f * a );

	lp->endPos = lp->startPos;
	sizeH = r->h - 2;
	for ( i = lp->startPos; i < count; i++ ) {
		float top = r->y + 2 + ( i - lp->startPos ) * eh, base = top + eh * 0.5f + em * 0.36f;
		qboolean sel = ( i == item->cursorPos ) ? qtrue : qfalse;
		qboolean hov = ( ( item->window.flags & WINDOW_MOUSEOVER ) && i == lp->cursorPos
			&& !( item->window.flags & ( WINDOW_LB_LEFTARROW | WINDOW_LB_RIGHTARROW | WINDOW_LB_THUMB | WINDOW_LB_PGUP | WINDOW_LB_PGDN ) ) ) ? qtrue : qfalse;

		if ( ( i - lp->startPos ) & 1 )
			RS_Fill( r->x + 1, top, rowW, eh, RS_WHITE, 0.022f * a );
		if ( hov && !sel )
			RS_Fill( r->x + 1, top, rowW, eh, RS_WHITE, 0.06f * a );
		if ( sel ) {
			RS_Fill( r->x + 1, top, rowW, eh, RS_CYAN, 0.15f * a );
			RS_Fill( r->x + 1, top, 1.4f * rsXs, eh, RS_CYAN, a );
		}
		RS_Color( RS_WHITE, a * ( sel ? 1.0f : 0.82f ), c );

		if ( lp->numColumns > 0 ) {
			for ( j = 0; j < lp->numColumns; j++ ) {
				qhandle_t im1, im2, im3;
				char tmp[MAX_STRING_CHARS];
				const char *text = DC->feederItemText( item->special, i, j, &im1, &im2, &im3 );
				float cx = r->x + 4 + lp->columnInfo[j].pos + 6.0f * rsXs;
				float next = ( j < lp->numColumns - 1 ) ? r->x + 4 + lp->columnInfo[j + 1].pos : r->x + rowW;
				float maxW = next - cx - 6.0f * rsXs, icons = 0;
				qhandle_t ims[3];
				int k;

				ims[0] = im3; ims[1] = im2; ims[2] = im1;
				for ( k = 0; k < 3; k++ ) {	// ícones do jogo (senha, só sabre, Força) no fim da coluna
					if ( ims[k] >= 0 ) {
						float isz = eh * 0.62f;
						icons += isz * rsXs + 2.0f * rsXs;
						RS_Pic( next - icons - 4.0f * rsXs, top + ( eh - isz ) * 0.5f, isz * rsXs, isz, RS_WHITE, 0.85f * a, ims[k], 0, 0, 1, 1 );
					}
				}
				if ( !text )
					continue;
				if ( text[0] == '@' ) {
					trap->SE_GetStringTextString( text + 1, tmp, sizeof( tmp ) );
					text = tmp;
				}
				RS_TextFit( cx, base, RS_IsNumber( text ) ? RS_FONT_MONO : ( j == 0 && sel ? RS_FONT_TEXTB : RS_FONT_TEXT ),
					RS_IsNumber( text ) ? em * 0.88f : em, c, text, 0, maxW - icons );
			}
		} else {
			qhandle_t im1, im2, im3;
			const char *text = DC->feederItemText( item->special, i, 0, &im1, &im2, &im3 );
			if ( text )
				RS_TextFit( r->x + 10.0f * rsXs, base, sel ? RS_FONT_TEXTB : RS_FONT_TEXT, em, c, text, 0, rowW - 14.0f * rsXs );
		}

		sizeH -= eh;
		if ( sizeH < eh ) {
			lp->drawPadding = eh - sizeH;
			break;
		}
		lp->endPos++;
	}

	if ( !count && item->rsSub ) {
		char buf[256];
		RS_Color( RS_WHITE, 0.45f * a, c );
		RS_Text( r->x + r->w / 2, r->y + r->h / 2, RS_FONT_TEXT, 8.0f, c, RS_Tr( item->rsSub, buf, sizeof( buf ) ), 1 );
	}

	// barra de rolagem fina no lugar da original (as áreas de clique continuam as mesmas)
	if ( !lp->scrollhidden && count > 0 && lp->endPos - lp->startPos + 1 < count ) {
		float cxs = sbX + SCROLLBAR_SIZE * 0.5f, thumb = Item_ListBox_ThumbDrawPosition( item );
		float lo = r->y + SCROLLBAR_SIZE, hi = r->y + r->h - SCROLLBAR_SIZE * 2;
		if ( thumb < lo ) thumb = lo;
		if ( thumb > hi ) thumb = hi;
		RS_VLine( cxs, lo, r->h - SCROLLBAR_SIZE * 2, RS_WHITE, 0.14f * a );
		RS_Fill( cxs - 1.2f * rsXs, thumb, 2.4f * rsXs, SCROLLBAR_SIZE, RS_CYAN, 0.9f * a );
		RS_Arrow( cxs, r->y + SCROLLBAR_SIZE * 0.5f, 2.4f, 3, RS_WHITE, 0.5f * a );
		RS_Arrow( cxs, r->y + r->h - SCROLLBAR_SIZE * 0.5f, 2.4f, 2, RS_WHITE, 0.5f * a );
	}
}

static void RS_PaintColHead( itemDef_t *item, float a, float h ) {
	rectDef_t *r = &item->window.rect;
	char label[128];
	qboolean desc;
	qboolean sel = ( item->rsSelValue && UI_RsServerSort( &desc ) == atoi( item->rsSelValue ) ) ? qtrue : qfalse;
	vec4_t c;
	float w, base = r->y + r->h * 0.5f + 2.6f;

	RS_Label( item, label, sizeof( label ) );
	RS_Upper( label );
	RS_Color( sel ? RS_CYAN : RS_WHITE, a * ( sel ? 1.0f : 0.5f + 0.4f * h ), c );
	w = RS_Text( r->x + 10.0f * rsXs, base, RS_FONT_CAPS, 6.6f, c, label, 0 );
	if ( sel )
		RS_Arrow( r->x + 10.0f * rsXs + w + 6.0f * rsXs, r->y + r->h * 0.5f, 2.2f, desc ? 2 : 3, RS_CYAN, a );
	if ( h > 0.01f )
		RS_HLine( r->x + 10.0f * rsXs, r->y + r->h - 2.0f, w, RS_WHITE, 0.4f * h * a );
}

// foto cobrindo um retângulo sem distorcer
static void RS_PicCover( float x, float y, float w, float h, qhandle_t sh, float imgAspect, const vec4_t col, float a ) {
	float boxA = ( w * rsSx ) / ( h * rsSy ), s0 = 0, t0 = 0, s1 = 1, t1 = 1;
	if ( boxA > imgAspect ) {
		float vis = imgAspect / boxA;
		t0 = ( 1 - vis ) * 0.5f;
		t1 = t0 + vis;
	} else {
		float vis = boxA / imgAspect;
		s0 = ( 1 - vis ) * 0.5f;
		s1 = s0 + vis;
	}
	RS_Pic( x, y, w, h, col, a, sh, s0, t0, s1, t1 );
}

static float RS_Badge( float x, float y, const char *text, const vec4_t col, float a ) {
	char up[128];
	float w;
	vec4_t c;
	Q_strncpyz( up, text, sizeof( up ) );
	RS_Upper( up );
	w = RS_TextW( up, RS_FONT_CAPS, 6.0f ) + 10.0f * rsXs;
	RS_Fill( x, y, w, 12.0f, col, 0.14f * a );
	RS_Frame( x, y, w, 12.0f, col, 0.55f * a );
	RS_Color( col, a, c );
	RS_Text( x + 5.0f * rsXs, y + 8.4f, RS_FONT_CAPS, 6.0f, c, up, 0 );
	return w;
}

static void RS_PaintBrowserInfo( itemDef_t *item, float a ) {
	rectDef_t *r = &item->window.rect;
	char info[MAX_STRING_CHARS], buf[256], lbl[64];
	qhandle_t shot = 0;
	vec4_t c;
	float x = r->x + 10.0f * rsXs, w = r->w - 20.0f * rsXs, y, ph, bx;
	int gt, wdis, fdis, i;
	qboolean saberOnly = qtrue;

	RS_Fill( r->x, r->y, r->w, r->h, RS_INK, 0.62f * a );
	RS_Fill( r->x, r->y, r->w, 1.4f, RS_CYAN, 0.8f * a );
	if ( !UI_RsCurrentServer( info, sizeof( info ), &shot ) ) {
		RS_Color( RS_WHITE, 0.45f * a, c );
		RS_TextWrap( x, r->y + r->h * 0.45f, w, 11.0f, RS_FONT_TEXT, 8.0f, c, RS_Tr( item->rsSub ? item->rsSub : "@RS_SB_PICK", buf, sizeof( buf ) ), 3 );
		return;
	}
	// foto do mapa (16:9 dentro do cartão)
	ph = ( r->w * rsSx ) / rsSy * 9.0f / 16.0f;
	if ( shot )
		RS_PicCover( r->x, r->y + 1.4f, r->w, ph, shot, 4.0f / 3.0f, RS_WHITE, a );
	else
		RS_Fill( r->x, r->y + 1.4f, r->w, ph, RS_DEEP, a );
	RS_Pic( r->x, r->y + 1.4f + ph * 0.45f, r->w, ph * 0.55f, RS_INK, 0.9f * a, rsSh.gradV, 0, 0, 1, 1 );
	RS_Color( RS_WHITE, 0.7f * a, c );
	RS_Text( x, r->y + ph - 4.0f, RS_FONT_MONO, 6.6f, c, Info_ValueForKey( info, "mapname" ), 0 );

	// nome do servidor (duas linhas)
	y = r->y + ph + 16.0f;
	Q_strncpyz( buf, Info_ValueForKey( info, "hostname" ), sizeof( buf ) );
	RS_Color( RS_WHITE, a, c );
	RS_TextWrap( x, y, w, 12.0f, RS_FONT_TEXTB, 9.0f, c, buf, 2 );
	y += 30.0f;

	// jogadores, modo, ping
	gt = atoi( Info_ValueForKey( info, "gametype" ) );
	{
		const char *keys[3], *vals[3];
		char v0[32], v1[64], v2[32], k0[64], k1[64], k2[64];
		Com_sprintf( v0, sizeof( v0 ), "%s / %s", Info_ValueForKey( info, "clients" ), Info_ValueForKey( info, "sv_maxclients" ) );
		RS_GametypeName( gt, v1, sizeof( v1 ) );
		Com_sprintf( v2, sizeof( v2 ), "%s ms", Info_ValueForKey( info, "ping" ) );
		keys[0] = RS_Str( "RS_SB_PLAYERS", k0, sizeof( k0 ) ); vals[0] = v0;
		keys[1] = RS_Str( "RS_SB_MODE", k1, sizeof( k1 ) ); vals[1] = v1;
		keys[2] = RS_Str( "RS_SB_PING", k2, sizeof( k2 ) ); vals[2] = v2;
		for ( i = 0; i < 3; i++ ) {
			Q_strncpyz( lbl, keys[i], sizeof( lbl ) );
			RS_Upper( lbl );
			RS_Color( RS_WHITE, 0.5f * a, c );
			RS_Text( x, y, RS_FONT_CAPS, 6.4f, c, lbl, 0 );
			RS_Color( RS_WHITE, 0.95f * a, c );
			RS_TextFit( x + w, y, i == 1 ? RS_FONT_TEXTB : RS_FONT_MONO, i == 1 ? 7.8f : 7.0f, c, vals[i], 2, w * 0.6f );
			RS_HLine( x, y + 5.0f, w, RS_WHITE, 0.08f * a );
			y += 15.0f;
		}
	}

	// selos: senha, só sabre, Força
	y += 2.0f;
	bx = x;
	wdis = atoi( Info_ValueForKey( info, "wdisable" ) );
	fdis = atoi( Info_ValueForKey( info, "fdisable" ) );
	for ( i = 0; i < WP_NUM_WEAPONS; i++ ) {
		if ( !( wdis & ( 1 << i ) ) && i != WP_SABER && i != WP_NONE )
			saberOnly = qfalse;
	}
	if ( atoi( Info_ValueForKey( info, "needpass" ) ) )
		bx += 4.0f * rsXs + RS_Badge( bx, y, RS_Str( "RS_SB_PASSWORD", buf, sizeof( buf ) ), RS_AMBER, a );
	if ( gt != GT_JEDIMASTER && saberOnly )
		bx += 4.0f * rsXs + RS_Badge( bx, y, RS_Str( "RS_LD_SABERONLY", buf, sizeof( buf ) ), RS_CYAN, a );
	if ( gt != GT_JEDIMASTER && fdis ) {
		if ( bx > x + w * 0.6f ) {
			bx = x;
			y += 16.0f;
		}
		bx += 4.0f * rsXs + RS_Badge( bx, y, RS_Str( UI_RsForceDisabledAll( fdis ) ? "RS_LD_NOFORCE" : "RS_SB_FORCELIM", buf, sizeof( buf ) ), RS_RED, a );
	}

	// endereço
	RS_Color( RS_WHITE, 0.4f * a, c );
	RS_Text( x, r->y + r->h - 8.0f, RS_FONT_MONO, 6.4f, c, Info_ValueForKey( info, "addr" ), 0 );
}

static void RS_PaintStatus( itemDef_t *item, float a ) {
	rectDef_t *r = &item->window.rect;
	char date[64], buf[256], fmt[128];
	int shown, total;
	vec4_t c;
	float x = r->x, base = r->y + r->h * 0.5f + 3.0f;

	if ( UI_RsServerRefresh( &shown, &total, date, sizeof( date ) ) ) {
		float p = 0.5f + 0.5f * sinf( DC->realTime / 180.0f );
		RS_Diamond( x + 3.0f * rsXs, r->y + r->h * 0.5f, 3.0f, RS_CYAN, a * ( 0.4f + 0.6f * p ), qfalse );
		Com_sprintf( buf, sizeof( buf ), RS_Str( "RS_SB_REFRESHING", fmt, sizeof( fmt ) ), total );
		RS_Color( RS_CYAN, a, c );
	} else {
		RS_Diamond( x + 3.0f * rsXs, r->y + r->h * 0.5f, 3.0f, RS_WHITE, 0.4f * a, qtrue );
		Com_sprintf( buf, sizeof( buf ), RS_Str( "RS_SB_COUNT", fmt, sizeof( fmt ) ), shown, total );
		if ( date[0] ) {
			Q_strcat( buf, sizeof( buf ), "  \xb7  " );
			Q_strcat( buf, sizeof( buf ), date );
		}
		RS_Color( RS_WHITE, 0.6f * a, c );
	}
	RS_TextFit( x + 11.0f * rsXs, base, RS_FONT_TEXT, 7.6f, c, buf, 0, r->w - 12.0f * rsXs );
}

// ---------------------------------------------------------------------------
// grade de imagens, cores de lâmina, cartão do mapa, opções de painel (etapa 2)
// ---------------------------------------------------------------------------

/*
Grade de imagens. O desenho, o mouse, o teclado e a rolagem saem todos de RS_Grid:
no jogo base cada um faz a sua conta, e bastava a largura da barra de rolagem para o
desenho ter uma coluna a mais que o mouse. A partir da segunda linha, o quadro aceso
não era o que estava debaixo do cursor.
*/
#define RS_GRID_BAR		10.0f	// faixa da barra de rolagem (medida do desenho de 854)

typedef struct rsGrid_s {
	int			count, cols, rows;
	int			first, maxFirst;	// primeiro item à vista; sempre começo de linha na vertical
	float		x, y, ew, eh;		// canto da primeira célula e tamanho da célula
	qboolean	horiz, scroll;
} rsGrid_t;

static qboolean RS_Grid( itemDef_t *item, rsGrid_t *g ) {
	listBoxDef_t *lp = item->typeData.listbox;
	rectDef_t *r = &item->window.rect;
	float w = r->w - 2;

	if ( item->rsStyle != RSS_IMAGELIST || item->type != ITEM_TYPE_LISTBOX || !lp || lp->elementWidth <= 0 || lp->elementHeight <= 0 )
		return qfalse;
	memset( g, 0, sizeof( *g ) );
	g->count = DC->feederCount( item->special );
	g->horiz = ( item->window.flags & WINDOW_HORIZONTAL ) ? qtrue : qfalse;
	g->x = r->x + 1;
	g->y = r->y + 1;
	g->ew = lp->elementWidth;
	g->eh = lp->elementHeight;
	g->cols = RS_MAX( 1, (int)( w / g->ew + 0.01f ) );
	g->rows = g->horiz ? 1 : RS_MAX( 1, (int)( ( r->h - 2 ) / g->eh + 0.01f ) );
	g->scroll = ( g->count > g->cols * g->rows ) ? qtrue : qfalse;
	if ( g->horiz ) {
		g->maxFirst = RS_MAX( 0, g->count - g->cols );
	} else {
		if ( g->scroll ) {	// as células dividem a largura que sobra ao lado da barra
			w -= RS_GRID_BAR * rsXs;
			g->cols = RS_MAX( 1, (int)( w / g->ew + 0.2f ) );
			g->ew = w / g->cols;
		}
		g->maxFirst = RS_MAX( 0, ( g->count + g->cols - 1 ) / g->cols - g->rows ) * g->cols;
	}
	g->first = RS_MAX( 0, RS_MIN( lp->startPos, g->maxFirst ) );
	if ( !g->horiz )
		g->first -= g->first % g->cols;
	return qtrue;
}

// item debaixo do ponto, ou -1 (barra de rolagem, sobra da lista, espaço depois do último)
static int RS_GridHit( const rsGrid_t *g, float x, float y ) {
	int col, row, i;

	if ( x < g->x || y < g->y )
		return -1;
	col = (int)( ( x - g->x ) / g->ew );
	row = (int)( ( y - g->y ) / g->eh );
	if ( col >= g->cols || row >= g->rows )
		return -1;
	i = g->first + row * g->cols + col;
	return i < g->count ? i : -1;
}

static void RS_GridSelect( itemDef_t *item, int i, itemDef_t *clicked ) {
	int prev = item->cursorPos;

	item->cursorPos = item->typeData.listbox->cursorPos = i;
	if ( !DC->feederSelection( item->special, i, clicked ) && clicked )
		item->cursorPos = item->typeData.listbox->cursorPos = prev;
}

qboolean RS_UI_GridMax( itemDef_t *item, int *max ) {
	rsGrid_t g;

	if ( !RS_Grid( item, &g ) )
		return qfalse;
	*max = g.maxFirst;
	return qtrue;
}

// a barra só existe quando há o que rolar; fora dela, tudo é célula
qboolean RS_UI_GridOver( itemDef_t *item, float x, float y, int *flags ) {
	rectDef_t *r = &item->window.rect;
	rsGrid_t g;
	float pos, thumb;

	if ( !RS_Grid( item, &g ) )
		return qfalse;
	*flags = 0;
	if ( !g.scroll || x < r->x || x > r->x + r->w || y < r->y || y > r->y + r->h )
		return qtrue;
	if ( g.horiz ? ( y < g.y + g.eh ) : ( x < g.x + g.cols * g.ew ) )
		return qtrue;
	pos = g.horiz ? x : y;
	thumb = Item_ListBox_ThumbPosition( item );
	*flags = pos < thumb ? WINDOW_LB_PGUP : ( pos > thumb + SCROLLBAR_SIZE ? WINDOW_LB_PGDN : WINDOW_LB_THUMB );
	return qtrue;
}

qboolean RS_UI_GridMouse( itemDef_t *item, float x, float y ) {
	rsGrid_t g;
	int i;

	if ( !RS_Grid( item, &g ) )
		return qfalse;
	i = RS_GridHit( &g, x, y );
	if ( i >= 0 )
		item->typeData.listbox->cursorPos = i;
	return qtrue;
}

// devolve qfalse se o item não é uma grade; *used diz se a tecla foi aproveitada
qboolean RS_UI_GridKey( itemDef_t *item, int key, int *lastClick, qboolean *used ) {
	listBoxDef_t *lp = item->typeData.listbox;
	rsGrid_t g;
	int cur, to, step, page;

	if ( !RS_Grid( item, &g ) )
		return qfalse;
	*used = qfalse;
	step = g.horiz ? 1 : g.cols;
	page = g.cols * g.rows;
	lp->startPos = g.first;
	cur = UI_RsFeederCurrent( (int)item->special );
	if ( cur < 0 )
		cur = item->cursorPos;
	to = cur;

	switch ( key ) {
	case A_MWHEELUP:
	case A_MWHEELDOWN:
		lp->startPos = RS_MAX( 0, RS_MIN( g.maxFirst, g.first + ( key == A_MWHEELUP ? -step : step ) ) );
		*used = ( lp->startPos != g.first ) ? qtrue : qfalse;
		return qtrue;
	case A_MOUSE1:
	case A_MOUSE2:
		*used = qtrue;
		if ( item->window.flags & ( WINDOW_LB_PGUP | WINDOW_LB_PGDN ) ) {
			lp->startPos = RS_MAX( 0, RS_MIN( g.maxFirst, g.first + ( ( item->window.flags & WINDOW_LB_PGUP ) ? -page : page ) ) );
			return qtrue;
		}
		if ( item->window.flags & WINDOW_LB_THUMB )
			return qtrue;
		to = RS_GridHit( &g, DC->cursorx, DC->cursory );
		if ( to < 0 )
			return qtrue;	// fora das células: não escolhe nada
		if ( DC->realTime < *lastClick && lp->doubleClick )
			Item_RunScript( item, lp->doubleClick );
		*lastClick = DC->realTime + DOUBLE_CLICK_DELAY;
		RS_GridSelect( item, to, item );
		return qtrue;
	case A_CURSOR_LEFT:		case A_KP_4:	to = cur - 1; break;
	case A_CURSOR_RIGHT:	case A_KP_6:	to = cur + 1; break;
	case A_CURSOR_UP:		case A_KP_8:	if ( g.horiz ) return qtrue; to = cur - g.cols; break;
	case A_CURSOR_DOWN:		case A_KP_2:	if ( g.horiz ) return qtrue; to = cur + g.cols; break;
	case A_HOME:			case A_KP_7:	to = 0; break;
	case A_END:				case A_KP_1:	to = g.count - 1; break;
	case A_PAGE_UP:			case A_KP_9:	to = RS_MAX( 0, cur - page ); break;
	case A_PAGE_DOWN:		case A_KP_3:	to = RS_MIN( g.count - 1, cur + page ); break;
	default:
		return qtrue;
	}
	if ( to < 0 || to >= g.count )
		return qtrue;	// na borda, a tecla segue para o próximo item do menu
	*used = qtrue;
	if ( to < g.first )
		lp->startPos = g.horiz ? to : to - to % g.cols;
	else if ( to >= g.first + page )
		lp->startPos = g.horiz ? to - g.cols + 1 : ( to / g.cols - g.rows + 1 ) * g.cols;
	RS_GridSelect( item, to, NULL );
	return qtrue;
}

static void RS_PaintImageList( itemDef_t *item, float a ) {
	listBoxDef_t *lp = item->typeData.listbox;
	rectDef_t *r = &item->window.rect;
	rsGrid_t g;
	int n, i, cur, hot;
	float pad = 1.5f, picW;
	vec4_t tint = { 1, 1, 1, 1 };
	const char *label;
	const vec4_t nameCol = { RS_WHITE[0], RS_WHITE[1], RS_WHITE[2], 0.9f * a };

	if ( !RS_Grid( item, &g ) )
		return;
	lp->startPos = g.first;
	lp->endPos = RS_MIN( g.count, g.first + g.cols * g.rows );
	lp->drawPadding = 0;
	if ( item->cursorPos > ( g.count ? g.count - 1 : g.count ) ) {
		item->cursorPos = g.count ? g.count - 1 : g.count;
		DC->feederSelection( item->special, item->cursorPos, NULL );
	}
	if ( item->window.flags & WINDOW_PLAYERCOLOR ) {
		tint[0] = DC->getCVarValue( "ui_char_color_red" ) / 255.0f;
		tint[1] = DC->getCVarValue( "ui_char_color_green" ) / 255.0f;
		tint[2] = DC->getCVarValue( "ui_char_color_blue" ) / 255.0f;
	}
	cur = UI_RsFeederCurrent( (int)item->special );	// 1.1.1: marca o que está em uso, não o primeiro da lista
	if ( cur == -2 )
		cur = item->cursorPos;
	if ( item->special == FEEDER_RS_CROSSHAIRS && DC->getCVarValue( "rs_crosshairColor" ) ) {	// miras na cor escolhida
		tint[0] = DC->getCVarValue( "rs_crosshairR" ) / 255.0f;
		tint[1] = DC->getCVarValue( "rs_crosshairG" ) / 255.0f;
		tint[2] = DC->getCVarValue( "rs_crosshairB" ) / 255.0f;
	}
	RS_Fill( r->x, r->y, r->w, r->h, RS_INK, 0.45f * a );
	hot = ( item->window.flags & WINDOW_MOUSEOVER ) ? RS_GridHit( &g, DC->cursorx, DC->cursory ) : -1;
	picW = RS_MIN( g.ew, lp->elementWidth ) - ( 2 * pad + 2 ) * rsXs;	// a imagem não estica com a célula

	for ( n = 0; n < g.cols * g.rows && ( i = g.first + n ) < g.count; n++ ) {
		float x = g.x + ( n % g.cols ) * g.ew, y = g.y + ( n / g.cols ) * g.eh, ew = g.ew, eh = g.eh;
		qhandle_t img = DC->feederItemImage( item->special, i );
		qboolean sel = ( i == cur ), hov = ( i == hot );

		RS_Fill( x + pad * rsXs, y + pad, ew - 2 * pad * rsXs, eh - 2 * pad, RS_WHITE, ( hov ? 0.09f : 0.035f ) * a );
		if ( img )
			RS_Pic( x + ( ew - picW ) * 0.5f, y + pad + 1, picW, eh - 2 * pad - 2, tint, a * ( sel || hov ? 1.0f : 0.8f ), img, 0, 0, 1, 1 );
		if ( item->special == FEEDER_Q3HEADS && ( label = UI_RsHeadLabel( i ) ) != NULL )	// 1.1.1: sem ícone, o nome
			RS_TextFit( x + ew * 0.5f, y + eh - pad - 5.0f, RS_FONT_TEXT, 6.6f, nameCol, label, 1, ew - ( 2 * pad + 6 ) * rsXs );
		if ( sel ) {
			RS_Frame( x + pad * rsXs, y + pad, ew - 2 * pad * rsXs, eh - 2 * pad, RS_CYAN, a );
			RS_Frame( x + ( pad + 1 ) * rsXs, y + pad + 1, ew - ( 2 * pad + 2 ) * rsXs, eh - 2 * pad - 2, RS_CYAN, 0.5f * a );
			RS_Diamond( x + ew - ( pad + 3 ) * rsXs, y + pad + 3, 2.6f, RS_CYAN, a, qfalse );
		} else if ( hov )
			RS_Frame( x + pad * rsXs, y + pad, ew - 2 * pad * rsXs, eh - 2 * pad, RS_WHITE, 0.45f * a );
	}

	// rolagem fina quando não cabe tudo
	if ( g.scroll && !lp->scrollhidden ) {
		float thumb = Item_ListBox_ThumbDrawPosition( item );
		if ( g.horiz ) {
			float cy = ( g.y + g.eh + r->y + r->h ) * 0.5f, lo = r->x + SCROLLBAR_SIZE;
			thumb = RS_MAX( lo, RS_MIN( thumb, r->x + r->w - SCROLLBAR_SIZE * 2 ) );
			RS_Fill( lo, cy - 0.25f, r->w - SCROLLBAR_SIZE * 2, 0.5f, RS_WHITE, 0.14f * a );
			RS_Fill( thumb, cy - 1.2f, SCROLLBAR_SIZE, 2.4f, RS_CYAN, 0.9f * a );
		} else {
			float cx = r->x + r->w - RS_GRID_BAR * 0.5f * rsXs, lo = r->y + SCROLLBAR_SIZE;
			thumb = RS_MAX( lo, RS_MIN( thumb, r->y + r->h - SCROLLBAR_SIZE * 2 ) );
			RS_VLine( cx, lo, r->h - SCROLLBAR_SIZE * 2, RS_WHITE, 0.14f * a );
			RS_Fill( cx - 1.2f * rsXs, thumb, 2.4f * rsXs, SCROLLBAR_SIZE, RS_CYAN, 0.9f * a );
		}
	}
}

// cor de lâmina: um pedaço de lâmina acesa; escolhida = moldura ciano e losango
/*
Cristal kyber na cor do sabre (1.0.4). A cor da lâmina ilumina a célula por trás; o
cristal da cor livre é multicolorido até ser escolhido e então fica na cor das barras.
*/
static void RS_PaintSwatch( itemDef_t *item, float a, float h ) {
	rectDef_t *r = &item->window.rect;
	const float *col = RS_Accent( item );
	qboolean sel = RS_Selected( item );
	qboolean rgbItem = ( item->rsSelValue && !Q_stricmp( item->rsSelValue, "rgb" ) ) ? qtrue : qfalse;
	float cx = r->x + r->w / 2, cy = r->y + r->h / 2, ch = r->h * ( 0.88f + 0.05f * h ), cw = ch * rsXs, g;
	vec4_t tint;

	tint[0] = col[0]; tint[1] = col[1]; tint[2] = col[2]; tint[3] = 1;
	if ( rgbItem )
		RS_UI_SliderRGB( ( item->rsSelCvar && !Q_stricmp( item->rsSelCvar, rsColorCvars[1] ) ) ? 1 : 0, tint );
	RS_Fill( r->x, r->y, r->w, r->h, RS_INK, 0.7f * a );
	RS_Fill( r->x, r->y, r->w, r->h, tint, ( sel ? 0.20f : 0.05f + 0.10f * h ) * a );
	if ( rsSh.saberGlow && ( !rgbItem || sel ) ) {	// brilho por trás (mistura aditiva: a força vai na cor)
		vec4_t c;
		g = ( sel ? 0.85f : 0.30f + 0.35f * h ) * a;
		VectorScale( tint, g, c );
		c[3] = 1;
		trap->R_SetColor( c );
		trap->R_DrawStretchPic( r->x, r->y, r->w, r->h, 0, 0, 1, 1, rsSh.saberGlow );
		trap->R_SetColor( NULL );
	}
	if ( rgbItem && !sel ) {
		RS_Pic( cx - cw / 2, cy - ch / 2, cw, ch, RS_WHITE, a, rsSh.kyberRgb, 0, 0, 1, 1 );
	} else {
		vec4_t body;	// cor escura demais ainda precisa mostrar o cristal
		body[0] = 0.12f + 0.88f * tint[0]; body[1] = 0.12f + 0.88f * tint[1]; body[2] = 0.12f + 0.88f * tint[2]; body[3] = 1;
		RS_Pic( cx - cw / 2, cy - ch / 2, cw, ch, body, a, rsSh.kyber, 0, 0, 1, 1 );
	}
	RS_Pic( cx - cw / 2, cy - ch / 2, cw, ch, RS_WHITE, ( sel ? 1.0f : 0.7f + 0.3f * h ) * a, rsSh.kyberLight, 0, 0, 1, 1 );
	if ( sel ) {
		RS_Frame( r->x, r->y, r->w, r->h, RS_WHITE, a );
		RS_Diamond( cx, r->y + r->h + 3.5f, 2.2f, RS_WHITE, a, qfalse );
	} else {
		RS_Frame( r->x, r->y, r->w, r->h, RS_WHITE, ( 0.15f + 0.45f * h ) * a );
	}
}

static void RS_PaintMapCard( itemDef_t *item, float a ) {
	rectDef_t *r = &item->window.rect;
	char name[128], up[128];
	qhandle_t shot = 0;
	vec4_t c;
	float ph = r->h - 22.0f;

	RS_Fill( r->x, r->y, r->w, r->h, RS_INK, 0.6f * a );
	RS_Fill( r->x, r->y, r->w, 1.4f, RS_CYAN, 0.8f * a );
	if ( !UI_RsCurrentMap( name, sizeof( name ), &shot ) )
		return;
	if ( shot )
		RS_PicCover( r->x, r->y + 1.4f, r->w, ph, shot, 4.0f / 3.0f, RS_WHITE, a );
	else
		RS_Fill( r->x, r->y + 1.4f, r->w, ph, RS_DEEP, a );
	RS_Pic( r->x, r->y + 1.4f + ph * 0.6f, r->w, ph * 0.4f, RS_INK, 0.85f * a, rsSh.gradV, 0, 0, 1, 1 );
	Q_strncpyz( up, name, sizeof( up ) );
	Q_CleanStr( up );
	RS_Upper( up );
	RS_Color( RS_WHITE, a, c );
	RS_TextFit( r->x + 10.0f * rsXs, r->y + r->h - 8.0f, RS_FONT_DISPB, 12.0f, c, up, 0, r->w - 20.0f * rsXs );
}

// opção grande de painel: faixa de cor à esquerda, texto, descrição pequena e seta
static void RS_PaintChoice( itemDef_t *item, float a, float h ) {
	rectDef_t *r = &item->window.rect;
	char label[128], sub[160];
	const float *acc = RS_Accent( item );
	vec4_t c;
	float cy = r->y + r->h / 2;

	RS_Fill( r->x, r->y, r->w, r->h, RS_INK, ( 0.55f + 0.2f * h ) * a );
	RS_Fill( r->x, r->y, r->w, r->h, acc, 0.07f * h * a );
	RS_Fill( r->x, r->y, ( 2.0f + 2.0f * h ) * rsXs, r->h, acc, a );
	RS_Frame( r->x, r->y, r->w, r->h, h > 0.5f ? acc : RS_WHITE, ( 0.08f + 0.5f * h ) * a );
	RS_Label( item, label, sizeof( label ) );
	RS_Color( RS_WHITE, a, c );
	if ( item->rsSub ) {
		RS_Text( r->x + 14.0f * rsXs, cy - 1.5f, RS_FONT_DISPB, 11.5f, c, label, 0 );
		RS_Color( RS_WHITE, 0.55f * a, c );
		RS_TextFit( r->x + 14.0f * rsXs, cy + 10.0f, RS_FONT_TEXT, 7.2f, c, RS_Tr( item->rsSub, sub, sizeof( sub ) ), 0, r->w - 34.0f * rsXs );
	} else {
		RS_Text( r->x + 14.0f * rsXs, cy + 4.0f, RS_FONT_DISPB, 11.5f, c, label, 0 );
	}
	RS_Color( h > 0.5f ? acc : RS_WHITE, a * ( 0.35f + 0.6f * h ), c );
	RS_Arrow( r->x + r->w - 12.0f * rsXs, cy, 3.0f, 0, c, 1.0f );
}

// ---------------------------------------------------------------------------
// entrada principal: desenha um item de menu largo
// ---------------------------------------------------------------------------
qboolean RS_UI_ItemPaint( itemDef_t *item ) {
	float a, h;
	if ( !rsFonts[0].h[0] || item->rsStyle <= RSS_NONE || item->rsStyle >= RSS_COUNT )
		return qfalse;
	a = RS_Appear( item );
	h = RS_Hover( item );
	if ( a <= 0.0f && item->rsStyle != RSS_BG && item->rsStyle != RSS_SCRIM )
		return qtrue;
	if ( item->rsStyle == RSS_BG || item->rsStyle == RSS_SCRIM )
		a = 1.0f;

	switch ( item->rsStyle ) {
	case RSS_NAV:		RS_PaintNav( item, a, h ); break;
	case RSS_TAB:		RS_PaintTab( item, a, h ); break;
	case RSS_ROW:		RS_PaintRow( item, a, h ); break;
	case RSS_PRIMARY:	RS_PaintButton( item, a, h, qtrue ); break;
	case RSS_GHOST:		RS_PaintButton( item, a, h, qfalse ); break;
	case RSS_SECTION:	RS_PaintSection( item, a ); break;
	case RSS_TEXT:		RS_PaintText( item, a ); break;
	case RSS_PANEL:		RS_PaintPanel( item, a ); break;
	case RSS_LINE:		RS_HLine( item->window.rect.x, item->window.rect.y, item->window.rect.w, item->window.foreColor, a ); break;
	case RSS_DIAMOND:	RS_Diamond( item->window.rect.x + item->window.rect.w / 2, item->window.rect.y + item->window.rect.h / 2,
							item->window.rect.h / 2, item->window.foreColor, a, item->window.border != 0 ); break;
	case RSS_EMBLEM:	RS_PaintEmblem( item->window.rect.x + item->window.rect.w / 2, item->window.rect.y + item->window.rect.h / 2, item->window.rect.h / 2, a ); break;
	case RSS_BG:		RS_PaintBackground( item, a, qfalse ); break;
	case RSS_SCRIM:		RS_PaintBackground( item, a, qtrue ); break;
	case RSS_HINTS:		RS_PaintHints( item, a ); break;
	case RSS_CAT:		RS_PaintCat( item, a, h ); break;
	case RSS_CARD:		RS_PaintCard( item, a, h ); break;
	case RSS_SEGMENT:	RS_PaintSegment( item, a, h ); break;
	case RSS_DETAIL:	RS_PaintDetail( item, a ); break;
	case RSS_CAPTION:	RS_PaintCaption( item, a ); break;
	case RSS_KV:		RS_PaintKV( item, a ); break;
	case RSS_WORDMARK:	RS_PaintWordmark( item, a ); break;
	case RSS_PLAYERCARD:	RS_PaintPlayerCard( item, a ); break;
	case RSS_SERVERINFO:	RS_PaintServerInfo( item, a ); break;
	case RSS_TITLE:		RS_PaintTitle( item, a ); break;
	case RSS_LIST:		RS_PaintList( item, a ); break;
	case RSS_COLHEAD:	RS_PaintColHead( item, a, h ); break;
	case RSS_BROWSERINFO:	RS_PaintBrowserInfo( item, a ); break;
	case RSS_STATUS:	RS_PaintStatus( item, a ); break;
	case RSS_IMAGELIST:	RS_PaintImageList( item, a ); break;
	case RSS_SWATCH:	RS_PaintSwatch( item, a, h ); break;
	case RSS_MAPCARD:	RS_PaintMapCard( item, a ); break;
	case RSS_CHOICE:	RS_PaintChoice( item, a, h ); break;
	default:			return qfalse;
	}
	return qtrue;
}

// cursor do mouse: seta fina, sem esticar
qboolean RS_UI_DrawCursor( void ) {
	if ( !ui_rsTheme.integer || !rsSh.cursor )
		return qfalse;
	trap->R_SetColor( NULL );
	trap->R_DrawStretchPic( DC->cursorx - 1.0f * rsXs, DC->cursory - 1.0f, 16.0f * rsXs, 16.0f, 0, 0, 1, 1, rsSh.cursor );
	return qtrue;
}

// ---------------------------------------------------------------------------
// RESOLVE: tela de conexão (do "Iniciando" até o mapa começar a carregar)
// ---------------------------------------------------------------------------
#define RS_TIP_COUNT	14	// RESOLVE 1.0.4: dica do Photo mode
#define RS_TIP_MS		7000
#define RS_ART_ASPECT	( 16.0f / 9.0f )

static qhandle_t rsLoadArt;
static int rsLoadStart;

// imagem cobrindo a tela inteira sem distorcer (a arte é 16:9 guardada em 2048x2048)
static void RS_CoverPic( qhandle_t sh, float imgAspect, float zoom, float a ) {
	float scrA = rsVW / 480.0f, s0 = 0, t0 = 0, s1 = 1, t1 = 1, cs, ct, hs, ht;
	if ( scrA > imgAspect ) {
		float vis = imgAspect / scrA;
		t0 = ( 1 - vis ) * 0.5f;
		t1 = t0 + vis;
	} else {
		float vis = scrA / imgAspect;
		s0 = ( 1 - vis ) * 0.5f;
		s1 = s0 + vis;
	}
	cs = ( s0 + s1 ) * 0.5f; ct = ( t0 + t1 ) * 0.5f;
	hs = ( s1 - s0 ) * 0.5f / zoom; ht = ( t1 - t0 ) * 0.5f / zoom;
	RS_Pic( 0, 0, 640, 480, RS_WHITE, a, sh, cs - hs, ct - ht, cs + hs, ct + ht );
}

static void RS_DrawWordmark( float x, float y, float a ) {
	char sub[128];
	vec4_t c;
	float tx = x + 26.0f * rsXs;
	RS_PaintEmblem( x + 10.0f * rsXs, y + 16.0f, 12.0f, a );
	RS_Color( RS_WHITE, 0.6f * a, c );
	RS_Text( tx, y + 8.0f, RS_FONT_CAPS, 6.6f, c, "STAR WARS  \xb7  JEDI ACADEMY", 0 );
	RS_Color( RS_WHITE, a, c );
	RS_Text( tx - 0.5f * rsXs, y + 25.0f, RS_FONT_DISPB, 19.0f, c, "RESOLVE", 0 );
	RS_Color( RS_CYAN, 0.9f * a, c );
	trap->SE_GetStringTextString( "RS_TAGLINE", sub, sizeof( sub ) );
	RS_Upper( sub );
	RS_Text( tx, y + 36.0f, RS_FONT_CAPS, 6.2f, c, sub, 0 );
}

// barra de progresso fina na base: frac < 0 = indeterminada (um traço correndo)
static void RS_LoadStrip( float frac, int ms, float a ) {
	float y = 458.0f, w = 640.0f;
	RS_Fill( 0, y, w, 2.0f, RS_WHITE, 0.10f * a );
	if ( frac < 0 ) {
		float run = ( ms % 1800 ) / 1800.0f;
		float seg = 140.0f * rsXs, x = -seg + ( w + seg ) * run;
		float x0 = RS_MAX( 0, x ), x1 = RS_MIN( w, x + seg );
		if ( x1 > x0 )
			RS_Pic( x0, y, x1 - x0, 2.0f, RS_CYAN, 0.95f * a, rsSh.gradH, 1.0f - ( x1 - x0 ) / seg, 0, 1, 1 );
	} else {
		float fw = w * RS_MIN( 1.0f, RS_MAX( 0.0f, frac ) );
		RS_Fill( 0, y, fw, 2.0f, RS_CYAN, 0.95f * a );
		RS_Diamond( fw, y + 1.0f, 4.0f, RS_WHITE, a, qfalse );
	}
}

void RS_UI_DrawConnect( const uiClientState_t *cs, qboolean downloading ) {
	char info[MAX_INFO_VALUE], buf[256], buf2[256], title[256];
	const char *status = NULL;
	qboolean local = !Q_stricmp( cs->servername, "localhost" );
	int now = DC->realTime ? DC->realTime : trap->Milliseconds();
	float t, x = 40.0f * rsXs, right = 640.0f - 40.0f * rsXs, a = 1.0f;
	vec4_t c;

	RS_ChooseScreen();
	if ( !rsFonts[0].h[0] )
		RS_RegisterFonts();
	if ( !rsLoadArt )
		rsLoadArt = trap->R_RegisterShaderNoMip( "gfx/rs/load/duel" );
	if ( !rsLoadStart || now < rsLoadStart || now - rsLoadStart > 600000 )
		rsLoadStart = now;
	t = ( now - rsLoadStart ) / 1000.0f;

	// arte com aproximação lenta, sombras para o texto
	RS_Fill( 0, 0, 640, 480, RS_DEEP, 1.0f );
	if ( rsLoadArt )
		RS_CoverPic( rsLoadArt, RS_ART_ASPECT, 1.0f + 0.05f * RS_MIN( 1.0f, t / 25.0f ), RS_MIN( 1.0f, t / 0.6f ) );
	RS_Pic( 0, 0, 640 * 0.5f, 480, RS_INK, 0.82f, rsSh.gradH, 0, 0, 1, 1 );
	RS_Pic( 0, 480 * 0.55f, 640, 480 * 0.45f, RS_INK, 0.95f, rsSh.gradV, 0, 0, 1, 1 );
	RS_Pic( 0, 0, 640, 480, RS_WHITE, 0.9f, rsSh.vignette, 0, 0, 1, 1 );

	RS_DrawWordmark( x, 30.0f, a );

	// mensagem do dia (servidor mestre), discreta no alto à direita
	if ( Info_ValueForKey( cs->updateInfoString, "motd" )[0] ) {
		RS_Color( RS_WHITE, 0.55f, c );
		RS_TextFit( right, 46.0f, RS_FONT_TEXT, 7.5f, c, Info_ValueForKey( cs->updateInfoString, "motd" ), 2, 300.0f * rsXs );
	}

	// título: o mapa, se o servidor já disse qual é; senão o servidor
	info[0] = 0;
	title[0] = 0;
	if ( trap->GetConfigString( CS_SERVERINFO, info, sizeof( info ) ) && Info_ValueForKey( info, "mapname" )[0] ) {
		const char *m = Info_ValueForKey( info, "mapname" ), *sl = strrchr( m, '/' );
		Q_strncpyz( title, sl ? sl + 1 : m, sizeof( title ) );	// "mp/ffa3" -> "ffa3"
	}
	else if ( local )
		RS_Str( "RS_LD_LOCAL", title, sizeof( title ) );
	else
		Q_strncpyz( title, cs->servername, sizeof( title ) );
	Q_CleanStr( title );
	RS_Upper( title );

	RS_Str( local ? "RS_LD_STARTING" : "RS_LD_CONNECTING", buf, sizeof( buf ) );
	RS_Upper( buf );
	RS_Diamond( x + 3.0f * rsXs, 361.0f, 3.0f, RS_CYAN, a, qfalse );
	RS_Color( RS_CYAN, a, c );
	{
		float w = RS_Text( x + 11.0f * rsXs, 364.0f, RS_FONT_CAPS, 8.0f, c, buf, 0 );
		if ( !local ) {
			char srv[128];
			Q_strncpyz( srv, cs->servername, sizeof( srv ) );
			Com_sprintf( buf2, sizeof( buf2 ), RS_Str( "RS_LD_TO", buf, sizeof( buf ) ), srv );
			RS_Color( RS_WHITE, 0.6f, c );
			RS_TextFit( x + 11.0f * rsXs + w + 6.0f * rsXs, 364.0f, RS_FONT_TEXT, 8.0f, c, buf2, 0, 320.0f * rsXs );
		}
	}
	RS_Color( RS_WHITE, a, c );
	RS_TextFit( x - 1.0f * rsXs, 396.0f, RS_FONT_DISPB, 30.0f, c, title, 0, 420.0f * rsXs );

	switch ( cs->connState ) {
	case CA_CONNECTING:
		Com_sprintf( buf2, sizeof( buf2 ), "%s  \xb7  %s", RS_Str( "RS_LD_AWAIT_CONN", buf, sizeof( buf ) ),
			va( RS_Str( "RS_LD_ATTEMPT", title, sizeof( title ) ), cs->connectPacketCount ) );
		status = buf2;
		break;
	case CA_CHALLENGING:
		Com_sprintf( buf2, sizeof( buf2 ), "%s  \xb7  %s", RS_Str( "RS_LD_AWAIT_CHAL", buf, sizeof( buf ) ),
			va( RS_Str( "RS_LD_ATTEMPT", title, sizeof( title ) ), cs->connectPacketCount ) );
		status = buf2;
		break;
	case CA_CONNECTED:
		if ( !downloading )
			status = RS_Str( "RS_LD_GAMESTATE", buf2, sizeof( buf2 ) );
		break;
	default:
		break;
	}
	if ( status ) {
		RS_Color( RS_WHITE, 0.72f, c );
		RS_Text( x, 418.0f, RS_FONT_TEXT, 9.0f, c, status, 0 );
	}
	// recusa do servidor, senha errada, servidor cheio...
	if ( cs->connState < CA_CONNECTED && cs->messageString[0] ) {
		RS_Color( RS_AMBER, a, c );
		RS_TextFit( x, 436.0f, RS_FONT_TEXTB, 8.5f, c, cs->messageString, 0, 420.0f * rsXs );
	}

	// dica do Resolve, trocando a cada 7 s
	if ( !downloading ) {
		int tip = ( ( now / RS_TIP_MS ) % RS_TIP_COUNT ) + 1;
		float tw = 250.0f * rsXs, tx = right - tw, fade = 1.0f, ph = ( now % RS_TIP_MS ) / (float)RS_TIP_MS;
		if ( ph < 0.06f ) fade = ph / 0.06f;
		else if ( ph > 0.94f ) fade = ( 1.0f - ph ) / 0.06f;
		RS_VLine( tx - 10.0f * rsXs, 372.0f, 52.0f, RS_CYAN, 0.5f );
		RS_Str( "RS_LD_TIP", buf, sizeof( buf ) );
		RS_Upper( buf );
		RS_Color( RS_CYAN, 0.9f, c );
		RS_Text( tx, 380.0f, RS_FONT_CAPS, 7.0f, c, buf, 0 );
		RS_Color( RS_WHITE, 0.82f * fade, c );
		RS_TextWrap( tx, 395.0f, tw, 11.0f, RS_FONT_TEXT, 8.2f, c, RS_Str( va( "RS_TIP_%d", tip ), buf2, sizeof( buf2 ) ), 3 );
	}

	// tecla para cancelar
	{
		float kw;
		RS_Str( "RS_LD_ESC", buf, sizeof( buf ) );
		RS_Color( RS_WHITE, 0.6f, c );
		kw = RS_TextW( buf, RS_FONT_TEXT, 7.5f );
		RS_Text( right - kw, 444.0f, RS_FONT_TEXT, 7.5f, c, buf, 0 );
		RS_KeyCap( right - kw - 6.0f * rsXs - 22.0f * rsXs, 435.0f, 12.0f, "ESC", RS_WHITE, 0.9f, 22.0f * rsXs );
	}
	RS_LoadStrip( -1.0f, now - rsLoadStart, a );
}

// fundo do console do motor: o "console" do jogo é trocado pelo do Resolve enquanto a interface
// nova estiver ligada (o motor mantém a troca até reiniciar o vídeo, quando a ui roda de novo)
void RS_UI_ConsoleRemap( void ) {
	if ( ui_rsTheme.integer )
		trap->R_RemapShader( "console", "gfx/rs/console", "0" );
	else
		trap->R_RemapShader( "console", "console", "0" );
}
