/*
===========================================================================
RESOLVE 1.3.3 — desenho dos menus

Todas as peças dos menus: navegação, abas, linhas de ajuste, botões, listas, painéis,
fundo e a tela de conexão. As medidas são as de 1920x1080 da prévia aprovada
(ui/rs_draw.c, RSD_Page): a tela inteira cabe em qualquer proporção sem esticar, e cada
letra e traço é desenhado no tamanho exato em que aparece.

Os arquivos .menu (resolve-assets/gen_ui.py) só dizem onde fica cada peça e o que ela
faz; o motor guarda os retângulos na tela virtual de 640x480, e P_Box devolve a medida.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: desenho dos menus
#include "ui_local.h"
#include "ui_rs.h"
#include "rs_draw.h"
#include "../game/rs_public.h"

extern displayContextDef_t *DC;
extern const char *Item_Multi_Setting( itemDef_t *item );
extern qboolean Item_EnableShowViaCvar( itemDef_t *item, int flag );
extern int Item_ListBox_ThumbDrawPosition( itemDef_t *item );
extern int Item_ListBox_ThumbPosition( itemDef_t *item );
extern void Item_RunScript( itemDef_t *item, const char *s );

#define P_HOVER_MS		90.0f	// realce de foco
#define P_APPEAR_MS		180.0f	// entrada das peças ao abrir
#define P_APPEAR_STEP	5.0f

static const vec4_t pDark = { 0.027f, 0.063f, 0.086f, 1.0f };	// #071016: letra sobre ciano

typedef struct { float x, y, w, h; } box_t;

static qboolean	pReady;
static float	pTime;		// ms do quadro anterior, para as animações

// ---------------------------------------------------------------------------
// base
// ---------------------------------------------------------------------------
void RS_UI_Page( void ) {
	RSD_Screen( DC->glconfig.vidWidth, DC->glconfig.vidHeight, pReady ? qfalse : qtrue );
	pReady = qtrue;
	RSD_Page();
}

static box_t P_Box( const itemDef_t *item ) {
	box_t	b;
	float	x1 = item->window.rect.x + item->window.rect.w, y1 = item->window.rect.y + item->window.rect.h;

	b.x = item->window.rect.x;
	b.y = item->window.rect.y;
	RSD_FromVirtual( &b.x, &b.y );
	RSD_FromVirtual( &x1, &y1 );
	b.w = x1 - b.x;
	b.h = y1 - b.y;
	return b;
}

static void P_Mouse( float *x, float *y ) {
	*x = DC->cursorx;
	*y = DC->cursory;
	RSD_FromVirtual( x, y );
}

static const char *P_Str( const char *key ) {
	static char	buf[4][512];
	static int	at;

	at = ( at + 1 ) & 3;
	buf[at][0] = 0;
	trap->SE_GetStringTextString( key, buf[at], sizeof( buf[at] ) );
	return buf[at];
}

// "@CHAVE" vira o texto no idioma escolhido; "*cvar", o valor dela
static const char *P_Tr( const char *s ) {
	static char	buf[4][1024];
	static int	at;

	if ( !s )
		return "";
	if ( s[0] != '@' && s[0] != '*' )
		return s;
	at = ( at + 1 ) & 3;
	buf[at][0] = 0;
	if ( s[0] == '@' )
		trap->SE_GetStringTextString( s + 1, buf[at], sizeof( buf[at] ) );
	else
		DC->getCVarString( s + 1, buf[at], sizeof( buf[at] ) );
	return buf[at];
}

// rótulo do item, sem o ':' dos textos do jogo
static const char *P_Label( const itemDef_t *item ) {
	static char	buf[4][256];
	static int	at;
	size_t		n;

	at = ( at + 1 ) & 3;
	Q_strncpyz( buf[at], P_Tr( item->text ), sizeof( buf[at] ) );
	n = strlen( buf[at] );
	if ( n && buf[at][n - 1] == ':' )
		buf[at][n - 1] = 0;
	return buf[at];
}

static const char *P_Cvar( const char *name ) {
	static char	buf[4][512];
	static int	at;

	at = ( at + 1 ) & 3;
	buf[at][0] = 0;
	if ( name )
		DC->getCVarString( name, buf[at], sizeof( buf[at] ) );
	return buf[at];
}

static const float *P_Accent( const itemDef_t *item ) {
	return item->rsHasColor ? item->rsColor : rsdCyan;
}

static float P_Appear( const itemDef_t *item ) {
	const menuDef_t *m = (const menuDef_t *)item->parent;
	float			t;

	if ( !m || !m->rsOpenTime )
		return 1.0f;
	t = ( DC->realTime - m->rsOpenTime - Q_min( item->rsIndex, 40 ) * P_APPEAR_STEP ) / P_APPEAR_MS;
	if ( t <= 0.0f )
		return 0.0f;
	return t >= 1.0f ? 1.0f : 1.0f - ( 1.0f - t ) * ( 1.0f - t );
}

static float P_Step( float *value, float target ) {
	const float step = DC->frameTime > 0 ? DC->frameTime / P_HOVER_MS : 0.1f;

	if ( *value < target )
		*value = Q_min( target, *value + step );
	else
		*value = Q_max( target, *value - step );
	return *value * *value * ( 3.0f - 2.0f * *value );
}

static float P_Hover( itemDef_t *item ) {
	return P_Step( &item->rsHover, ( item->window.flags & WINDOW_HASFOCUS ) && !item->disabled && !( item->window.flags & WINDOW_DECORATION ) ? 1.0f : 0.0f );
}

static qboolean P_Selected( const itemDef_t *item ) {
	const menuDef_t *m = (const menuDef_t *)item->parent;
	int				i;

	if ( item->rsSelCvar ) {
		const char	*v = P_Cvar( item->rsSelCvar[0] ? item->rsSelCvar : NULL ), *want = item->rsSelValue ? item->rsSelValue : "";

		if ( !Q_stricmp( item->rsSelCvar, "ui_rsPreset" ) && RS_UI_RuleState( "rs_pbWindow" ) )
			return qfalse;	// é o preset da nossa partida, não o do servidor

		if ( !Q_stricmp( v, want ) )
			return qtrue;
		if ( !v[0] || !want[0] || strspn( v, "0123456789.-" ) != strlen( v ) || strspn( want, "0123456789.-" ) != strlen( want ) )
			return qfalse;	// 1.3.4: "1h" e "1d" não são o mesmo número
		return ( atof( v ) == atof( want ) ) ? qtrue : qfalse;
	}
	if ( item->rsGroupSel && m ) {
		for ( i = 0; i < m->itemCount; i++ ) {
			const itemDef_t *o = m->items[i];
			if ( o->window.group && !Q_stricmp( o->window.group, item->rsGroupSel ) && ( o->window.flags & WINDOW_VISIBLE ) )
				return qtrue;
		}
	}
	return qfalse;
}

// linha, cartão ou opção ligada a uma regra: 0 não é, ou é a própria partida; 1 oculta; 2 só ver; 3 editar
static int P_RuleState( const itemDef_t *item ) {
	const char *cvar = item->cvar ? item->cvar : item->rsSelCvar;

	return cvar ? RS_UI_RuleState( !Q_stricmp( cvar, "ui_rsPreset" ) ? "rs_pbWindow" : cvar ) : 0;
}

static qboolean P_Disabled( itemDef_t *item ) {
	const int rule = P_RuleState( item );

	if ( item->disabled || rule == 1 || rule == 2 )	// 1.3.4: regra de um servidor dos outros
		return qtrue;
	return ( item->enableCvar && *item->enableCvar && item->cvarTest && *item->cvarTest
		&& ( item->cvarFlags & ( CVAR_ENABLE | CVAR_DISABLE ) ) && !Item_EnableShowViaCvar( item, CVAR_ENABLE ) ) ? qtrue : qfalse;
}

// item em foco do menu, ou o último que esteve
static itemDef_t *P_Focus( menuDef_t *m ) {
	int i;

	if ( !m )
		return NULL;
	for ( i = 0; i < m->itemCount; i++ ) {
		itemDef_t *it = m->items[i];
		if ( ( it->window.flags & WINDOW_HASFOCUS ) && ( it->window.flags & WINDOW_VISIBLE ) && !( it->window.flags & WINDOW_DECORATION ) ) {
			m->rsLastFocus = it;
			return it;
		}
	}
	return ( m->rsLastFocus && ( m->rsLastFocus->window.flags & WINDOW_VISIBLE ) ) ? m->rsLastFocus : NULL;
}

// ---------------------------------------------------------------------------
// peças soltas
// ---------------------------------------------------------------------------
/*
Q e E passam para a aba vizinha, em qualquer tela com abas (itens "tab_..."): faz o mesmo
que clicar nela.
*/
qboolean RS_UI_MenuKey( menuDef_t *m, int key ) {
	itemDef_t	*tabs[16];
	int			i, n = 0, cur = -1;

	key = tolower( key );
	if ( !m || !m->rsWide || ( key != 'q' && key != 'e' ) )
		return qfalse;
	for ( i = 0; i < m->itemCount && n < (int)ARRAY_LEN( tabs ); i++ ) {
		itemDef_t *it = m->items[i];

		if ( it->window.name && !Q_stricmpn( it->window.name, "tab_", 4 ) && ( it->window.flags & WINDOW_VISIBLE ) ) {
			if ( P_Selected( it ) )
				cur = n;
			tabs[n++] = it;
		}
	}
	if ( n < 2 || cur < 0 )
		return qfalse;
	Item_RunScript( tabs[( cur + ( key == 'e' ? 1 : n - 1 ) ) % n], tabs[( cur + ( key == 'e' ? 1 : n - 1 ) ) % n]->action );
	return qtrue;
}

static float P_KeyW( const char *label, float size ) {
	if ( !Q_stricmp( label, "UP" ) || !Q_stricmp( label, "DOWN" ) || !Q_stricmp( label, "LEFT" ) || !Q_stricmp( label, "RIGHT" ) )
		return size * 2.1f;
	return RSD_TextWidth( RSF_MONO, size, 0.0f, 0, label ) + size * 1.3f;
}

static void P_Key( float x, float cy, float w, const char *label, float size, const vec4_t color, float a ) {
	const float h = size * 2.06f, y = cy - h * 0.5f;

	RSD_Rect( x, y, w, h, rsdInk, 0.6f * a );
	RSD_Frame( x, y, w, h, 1.5f, color, 0.6f * a );
	if ( !Q_stricmp( label, "UP" ) || !Q_stricmp( label, "DOWN" ) )
		RSD_Tri( x + w * 0.5f, cy, size * 0.62f, size * 0.56f, toupper( (unsigned char)label[0] ) == 'U' ? 0.0f : (float)M_PI, color, a );
	else if ( !Q_stricmp( label, "LEFT" ) || !Q_stricmp( label, "RIGHT" ) )
		RSD_Tri( x + w * 0.5f, cy, size * 0.62f, size * 0.56f, toupper( (unsigned char)label[0] ) == 'R' ? (float)M_PI * 0.5f : (float)M_PI * 1.5f, color, a );
	else
		RSD_Text( RSF_MONO, size, x + w * 0.5f, cy + size * 0.35f, RSD_MID, 0.0f, color, a, 0, label );
}

// faixa que some para a direita: linha em foco, categoria escolhida
static void P_Glow( float x, float y, float w, float h, float a0, float a1 ) {
	RSD_Rect( x, y, w, h, rsdCyan, a1 );
	RSD_Pic( x, y, w, h, rsdImg.gradH, rsdCyan, a0 - a1 );
}

static void P_Section( float x, float y, float w, const char *label, const vec4_t color, float a ) {
	const float tw = RSD_TextWidth( RSF_CAPS, 18.0f, 0.16f, RSD_UPPER, label );

	RSD_Text( RSF_CAPS, 18.0f, x, y + 14.0f, RSD_LEFT, 0.16f, color, a, RSD_UPPER, label );
	RSD_Rect( x + tw + 18.0f, y + 8.0f, w - tw - 18.0f, 1.0f, rsdWhite, 0.18f * a );
}

// texto que encolhe um pouco e só depois corta
static void P_FitText( rsdFont_t font, float size, float x, float y, rsdAlign_t align, float width, const vec4_t color, float a, int flags, const char *text ) {
	const float w = RSD_TextWidth( font, size, 0.0f, flags, text );

	if ( w > width && width > 0.0f ) {
		const float s = size * Q_max( width / w, 0.82f );
		y -= ( size - s ) * 0.3f;
		size = s;
	}
	RSD_Text( font, size, x, y, align, 0.0f, color, a, flags, RSD_Fit( font, size, 0.0f, flags, text, width ) );
}

static int P_Wrap( rsdFont_t font, float size, float x, float y, float w, float lineH, const vec4_t color, float a, int maxLines, const char *text ) {
	static char	lines[16][512];
	const int	n = RSD_Wrap( font, size, text, w, Q_min( maxLines, 16 ), lines );
	int			i;

	for ( i = 0; i < n; i++ )
		RSD_Text( font, size, x, y + i * lineH, RSD_LEFT, 0.0f, color, a, RSD_COLORS, lines[i] );
	return n;
}

static int P_Lines( rsdFont_t font, float size, float w, int maxLines, const char *text ) {
	static char lines[16][512];

	return RSD_Wrap( font, size, text, w, Q_min( maxLines, 16 ), lines );
}

static void P_Panel( float x, float y, float w, float h, const vec4_t accent, float dark, float a ) {
	RSD_Rect( x, y, w, h, rsdInk, dark * a );
	RSD_Rect( x, y, w, 3.0f, accent, a );
}

static float P_FitPanel( const itemDef_t *panel, const box_t *b ) {
	const menuDef_t	*menu = (const menuDef_t *)panel->parent;
	float			bottom = b->y;
	int				i;

	for ( i = 0; i < menu->itemCount; i++ ) {
		itemDef_t *it = menu->items[i];
		box_t c;

		if ( it == panel || !( it->window.flags & WINDOW_VISIBLE ) || ( ( it->cvarFlags & ( CVAR_SHOW | CVAR_HIDE ) ) && !Item_EnableShowViaCvar( it, CVAR_SHOW ) ) )
			continue;
		c = P_Box( it );
		if ( c.x >= b->x && c.x + c.w <= b->x + b->w + 1.0f && c.y >= b->y && c.y + c.h <= b->y + b->h && c.y + c.h > bottom )
			bottom = c.y + c.h;
	}
	return bottom - b->y + 28.0f;
}

static void P_KeyValue( float x, float y, float w, float h, const char *label, const char *value, const vec4_t color, qboolean mono, float a ) {
	const float base = y + h * 0.5f + 7.0f, lw = RSD_TextWidth( RSF_TEXT, 19.0f, 0.0f, 0, label );

	RSD_Text( RSF_TEXT, 19.0f, x, base, RSD_LEFT, 0.0f, rsdWhite, 0.82f * a, 0, RSD_Fit( RSF_TEXT, 19.0f, 0.0f, 0, label, w * 0.72f ) );
	P_FitText( mono ? RSF_MONO : RSF_TEXTB, mono ? 17.0f : 19.0f, x + w, base, RSD_RIGHT, w - Q_min( lw, w * 0.72f ) - 16.0f, color, a, RSD_COLORS, value );
	RSD_Rect( x, y + h - 1.0f, w, 1.0f, rsdWhite, 0.10f * a );
}

// foto cobrindo a caixa sem distorcer; (dx, dy) desloca, zoom aproxima
static void P_Cover( float x, float y, float w, float h, qhandle_t image, float imageAspect, float zoom, float dx, float dy, const vec4_t color, float a ) {
	const float	box = w / h, hs = 0.5f / zoom * ( box > imageAspect ? 1.0f : box / imageAspect ), ht = 0.5f / zoom * ( box > imageAspect ? imageAspect / box : 1.0f );

	RSD_PicST( x, y, w, h, 0.5f + dx - hs, 0.5f + dy - ht, 0.5f + dx + hs, 0.5f + dy + ht, image, color, a );
}

void RS_UI_Emblem( float cx, float cy, float r, float a ) {
	RSD_DiaLine( cx, cy, r, r, r * 0.17f, rsdCyan, a );
	RSD_Dia( cx, cy, r * 0.55f, r * 0.55f, rsdRed, a );
	RSD_Para( cx - r * 1.13f, cy - r * 0.10f, r * 2.26f, r * 0.20f, r * 0.2f, rsdWhite, a );
}

static void P_Wordmark( float x, float y, qboolean tagline, float a ) {
	RS_UI_Emblem( x + 41.0f, y + 41.0f, 36.0f, a );
	RSD_Text( RSF_CAPS, 17.0f, x + 99.0f, y + 14.0f, RSD_LEFT, 0.16f, rsdWhite, 0.8f * a, 0, "STAR WARS  ·  JEDI ACADEMY" );
	RSD_Text( RSF_BOLD, 62.0f, x + 98.0f, y + 72.0f, RSD_LEFT, 0.02f, rsdWhite, a, 0, "RESOLVE" );
	if ( tagline )
		RSD_Text( RSF_CAPS, 17.0f, x + 99.0f, y + 101.0f, RSD_LEFT, 0.16f, rsdCyan, a, RSD_UPPER, P_Str( "RS_TAGLINE" ) );
}

// ---------------------------------------------------------------------------
// fundo
// ---------------------------------------------------------------------------
#define P_MAX_SHOTS 24
static qhandle_t	pShots[P_MAX_SHOTS];
static int			pShotCount, pShotIndex, pShotStart;

void RS_UI_FindShots( void ) {
	static const char *const maps[] = {
		"ffa1", "ffa2", "ffa3", "ffa4", "ffa5", "duel1", "duel2", "duel3", "duel4", "duel5", "duel6", "duel7", "duel8", "duel9", "duel10",
		"ctf1", "ctf2", "ctf3", "ctf4", "ctf5", "siege_hoth", "siege_desert", "siege_korriban"
	};
	static const char *const ext[] = { "jpg", "tga", "png" };
	size_t i, e;

	pReady = qfalse;
	pShotCount = 0;
	for ( i = 0; i < ARRAY_LEN( maps ) && pShotCount < P_MAX_SHOTS; i++ ) {
		for ( e = 0; e < ARRAY_LEN( ext ); e++ ) {
			fileHandle_t f;
			const int len = trap->FS_Open( va( "levelshots/mp/%s.%s", maps[i], ext[e] ), &f, FS_READ );

			if ( f )
				trap->FS_Close( f );
			if ( len > 0 ) {
				pShots[pShotCount++] = trap->R_RegisterShaderNoMip( va( "levelshots/mp/%s", maps[i] ) );
				break;
			}
		}
	}
	pShotIndex = pShotCount ? ( trap->Milliseconds() / 7 ) % pShotCount : 0;
	pShotStart = 0;
}

/*
A foto dos mapas tem 512 pontos de lado: esticada numa tela 4K, mostraria os pontos. Fica
desfocada de propósito: a mesma foto várias vezes, um pouco deslocada numa espiral (nenhum
deslocamento se repete, então não sobram riscos), cada uma com o peso que faz a média de
todas. O fundo vira cor e luz, e as letras ficam nítidas na frente.
*/
static void P_Blurred( qhandle_t image, float zoom, float dx, float dy, float radius, float a ) {
	const int	taps = radius < 10.0f ? 7 : 16;
	const float l = RSD_Left(), t = RSD_Top(), w = RSD_RightEdge() - l, h = RSD_Bottom() - t;
	int			i;

	for ( i = 0; i < taps; i++ ) {
		const float r = radius * sqrtf( ( i + 0.3f ) / taps ), ang = i * 2.39996f;

		P_Cover( l, t, w, h, image, 4.0f / 3.0f, zoom, dx + cosf( ang ) * r / 1920.0f, dy + sinf( ang ) * r / 1440.0f, colorWhite, a / ( i + 1 ) );
	}
}

static void P_Background( const itemDef_t *item, qboolean live ) {
	const char	*style = item->rsSub ? item->rsSub : "";
	const float	l = RSD_Left(), t = RSD_Top(), w = RSD_RightEdge() - l, h = RSD_Bottom() - t;
	const qboolean open = !Q_stricmp( style, "open" ) ? qtrue : qfalse, model = !Q_stricmp( style, "model" ) ? qtrue : qfalse, right = !Q_stricmp( style, "modelleft" ) ? qtrue : qfalse;

	if ( !live ) {
		RSD_Full( rsdImg.white, rsdInk, 1.0f );
		if ( pShotCount ) {
			const int	cycle = Q_max( 8, (int)DC->getCVarValue( "ui_rsBgCycle" ) ) * 1000;
			int			el;
			float		k, fade;

			if ( !pShotStart || DC->realTime < pShotStart )
				pShotStart = DC->realTime;
			el = DC->realTime - pShotStart;
			if ( el >= cycle ) {
				pShotStart = DC->realTime;
				pShotIndex = ( pShotIndex + 1 ) % pShotCount;
				el = 0;
			}
			k = el / (float)cycle;
			fade = el > cycle - 1800 ? ( el - ( cycle - 1800 ) ) / 1800.0f : 0.0f;
			P_Blurred( pShots[pShotIndex], 1.06f + 0.06f * k, -0.012f + 0.024f * k, 0.0f, open ? 5.0f : 22.0f, open ? 0.85f : 0.95f );
			if ( fade > 0.0f )
				P_Blurred( pShots[( pShotIndex + 1 ) % pShotCount], 1.06f, -0.012f, 0.0f, open ? 5.0f : 22.0f, ( open ? 0.85f : 0.95f ) * fade );
		}
	}
	if ( !Q_stricmp( style, "popup" ) ) {
		RSD_Full( rsdImg.white, rsdInk, 0.72f );
		return;
	}
	if ( open || model || right ) {
		// escuro do lado da navegação; o cenário (ou o personagem) do outro
		RSD_Full( rsdImg.white, rsdInk, open ? 0.24f : live ? 0.45f : 0.30f );
		if ( right ) {
			RSD_PicST( l + w * 0.24f, t, w * 0.30f, h, 1, 0, 0, 1, rsdImg.gradH, rsdInk, 0.94f );
			RSD_Rect( l + w * 0.54f, t, w * 0.46f, h, rsdInk, 0.94f );
		} else if ( model ) {
			RSD_Rect( l, t, w * 0.46f, h, rsdInk, 0.94f );
			RSD_Pic( l + w * 0.46f, t, w * 0.26f, h, rsdImg.gradH, rsdInk, 0.94f );
		} else {
			RSD_Pic( l, t, w * 0.58f, h, rsdImg.gradH, rsdInk, 0.95f );
			RSD_PicST( l + w * 0.62f, t, w * 0.38f, h, 1, 0, 0, 1, rsdImg.gradH, rsdInk, 0.45f );
		}
		RSD_PicST( l, t + h * 0.74f, w, h * 0.26f, 0, 1, 1, 0, rsdImg.gradV, rsdInk, 0.85f );
		if ( !open )
			RSD_Pic( l, t, w, h * 0.24f, rsdImg.gradV, rsdInk, 0.80f );
		return;
	}
	RSD_Full( rsdImg.white, rsdInk, live ? 0.72f : 0.62f );
	RSD_Pic( l, t, w, h, rsdImg.gradH, rsdInk, 0.78f );
}

// véu de um menu por cima de outro
void RS_UI_DrawScrim( void ) {
	RS_UI_Page();
	RSD_Full( rsdImg.white, rsdInk, 0.9f );
}

// ---------------------------------------------------------------------------
// cabeçalho, rodapé, navegação
// ---------------------------------------------------------------------------
static void P_Title( const itemDef_t *item, float a, float h ) {
	const box_t	b = P_Box( item );
	const float	kw = P_KeyW( "Esc", 17.0f );
	const char	*title = P_Label( item ), *sub = item->descText ? P_Tr( item->descText ) : "";
	float		x = b.x;
	char		buf[256], date[64];

	P_Key( x, b.y + 28.0f, kw, "Esc", 17.0f, h > 0.5f ? rsdCyan : rsdWhite, a );
	x += kw + 26.0f;
	RSD_Text( RSF_BOLD, 56.0f, x, b.y + 46.0f, RSD_LEFT, 0.0f, rsdWhite, a, 0, title );
	x += RSD_TextWidth( RSF_BOLD, 56.0f, 0.0f, 0, title ) + 26.0f;
	if ( item->rsUnit && !Q_stricmp( item->rsUnit, "servers" ) ) {	// quantos servidores, ou a busca em andamento
		int shown, total;

		if ( UI_RsServerRefresh( &shown, &total, date, sizeof( date ) ) ) {
			RSD_Dia( x + 7.0f, b.y + 38.0f, 7.0f, 7.0f, rsdCyan, a * ( 0.65f + 0.35f * sinf( DC->realTime / 180.0f ) ) );
			x += 24.0f;
			Com_sprintf( buf, sizeof( buf ), P_Str( "RS_SB_REFRESHING" ), total );
		} else
			Com_sprintf( buf, sizeof( buf ), P_Str( "RS_SB_COUNT" ), shown, total );
		sub = buf;
	}
	RSD_Text( RSF_TEXT, 20.0f, x, b.y + 45.0f, RSD_LEFT, 0.0f, rsdWhite, 0.78f * a, 0, sub );
}

// "UP DOWN:escolher|Enter:abrir", da direita para a esquerda
static void P_Hints( const itemDef_t *item, float a ) {
	const box_t	b = P_Box( item );
	const float	cy = b.y + b.h * 0.5f;
	char		buf[512], *entries[8], *p;
	float		x = b.x + b.w;
	int			n = 0, i, k;

	if ( ( (const menuDef_t *)item->parent )->items[0]->rsStyle != RSS_SCRIM && ( (const menuDef_t *)item->parent )->items[0]->rsStyle != RSS_BG )	// jogo à vista, sem véu: só um escuro embaixo
		RSD_PicST( RSD_Left(), RSD_Bottom() - 170.0f, RSD_RightEdge() - RSD_Left(), 170.0f, 0, 1, 1, 0, rsdImg.gradV, rsdInk, 0.85f * a );
	Q_strncpyz( buf, P_Tr( item->text ), sizeof( buf ) );
	for ( p = buf; p && *p && n < 8; ) {
		entries[n++] = p;
		p = strchr( p, '|' );
		if ( p )
			*p++ = 0;
	}
	for ( i = n - 1; i >= 0; i-- ) {
		char	*label = strchr( entries[i], ':' ), *keys[4];
		int		nk = 0;

		if ( !label )
			continue;
		*label++ = 0;
		x -= RSD_TextWidth( RSF_TEXT, 18.0f, 0.0f, 0, label );
		RSD_Text( RSF_TEXT, 18.0f, x, cy + 6.5f, RSD_LEFT, 0.0f, rsdWhite, 0.85f * a, 0, label );
		x -= 11.0f;
		for ( p = entries[i]; *p && nk < 4; ) {	// teclas separadas por espaço; "_" é um espaço dentro do nome
			keys[nk++] = p;
			for ( ; *p && *p != ' '; p++ )
				if ( *p == '_' )
					*p = 1;
			if ( *p )
				*p++ = 0;
		}
		for ( k = nk - 1; k >= 0; k-- ) {
			float kw;

			for ( p = keys[k]; *p; p++ )
				if ( *p == 1 )
					*p = ' ';
			kw = P_KeyW( keys[k], 17.0f );
			x -= kw;
			P_Key( x, cy, kw, keys[k], 17.0f, rsdWhite, a );
			x -= k ? 7.0f : 34.0f;
		}
	}
}

// menu principal e menu do jogo: o item cresce, ganha o losango, o traço e a explicação curta
static void P_Nav( itemDef_t *item, float a, float h ) {
	const box_t		b = P_Box( item );
	const float		size = item->textscale * 10.0f * ( 1.0f + 0.2f * h ), base = b.y + b.h * 0.5f + size * 0.33f, x = b.x + 34.0f;
	const qboolean	danger = item->rsHasColor;
	const float		*accent = danger ? rsdRed : rsdCyan;
	const char		*label = P_Label( item );
	float			w;

	if ( P_Disabled( item ) ) {
		a *= 0.35f;
		h = 0.0f;
	}
	RSD_Text( h > 0.5f ? RSF_BOLD : RSF_CAPS, size, x, base, RSD_LEFT, 0.0f, danger ? rsdRed : rsdWhite, a * ( ( danger ? 0.92f : 0.80f ) + 0.20f * h ), 0, label );
	if ( h <= 0.01f )
		return;
	w = RSD_TextWidth( RSF_BOLD, size, 0.0f, 0, label );
	RSD_Dia( b.x + 6.0f, base - size * 0.33f, 11.0f * h, 11.0f * h, accent, a );
	RSD_Para( x - 4.0f, b.y + b.h - 5.0f, ( Q_max( w, 150.0f ) + 26.0f ) * h, 4.0f, 4.0f, accent, a );
	if ( item->rsSub )
		RSD_Text( RSF_TEXT, 19.0f, x + w + 20.0f, base, RSD_LEFT, 0.0f, rsdWhite, 0.88f * a * h, RSD_SHADOW, P_Tr( item->rsSub ) );
}

static void P_Cat( itemDef_t *item, float a, float h ) {
	const box_t		b = P_Box( item );
	const qboolean	sel = P_Selected( item );

	if ( sel ) {
		RSD_Pic( b.x, b.y, b.w, b.h, rsdImg.gradH, rsdCyan, 0.17f * a );
		RSD_Para( b.x - 3.0f, b.y + 5.0f, 12.0f, b.h - 10.0f, 7.0f, rsdCyan, a );
	} else if ( h > 0.01f )
		RSD_Pic( b.x, b.y, b.w, b.h, rsdImg.gradH, rsdWhite, 0.10f * h * a );
	RSD_Text( RSF_CAPS, 25.0f, b.x + 22.0f, b.y + b.h * 0.5f + 8.0f, RSD_LEFT, 0.0f, rsdWhite, a * ( sel ? 1.0f : 0.76f + 0.24f * h ), 0, P_Label( item ) );
}

// aba e opção de um grupo de opções
static void P_Tab( itemDef_t *item, float a, float h ) {
	const box_t		b = P_Box( item );
	const qboolean	sel = P_Selected( item );
	const float		size = b.h >= 45.0f ? 19.0f : 18.0f;

	if ( P_RuleState( item ) == 1 )
		a *= 0.35f;
	RSD_Para( b.x, b.y, b.w, b.h, 12.0f, sel ? P_Accent( item ) : rsdWhite, sel ? a : ( 0.07f + 0.09f * h ) * a );
	P_FitText( RSF_TEXTB, size, b.x + b.w * 0.5f, b.y + b.h * 0.5f + size * 0.36f, RSD_MID, b.w - 34.0f, sel ? pDark : rsdWhite, a * ( sel ? 1.0f : 0.84f + 0.16f * h ), 0, P_Label( item ) );
}

static void P_Button( itemDef_t *item, float a, float h, qboolean primary ) {
	const box_t		b = P_Box( item );
	const float		*accent = P_Accent( item );
	const char		*label = P_Label( item );
	const float		cy = b.y + b.h * 0.5f;

	if ( P_Disabled( item ) )
		a *= 0.35f;
	if ( primary ) {
		vec4_t			fill;
		const qboolean	red = ( item->rsHasColor && accent[0] > 0.9f && accent[1] < 0.4f ) ? qtrue : qfalse;
		const float		slant = Q_min( 18.0f, b.h * 0.32f );
		int				i;

		for ( i = 0; i < 3; i++ )
			fill[i] = accent[i] + ( 1.0f - accent[i] ) * 0.35f * h;
		fill[3] = 1.0f;
		RSD_Para( b.x, b.y, b.w, b.h, slant, fill, a );
		RSD_Text( RSF_BOLD, 22.0f, b.x + b.w * 0.5f, cy + 7.5f, RSD_MID, 0.14f, red ? rsdWhite : pDark, a, RSD_UPPER, label );
		return;
	}
	RSD_Para( b.x, b.y, b.w, b.h, 12.0f, accent == rsdCyan ? rsdWhite : accent, ( ( accent == rsdCyan ? 0.08f : 0.16f ) + 0.10f * h ) * a );
	P_FitText( RSF_TEXTB, 19.0f, b.x + b.w * 0.5f, cy + 7.0f, RSD_MID, b.w - 30.0f, accent == rsdCyan ? rsdWhite : accent, a * ( 0.92f + 0.08f * h ), 0, label );
}

// ---------------------------------------------------------------------------
// linhas de ajuste
// ---------------------------------------------------------------------------

// "< valor >"; guarda onde fica a seta da esquerda, para o clique nela voltar uma opção
static void P_Choice( itemDef_t *item, float right, float cy, float maxW, const char *value, const vec4_t color, float a, float h ) {
	const float *arrow = h > 0.5f ? rsdCyan : rsdWhite;
	float		w = RSD_TextWidth( RSF_TEXTB, 20.0f, 0.0f, 0, value ), x, y;

	if ( w > maxW )
		w = maxW;
	RSD_Tri( right - 5.0f, cy, 12.0f, 9.0f, (float)M_PI * 0.5f, arrow, a * ( 0.7f + 0.3f * h ) );
	P_FitText( RSF_TEXTB, 20.0f, right - 24.0f, cy + 7.2f, RSD_RIGHT, maxW, color, a, 0, value );
	x = right - 24.0f - w - 19.0f;
	RSD_Tri( x, cy, 12.0f, 9.0f, (float)M_PI * 1.5f, arrow, a * ( 0.7f + 0.3f * h ) );
	x += 14.0f;
	y = cy;
	RSD_ToVirtual( &x, &y );
	item->rsArrowX = x;
}

qboolean RS_UI_OverPrevious( const itemDef_t *item ) {
	const rectDef_t *r = &item->window.rect;

	return ( item->rsStyle == RSS_ROW && item->rsArrowX > r->x + r->w * 0.3f && DC->cursorx < item->rsArrowX && DC->cursorx > item->rsArrowX - r->w * 0.12f
		&& DC->cursory >= r->y && DC->cursory <= r->y + r->h ) ? qtrue : qfalse;
}

static void P_Switch( float x, float cy, float on, float a, float h ) {
	const float y = cy - 10.0f;

	RSD_Para( x, y, 60.0f, 20.0f, 12.0f, rsdCyan, on * a );
	RSD_Para( x, y, 60.0f, 20.0f, 12.0f, rsdWhite, 0.12f * ( 1.0f - on ) * a );
	RSD_ParaLine( x, y, 60.0f, 20.0f, 12.0f, 1.5f, rsdWhite, ( 0.5f + 0.4f * h ) * ( 1.0f - on ) * a );
	RSD_Para( x + 4.0f + 28.0f * on, y + 3.0f, 24.0f, 14.0f, 8.0f, on > 0.5f ? pDark : rsdWhite, ( on > 0.5f ? 1.0f : 0.8f ) * a );
}

static void P_YesNo( itemDef_t *item, float right, float cy, float a, float h ) {
	qboolean	on = item->cvar && DC->getCVarValue( item->cvar ) != 0.0f ? qtrue : qfalse;
	float		k;

	if ( item->invertYesNo )
		on = !on;
	if ( !item->rsHover && !DC->frameTime )
		item->rsAnim = on ? 1.0f : 0.0f;
	k = P_Step( &item->rsAnim, on ? 1.0f : 0.0f );
	if ( item->rsUnit && !Q_stricmp( item->rsUnit, "bare" ) ) {	// só a chave, logo depois do nome
		P_Switch( right - 60.0f, cy, k, a, h );
		return;
	}
	P_Switch( right - 60.0f - 58.0f, cy, k, a, h );
	RSD_Text( RSF_TEXT, 20.0f, right, cy + 7.2f, RSD_RIGHT, 0.0f, rsdWhite, a * ( on ? 1.0f : 0.8f ), 0, P_Str( on ? "RS_YES" : "RS_NO" ) );
}

static void P_Bind( itemDef_t *item, float right, float cy, float a, float h ) {
	const qboolean	waiting = RS_IsBinding( item );
	int				k[2], i;
	char			name[32];

	RS_GetBindKeys( item->cvar, &k[0], &k[1] );
	for ( i = 0; i < 2; i++ ) {
		const float w = 128.0f, x = right - ( 2 - i ) * w - ( i ? 0.0f : 14.0f );

		name[0] = 0;
		if ( k[i] >= 0 )
			DC->keynumToStringBuf( k[i], name, sizeof( name ) );
		if ( waiting && ( i == 1 ? k[0] >= 0 && k[1] < 0 : !( k[0] >= 0 && k[1] < 0 ) ) ) {
			RSD_Rect( x, cy - 17.5f, w, 35.0f, rsdCyan, 0.14f * a );
			RSD_Frame( x, cy - 17.5f, w, 35.0f, 1.5f, rsdCyan, a );
			RSD_Text( RSF_MONO, 17.0f, x + w * 0.5f, cy + 6.0f, RSD_MID, 0.0f, rsdCyan, a * ( 0.6f + 0.4f * sinf( DC->realTime / 120.0f ) ), 0, P_Str( "RS_PRESS" ) );
		} else if ( name[0] ) {
			RSD_Rect( x, cy - 17.5f, w, 35.0f, rsdInk, 0.6f * a );
			RSD_Frame( x, cy - 17.5f, w, 35.0f, 1.5f, h > 0.5f ? rsdCyan : rsdWhite, ( 0.6f + 0.3f * h ) * a );
			P_FitText( RSF_MONO, 17.0f, x + w * 0.5f, cy + 6.0f, RSD_MID, w - 14.0f, rsdWhite, a, 0, name );
		} else {
			RSD_Dash( x, cy - 17.0f, x + w, cy - 17.0f, 1.5f, 6.0f, 5.0f, rsdWhite, 0.28f * a );
			RSD_Dash( x, cy + 17.0f, x + w, cy + 17.0f, 1.5f, 6.0f, 5.0f, rsdWhite, 0.28f * a );
			RSD_Dash( x + 0.5f, cy - 17.0f, x + 0.5f, cy + 17.0f, 1.5f, 6.0f, 5.0f, rsdWhite, 0.28f * a );
			RSD_Dash( x + w - 0.5f, cy - 17.0f, x + w - 0.5f, cy + 17.0f, 1.5f, 6.0f, 5.0f, rsdWhite, 0.28f * a );
			RSD_Text( RSF_MONO, 17.0f, x + w * 0.5f, cy + 6.0f, RSD_MID, 0.0f, rsdWhite, 0.45f * a, 0, P_Str( "RS_UNBOUND" ) );
		}
	}
}

// trilho do deslizante, na medida do desenho
static void P_SliderBox( const itemDef_t *item, const box_t *b, float *x, float *w ) {
	const float num = 88.0f;

	*w = Q_min( 210.0f, b->w * 0.36f );
	if ( item->rsHasColor )		// barras de cor: a linha toda
		*w = b->w - 40.0f - num - ( b->w > 460.0f ? 130.0f : 60.0f );
	*x = b->x + b->w - 20.0f - num - *w;
}

qboolean RS_UI_SliderGeom( itemDef_t *item, float *x, float *w ) {
	const menuDef_t	*m = item ? (const menuDef_t *)item->parent : NULL;
	box_t			b;
	float			x0, x1, y = 0.0f;

	if ( !m || !m->rsWide || item->rsStyle != RSS_ROW )
		return qfalse;
	RS_UI_Page();
	b = P_Box( item );
	P_SliderBox( item, &b, &x0, w );
	x1 = x0 + *w;
	RSD_ToVirtual( &x0, &y );
	y = 0.0f;
	RSD_ToVirtual( &x1, &y );
	*x = x0;
	*w = x1 - x0;
	return qtrue;
}

static void P_Slider( const itemDef_t *item, const box_t *b, float cy, float a, float h ) {
	const editFieldDef_t	*ed = item->typeData.edit;
	const qboolean			pt = DC->getCVarString ? ( P_Cvar( "ui_rsLang" )[0] == 'p' ? qtrue : qfalse ) : qfalse;
	float					x, w, v = 0.0f, f = 0.0f;
	char					num[32], *p;

	P_SliderBox( item, b, &x, &w );
	if ( ed && item->cvar ) {
		v = DC->getCVarValue( item->cvar );
		f = ed->maxVal > ed->minVal ? Com_Clamp( 0.0f, 1.0f, ( v - ed->minVal ) / ( ed->maxVal - ed->minVal ) ) : 0.0f;
	}
	RSD_Rect( x, cy - 1.0f, w, 2.0f, rsdWhite, 0.3f * a );
	if ( f > 0.0f )
		RSD_Para( x - 4.0f, cy - 4.0f, w * f + 6.0f, 8.0f, 6.0f, P_Accent( item ), a );
	RSD_Dia( x + w * f, cy, 9.0f + 2.0f * h, 9.0f + 2.0f * h, rsdWhite, a );
	if ( ed && ed->maxVal <= 1.0f )
		Com_sprintf( num, sizeof( num ), "%d%%", (int)( f * 100.0f + 0.5f ) );
	else if ( ed && ed->maxVal - ed->minVal < 10.0f )
		Com_sprintf( num, sizeof( num ), "%.1f", v );
	else
		Com_sprintf( num, sizeof( num ), "%d", (int)floorf( v + 0.5f ) );
	if ( pt )
		for ( p = num; *p; p++ )
			if ( *p == '.' )
				*p = ',';
	if ( item->rsUnit )
		Q_strcat( num, sizeof( num ), va( " %s", item->rsUnit ) );
	RSD_Text( RSF_MONO, 20.0f, b->x + b->w - 20.0f, cy + 7.0f, RSD_RIGHT, 0.0f, rsdWhite, a, 0, num );
}

// campo de texto: o fim aparece quando não cabe, com o cursor
static void P_Field( const itemDef_t *item, float x, float right, float cy, float size, float a, float h ) {
	const qboolean	editing = RS_IsEditing( (itemDef_t *)item ), secret = ( item->cvar && Q_stristr( item->cvar, "password" ) ) ? qtrue : qfalse;
	const char		*text = P_Cvar( item->cvar );
	char			shown[256], pre[256];
	const int		cursor = item->cursorPos;
	int				start = 0, len, i;
	float			w, tx;

	Q_strncpyz( shown, text, sizeof( shown ) );
	len = (int)strlen( shown );
	if ( secret )
		for ( i = 0; i < len; i++ )
			shown[i] = '*';
	while ( start < len && RSD_TextWidth( RSF_TEXTB, size, 0.0f, 0, shown + start ) > right - x - 10.0f )
		start++;
	w = RSD_TextWidth( RSF_TEXTB, size, 0.0f, 0, shown + start );
	RSD_Rect( x, cy + size * 0.85f, right - x, 1.5f, editing ? rsdCyan : rsdWhite, ( editing ? 1.0f : 0.45f + 0.3f * h ) * a );
	tx = right - 6.0f - w;
	RSD_Text( RSF_TEXTB, size, tx, cy + size * 0.36f, RSD_LEFT, 0.0f, rsdWhite, a, 0, shown + start );
	if ( editing && ( ( DC->realTime / 500 ) & 1 ) == 0 ) {
		Q_strncpyz( pre, shown + start, sizeof( pre ) );
		pre[Com_Clampi( 0, (int)strlen( pre ), cursor - start )] = 0;
		RSD_Rect( tx + RSD_TextWidth( RSF_TEXTB, size, 0.0f, 0, pre ) + 1.0f, cy - size * 0.62f, 2.0f, size * 1.24f, rsdCyan, a );
	}
}

static const char *P_Gametype( int gt ) {
	static const char *const names[] = { "FFA", "HOLOCRON", "JEDIMASTER", "DUEL", "POWERDUEL", "SINGLE", "TEAM", "SIEGE", "CTF", "CTY" };

	return ( gt < 0 || gt >= (int)ARRAY_LEN( names ) ) ? P_Str( "RS_SB_ALLMODES" ) : P_Str( va( "RS_GT_%s", names[gt] ) );
}

// valor de um campo que o jogo desenhava por conta própria; NULL = não aparece
static const char *P_OwnerDraw( const itemDef_t *item, const float **color ) {
	const int	od = item->window.ownerDraw;
	const char	*v;
	int			num = 0;

	*color = rsdWhite;
	switch ( od ) {
	case UI_NETSOURCE:
		switch ( UI_RsNetSource( &num ) ) {
		case 1:		return num > 1 ? va( "%s %d", P_Str( "RS_SB_SRC_NET" ), num ) : P_Str( "RS_SB_SRC_NET" );
		case 2:		return P_Str( "RS_SB_SRC_FAV" );
		default:	return P_Str( "RS_SB_SRC_LAN" );
		}
	case UI_NETFILTER:
		v = UI_RsNetFilter();
		return v ? v : P_Str( "RS_SB_ALLGAMES" );
	case UI_JOINGAMETYPE:
		return P_Gametype( UI_RsJoinGametype() );
	case UI_NETGAMETYPE:
	case UI_GAMETYPE:
		UI_RsOwnerDrawInfo( od, &num );
		return P_Gametype( num );
	case UI_SKILL:
	case UI_BOTSKILL:
		UI_RsOwnerDrawInfo( od, &num );
		return P_Str( va( "RS_SKILL_%d", num ) );
	case UI_BOTNAME:
	case UI_ALLMAPS_SELECTION:
		v = UI_RsOwnerDrawInfo( od, &num );
		return v ? v : "";
	case UI_FORCE_MASTERY_SET:
	case UI_FORCE_RANK:
		UI_RsOwnerDrawInfo( od, &num );
		return P_Str( va( "RS_FM_%d", num ) );
	case UI_REDBLUE:
		UI_RsOwnerDrawInfo( od, &num );
		*color = num == TEAM_RED ? rsdRed : rsdBlue;
		return P_Str( num == TEAM_RED ? "RS_TC_RED" : "RS_TC_BLUE" );
	case UI_FORCE_SIDE:
		UI_RsOwnerDrawInfo( od, &num );
		*color = num == FORCE_DARKSIDE ? rsdRed : rsdCyan;
		return P_Str( num == FORCE_DARKSIDE ? "RS_FC_DARK" : "RS_FC_LIGHT" );
	case UI_JEDI_NONJEDI:
		if ( UI_RsOwnerDrawInfo( od, &num ) )
			return NULL;		// modo Jedi x não-Jedi desligado no servidor
		return P_Str( num == 1 ? "RS_FC_JEDI" : "RS_FC_NONJEDI" );
	case UI_FORCE_POINTS:
		UI_RsOwnerDrawInfo( od, &num );
		return va( "%d", num );
	case UI_SKIN_COLOR:
		UI_RsOwnerDrawInfo( od, &num );
		*color = num == TEAM_RED ? rsdRed : num == TEAM_BLUE ? rsdBlue : rsdWhite;
		return P_Str( num == TEAM_RED ? "RS_TC_RED" : num == TEAM_BLUE ? "RS_TC_BLUE" : "RS_TC_DEFAULT" );
	default:
		return "";
	}
}

static void P_Pips( float right, float cy, int n, const vec4_t color, float a ) {
	int i;

	for ( i = 0; i < 3; i++ ) {
		const float x = right - 96.0f + i * 31.0f;

		if ( i < n )
			RSD_Para( x, cy - 7.0f, 30.0f, 14.0f, 9.0f, color, a );
		else {
			RSD_Para( x, cy - 7.0f, 30.0f, 14.0f, 9.0f, rsdWhite, 0.06f * a );
			RSD_ParaLine( x, cy - 7.0f, 30.0f, 14.0f, 9.0f, 1.5f, rsdWhite, 0.45f * a );
		}
	}
}

static qboolean P_IsSlot( int od ) {
	return ( ( od >= UI_BLUETEAM1 && od <= UI_BLUETEAM5 ) || ( od >= UI_BLUETEAM6 && od <= UI_BLUETEAM8 ) || ( od >= UI_REDTEAM1 && od <= UI_REDTEAM5 )
		|| ( od >= UI_REDTEAM6 && od <= UI_REDTEAM8 ) ) ? qtrue : qfalse;
}

static void P_Row( itemDef_t *item, float a, float h ) {
	const box_t		b = P_Box( item );
	const float		cy = b.y + b.h * 0.5f, right = b.x + b.w - 20.0f;
	const qboolean	disabled = P_Disabled( item );
	const char		*label = P_Label( item ), *v;
	const float		*color;
	float			lw = b.w * 0.6f, x, w;
	int				num;

	if ( disabled ) {
		a *= ( item->cvar && RS_UI_RuleState( item->cvar ) == 2 ) ? 0.75f : 0.35f;	// só para ver: dá para ler
		h = 0.0f;
	}
	RSD_Rect( b.x, b.y + b.h - 1.0f, b.w, 1.0f, rsdWhite, 0.07f * ( 1.0f - h ) * a );
	if ( h > 0.01f ) {
		P_Glow( b.x, b.y, b.w, b.h, 0.18f * h * a, 0.04f * h * a );
		RSD_Rect( b.x, b.y, 4.0f, b.h, rsdCyan, h * a );
	}

	// vagas de uma partida: número, quem está nela e o tipo
	if ( item->type == ITEM_TYPE_OWNERDRAW && P_IsSlot( item->window.ownerDraw ) ) {
		v = UI_RsOwnerDrawInfo( item->window.ownerDraw, &num );
		RSD_Text( RSF_MONO, 18.0f, b.x + 20.0f, cy + 6.5f, RSD_LEFT, 0.0f, rsdWhite, 0.65f * a, 0, label );
		RSD_Text( RSF_TEXTB, 20.0f, b.x + 56.0f, cy + 7.2f, RSD_LEFT, 0.0f, rsdWhite, a * ( num < 0 ? 0.55f : 1.0f ), 0, v ? v : num == 1 ? P_Str( "RS_CG_OPEN" ) : "-" );
		P_Choice( item, right, cy, b.w * 0.4f, P_Str( v ? "RS_CG_BOT" : num < 0 ? "RS_CG_CLOSED" : "RS_CG_HUMAN" ), num == 1 ? rsdCyan : rsdWhite, a * ( num < 0 ? 0.6f : 1.0f ), h );
		return;
	}

	if ( item->type == ITEM_TYPE_SLIDER ) {
		P_SliderBox( item, &b, &x, &w );
		lw = x - b.x - 34.0f;
	} else if ( item->type == ITEM_TYPE_BIND )
		lw = b.w - 40.0f - 290.0f;
	P_FitText( RSF_TEXT, 20.0f, b.x + 20.0f, cy + 7.2f, RSD_LEFT, lw, rsdWhite, a * ( 0.84f + 0.16f * h ), 0, label );

	if ( item->cvar && RS_UI_RuleState( item->cvar ) == 1 ) {
		RSD_Text( RSF_TEXT, 19.0f, right, cy + 7.0f, RSD_RIGHT, 0.0f, rsdWhite, a, 0, P_Str( "RS_SV_HIDDEN" ) );
		return;
	}
	switch ( item->type ) {
	case ITEM_TYPE_BIND:		P_Bind( item, right, cy, a, h ); break;
	case ITEM_TYPE_YESNO:		P_YesNo( item, right, cy, a, h ); break;
	case ITEM_TYPE_SLIDER:		P_Slider( item, &b, cy, a, h ); break;
	case ITEM_TYPE_MULTI:
		w = RSD_TextWidth( RSF_TEXT, 20.0f, 0.0f, 0, label );
		P_Choice( item, right, cy, Q_max( b.w - w - 110.0f, b.w * 0.3f ), P_Tr( Item_Multi_Setting( item ) ), item->rsHasColor ? item->rsColor : rsdWhite, a, h );
		break;
	case ITEM_TYPE_EDITFIELD:
	case ITEM_TYPE_NUMERICFIELD:
		w = RSD_TextWidth( RSF_TEXT, 20.0f, 0.0f, 0, label );
		w = item->type == ITEM_TYPE_NUMERICFIELD ? 110.0f : Q_min( b.w - w - 64.0f, b.w * 0.62f );
		P_Field( item, right - w, right, cy, 20.0f, a, h );
		break;
	case ITEM_TYPE_OWNERDRAW:
		if ( item->window.ownerDraw >= UI_FORCE_RANK_HEAL && item->window.ownerDraw <= UI_FORCE_RANK_SABERTHROW ) {
			v = UI_RsOwnerDrawInfo( item->window.ownerDraw, &num );
			P_Pips( right, cy, num, rsdCyan, v ? a * 0.4f : a );
			break;
		}
		v = P_OwnerDraw( item, &color );
		if ( v ) {
			w = RSD_TextWidth( RSF_TEXT, 20.0f, 0.0f, 0, label );
			if ( item->window.flags & WINDOW_DECORATION )
				RSD_Text( RSF_TEXTB, 20.0f, right, cy + 7.2f, RSD_RIGHT, 0.0f, color, a, 0, v );
			else
				P_Choice( item, right, cy, Q_max( b.w - w - 110.0f, b.w * 0.3f ), v, color, a, h );
		}
		break;
	default:
		if ( item->rsSub )
			RSD_Text( RSF_TEXT, 19.0f, right - ( item->type == ITEM_TYPE_BUTTON ? 22.0f : 0.0f ), cy + 7.0f, RSD_RIGHT, 0.0f, rsdWhite, 0.72f * a, 0, P_Tr( item->rsSub ) );
		if ( item->type == ITEM_TYPE_BUTTON )
			RSD_Tri( right - 5.0f, cy, 12.0f, 9.0f, (float)M_PI * 0.5f, h > 0.5f ? rsdCyan : rsdWhite, a * ( 0.7f + 0.3f * h ) );
		break;
	}
}

// filtro da lista de servidores: botão com o valor
static void P_Drop( itemDef_t *item, float a, float h ) {
	const box_t	b = P_Box( item );
	const float	*color, cy = b.y + b.h * 0.5f;
	const char	*v = P_OwnerDraw( item, &color );

	RSD_Para( b.x, b.y, b.w, b.h, 12.0f, rsdWhite, ( 0.08f + 0.10f * h ) * a );
	P_FitText( RSF_TEXTB, 19.0f, b.x + 26.0f, cy + 7.0f, RSD_LEFT, b.w - 74.0f, rsdWhite, a, 0, v ? v : "" );
	RSD_Tri( b.x + b.w - 30.0f, cy, 12.0f, 9.0f, (float)M_PI, h > 0.5f ? rsdCyan : rsdWhite, a );
}

static void P_KV( const itemDef_t *item, float a ) {
	const box_t	b = P_Box( item );
	const char	*v = "-";
	char		val[256], *p;

	if ( item->cvar && RS_UI_RuleState( item->cvar ) == 1 )
		v = P_Str( "RS_SV_HIDDEN" );
	else if ( item->type == ITEM_TYPE_MULTI && item->typeData.multi && item->cvar ) {
		if ( P_Cvar( item->cvar )[0] )
			v = P_Tr( Item_Multi_Setting( (itemDef_t *)item ) );
	} else if ( item->cvar && P_Cvar( item->cvar )[0] ) {
		Q_strncpyz( val, P_Cvar( item->cvar ), sizeof( val ) );
		if ( item->rsUnit && !Q_stricmp( item->rsUnit, "ms" ) && atoi( val ) >= 1000 ) {	// 1500 ms: 1,5 s
			Com_sprintf( val, sizeof( val ), "%g s", atoi( val ) / 1000.0f );
			if ( P_Cvar( "ui_rsLang" )[0] == 'p' )
				for ( p = val; *p; p++ )
					if ( *p == '.' )
						*p = ',';
		} else if ( item->rsUnit )
			Q_strcat( val, sizeof( val ), va( item->rsUnit[0] == '%' ? "%s" : " %s", P_Tr( item->rsUnit ) ) );
		v = val;
	}
	P_KeyValue( b.x, b.y, b.w, b.h, P_Label( item ), v, item->rsHasColor ? item->rsColor : rsdWhite, qfalse, a );
}

static void P_Text( const itemDef_t *item, float a ) {
	static const rsdFont_t map[] = { RSF_CAPS, RSF_BOLD, RSF_TEXT, RSF_TEXTB, RSF_MONO, RSF_CAPS };
	const box_t			b = P_Box( item );
	const int			f = item->iMenuFont >= RS_FONT_FIRST && item->iMenuFont <= RS_FONT_LAST ? item->iMenuFont - RS_FONT_FIRST : 2;
	const rsdFont_t		font = map[f];
	const float			size = item->textscale * 10.0f;
	const char			*text = ( !item->text || !item->text[0] ) && item->cvar ? P_Tr( P_Cvar( item->cvar ) ) : P_Label( item );
	const float			*color;
	float				x = b.x;
	rsdAlign_t			align = RSD_LEFT;

	if ( item->type == ITEM_TYPE_OWNERDRAW )	// número que o jogo calcula (pontos da Força)
		text = P_OwnerDraw( item, &color );
	if ( !text )
		return;
	if ( item->window.flags & WINDOW_AUTOWRAPPED ) {
		P_Wrap( font, size, b.x, b.y + size, b.w, floorf( size * 1.45f ), item->window.foreColor, a, Q_max( 1, (int)( b.h / ( size * 1.45f ) + 0.2f ) ), text );
		return;
	}
	if ( item->textalignment == ITEM_ALIGN_CENTER ) {
		align = RSD_MID;
		x += b.w * 0.5f;
	} else if ( item->textalignment == ITEM_ALIGN_RIGHT ) {
		align = RSD_RIGHT;
		x += b.w;
	}
	if ( f == 5 )
		RSD_Text( font, size, x, b.y + b.h * 0.5f + size * 0.33f, align, 0.16f, item->window.foreColor, a, RSD_UPPER, text );
	else
		P_FitText( font, size, x, b.y + b.h * 0.5f + size * 0.35f, align, b.w, item->window.foreColor, a, RSD_COLORS, text );
	if ( item->rsUnit )	// o que o número conta, logo depois dele
		RSD_Text( RSF_TEXT, 20.0f, x + RSD_TextWidth( font, size, 0.0f, RSD_COLORS, text ) + 16.0f, b.y + b.h * 0.5f + size * 0.35f, RSD_LEFT, 0.0f, rsdWhite, 0.8f * a, 0, P_Tr( item->rsUnit ) );
}

// opção grande: preset de regras, equipe, votação
static void P_Option( itemDef_t *item, float a, float h ) {
	const box_t		b = P_Box( item );
	const qboolean	sel = P_Selected( item );
	const float		*accent = item->rsHasColor ? item->rsColor : rsdWhite, k = sel ? 1.0f : h;
	char			sub[256];

	if ( P_Disabled( item ) )
		a *= 0.35f;
	RSD_Rect( b.x, b.y, b.w, b.h, rsdWhite, 0.05f * ( 1.0f - k ) * a );
	RSD_Rect( b.x, b.y, b.w, b.h, item->rsHasColor ? accent : rsdCyan, 0.17f * k * a );
	RSD_Rect( b.x, b.y, 4.0f, b.h, k > 0.5f && !item->rsHasColor ? rsdCyan : accent, a * ( item->rsHasColor || k > 0.5f ? 1.0f : 0.35f ) );
	if ( !item->rsSub ) {
		P_FitText( RSF_BOLD, 25.0f, b.x + 22.0f, b.y + b.h * 0.5f + 8.0f, RSD_LEFT, b.w - 44.0f, rsdWhite, a, 0, P_Label( item ) );
		return;
	}
	Q_strncpyz( sub, P_Tr( item->rsSub ), sizeof( sub ) );
	if ( item->rsUnit )
		Q_strcat( sub, sizeof( sub ), va( " %s", P_Tr( item->rsUnit ) ) );
	P_FitText( RSF_BOLD, 25.0f, b.x + 22.0f, b.y + b.h * 0.5f - 4.0f, RSD_LEFT, b.w - 44.0f, rsdWhite, a, 0, P_Label( item ) );
	P_FitText( RSF_TEXT, 18.0f, b.x + 22.0f, b.y + b.h * 0.5f + 22.0f, RSD_LEFT, b.w - 40.0f, rsdWhite, 0.80f * a, 0, sub );
}

// ---------------------------------------------------------------------------
// painel de detalhe, com a HUD de exemplo
// ---------------------------------------------------------------------------

// mira do Resolve, a mesma do cgame (CG_RsDrawCross)
void RS_UI_Cross( float cx, float cy, float size, const vec4_t color, float a ) {
	const float gap = size * 0.21f, len = size * 0.24f, t = Q_max( 2.0f, size * 0.055f );

	RSD_Rect( cx - gap - len, cy - t * 0.5f, len, t, color, a );
	RSD_Rect( cx + gap, cy - t * 0.5f, len, t, color, a );
	RSD_Rect( cx - t * 0.5f, cy - gap - len, t, len, color, a );
	RSD_Rect( cx - t * 0.5f, cy + gap, t, len, color, a );
	RSD_Dia( cx, cy, t * 1.1f, t * 1.1f, color, a );
}

// a HUD com as opções de agora, sobre a foto de um mapa
static void P_Preview( const itemDef_t *f, float x, float y, float w, float h, float a ) {
	const float		k = w / 1920.0f, s = DC->getCVarValue( "rs_hudScale" ), e = k * 1.75f * Com_Clamp( 0.5f, 1.5f, s ), bottom = y + h - 60.0f * k;
	const qboolean	cb = DC->getCVarValue( "rs_hudColorblind" ) != 0.0f ? qtrue : qfalse, center = DC->getCVarValue( "rs_hudStyle" ) != 1.0f ? qtrue : qfalse;
	const float		cx = x + w * 0.5f, cy = y + h * 0.42f;
	float			px;
	int				i;

	if ( pShotCount )
		P_Cover( x, y, w, h, pShots[pShotIndex], 4.0f / 3.0f, 1.0f, 0.0f, 0.0f, colorWhite, 0.85f * a );
	else
		RSD_Rect( x, y, w, h, rsdBlack, 0.5f * a );
	RSD_PicST( x, y + h * 0.55f, w, h * 0.45f, 0, 1, 1, 0, rsdImg.gradV, rsdInk, 0.85f * a );
	RSD_Frame( x, y, w, h, 1.0f, rsdWhite, 0.2f * a );

	if ( f->cvar && ( Q_stristr( f->cvar, "crosshair" ) ) ) {	// a mira escolhida, no tamanho e na cor
		const float	size = DC->getCVarValue( "cg_crosshairSize" ) * 1.6f, op = a * Com_Clamp( 0.1f, 1.0f, DC->getCVarValue( "rs_crosshairAlpha" ) );
		vec4_t		c = { 1, 1, 1, 1 };
		const int	idx = UI_RsCrosshairIndex();

		if ( DC->getCVarValue( "rs_crosshairColor" ) ) {
			c[0] = DC->getCVarValue( "rs_crosshairR" ) / 255.0f;
			c[1] = DC->getCVarValue( "rs_crosshairG" ) / 255.0f;
			c[2] = DC->getCVarValue( "rs_crosshairB" ) / 255.0f;
		}
		if ( UI_RsCrosshairIsOwn( idx ) )
			RS_UI_Cross( x + w * 0.5f, y + h * 0.5f, size, c, op );
		else if ( idx > 0 )
			RSD_Pic( x + ( w - size ) * 0.5f, y + ( h - size ) * 0.5f, size, size, UI_RsCrosshairImage( idx ), c, op );
		return;
	}

	// vida, escudo e Força
	px = x + 66.0f * k;
	RSD_DiaLine( px + 22.0f * e, bottom - 20.0f * e, 20.0f * e, 26.0f * e, 2.0f * e, rsdWhite, 0.8f * a );
	RSD_Dia( px + 22.0f * e, bottom - 20.0f * e, 11.0f * e, 16.0f * e, rsdAmber, a );
	for ( i = 0; i < 4; i++ )
		RSD_Para( px + ( 52.0f + i * 58.0f ) * e, bottom - 42.0f * e, 60.0f * e, 18.0f * e, 10.0f * e, i == 3 ? rsdRed : rsdWhite, a );
	RSD_Para( px + 48.0f * e, bottom - 20.0f * e, 160.0f * e, 4.0f * e, 2.0f * e, rsdCyan, a );
	for ( i = 0; i < 5; i++ )
		RSD_Para( px + ( 42.0f + i * 46.0f ) * e, bottom - 11.0f * e, 44.0f * e, 10.0f * e, 6.0f * e, rsdCyan, a * ( i == 4 ? 0.35f : 1.0f ) );
	RSD_Text( RSF_BOLD, 27.0f * e, px + 298.0f * e, bottom - 22.0f * e, RSD_LEFT, 0.0f, rsdWhite, a, 0, "84" );
	// estilo de luta
	RSD_Text( RSF_BOLD, 30.0f * e, x + w - 66.0f * k, bottom - 14.0f * e, RSD_RIGHT, 0.04f, rsdAmber, a, RSD_UPPER, P_Str( "RS_ST_MEDIUM" ) );
	// Postura no centro
	if ( center && DC->getCVarValue( "rs_hudPosture" ) ) {
		RSD_Dia( cx, bottom - 12.0f * e, 8.0f * e, 11.0f * e, rsdAmber, a );
		RSD_Para( cx - 132.0f * e, bottom - 18.0f * e, 116.0f * e, 11.0f * e, -6.0f * e, rsdAmber, a );
		RSD_Para( cx + 16.0f * e, bottom - 18.0f * e, 116.0f * e, 11.0f * e, 6.0f * e, rsdAmber, a );
		RSD_Rect( cx - 200.0f * e, bottom - 8.0f * e, 400.0f * e, 1.5f * e, rsdWhite, 0.3f * a );
	}
	if ( DC->getCVarValue( "rs_hudRing" ) ) {
		RSD_Circle( cx, cy, 34.0f * e, 1.5f * e, rsdWhite, 0.35f * a );
		RSD_Arc( cx, cy, 34.0f * e, 0.0f, (float)M_PI * 1.1f, 4.0f * e, rsdCyan, a );
	}
	RS_UI_Cross( cx, cy, 16.0f * e, colorWhite, a );
	if ( DC->getCVarValue( "rs_hudText" ) )
		RSD_Text( RSF_BOLD, 26.0f * e, cx, cy + 74.0f * e, RSD_MID, 0.12f, cb ? rsdWhite : rsdCyan, a, RSD_UPPER, va( "%s +15", P_Str( "RS_PV_BLOCK" ) ) );
	if ( DC->getCVarValue( "rs_hudTiming" ) )
		for ( i = 0; i < 10; i++ )
			RSD_Para( cx + ( -86.0f + i * 17.0f ) * e, cy + 88.0f * e, 16.0f * e, 6.0f * e, 4.0f * e, i % 4 == 0 ? rsdWhite : i == 5 ? rsdRed : rsdCyan, a );
	if ( DC->getCVarValue( "rs_hudEnemy" ) ) {
		const float ex = x + w * 0.76f, ey = y + h * 0.26f;

		RSD_Text( RSF_TEXTB, 15.0f * e, ex, ey - 10.0f * e, RSD_MID, 0.0f, rsdWhite, a, 0, "Tavion" );
		RSD_Dia( ex, ey, 4.5f * e, 6.0f * e, rsdWhite, a );
		RSD_Para( ex - 38.0f * e, ey - 3.0f * e, 30.0f * e, 6.0f * e, -3.0f * e, rsdAmber, a );
		RSD_Para( ex + 8.0f * e, ey - 3.0f * e, 30.0f * e, 6.0f * e, 3.0f * e, rsdAmber, a );
	}
	if ( DC->getCVarValue( "rs_hudFlash" ) == 1.0f && f->cvar && !Q_stricmp( f->cvar, "rs_hudFlash" ) )
		RSD_Frame( x, y, w, h, 6.0f, rsdCyan, 0.7f * a );
}

static void P_Detail( itemDef_t *item, float a ) {
	const box_t	b = P_Box( item );
	itemDef_t	*f = P_Focus( (menuDef_t *)item->parent );
	const float	x = b.x + 28.0f, w = b.w - 56.0f;
	const char	*title, *body;
	char		rule[700];
	qboolean	preview, code, keys, force;
	int			tl, bl, k1, k2, i;
	float		h, y;

	if ( !f || ( !f->descText && !f->text ) || ( f->rsStyle != RSS_ROW && !f->descText ) ) {
		body = P_Tr( item->rsSub ? item->rsSub : "@RS_DETAIL_EMPTY" );
		bl = P_Lines( RSF_TEXT, 20.0f, w, 8, body );
		P_Panel( b.x, b.y, b.w, 56.0f + bl * 29.0f, rsdCyan, 0.72f, a );
		P_Wrap( RSF_TEXT, 20.0f, x, b.y + 48.0f, w, 29.0f, rsdWhite, 0.80f * a, 8, body );
		return;
	}
	title = P_Label( f );
	body = f->descText ? P_Tr( f->descText ) : "";
	if ( P_RuleState( f ) == 1 || P_RuleState( f ) == 2 ) {
		Com_sprintf( rule, sizeof( rule ), "%s%s%s", body, body[0] ? " " : "", P_Str( "RS_SV_ONLYOWNER" ) );
		body = rule;
	}
	preview = ( f->cvar && ( !Q_stricmpn( f->cvar, "rs_hud", 6 ) || Q_stristr( f->cvar, "crosshair" ) ) && Q_stricmp( f->cvar, "rs_hudVehicle" )
		&& Q_stricmp( f->cvar, "rs_hudChatScale" ) && Q_stricmp( f->cvar, "rs_hudDuel" ) ) ? qtrue : qfalse;
	keys = ( f->type == ITEM_TYPE_BIND && f->cvar ) ? qtrue : qfalse;
	code = ( f->cvar && RS_UI_RuleState( f->cvar ) != 1 && !keys && f->type != ITEM_TYPE_BUTTON && Q_stricmpn( f->cvar, "ui_", 3 ) && f->type != ITEM_TYPE_EDITFIELD ) ? qtrue : qfalse;
	force = ( f->type == ITEM_TYPE_OWNERDRAW && f->window.ownerDraw >= UI_FORCE_RANK_HEAL && f->window.ownerDraw <= UI_FORCE_RANK_SABERTHROW ) ? qtrue : qfalse;
	tl = P_Lines( RSF_BOLD, 30.0f, w, 2, title );
	bl = body[0] ? P_Lines( RSF_TEXT, 20.0f, w, 14, body ) : 0;
	h = 26.0f + ( preview ? w * 9.0f / 16.0f + 22.0f : 0.0f ) + tl * 33.0f + 8.0f + bl * 29.0f + ( code ? 40.0f : 0.0f ) + ( keys ? 62.0f : 0.0f ) + ( force ? 180.0f : 0.0f ) + 26.0f;
	P_Panel( b.x, b.y, b.w, h, item->rsHasColor ? item->rsColor : rsdCyan, 0.72f, a );
	y = b.y + 26.0f;
	if ( preview ) {
		P_Preview( f, x, y, w, w * 9.0f / 16.0f, a );
		y += w * 9.0f / 16.0f + 22.0f;
	}
	P_Wrap( RSF_BOLD, 30.0f, x, y + 25.0f, w, 33.0f, rsdWhite, a, 2, title );
	y += tl * 33.0f + 8.0f;
	P_Wrap( RSF_TEXT, 20.0f, x, y + 21.0f, w, 29.0f, rsdWhite, 0.84f * a, 14, body );
	y += bl * 29.0f;
	if ( code )
		RSD_Text( RSF_MONO, 17.0f, x, y + 34.0f, RSD_LEFT, 0.0f, rsdCyan, a, 0, RSD_Fit( RSF_MONO, 17.0f, 0.0f, 0, va( "%s %s", f->cvar, P_Cvar( f->cvar ) ), w ) );
	if ( force ) {
		const int power = f->window.ownerDraw - UI_FORCE_RANK - 1;

		P_Section( x, y + 22.0f, w, P_Str( "RS_FC_COST" ), rsdCyan, a );
		for ( i = 1; i <= 3; i++ )
			P_KeyValue( x, y + 48.0f + ( i - 1 ) * 44.0f, w, 44.0f, va( P_Str( "RS_FC_LEVEL" ), i ), va( "%d", bgForcePowerCost[power][i] ), rsdWhite, qtrue, a );
	}
	if ( keys ) {
		char names[96], one[32];

		RS_GetBindKeys( f->cvar, &k1, &k2 );
		names[0] = 0;
		if ( k1 >= 0 )
			DC->keynumToStringBuf( k1, names, 32 );
		if ( k2 >= 0 ) {
			DC->keynumToStringBuf( k2, one, sizeof( one ) );
			Q_strcat( names, sizeof( names ), va( " / %s", one ) );
		}
		P_KeyValue( x, y + 14.0f, w, 46.0f, P_Str( "RS_KEYS" ), names[0] ? names : P_Str( "RS_UNBOUND" ), names[0] ? rsdWhite : rsdAmber, qtrue, a );
	}
}

static void P_Caption( const itemDef_t *item, float a ) {
	const box_t	b = P_Box( item );
	itemDef_t	*f = P_Focus( (menuDef_t *)item->parent );

	if ( f && f->descText )
		P_Wrap( RSF_TEXT, 18.0f, b.x, b.y + 18.0f, b.w, 26.0f, rsdWhite, 0.78f * a, Q_max( 1, (int)( b.h / 26.0f ) ), P_Tr( f->descText ) );
}

// ---------------------------------------------------------------------------
// jogador, servidor, votação
// ---------------------------------------------------------------------------
static void P_PlayerCard( itemDef_t *item, float a, float h ) {
	const box_t	b = P_Box( item );
	const float	r = b.h * 0.5f, cy = b.y + r, tx = b.x + b.h + 18.0f;
	char		clean[64], model[64], ini[2], *slash;

	Q_strncpyz( clean, P_Cvar( "name" ), sizeof( clean ) );
	Q_StripColor( clean );
	Q_strncpyz( model, P_Cvar( "model" ), sizeof( model ) );
	slash = strchr( model, '/' );
	if ( slash )
		*slash = 0;
	model[0] = (char)toupper( (unsigned char)model[0] );
	ini[0] = clean[0] ? (char)toupper( (unsigned char)clean[0] ) : '?';
	ini[1] = 0;
	RSD_Dia( b.x + r, cy, r * 0.92f, r * 0.92f, h > 0.01f ? rsdCyan : rsdInk, a * ( h > 0.01f ? 0.25f * h : 0.8f ) );
	RSD_DiaLine( b.x + r, cy, r * 0.92f, r * 0.92f, 3.0f, rsdCyan, a );
	RSD_Text( RSF_BOLD, r * 0.87f, b.x + r, cy + r * 0.29f, RSD_MID, 0.0f, rsdWhite, a, 0, ini );
	P_FitText( RSF_BOLD, 28.0f, tx, cy - 3.0f, RSD_LEFT, b.x + b.w - tx, h > 0.5f ? rsdCyan : rsdWhite, a, RSD_COLORS, P_Cvar( "name" ) );
	P_FitText( RSF_TEXT, 20.0f, tx, cy + 25.0f, RSD_LEFT, b.x + b.w - tx, rsdWhite, 0.84f * a, 0, model );
}

static const char *P_Seconds( const char *ms ) {
	static char buf[4][32];
	static int	at;
	char		*p;

	at = ( at + 1 ) & 3;
	if ( !ms[0] )
		return "-";
	if ( atoi( ms ) < 1000 )
		Com_sprintf( buf[at], sizeof( buf[at] ), "%s ms", ms );
	else {
		Com_sprintf( buf[at], sizeof( buf[at] ), "%g s", atoi( ms ) / 1000.0f );
		if ( P_Cvar( "ui_rsLang" )[0] == 'p' )
			for ( p = buf[at]; *p; p++ )
				if ( *p == '.' )
					*p = ',';
	}
	return buf[at];
}

static void P_ServerInfo( const itemDef_t *item, float a ) {
	const box_t	b = P_Box( item );
	const float	x = b.x + 28.0f, w = b.w - 56.0f;
	static char	info[MAX_INFO_STRING], sys[BIG_INFO_STRING];
	char		one[MAX_INFO_STRING], name[96], map[MAX_QPATH];	// cópias: Info_ValueForKey repete os mesmos dois espaços
	static const char *const shown[] = { "rs_pbWindow", "rs_blockNormalMax", "rs_postureDecay", "rs_breakTime" };
	char		rules[64], val[4][32];
	const char	*slash;
	qboolean	on, hidden;
	int			i, n = 0;
	float		y;

	trap->GetConfigString( CS_SERVERINFO, info, sizeof( info ) );
	trap->GetConfigString( CS_SYSTEMINFO, sys, sizeof( sys ) );
	for ( i = 0; i < MAX_CLIENTS; i++ )
		n += trap->GetConfigString( CS_PLAYERS + i, one, sizeof( one ) ) && one[0];
	rules[0] = 0;
	trap->GetConfigString( CS_RS_RULES, rules, sizeof( rules ) );	// 1.3.4: servidor que controla quem vê as regras dele
	on = ( rules[0] || atoi( Info_ValueForKey( sys, "rs_enable" ) ) ) ? qtrue : qfalse;
	hidden = ( rules[0] && RS_UI_RuleState( "rs_pbWindow" ) == 1 ) ? qtrue : qfalse;
	for ( i = 0; i < 4; i++ ) {
		if ( rules[0] )
			RS_UI_GetCvarString( shown[i], val[i], sizeof( val[i] ) );
		else
			Q_strncpyz( val[i], Info_ValueForKey( sys, shown[i] ), sizeof( val[i] ) );
	}
	Q_strncpyz( name, Info_ValueForKey( info, "sv_hostname" ), sizeof( name ) );
	Q_strncpyz( map, Info_ValueForKey( info, "mapname" ), sizeof( map ) );
	slash = strrchr( map, '/' );

	P_Panel( b.x, b.y, b.w, on && !hidden ? 156.0f + 4 * 44.0f + 22.0f : 220.0f, rsdCyan, 0.72f, a );
	P_FitText( RSF_BOLD, 30.0f, x, b.y + 52.0f, RSD_LEFT, w, rsdWhite, a, RSD_STRIP, name[0] ? name : "Jedi Academy" );
	Com_sprintf( one, sizeof( one ), "%s  ·  %s", P_Gametype( atoi( Info_ValueForKey( info, "g_gametype" ) ) ), va( P_Str( "RS_SI_PLAYERS" ), n, atoi( Info_ValueForKey( info, "sv_maxclients" ) ) ) );
	if ( RSD_TextWidth( RSF_TEXT, 20.0f, 0.0f, 0, va( "%s  ·  %s", slash ? slash + 1 : map, one ) ) <= w )	// o mapa entra quando cabe
		Q_strncpyz( one, va( "%s  ·  %s", slash ? slash + 1 : map, one ), sizeof( one ) );
	P_FitText( RSF_TEXT, 20.0f, x, b.y + 86.0f, RSD_LEFT, w, rsdWhite, 0.84f * a, 0, one );
	P_Section( x, b.y + 116.0f, w, P_Str( "RS_SI_RULES" ), rsdCyan, a );
	y = b.y + 142.0f;
	if ( !on ) {
		P_Wrap( RSF_TEXT, 19.0f, x, y + 26.0f, w, 27.0f, rsdAmber, a, 2, P_Str( "RS_SI_OFF" ) );
		return;
	}
	if ( hidden ) {
		P_Wrap( RSF_TEXT, 19.0f, x, y + 26.0f, w, 27.0f, rsdWhite, 0.8f * a, 2, P_Str( "RS_SI_HIDDEN" ) );
		return;
	}
	P_KeyValue( x, y, w, 44.0f, P_Str( "RS_SI_PERFECT" ), P_Seconds( val[0] ), rsdWhite, qfalse, a );
	P_KeyValue( x, y + 44.0f, w, 44.0f, P_Str( "RS_SI_NORMAL" ), P_Seconds( val[1] ), rsdWhite, qfalse, a );
	P_KeyValue( x, y + 88.0f, w, 44.0f, P_Str( "RS_SI_DECAY" ), va( P_Str( "RS_SI_PERSEC" ), val[2] ), rsdWhite, qfalse, a );
	P_KeyValue( x, y + 132.0f, w, 44.0f, P_Str( "RS_SI_BREAK" ), P_Seconds( val[3] ), rsdWhite, qfalse, a );
}

// a votação aberta, com os votos; ou o aviso de que não há nenhuma
static void P_Vote( const itemDef_t *item, float a ) {
	const box_t	b = P_Box( item );
	char		what[256], buf[64];
	int			yes = 0, no = 0, start = 0, left, total = 0, i;
	float		w = b.w;

	what[0] = 0;
	trap->GetConfigString( CS_VOTE_STRING, what, sizeof( what ) );
	if ( trap->GetConfigString( CS_VOTE_TIME, buf, sizeof( buf ) ) )
		start = atoi( buf );
	if ( ( start && what[0] ) != ( DC->getCVarValue( "ui_rsVote" ) != 0.0f ) )	// Sim e Não só valem com uma votação aberta
		trap->Cvar_Set( "ui_rsVote", start && what[0] ? "1" : "0" );
	if ( !start || !what[0] ) {
		P_Section( b.x, b.y, w, P_Str( "RS_VT_TITLE" ), rsdCyan, a );
		RSD_Text( RSF_BOLD, 34.0f, b.x, b.y + 62.0f, RSD_LEFT, 0.0f, rsdWhite, 0.8f * a, 0, P_Str( "RS_VT_NONE" ) );
		return;
	}
	if ( trap->GetConfigString( CS_VOTE_YES, buf, sizeof( buf ) ) )
		yes = atoi( buf );
	if ( trap->GetConfigString( CS_VOTE_NO, buf, sizeof( buf ) ) )
		no = atoi( buf );
	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		char one[MAX_INFO_STRING];
		total += trap->GetConfigString( CS_PLAYERS + i, one, sizeof( one ) ) && one[0] && !Info_ValueForKey( one, "skill" )[0];
	}
	if ( total < yes + no )
		total = yes + no;
	left = Q_max( 0, 30 - ( (int)DC->getCVarValue( "ui_rsServerTime" ) - start ) / 1000 );
	RSD_Text( RSF_CAPS, 18.0f, b.x, b.y + 14.0f, RSD_LEFT, 0.16f, rsdCyan, a, RSD_UPPER, DC->getCVarValue( "ui_rsServerTime" ) > 0.0f ? va( "%s  ·  %d s", P_Str( "RS_VT_TITLE" ), left ) : P_Str( "RS_VT_TITLE" ) );
	if ( what[0] == '@' ) {	// "@@@TEXTO resto"
		char	key[64], *rest;

		Q_strncpyz( key, what + strspn( what, "@" ), sizeof( key ) );
		rest = strchr( key, ' ' );
		if ( rest )
			*rest = 0;
		Com_sprintf( what, sizeof( what ), "%s%s", P_Str( va( "MP_SVGAME_%s", key ) ), rest ? va( " %s", rest + 1 ) : "" );
	}
	P_FitText( RSF_BOLD, 34.0f, b.x, b.y + 58.0f, RSD_LEFT, w, rsdWhite, a, RSD_STRIP, what );
	RSD_Para( b.x, b.y + 88.0f, w, 14.0f, 10.0f, rsdWhite, 0.12f * a );
	if ( yes && total )
		RSD_Para( b.x, b.y + 88.0f, Q_max( 14.0f, w * yes / total ), 14.0f, 10.0f, rsdCyan, a );
	if ( no && total )
		RSD_Para( b.x + w - Q_max( 14.0f, w * no / total ), b.y + 88.0f, Q_max( 14.0f, w * no / total ), 14.0f, 10.0f, rsdRed, a );
	RSD_Text( RSF_TEXTB, 20.0f, b.x, b.y + 134.0f, RSD_LEFT, 0.0f, rsdWhite, a, 0, va( P_Str( "RS_VT_NYES" ), yes ) );
	RSD_Text( RSF_TEXTB, 20.0f, b.x + w, b.y + 134.0f, RSD_RIGHT, 0.0f, rsdWhite, a, 0, va( P_Str( "RS_VT_NNO" ), no ) );
}

// ---------------------------------------------------------------------------
// listas
// ---------------------------------------------------------------------------

/*
O desenho, o mouse, o teclado e a rolagem saem todos daqui: no jogo base cada um faz a
sua conta, e o quadro aceso podia não ser o que estava debaixo do cursor.
*/
#define P_BAR	22.0f	// faixa da barra de rolagem

typedef struct {
	int			count, cols, rows, first, maxFirst;	// first: primeiro item à vista, sempre começo de linha
	float		x, y, w, h, ew, eh;
	qboolean	horiz, scroll, list;
} grid_t;

static qboolean P_Grid( const itemDef_t *item, grid_t *g ) {
	const listBoxDef_t	*lp = item->typeData.listbox;
	box_t				b;
	float				w, dx, dy, ox = 0.0f, oy = 0.0f;

	if ( ( item->rsStyle != RSS_IMAGELIST && item->rsStyle != RSS_LIST ) || item->type != ITEM_TYPE_LISTBOX || !lp || lp->elementHeight <= 0.0f )
		return qfalse;
	RS_UI_Page();
	b = P_Box( item );
	memset( g, 0, sizeof( *g ) );
	dx = lp->elementWidth;		// medida virtual -> medida do desenho
	dy = lp->elementHeight;
	RSD_FromVirtual( &dx, &dy );
	RSD_FromVirtual( &ox, &oy );
	g->list = item->rsStyle == RSS_LIST ? qtrue : qfalse;
	g->count = DC->feederCount( item->special );
	g->horiz = ( item->window.flags & WINDOW_HORIZONTAL ) && !g->list ? qtrue : qfalse;
	g->x = b.x;
	g->y = b.y;
	g->w = w = b.w;
	g->h = b.h;
	g->ew = g->list ? w : dx - ox;
	g->eh = dy - oy;
	g->cols = g->list ? 1 : Q_max( 1, (int)( w / g->ew + 0.02f ) );
	g->rows = g->horiz ? 1 : Q_max( 1, (int)( b.h / g->eh + 0.02f ) );
	g->scroll = g->count > g->cols * g->rows ? qtrue : qfalse;
	if ( g->horiz )
		g->maxFirst = Q_max( 0, g->count - g->cols );
	else {
		if ( g->scroll )
			w -= P_BAR;
		if ( g->scroll && !g->list )
			g->cols = Q_max( 1, (int)( w / g->ew + 0.2f ) );
		g->ew = w / g->cols;	// as células dividem a largura que sobra
		g->maxFirst = Q_max( 0, ( g->count + g->cols - 1 ) / g->cols - g->rows ) * g->cols;
	}
	g->first = Com_Clampi( 0, g->maxFirst, lp->startPos );
	if ( !g->horiz )
		g->first -= g->first % g->cols;
	return qtrue;
}

// item debaixo do ponto, ou -1
static int P_GridHit( const grid_t *g, float x, float y ) {
	const int	col = x < g->x ? -1 : (int)( ( x - g->x ) / g->ew ), row = y < g->y ? -1 : (int)( ( y - g->y ) / g->eh );
	int			i;

	if ( col < 0 || row < 0 || col >= g->cols || row >= g->rows )
		return -1;
	i = g->first + row * g->cols + col;
	return i < g->count ? i : -1;
}

static void P_GridSelect( itemDef_t *item, int i, itemDef_t *clicked ) {
	const int prev = item->cursorPos;

	item->cursorPos = item->typeData.listbox->cursorPos = i;
	if ( !DC->feederSelection( item->special, i, clicked ) && clicked )
		item->cursorPos = item->typeData.listbox->cursorPos = prev;
}

qboolean RS_UI_GridMax( itemDef_t *item, int *max ) {
	grid_t g;

	if ( !P_Grid( item, &g ) )
		return qfalse;
	*max = g.maxFirst;
	return qtrue;
}

// a barra só existe quando há o que rolar; fora dela, tudo é célula
qboolean RS_UI_GridOver( itemDef_t *item, float x, float y, int *flags ) {
	const rectDef_t	*r = &item->window.rect;
	grid_t			g;
	float			mx = x, my = y, pos, thumb;

	if ( !P_Grid( item, &g ) )
		return qfalse;
	*flags = 0;
	if ( !g.scroll || x < r->x || x > r->x + r->w || y < r->y || y > r->y + r->h )
		return qtrue;
	RSD_FromVirtual( &mx, &my );
	if ( g.horiz ? ( my < g.y + g.eh ) : ( mx < g.x + g.cols * g.ew ) )
		return qtrue;
	pos = g.horiz ? x : y;
	thumb = Item_ListBox_ThumbPosition( item );
	*flags = pos < thumb ? WINDOW_LB_PGUP : pos > thumb + SCROLLBAR_SIZE ? WINDOW_LB_PGDN : WINDOW_LB_THUMB;
	return qtrue;
}

qboolean RS_UI_GridMouse( itemDef_t *item, float x, float y ) {
	grid_t	g;
	int		i;

	if ( !P_Grid( item, &g ) )
		return qfalse;
	RSD_FromVirtual( &x, &y );
	i = P_GridHit( &g, x, y );
	if ( i >= 0 && !g.list )	// na lista, a seleção é outra coisa: só o clique muda
		item->typeData.listbox->cursorPos = i;
	return qtrue;
}

// devolve qfalse se o item não é uma lista nova; *used diz se a tecla foi aproveitada
qboolean RS_UI_GridKey( itemDef_t *item, int key, int *lastClick, qboolean *used ) {
	listBoxDef_t	*lp = item->typeData.listbox;
	grid_t			g;
	int				cur, to, step, page;
	float			mx, my;

	if ( !P_Grid( item, &g ) )
		return qfalse;
	*used = qfalse;
	step = g.horiz ? 1 : g.list ? 3 : g.cols;
	page = g.cols * g.rows;
	lp->startPos = g.first;
	cur = UI_RsFeederCurrent( (int)item->special );
	if ( cur < 0 )
		cur = item->cursorPos;
	to = cur;

	switch ( key ) {
	case A_MWHEELUP:
	case A_MWHEELDOWN:
		lp->startPos = Com_Clampi( 0, g.maxFirst, g.first + ( key == A_MWHEELUP ? -step : step ) );
		*used = lp->startPos != g.first ? qtrue : qfalse;
		return qtrue;
	case A_MOUSE1:
	case A_MOUSE2:
		*used = qtrue;
		if ( item->window.flags & ( WINDOW_LB_PGUP | WINDOW_LB_PGDN ) ) {
			lp->startPos = Com_Clampi( 0, g.maxFirst, g.first + ( ( item->window.flags & WINDOW_LB_PGUP ) ? -page : page ) );
			return qtrue;
		}
		if ( item->window.flags & WINDOW_LB_THUMB )
			return qtrue;
		P_Mouse( &mx, &my );
		to = P_GridHit( &g, mx, my );
		if ( to < 0 || lp->notselectable )
			return qtrue;	// fora das células: não escolhe nada
		if ( DC->realTime < *lastClick && lp->doubleClick && to == item->cursorPos ) {
			Item_RunScript( item, lp->doubleClick );
			*lastClick = 0;
			return qtrue;
		}
		*lastClick = DC->realTime + DOUBLE_CLICK_DELAY;
		P_GridSelect( item, to, item );
		return qtrue;
	case A_CURSOR_LEFT:		case A_KP_4:	if ( g.list ) return qtrue; to = cur - 1; break;
	case A_CURSOR_RIGHT:	case A_KP_6:	if ( g.list ) return qtrue; to = cur + 1; break;
	case A_CURSOR_UP:		case A_KP_8:	if ( g.horiz ) return qtrue; to = cur - g.cols; break;
	case A_CURSOR_DOWN:		case A_KP_2:	if ( g.horiz ) return qtrue; to = cur + g.cols; break;
	case A_HOME:			case A_KP_7:	to = 0; break;
	case A_END:				case A_KP_1:	to = g.count - 1; break;
	case A_PAGE_UP:			case A_KP_9:	to = Q_max( 0, cur - page ); break;
	case A_PAGE_DOWN:		case A_KP_3:	to = Q_min( g.count - 1, cur + page ); break;
	default:
		return qtrue;
	}
	if ( lp->notselectable ) {	// lista só de leitura: as teclas rolam
		lp->startPos = Com_Clampi( 0, g.maxFirst, g.first + ( to - cur ) );
		*used = lp->startPos != g.first ? qtrue : qfalse;
		return qtrue;
	}
	if ( to < 0 || to >= g.count )
		return qtrue;	// na borda, a tecla segue para o próximo item do menu
	*used = qtrue;
	if ( to < g.first )
		lp->startPos = g.horiz ? to : to - to % g.cols;
	else if ( to >= g.first + page )
		lp->startPos = g.horiz ? to - g.cols + 1 : ( to / g.cols - g.rows + 1 ) * g.cols;
	P_GridSelect( item, to, NULL );
	return qtrue;
}

static void P_ScrollBar( itemDef_t *item, const grid_t *g, float a ) {
	const float	thumb = Item_ListBox_ThumbDrawPosition( item );
	float		x = item->window.rect.x, y = item->window.rect.y, x0 = 0.0f, y0 = 0.0f, x1 = SCROLLBAR_SIZE, y1 = SCROLLBAR_SIZE, size;

	if ( !g->scroll || item->typeData.listbox->scrollhidden )
		return;
	RSD_FromVirtual( &x0, &y0 );
	RSD_FromVirtual( &x1, &y1 );
	if ( g->horiz )
		x = thumb;
	else
		y = thumb;
	RSD_FromVirtual( &x, &y );
	if ( g->horiz ) {
		const float cy = ( g->y + g->eh + g->y + g->h ) * 0.5f;

		size = x1 - x0;
		RSD_Rect( g->x, cy - 1.0f, g->w, 2.0f, rsdWhite, 0.18f * a );
		RSD_Rect( x, cy - 3.0f, size, 6.0f, rsdCyan, a );
	} else {
		const float cx = g->x + g->w - 7.0f;

		size = y1 - y0;
		RSD_Rect( cx - 1.0f, g->y, 2.0f, g->h, rsdWhite, 0.18f * a );
		RSD_Rect( cx - 3.0f, y, 6.0f, size, rsdCyan, a );
	}
}

static qboolean P_IsNumber( const char *s ) {
	if ( !s || !*s )
		return qfalse;
	for ( ; *s; s++ )
		if ( !( isdigit( (unsigned char)*s ) || strchr( " ()/.:-", *s ) ) )
			return qfalse;
	return qtrue;
}

static void P_List( itemDef_t *item, float a, float h ) {
	listBoxDef_t	*lp = item->typeData.listbox;
	const qboolean	servers = item->special == FEEDER_SERVERS ? qtrue : qfalse;
	grid_t			g;
	float			mx, my;
	int				i, j, hot;

	if ( !P_Grid( item, &g ) )
		return;
	lp->startPos = g.first;
	lp->endPos = Q_min( g.count, g.first + g.rows );
	lp->drawPadding = 0;
	if ( UI_RsFeederCurrent( (int)item->special ) >= 0 && item->special >= FEEDER_RS_PLAYERS && item->special <= FEEDER_RS_REPORTS )
		item->cursorPos = UI_RsFeederCurrent( (int)item->special );	// 1.3.4: a lista muda enquanto se olha para ela
	if ( item->cursorPos >= g.count && item->cursorPos > 0 ) {
		item->cursorPos = g.count ? g.count - 1 : 0;
		DC->feederSelection( item->special, item->cursorPos, NULL );
	}
	P_Mouse( &mx, &my );
	hot = ( item->window.flags & WINDOW_MOUSEOVER ) ? P_GridHit( &g, mx, my ) : -1;

	for ( i = g.first; i < lp->endPos; i++ ) {
		const float		y = g.y + ( i - g.first ) * g.eh, size = g.eh < 38.0f ? 17.0f : g.eh < 44.0f ? 18.0f : 19.0f, base = y + g.eh * 0.5f + size * 0.36f;
		const qboolean	sel = ( i == item->cursorPos && !lp->notselectable ) ? qtrue : qfalse;
		qhandle_t		im[3];

		RSD_Rect( g.x, y + g.eh - 1.0f, g.ew, 1.0f, rsdWhite, ( sel ? 0.0f : 0.07f ) * a );
		if ( sel ) {
			P_Glow( g.x, y, g.ew, g.eh, 0.19f * a, 0.10f * a );
			RSD_Rect( g.x, y, 4.0f, g.eh, rsdCyan, a );
		} else if ( i == hot && !lp->notselectable )
			RSD_Rect( g.x, y, g.ew, g.eh, rsdWhite, 0.06f * a );

		if ( lp->numColumns <= 0 ) {
			const char *text = DC->feederItemText( item->special, i, 0, &im[0], &im[1], &im[2] );

			P_FitText( sel ? RSF_TEXTB : RSF_TEXT, size + 1.0f, g.x + 20.0f, base, RSD_LEFT, g.ew - 40.0f - ( sel && item->rsUnit ? 90.0f : 0.0f ), rsdWhite, a * ( sel ? 1.0f : 0.84f ), RSD_COLORS, P_Tr( text ) );
			if ( sel && item->rsUnit )
				RSD_Text( RSF_TEXT, size, g.x + g.ew - 20.0f, base, RSD_RIGHT, 0.0f, rsdCyan, a, 0, P_Tr( item->rsUnit ) );
			continue;
		}
		for ( j = 0; j < lp->numColumns; j++ ) {
			const char		*text = DC->feederItemText( item->special, i, j, &im[0], &im[1], &im[2] );
			float			x = lp->columnInfo[j].pos, w = fabsf( (float)lp->columnInfo[j].width );	// em unidades de 1920x1080
			const qboolean	right = lp->columnInfo[j].width < 0 ? qtrue : qfalse, number = P_IsNumber( text );
			const float		*color = rsdWhite;
			rsdFont_t		font = number || ( servers && j == 1 ) ? RSF_MONO : j == 0 && sel ? RSF_TEXTB : RSF_TEXT;
			float			alpha = a * ( sel ? 1.0f : 0.84f ), extra = 0.0f;

			x += g.x + 18.0f;
			if ( servers && j == 2 && text ) {	// "9 (16)" do jogo vira "9/16"
				int now, most;
				if ( sscanf( text, "%i (%i)", &now, &most ) == 2 )
					text = va( "%i/%i", now, most );
			}
			if ( !text )
				continue;
			if ( servers && j == 4 && number ) {
				const int ping = atoi( text );
				color = ping < 60 ? rsdCyan : ping < 120 ? rsdWhite : rsdAmber;
				alpha = a;
			}
			if ( servers && j == 0 ) {
				const int marks = UI_RsServerMarks( i );

				extra = ( ( marks & 1 ) ? 30.0f : 0.0f ) + ( ( marks & 2 ) ? RSD_TextWidth( RSF_TEXT, 16.0f, 0.0f, 0, P_Str( "RS_SB_LOCKED" ) ) + 14.0f : 0.0f );
				text = RSD_Fit( font, size, 0.0f, RSD_COLORS, text, w - extra );
				RSD_Text( font, size, x, base, RSD_LEFT, 0.0f, color, alpha, RSD_COLORS, text );
				x += RSD_TextWidth( font, size, 0.0f, RSD_COLORS, text ) + 18.0f;
				if ( marks & 1 ) {	// roda o Resolve
					RSD_Dia( x, y + g.eh * 0.5f, 7.0f, 7.0f, rsdCyan, a );
					x += 20.0f;
				}
				if ( marks & 2 )
					RSD_Text( RSF_TEXT, 16.0f, x - 4.0f, base, RSD_LEFT, 0.0f, rsdAmber, a, 0, P_Str( "RS_SB_LOCKED" ) );
				continue;
			}
			P_FitText( font, font == RSF_MONO ? size - 1.0f : size, right ? x + w : x, base, right ? RSD_RIGHT : RSD_LEFT, w, color, alpha, RSD_COLORS, P_Tr( text ) );
		}
	}
	if ( !g.count && item->rsSub )
		P_Wrap( RSF_TEXT, 20.0f, g.x + 18.0f, g.y + 44.0f, Q_min( g.w - 36.0f, 700.0f ), 29.0f, rsdWhite, 0.78f * a, 3, P_Tr( item->rsSub ) );
	P_ScrollBar( item, &g, a );
	(void)h;
}

static void P_ColHead( const itemDef_t *item, float a, float h ) {
	const box_t		b = P_Box( item );
	qboolean		desc = qfalse;
	const qboolean	sel = ( item->rsSelValue && item->type == ITEM_TYPE_BUTTON && UI_RsServerSort( &desc ) == atoi( item->rsSelValue ) ) ? qtrue : qfalse, right = item->textalignment == ITEM_ALIGN_RIGHT ? qtrue : qfalse;
	const char		*label = P_Label( item );
	const float		w = RSD_TextWidth( RSF_CAPS, 17.0f, 0.14f, RSD_UPPER, label ), x = right ? b.x + b.w - ( sel ? 20.0f : 0.0f ) : b.x;

	RSD_Text( RSF_CAPS, 17.0f, x, b.y + b.h * 0.5f + 6.0f, right ? RSD_RIGHT : RSD_LEFT, 0.14f, sel ? rsdCyan : rsdWhite, a * ( sel ? 1.0f : 0.75f + 0.25f * h ), RSD_UPPER, label );
	if ( sel )
		RSD_Tri( right ? x + 12.0f : x + w + 14.0f, b.y + b.h * 0.5f, 11.0f, 9.0f, desc ? (float)M_PI : 0.0f, rsdCyan, a );
}

static void P_ImageList( itemDef_t *item, float a ) {
	listBoxDef_t	*lp = item->typeData.listbox;
	const qboolean	cross = item->special == FEEDER_RS_CROSSHAIRS ? qtrue : qfalse;
	vec4_t			tint = { 1, 1, 1, 1 };
	grid_t			g;
	float			mx, my;
	int				n, i, cur, hot;

	if ( !P_Grid( item, &g ) )
		return;
	lp->startPos = g.first;
	lp->endPos = Q_min( g.count, g.first + g.cols * g.rows );
	lp->drawPadding = 0;
	if ( item->cursorPos >= g.count && item->cursorPos > 0 ) {
		item->cursorPos = g.count ? g.count - 1 : 0;
		DC->feederSelection( item->special, item->cursorPos, NULL );
	}
	if ( item->window.flags & WINDOW_PLAYERCOLOR ) {
		tint[0] = DC->getCVarValue( "ui_char_color_red" ) / 255.0f;
		tint[1] = DC->getCVarValue( "ui_char_color_green" ) / 255.0f;
		tint[2] = DC->getCVarValue( "ui_char_color_blue" ) / 255.0f;
	}
	if ( cross && DC->getCVarValue( "rs_crosshairColor" ) ) {	// miras na cor escolhida
		tint[0] = DC->getCVarValue( "rs_crosshairR" ) / 255.0f;
		tint[1] = DC->getCVarValue( "rs_crosshairG" ) / 255.0f;
		tint[2] = DC->getCVarValue( "rs_crosshairB" ) / 255.0f;
	}
	cur = UI_RsFeederCurrent( (int)item->special );	// o que está em uso
	if ( cur == -2 )
		cur = item->cursorPos;
	P_Mouse( &mx, &my );
	hot = ( item->window.flags & WINDOW_MOUSEOVER ) ? P_GridHit( &g, mx, my ) : -1;

	for ( n = 0; n < g.cols * g.rows && ( i = g.first + n ) < g.count; n++ ) {
		const float		pad = 4.0f, x = g.x + ( n % g.cols ) * g.ew + pad, y = g.y + ( n / g.cols ) * g.eh + pad, w = g.ew - 2.0f * pad, h = g.eh - 2.0f * pad, in = cross ? w * 0.18f : 6.0f, s = Q_min( w, h ) - 2.0f * in;
		const qboolean	sel = i == cur ? qtrue : qfalse, hov = i == hot ? qtrue : qfalse;
		const qhandle_t	img = DC->feederItemImage( item->special, i );
		const char		*label;

		RSD_Rect( x, y, w, h, sel ? rsdCyan : rsdWhite, ( sel ? 0.16f : hov ? 0.12f : 0.05f ) * a );
		if ( cross && UI_RsCrosshairIsOwn( i ) )
			RS_UI_Cross( x + w * 0.5f, y + h * 0.5f, s * 1.15f, tint, a );
		else if ( img )
			RSD_Pic( x + ( w - s ) * 0.5f, y + ( h - s ) * 0.5f, s, s, img, tint, a * ( sel || hov ? 1.0f : 0.88f ) );
		if ( item->special == FEEDER_Q3HEADS && ( label = UI_RsHeadLabel( i ) ) != NULL )	// sem ícone, o nome
			P_FitText( RSF_TEXT, 16.0f, x + w * 0.5f, y + h - 12.0f, RSD_MID, w - 10.0f, rsdWhite, a, 0, label );
		if ( item->special == FEEDER_SIEGE_CLASS_FORCE )	// nível do poder
			RSD_Text( RSF_MONO, 17.0f, x + w - 6.0f, y + h - 8.0f, RSD_RIGHT, 0.0f, rsdCyan, a, 0, P_Cvar( va( "ui_class_powerlevel%d", i ) ) );
		if ( sel )
			RSD_Rect( x, y + h - 3.0f, w, 3.0f, rsdCyan, a );
		else if ( hov )
			RSD_Rect( x, y + h - 3.0f, w, 3.0f, rsdWhite, 0.5f * a );
	}
	P_ScrollBar( item, &g, a );
}

// cristal kyber na cor da lâmina; o da cor livre é multicolorido até ser escolhido
static void P_Swatch( itemDef_t *item, float a, float h ) {
	static qhandle_t	kyber, kyberLight, kyberRgb;
	const box_t			b = P_Box( item );
	const qboolean		sel = P_Selected( item ), rgb = ( item->rsSelValue && !Q_stricmp( item->rsSelValue, "rgb" ) ) ? qtrue : qfalse;
	const float			s = Q_min( b.w, b.h ) * ( 0.80f + 0.05f * h ), x = b.x + ( b.w - s ) * 0.5f, y = b.y + ( b.h - s ) * 0.5f;
	vec4_t				tint, body;
	int					i;

	kyber = trap->R_RegisterShaderNoMip( "gfx/rs/kyber" );
	kyberLight = trap->R_RegisterShaderNoMip( "gfx/rs/kyber_light" );
	kyberRgb = trap->R_RegisterShaderNoMip( "gfx/rs/kyber_rgb" );
	VectorCopy4( P_Accent( item ), tint );
	if ( rgb )
		RS_UI_SliderRGB( ( item->rsSelCvar && !Q_stricmp( item->rsSelCvar, "ui_saber2_color" ) ) ? 1 : 0, tint );
	RSD_Rect( b.x, b.y, b.w, b.h, sel ? rsdCyan : rsdWhite, ( sel ? 0.15f : 0.05f + 0.07f * h ) * a );
	if ( rgb && !sel )
		RSD_Pic( x, y, s, s, kyberRgb, NULL, a );
	else {
		for ( i = 0; i < 3; i++ )	// cor escura demais ainda mostra o cristal
			body[i] = 0.12f + 0.88f * tint[i];
		body[3] = 1.0f;
		RSD_Pic( x, y, s, s, kyber, body, a );
	}
	RSD_Pic( x, y, s, s, kyberLight, NULL, ( sel ? 1.0f : 0.75f + 0.25f * h ) * a );
	if ( sel )
		RSD_Rect( b.x, b.y + b.h - 3.0f, b.w, 3.0f, rsdCyan, a );
}

static void P_MapCard( const itemDef_t *item, float a ) {
	const box_t	b = P_Box( item );
	char		name[128];
	qhandle_t	shot = 0;

	if ( !UI_RsCurrentMap( name, sizeof( name ), &shot ) ) {
		RSD_Rect( b.x, b.y, b.w, b.h, rsdWhite, 0.05f * a );
		return;
	}
	if ( shot )
		P_Cover( b.x, b.y, b.w, b.h, shot, 4.0f / 3.0f, 1.0f, 0.0f, 0.0f, colorWhite, a );
	else
		RSD_Rect( b.x, b.y, b.w, b.h, rsdWhite, 0.05f * a );
	RSD_PicST( b.x, b.y + b.h - Q_min( 130.0f, b.h * 0.6f ), b.w, Q_min( 130.0f, b.h * 0.6f ), 0, 1, 1, 0, rsdImg.gradV, rsdInk, 0.94f * a );
	Q_CleanStr( name );
	P_FitText( RSF_BOLD, 38.0f, b.x + 24.0f, b.y + b.h - 22.0f, RSD_LEFT, b.w - 48.0f, rsdWhite, a, 0, name );
}

static void P_BrowserInfo( const itemDef_t *item, float a ) {
	const box_t	b = P_Box( item );
	const float	x = b.x + 28.0f, w = b.w - 56.0f;
	char		info[MAX_STRING_CHARS], extra[2][64];
	qhandle_t	shot = 0;
	int			lines, i, gt, wdis, fdis, rows;
	qboolean	sabers = qtrue, resolve;
	float		y, h;

	if ( !UI_RsCurrentServer( info, sizeof( info ), &shot ) ) {
		P_Panel( b.x, b.y, b.w, 150.0f, rsdCyan, 0.72f, a );
		P_Wrap( RSF_TEXT, 20.0f, x, b.y + 50.0f, w, 29.0f, rsdWhite, 0.80f * a, 4, P_Tr( item->rsSub ) );
		return;
	}
	gt = atoi( Info_ValueForKey( info, "gametype" ) );
	wdis = atoi( Info_ValueForKey( info, "wdisable" ) );
	fdis = atoi( Info_ValueForKey( info, "fdisable" ) );
	for ( i = 0; i < WP_NUM_WEAPONS; i++ )
		if ( !( wdis & ( 1 << i ) ) && i != WP_SABER && i != WP_NONE )
			sabers = qfalse;
	resolve = UI_RsServerRules( Info_ValueForKey( info, "addr" ), extra[0], sizeof( extra[0] ), extra[1], sizeof( extra[1] ) );
	lines = P_Lines( RSF_BOLD, 30.0f, w, 2, Info_ValueForKey( info, "hostname" ) );
	rows = 5 + ( resolve ? 2 : 0 ) + ( gt != GT_JEDIMASTER && fdis ? 1 : 0 );
	h = 233.0f + 24.0f + lines * 33.0f + 6.0f + rows * 44.0f + 16.0f;
	P_Panel( b.x, b.y, b.w, h, rsdCyan, 0.72f, a );
	if ( shot )
		P_Cover( b.x, b.y + 3.0f, b.w, 230.0f, shot, 4.0f / 3.0f, 1.0f, 0.0f, 0.0f, colorWhite, a );
	else
		RSD_Rect( b.x, b.y + 3.0f, b.w, 230.0f, rsdWhite, 0.05f * a );
	y = b.y + 257.0f;
	P_Wrap( RSF_BOLD, 30.0f, x, y + 25.0f, w, 33.0f, rsdWhite, a, 2, Info_ValueForKey( info, "hostname" ) );
	y += lines * 33.0f + 6.0f;
	#define P_INFO( label, value, color, mono )	P_KeyValue( x, y, w, 44.0f, label, value, color, mono, a ); y += 44.0f
	P_INFO( P_Str( "RS_SB_PLAYERS" ), va( P_Str( "RS_SB_OF" ), atoi( Info_ValueForKey( info, "clients" ) ), atoi( Info_ValueForKey( info, "sv_maxclients" ) ) ), rsdWhite, qfalse );
	P_INFO( P_Str( "RS_SB_MODE" ), P_Gametype( gt ), rsdWhite, qfalse );
	P_INFO( "Ping", va( "%s ms", Info_ValueForKey( info, "ping" ) ), rsdWhite, qfalse );
	if ( resolve ) {
		P_INFO( P_Str( "RS_ST_PERFECT" ), extra[0], rsdWhite, qfalse );
		P_INFO( "Bots", extra[1], rsdWhite, qfalse );
	}
	P_INFO( P_Str( "RS_G_WEAPONS" ), P_Str( gt != GT_JEDIMASTER && sabers ? "RS_LD_SABERONLY" : "RS_SB_ALLWEAPONS" ), rsdWhite, qfalse );
	if ( gt != GT_JEDIMASTER && fdis ) {
		P_INFO( P_Str( "RS_CH_FORCE" ), P_Str( UI_RsForceDisabledAll( fdis ) ? "RS_LD_NOFORCE" : "RS_SB_FORCELIM" ), rsdAmber, qfalse );
	}
	P_INFO( P_Str( "RS_FV_ADDR" ), Info_ValueForKey( info, "addr" ), rsdWhite, qtrue );
	#undef P_INFO
}

// ---------------------------------------------------------------------------
// Cerco (Siege): objetivos e mapa da missão, pelas cvars que o cgame prepara (cg_saga.c)
// ---------------------------------------------------------------------------
static int P_SiegeTeam( const itemDef_t *item ) {
	const int t = (int)DC->getCVarValue( item->rsUnit && !Q_stricmp( item->rsUnit, "mine" ) ? "ui_myteam" : "ui_holdteam" );

	return ( t == 1 || t == 2 ) ? t : 0;
}

static void P_SiegeGoals( const itemDef_t *item, float a ) {
	const box_t	b = P_Box( item );
	const int	team = P_SiegeTeam( item );
	const float	*color = team == 1 ? rsdRed : rsdBlue;
	float		y = b.y;
	int			i, n;

	if ( !team ) {
		P_Wrap( RSF_TEXT, 20.0f, b.x, y + 26.0f, b.w, 29.0f, rsdWhite, 0.80f * a, 3, P_Str( "RS_SG_NONE" ) );
		return;
	}
	for ( i = 1; i <= 8; i++ ) {
		char		text[1024];
		qboolean	done;

		if ( i > 1 && !atoi( P_Cvar( va( "team%d_objective%d_inuse", team, i ) ) ) )
			continue;
		Q_strncpyz( text, P_Tr( P_Cvar( va( "team%d_objective%d_longdesc", team, i ) ) ), sizeof( text ) );
		if ( !text[0] )
			continue;
		done = P_Cvar( va( "team%d_objective%d", team, i ) )[0] == '1' ? qtrue : qfalse;
		n = P_Lines( RSF_TEXT, 19.0f, b.w - 60.0f, 5, text );
		if ( y + n * 27.0f + 24.0f > b.y + b.h )
			break;
		RSD_Dia( b.x + 18.0f, y + 23.0f, 16.0f, 16.0f, color, ( done ? 0.35f : 1.0f ) * a );
		RSD_Text( RSF_BOLD, 19.0f, b.x + 18.0f, y + 29.5f, RSD_MID, 0.0f, rsdWhite, a, 0, va( "%d", i ) );
		P_Wrap( RSF_TEXT, 19.0f, b.x + 48.0f, y + 29.0f, b.w - 60.0f, 27.0f, rsdWhite, ( done ? 0.55f : 0.88f ) * a, 5, text );
		y += n * 27.0f + 18.0f;
		if ( done ) {
			RSD_Text( RSF_TEXTB, 18.0f, b.x + 48.0f, y + 10.0f, RSD_LEFT, 0.0f, rsdCyan, a, 0, P_Str( "RS_SG_DONE" ) );
			y += 26.0f;
		}
		RSD_Rect( b.x, y, b.w, 1.0f, rsdWhite, 0.10f * a );
	}
}

static void P_SiegeMap( const itemDef_t *item, float a ) {
	const box_t		b = P_Box( item );
	const char		*name = P_Cvar( "siege_mapgraphic" );
	const qhandle_t	map = name[0] ? trap->R_RegisterShaderNoMip( name ) : 0;
	const float		k = Q_min( b.w / 180.0f, b.h / 320.0f ), x = b.x + ( b.w - 180.0f * k ) * 0.5f, y = b.y + ( b.h - 320.0f * k ) * 0.5f;
	int				t, i;

	if ( !map )
		return;
	RSD_Pic( x, y, 180.0f * k, 320.0f * k, map, NULL, a );
	RSD_Frame( x, y, 180.0f * k, 320.0f * k, 1.0f, rsdWhite, 0.2f * a );
	for ( t = 1; t <= 2; t++ ) {
		for ( i = 1; i <= 8; i++ ) {	// posições feitas para o mapa em 70,46 180x320 da tela original
			float		px, py, pw, ph;
			qboolean	done;

			if ( !atoi( P_Cvar( va( "team%d_objective%d_inuse", t, i ) ) ) || sscanf( P_Cvar( va( "team%d_objective%d_mappos", t, i ) ), "%f %f %f %f", &px, &py, &pw, &ph ) != 4 )
				continue;
			done = P_Cvar( va( "team%d_objective%d", t, i ) )[0] == '1' ? qtrue : qfalse;
			px = x + ( px + pw * 0.5f - 70.0f ) * k;
			py = y + ( py + ph * 0.5f - 46.0f ) * k;
			RSD_Dia( px, py, 18.0f, 18.0f, t == 1 ? rsdRed : rsdBlue, ( done ? 0.45f : 1.0f ) * a );
			RSD_DiaLine( px, py, 18.0f, 18.0f, 2.0f, rsdWhite, ( done ? 0.5f : 1.0f ) * a );
			RSD_Text( RSF_BOLD, 20.0f, px, py + 7.0f, RSD_MID, 0.0f, rsdWhite, a, 0, va( "%d", i ) );
		}
	}
}

// ---------------------------------------------------------------------------
// entrada principal
// ---------------------------------------------------------------------------
qboolean RS_UI_ItemPaint( itemDef_t *item ) {
	float a, h;

	if ( item->rsStyle <= RSS_NONE || item->rsStyle >= RSS_COUNT )
		return qfalse;
	RS_UI_Page();
	if ( item->rsStyle == RSS_BG || item->rsStyle == RSS_SCRIM ) {
		P_Background( item, item->rsStyle == RSS_SCRIM ? qtrue : qfalse );
		RS_UI_Flow( (menuDef_t *)item->parent );	// o fundo é sempre o primeiro item
		return qtrue;
	}
	a = P_Appear( item );
	h = P_Hover( item );
	if ( a <= 0.0f )
		return qtrue;

	switch ( item->rsStyle ) {
	case RSS_NAV:			P_Nav( item, a, h ); break;
	case RSS_TAB:
	case RSS_SEGMENT:		P_Tab( item, a, h ); break;
	case RSS_ROW:			P_Row( item, a, h ); break;
	case RSS_PRIMARY:		P_Button( item, a, h, qtrue ); break;
	case RSS_GHOST:			P_Button( item, a, h, qfalse ); break;
	case RSS_SECTION: {
		const box_t b = P_Box( item );
		P_Section( b.x, b.y, b.w, P_Label( item ), P_Accent( item ), a );
		break;
	}
	case RSS_TEXT:			P_Text( item, a ); break;
	case RSS_PANEL: {
		box_t b = P_Box( item );
		if ( item->rsSub && !strcmp( item->rsSub, "fit" ) )	// a altura acompanha o que aparece dentro
			b.h = P_FitPanel( item, &b );
		P_Panel( b.x, b.y, b.w, b.h, P_Accent( item ), item->rsUnit ? atof( item->rsUnit ) : 0.72f, a );
		break;
	}
	case RSS_LINE: {
		const box_t b = P_Box( item );
		RSD_Rect( b.x, b.y, b.w, 1.0f, item->window.foreColor, a );
		break;
	}
	case RSS_DIAMOND: {
		const box_t b = P_Box( item );
		RSD_Dia( b.x + b.w * 0.5f, b.y + b.h * 0.5f, b.w * 0.5f, b.h * 0.5f, item->window.foreColor, a );
		break;
	}
	case RSS_HINTS:			P_Hints( item, a ); break;
	case RSS_CAT:			P_Cat( item, a, h ); break;
	case RSS_CARD:
	case RSS_CHOICE:		P_Option( item, a, h ); break;
	case RSS_DETAIL:		P_Detail( item, a ); break;
	case RSS_CAPTION:		P_Caption( item, a ); break;
	case RSS_KV:			P_KV( item, a ); break;
	case RSS_WORDMARK: {
		const box_t b = P_Box( item );
		P_Wordmark( b.x, b.y, item->rsUnit ? qtrue : qfalse, a );
		break;
	}
	case RSS_PLAYERCARD:	P_PlayerCard( item, a, h ); break;
	case RSS_SERVERINFO:	P_ServerInfo( item, a ); break;
	case RSS_TITLE:			P_Title( item, a, h ); break;
	case RSS_LIST:			P_List( item, a, h ); break;
	case RSS_COLHEAD:		P_ColHead( item, a, h ); break;
	case RSS_BROWSERINFO:	P_BrowserInfo( item, a ); break;
	case RSS_IMAGELIST:		P_ImageList( item, a ); break;
	case RSS_SWATCH:		P_Swatch( item, a, h ); break;
	case RSS_MAPCARD:		P_MapCard( item, a ); break;
	case RSS_DROP:			P_Drop( item, a, h ); break;
	case RSS_VOTE:			P_Vote( item, a ); break;
	case RSS_SIEGEGOALS:	P_SiegeGoals( item, a ); break;
	case RSS_SIEGEMAP:		P_SiegeMap( item, a ); break;
	case RSS_FIELD: {
		const box_t b = P_Box( item );
		P_Field( item, b.x, b.x + b.w, b.y + b.h * 0.5f, 26.0f, a, h );
		break;
	}
	default:				return qfalse;
	}
	return qtrue;
}

// menu com o cursor parado em cima: seta fina, do tamanho certo em qualquer tela
qboolean RS_UI_DrawCursor( void ) {
	const qhandle_t	cursor = trap->R_RegisterShaderNoMip( "gfx/rs/cursor" );
	float			x, y;

	if ( !cursor )
		return qfalse;
	RS_UI_Page();
	P_Mouse( &x, &y );
	RSD_Pic( x - 2.0f, y - 2.0f, 36.0f, 36.0f, cursor, NULL, 1.0f );
	return qtrue;
}

// ---------------------------------------------------------------------------
// tela de conexão: do "Iniciando" até o mapa começar a carregar (cg_resolve_load.c segue dela)
// ---------------------------------------------------------------------------
#define P_TIP_COUNT		19
#define P_TIP_MS		7000

static const char *P_Size( float bytes ) {
	static char	buf[4][32];
	static int	at;

	at = ( at + 1 ) & 3;
	if ( bytes > 1024.0f * 1024.0f )
		Com_sprintf( buf[at], sizeof( buf[at] ), "%.1f MB", bytes / ( 1024.0f * 1024.0f ) );
	else
		Com_sprintf( buf[at], sizeof( buf[at] ), "%d KB", (int)( bytes / 1024.0f ) );
	return buf[at];
}

/*
Fotos do Photo mode atrás da conexão e do carregamento: gfx/rs/load/photo1, photo2... (resolve-assets/art/gen_load_photos.py).
Uma por conexão, sem repetir a última. O número fica em ui_rsLoadPhoto, para o cgame continuar com a mesma.
*/
static int P_LoadPhotoCount( void ) {
	static int	count = -1;
	char		list[2048], *f;
	int			n, i;

	if ( count < 0 ) {
		count = 0;
		n = trap->FS_GetFileList( "gfx/rs/load", ".jpg", list, sizeof( list ) );
		for ( i = 0, f = list; i < n; i++, f += strlen( f ) + 1 )
			if ( !Q_stricmpn( f, "photo", 5 ) )
				count++;
		count = Q_min( count, RS_LOAD_PHOTOS );
	}
	return count;
}

// só a foto sorteada vai para a memória. A cvar guarda "número hora": o motor recria a interface no meio da
// conexão, e a mesma conexão tem de continuar com a mesma foto
static qhandle_t P_LoadPhoto( qboolean pick, qboolean midway ) {
	static qhandle_t	photo;
	static int			seed;
	const int			count = P_LoadPhotoCount(), when = (int)time( NULL );
	char				buf[32] = "";
	int					at, last = 0, then = 0;

	if ( !count )
		return 0;
	if ( !pick )
		return photo;
	trap->Cvar_VariableStringBuffer( "ui_rsLoadPhoto", buf, sizeof( buf ) );
	sscanf( buf, "%d %d", &last, &then );
	if ( midway && last >= 1 && last <= count && when >= then && when - then < 20 ) {
		at = last;
	} else {
		vmCvar_t c;

		at = 1 + ( ( trap->Milliseconds() / 7 + when + 5 * seed++ ) & 0x7fffffff ) % count;
		if ( at == last )
			at = at % count + 1;
		trap->Cvar_Register( &c, "ui_rsLoadPhoto", "0", CVAR_ARCHIVE );
		trap->Cvar_Set( "ui_rsLoadPhoto", va( "%d %d", at, when ) );
	}
	photo = trap->R_RegisterShaderNoMip( va( "gfx/rs/load/photo%d", at ) );
	return photo;
}

void RS_UI_DrawConnect( const uiClientState_t *cs, qboolean downloading ) {
	static int			start, last;
	qhandle_t			art;
	static char			lines[4][512];
	const qboolean		local = !Q_stricmp( cs->servername, "localhost" ) ? qtrue : qfalse;
	const int			now = DC->realTime ? DC->realTime : trap->Milliseconds();
	char				info[MAX_INFO_VALUE], title[256], status[256];
	const char			*motd = Info_ValueForKey( cs->updateInfoString, "motd" );
	float				l, r, x, frac = -1.0f, t;
	int					n, i;

	RS_UI_Page();
	art = P_LoadPhoto( ( !last || now < last || now - last > 2000 ) ? qtrue : qfalse,	// tela aberta de novo: outra foto
		( !last && cs->connState > CA_CONNECTING ) ? qtrue : qfalse );
	if ( !last || now < last || now - last > 2000 )
		start = now;
	last = now;
	t = ( now - start ) / 1000.0f;

	RSD_Full( rsdImg.white, rsdInk, 1.0f );
	RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
	l = RSD_Left(); r = RSD_RightEdge();
	if ( art )
		P_Cover( l, RSD_Top(), r - l, RSD_Bottom() - RSD_Top(), art, 16.0f / 9.0f, 1.0f + 0.05f * Q_min( 1.0f, t / 25.0f ), 0.0f, 0.0f, colorWhite, Q_min( 1.0f, t / 0.5f ) );
	RSD_Full( rsdImg.white, rsdInk, 0.06f );	// as fotos já vêm com o acabamento: só o que o texto precisa
	RSD_Pic( l, RSD_Top(), ( r - l ) * 0.55f, RSD_Bottom() - RSD_Top(), rsdImg.gradH, rsdInk, 0.62f );
	RSD_Pic( l, RSD_Top(), r - l, 260.0f, rsdImg.gradV, rsdInk, 0.80f );	// marca e servidor, em cima, sobre qualquer foto
	RSD_PicST( l, 420.0f, r - l, RSD_Bottom() - 420.0f, 0, 1, 1, 0, rsdImg.gradV, rsdInk, 0.96f );

	RSD_View( RSD_LEFT, RSD_LEFT, RSD_PageScale(), 0.0f, 0.0f );
	P_Wordmark( 96.0f, 66.0f, qfalse, 1.0f );
	RSD_View( RSD_RIGHT, RSD_LEFT, RSD_PageScale(), 0.0f, 0.0f );
	if ( motd[0] )
		RSD_Text( RSF_TEXT, 20.0f, 1824.0f, 103.0f, RSD_RIGHT, 0.0f, rsdWhite, 0.78f, RSD_STRIP, RSD_Fit( RSF_TEXT, 20.0f, 0.0f, RSD_STRIP, motd, 760.0f ) );

	// o mapa, se o servidor já disse qual é; senão, o servidor
	info[0] = title[0] = status[0] = 0;
	if ( trap->GetConfigString( CS_SERVERINFO, info, sizeof( info ) ) && Info_ValueForKey( info, "mapname" )[0] ) {
		const char *m = Info_ValueForKey( info, "mapname" ), *slash = strrchr( m, '/' );
		Q_strncpyz( title, slash ? slash + 1 : m, sizeof( title ) );
	} else
		Q_strncpyz( title, local ? P_Str( "RS_LD_LOCAL" ) : cs->servername, sizeof( title ) );
	RSD_View( RSD_LEFT, RSD_RIGHT, RSD_PageScale(), 0.0f, 0.0f );
	RSD_Text( RSF_CAPS, 19.0f, 96.0f, 771.0f, RSD_LEFT, 0.14f, rsdCyan, 1.0f, RSD_UPPER, P_Str( downloading ? "RS_LD_DOWNLOADING" : local ? "RS_LD_STARTING" : "RS_LD_CONNECTING" ) );
	RSD_Text( RSF_BOLD, 88.0f, 93.0f, 857.0f, RSD_LEFT, 0.0f, rsdWhite, 1.0f, RSD_STRIP, RSD_Fit( RSF_BOLD, 88.0f, 0.0f, RSD_STRIP, title, 1080.0f ) );

	if ( downloading ) {	// arquivo, tamanho, velocidade e quanto falta
		const float	size = trap->Cvar_VariableValue( "cl_downloadSize" ), done = trap->Cvar_VariableValue( "cl_downloadCount" ), sec = ( now - trap->Cvar_VariableValue( "cl_downloadTime" ) ) / 1000.0f;
		const float	rate = sec > 0.5f ? done / sec : 0.0f;
		const char	*file = P_Cvar( "cl_downloadName" ), *slash = strrchr( file, '/' );

		if ( size > 0.0f )
			frac = Com_Clamp( 0.0f, 1.0f, done / size );
		Com_sprintf( status, sizeof( status ), "%s  ·  %s", slash ? slash + 1 : file, size > 0.0f ? va( P_Str( "RS_SB_OF_S" ), P_Size( done ), P_Size( size ) ) : P_Size( done ) );
		if ( rate > 1.0f )
			Q_strcat( status, sizeof( status ), va( "  ·  %s/s", P_Size( rate ) ) );
		if ( rate > 1.0f && size > done )
			Q_strcat( status, sizeof( status ), va( "  ·  %s", va( P_Str( "RS_LD_LEFT" ), (int)( ( size - done ) / rate ) + 1 ) ) );
	} else if ( cs->connState == CA_CONNECTING || cs->connState == CA_CHALLENGING )
		Com_sprintf( status, sizeof( status ), "%s  ·  %s", P_Str( cs->connState == CA_CONNECTING ? "RS_LD_AWAIT_CONN" : "RS_LD_AWAIT_CHAL" ), va( P_Str( "RS_LD_ATTEMPT" ), cs->connectPacketCount ) );
	else if ( cs->connState == CA_CONNECTED )
		Q_strncpyz( status, P_Str( "RS_LD_GAMESTATE" ), sizeof( status ) );
	RSD_Text( RSF_TEXT, 24.0f, 96.0f, 912.0f, RSD_LEFT, 0.0f, rsdWhite, 0.88f, RSD_STRIP, RSD_Fit( RSF_TEXT, 24.0f, 0.0f, RSD_STRIP, status, 1100.0f ) );
	// recusa do servidor, senha errada, servidor cheio
	if ( cs->connState < CA_CONNECTED && cs->messageString[0] ) {
		n = RSD_Wrap( RSF_TEXTB, 22.0f, cs->messageString, 1100.0f, 2, lines );
		for ( i = 0; i < n; i++ )
			RSD_Text( RSF_TEXTB, 22.0f, 96.0f, 950.0f + i * 30.0f, RSD_LEFT, 0.0f, rsdAmber, 1.0f, RSD_STRIP, lines[i] );
	}

	// dica
	RSD_View( RSD_RIGHT, RSD_RIGHT, RSD_PageScale(), 0.0f, 0.0f );
	{
		const float phase = ( now % P_TIP_MS ) / (float)P_TIP_MS, fade = phase < 0.06f ? phase / 0.06f : phase > 0.94f ? ( 1.0f - phase ) / 0.06f : 1.0f;

		n = RSD_Wrap( RSF_TEXT, 24.0f, P_Str( va( "RS_TIP_%d", ( now / P_TIP_MS ) % P_TIP_COUNT + 1 ) ), 530.0f, 4, lines );
		if ( n ) {
			const float top = 960.0f - 32.0f - n * 33.0f;

			RSD_Rect( 1264.0f, top, 4.0f, 960.0f - top, rsdCyan, 1.0f );
			RSD_Text( RSF_CAPS, 17.0f, 1294.0f, top + 17.0f, RSD_LEFT, 0.16f, rsdCyan, 1.0f, RSD_UPPER, P_Str( "RS_LD_TIP" ) );
			for ( i = 0; i < n; i++ )
				RSD_Text( RSF_TEXT, 24.0f, 1294.0f, top + 56.0f + i * 33.0f, RSD_LEFT, 0.0f, rsdWhite, 0.95f * fade, 0, lines[i] );
		}
	}
	// cancelar
	{
		const char *cancel = P_Str( "RS_LD_ESC" );

		x = 1824.0f - RSD_TextWidth( RSF_TEXT, 18.0f, 0.0f, 0, cancel );
		RSD_Text( RSF_TEXT, 18.0f, x, 1052.0f, RSD_LEFT, 0.0f, rsdWhite, 0.85f, 0, cancel );
		P_Key( x - 11.0f - P_KeyW( "Esc", 17.0f ), 1045.0f, P_KeyW( "Esc", 17.0f ), "Esc", 17.0f, rsdWhite, 1.0f );
	}

	// andamento: um traço correndo enquanto não dá para saber quanto falta
	RSD_View( RSD_LEFT, RSD_RIGHT, RSD_PageScale(), 0.0f, 0.0f );
	r = RSD_RightEdge() - 96.0f;
	RSD_Rect( 96.0f, 1010.0f, r - 96.0f, 4.0f, rsdWhite, 0.18f );
	if ( frac >= 0.0f ) {
		RSD_Para( 96.0f, 1008.0f, 8.0f + ( r - 104.0f ) * frac, 8.0f, 7.0f, rsdCyan, 1.0f );
		RSD_Dia( 100.0f + ( r - 104.0f ) * frac, 1012.0f, 11.0f, 11.0f, rsdWhite, 1.0f );
		RSD_Text( RSF_MONO, 18.0f, 96.0f, 1050.0f, RSD_LEFT, 0.0f, rsdWhite, 1.0f, 0, va( "%d%%", (int)( frac * 100.0f + 0.5f ) ) );
	} else {
		const float run = ( now % 1800 ) / 1800.0f, seg = 420.0f, a0 = 96.0f - seg + ( r - 96.0f + seg ) * run, x0 = Q_max( 96.0f, a0 ), x1 = Q_min( r, a0 + seg );

		if ( x1 > x0 )
			RSD_PicST( x0, 1010.0f, x1 - x0, 4.0f, 1.0f - ( x0 - a0 ) / seg, 0, 1.0f - ( x1 - a0 ) / seg, 1, rsdImg.gradH, rsdCyan, 1.0f );
	}
	RS_UI_Page();
	(void)pTime;
}
