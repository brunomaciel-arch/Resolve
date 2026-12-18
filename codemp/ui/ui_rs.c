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
#include "rs_fonts.h"
#include "../game/rs_public.h"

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
#define RS_APPEAR_STEP	14.0f		// atraso entre itens na entrada

static vmCvar_t ui_rsTheme;
static vmCvar_t ui_rsLang;
static vmCvar_t ui_rsBgCycle;
static vmCvar_t ui_rsVersion;

static qhandle_t rsFonts[RS_FONT_LAST - RS_FONT_FIRST + 1];
static float rsXs = 0.75f;			// unidades de altura -> unidades x da tela virtual (640/largura virtual)
static float rsVW = 853.333f;		// largura virtual da tela em unidades de altura
static float rsSx = 3.0f, rsSy = 2.25f;	// tela virtual -> pixels

typedef struct {
	qhandle_t white, diamond, diamondLine, triBR, triTL, arrowR, arrowD, gradH, gradV, vignette, cursor, ink;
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
		rsFonts[i] = trap->R_RegisterFont( va( "%s_a%d", rsFontInfo[i].name, rsFontBuckets[best] ) );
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

void RS_UI_Init( void ) {
	trap->Cvar_Register( &ui_rsTheme, "ui_rsTheme", "1", CVAR_ARCHIVE );
	trap->Cvar_Register( &ui_rsLang, "ui_rsLang", "en", CVAR_ARCHIVE );
	trap->Cvar_Register( &ui_rsBgCycle, "ui_rsBgCycle", "24", CVAR_ARCHIVE );
	{
		vmCvar_t preset;	// preset de regras escolhido por último (os resolve_*.cfg gravam)
		trap->Cvar_Register( &preset, "ui_rsPreset", "2", CVAR_ARCHIVE );
	}
	trap->Cvar_Register( &ui_rsVersion, "ui_rsVersion", RS_VERSION, CVAR_ROM );
	trap->Cvar_Set( "ui_rsVersion", RS_VERSION );

	// troca a tradução do jogo pela nossa primeiro (cópia da tabela de funções do motor)
	if ( trap != &rsTrap ) {
		rsTrap = *trap;
		rsOrigSE = rsTrap.SE_GetStringTextString;
		rsTrap.SE_GetStringTextString = RS_SE_Hook;
		trap = &rsTrap;
	}
	RS_LoadStrings();
	RS_ChooseScreen();

	if ( !ui_rsTheme.integer )
		return;

	// as fontes novas já vêm corrigidas para a proporção; a correção do motor apertaria de novo
	trap->Cvar_Set( "r_aspectCorrectFonts", "0" );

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
	RS_FindShots();
}

void RS_UI_Frame( void ) {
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
int RS_UI_FontHandle( int iMenuFont, float *scale ) {
	if ( !ui_rsTheme.integer || !rsFonts[0] )
		return 0;
	if ( iMenuFont >= RS_FONT_FIRST && iMenuFont <= RS_FONT_LAST )
		return rsFonts[iMenuFont - RS_FONT_FIRST];
	switch ( iMenuFont ) {
	case FONT_SMALL:	*scale *= 1.05f; return rsFonts[RS_FONT_TEXT - RS_FONT_FIRST];
	case FONT_MEDIUM:	*scale *= 1.10f; return rsFonts[RS_FONT_TEXT - RS_FONT_FIRST];
	case FONT_LARGE:	*scale *= 0.92f; return rsFonts[RS_FONT_DISP - RS_FONT_FIRST];
	case FONT_SMALL2:	*scale *= 0.95f; return rsFonts[RS_FONT_TEXT - RS_FONT_FIRST];
	}
	return 0;
}

static const rsFontInfo_t *RS_FontInfo( int font ) {
	return &rsFontInfo[font - RS_FONT_FIRST];
}

// largura (unidades x da tela virtual) do texto numa fonte nova, em "em" de altura
static float RS_StrLen( const char *text, qhandle_t font, float scale ) {
	if ( trap->ext.R_Font_StrLenPixels )	// largura com fração (OpenJK)
		return trap->ext.R_Font_StrLenPixels( text, font, scale );
	return (float)trap->R_Font_StrLenPixels( text, font, scale );
}

static float RS_TextW( const char *text, int font, float em ) {
	float scale = em / RS_FontInfo( font )->em;
	if ( !text || !text[0] )
		return 0;
	return RS_StrLen( text, rsFonts[font - RS_FONT_FIRST], scale );
}

// distância do topo do texto até a linha de base, com a variante que o motor vai escolher
// (RE_Font_GetVariant: a menor que seja do tamanho pedido ou maior)
static float RS_BaseOffset( const rsFontInfo_t *fi, float scale ) {
	float sharp = trap->Cvar_VariableValue( "r_fontSharpness" );
	int req, i;
	if ( sharp <= 0 )
		sharp = 1.0f;
	req = (int)( fi->vpoint[0] * scale * sharp * rsSy );
	if ( fi->nv <= 1 || req <= fi->vpoint[0] )
		return fi->voff[0] * scale;
	for ( i = 1; i < fi->nv - 1; i++ ) {
		if ( req <= fi->vpoint[i] )
			break;
	}
	return fi->voff[i] * scale * fi->vpoint[0] / (float)fi->vpoint[i];
}

// desenha texto: y é a linha de base; align 0 esquerda, 1 centro, 2 direita
static float RS_Text( float x, float y, int font, float em, const vec4_t color, const char *text, int align ) {
	const rsFontInfo_t *fi = RS_FontInfo( font );
	float scale = em / fi->em;
	float w;

	if ( !text || !text[0] )
		return 0;
	w = RS_StrLen( text, rsFonts[font - RS_FONT_FIRST], scale );
	if ( align == 1 )
		x -= w * 0.5f;
	else if ( align == 2 )
		x -= w;
	trap->R_Font_DrawString( (int)floorf( x + 0.5f ), (int)floorf( y - RS_BaseOffset( fi, scale ) + 0.5f ), text, color,
		rsFonts[font - RS_FONT_FIRST], -1, scale );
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
	t = ( DC->realTime - m->rsOpenTime - item->rsIndex * RS_APPEAR_STEP ) / RS_APPEAR_MS;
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
	*x = item->window.rect.x + item->window.rect.w - ( 12.0f + RS_SLIDER_VAL + RS_SLIDER_W ) * rsXs;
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
	RS_Blade( x, cy - 1.8f, w * f, 3.6f, RS_CYAN, a, 3.6f );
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
	RS_Color( RS_WHITE, 0.6f * a, c );
	RS_Text( x, r->y + 8.0f, RS_FONT_CAPS, 6.6f, c, "STAR WARS", 0 );
	RS_Color( RS_WHITE, a, c );
	RS_Text( x - 0.5f * rsXs, r->y + 25.0f, RS_FONT_DISPB, 19.0f, c, "JEDI ACADEMY", 0 );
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
	if ( f->cvar && f->type != ITEM_TYPE_BUTTON ) {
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
// entrada principal: desenha um item de menu largo
// ---------------------------------------------------------------------------
qboolean RS_UI_ItemPaint( itemDef_t *item ) {
	float a, h;
	if ( !rsFonts[0] || item->rsStyle <= RSS_NONE || item->rsStyle >= RSS_COUNT )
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
