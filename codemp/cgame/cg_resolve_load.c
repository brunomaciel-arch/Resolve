/*
===========================================================================
RESOLVE — tela de carregamento do mapa (cgame)

Substitui CG_DrawInformation enquanto a interface nova (ui_rsTheme) estiver ligada:
foto do mapa cobrindo a tela, nome e modo de jogo, regras do servidor em etiquetas,
dica do Resolve e a barra de progresso fina na base, no mesmo estilo dos menus.
Os textos vêm de ui/rs/strings.txt (o mesmo arquivo dos menus), no idioma de ui_rsLang.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/
#include "cg_local.h"
#include "../ui/rs_fonts.h"

#define RS_LD_FONTS		6	// rs_disp, rs_dispb, rs_text, rs_textb, rs_mono, rs_caps (ordem de rsFontInfo)
enum { LDF_DISP, LDF_DISPB, LDF_TEXT, LDF_TEXTB, LDF_MONO, LDF_CAPS };

#define RS_LD_STR_MAX	96
#define RS_LD_BUF		24000
#define RS_LD_TIPS		12
#define RS_LD_TIP_MS	7000
#define LD_MIN( a, b ) ( ( a ) < ( b ) ? ( a ) : ( b ) )

static const vec4_t ldInk	= { 0.043f, 0.059f, 0.078f, 1.0f };
static const vec4_t ldDeep	= { 0.024f, 0.039f, 0.078f, 1.0f };
static const vec4_t ldCyan	= { 0.247f, 0.878f, 1.000f, 1.0f };
static const vec4_t ldWhite	= { 0.949f, 0.965f, 0.980f, 1.0f };
static const vec4_t ldAmber	= { 1.000f, 0.690f, 0.125f, 1.0f };
static const vec4_t ldRed	= { 1.000f, 0.231f, 0.306f, 1.0f };

static struct {
	qboolean	init;
	int			fontKey;
	qhandle_t	font[RS_LD_FONTS];
	qhandle_t	white, gradH, gradV, vignette, diamond, diamondLine;
	float		vw, xs, sx, sy;			// largura virtual (unid. de altura), 640/vw, pixels por unidade
	int			start;
	char		lang[8];
	// textos: só as chaves RS_LD_*, RS_GT_*, RS_RULES_*, RS_FM_* e RS_TIP_* do strings.txt
	char		buf[RS_LD_BUF];
	int			count;
	const char	*key[RS_LD_STR_MAX];
	const char	*en[RS_LD_STR_MAX];
	const char	*pt[RS_LD_STR_MAX];
} ld;

// ---------------------------------------------------------------- textos

static qboolean LD_WantKey( const char *k ) {
	return !Q_strncmp( k, "RS_LD_", 6 ) || !Q_strncmp( k, "RS_GT_", 6 ) || !Q_strncmp( k, "RS_RULES_", 9 )
		|| !Q_strncmp( k, "RS_FM_", 6 ) || !Q_strncmp( k, "RS_TIP_", 7 ) || !Q_strncmp( k, "RS_TAGLINE", 10 );
}

static void LD_LoadStrings( void ) {
	fileHandle_t f;
	static char file[160 * 1024];
	int len, used = 0;
	char *p, *line;

	ld.count = 0;
	len = trap->FS_Open( "ui/rs/strings.txt", &f, FS_READ );
	if ( !f )
		return;
	if ( len <= 0 || len >= (int)sizeof( file ) ) {
		trap->FS_Close( f );
		return;
	}
	trap->FS_Read( file, len, f );
	trap->FS_Close( f );
	file[len] = 0;

	for ( p = file; *p && ld.count < RS_LD_STR_MAX; ) {
		char *tab1, *tab2, *end;
		line = p;
		end = strchr( p, '\n' );
		p = end ? end + 1 : p + strlen( p );
		if ( end ) {
			*end = 0;
			if ( end > line && end[-1] == '\r' )
				end[-1] = 0;
		}
		tab1 = strchr( line, '\t' );
		if ( !tab1 || !LD_WantKey( line ) )
			continue;
		tab2 = strchr( tab1 + 1, '\t' );
		*tab1 = 0;
		if ( tab2 )
			*tab2 = 0;
		{
			int nk = strlen( line ) + 1, ne = strlen( tab1 + 1 ) + 1, np = tab2 ? (int)strlen( tab2 + 1 ) + 1 : 1;
			if ( used + nk + ne + np > RS_LD_BUF )
				break;
			ld.key[ld.count] = memcpy( ld.buf + used, line, nk ); used += nk;
			ld.en[ld.count] = memcpy( ld.buf + used, tab1 + 1, ne ); used += ne;
			if ( tab2 ) {
				ld.pt[ld.count] = memcpy( ld.buf + used, tab2 + 1, np );
				used += np;
			} else {
				ld.pt[ld.count] = ld.en[ld.count];
			}
			ld.count++;
		}
	}
}

static const char *LD_Str( const char *key, const char *fallback ) {
	int i;
	for ( i = 0; i < ld.count; i++ ) {
		if ( !strcmp( ld.key[i], key ) )
			return ( !Q_stricmp( ld.lang, "pt" ) && ld.pt[i][0] ) ? ld.pt[i] : ld.en[i];
	}
	return fallback;
}

static void LD_Upper( char *s ) {
	for ( ; *s; s++ ) {
		unsigned char c = (unsigned char)*s;
		if ( ( c >= 'a' && c <= 'z' ) || ( c >= 0xE0 && c <= 0xFE && c != 0xF7 ) )
			*s = (char)( c - 32 );
	}
}

// ---------------------------------------------------------------- tela e fontes

static void LD_Screen( void ) {
	float aspect = cgs.glconfig.vidHeight > 0 ? (float)cgs.glconfig.vidWidth / cgs.glconfig.vidHeight : 4.0f / 3.0f;
	int i, best = 0, key;

	ld.vw = 480.0f * aspect;
	ld.xs = 640.0f / ld.vw;
	ld.sx = cgs.glconfig.vidWidth > 0 ? cgs.glconfig.vidWidth / 640.0f : 1.0f;
	ld.sy = cgs.glconfig.vidHeight > 0 ? cgs.glconfig.vidHeight / 480.0f : 1.0f;
	key = cgs.glconfig.vidWidth * 10000 + cgs.glconfig.vidHeight;
	if ( key == ld.fontKey )
		return;
	ld.fontKey = key;
	for ( i = 1; i < RS_FONT_BUCKETS; i++ ) {
		if ( fabsf( rsFontBuckets[i] - 100.0f * ld.xs ) < fabsf( rsFontBuckets[best] - 100.0f * ld.xs ) )
			best = i;
	}
	for ( i = 0; i < RS_LD_FONTS; i++ )
		ld.font[i] = trap->R_RegisterFont( va( "%s_a%d", rsFontInfo[i].name, rsFontBuckets[best] ) );
}

static qboolean LD_Init( void ) {
	if ( ld.init )
		return ld.font[LDF_TEXT] ? qtrue : qfalse;
	ld.init = qtrue;
	ld.white = trap->R_RegisterShaderNoMip( "white" );
	ld.gradH = trap->R_RegisterShaderNoMip( "gfx/rs/grad_h" );
	ld.gradV = trap->R_RegisterShaderNoMip( "gfx/rs/grad_v" );
	ld.vignette = trap->R_RegisterShaderNoMip( "gfx/rs/vignette" );
	ld.diamond = trap->R_RegisterShaderNoMip( "gfx/rs/diamond" );
	ld.diamondLine = trap->R_RegisterShaderNoMip( "gfx/rs/diamond_line" );
	ld.fontKey = -1;
	LD_Screen();
	LD_LoadStrings();
	ld.start = trap->Milliseconds();
	return ld.font[LDF_TEXT] ? qtrue : qfalse;
}

static float LD_BaseOffset( const rsFontInfo_t *fi, float scale ) {
	char buf[16];
	float sharp;
	int req, i;
	trap->Cvar_VariableStringBuffer( "r_fontSharpness", buf, sizeof( buf ) );
	sharp = atof( buf );
	if ( sharp <= 0 )
		sharp = 1.0f;
	req = (int)( fi->vpoint[0] * scale * sharp * ld.sy );
	if ( fi->nv <= 1 || req <= fi->vpoint[0] )
		return fi->voff[0] * scale;
	for ( i = 1; i < fi->nv - 1; i++ ) {
		if ( req <= fi->vpoint[i] )
			break;
	}
	return fi->voff[i] * scale * fi->vpoint[0] / (float)fi->vpoint[i];
}

static float LD_TextW( const char *text, int font, float em ) {
	float scale = em / rsFontInfo[font].em;
	if ( !text || !text[0] )
		return 0;
	if ( trap->ext.R_Font_StrLenPixels )
		return trap->ext.R_Font_StrLenPixels( text, ld.font[font], scale );
	return (float)trap->R_Font_StrLenPixels( text, ld.font[font], scale );
}

// y = linha de base; align 0 esquerda, 1 centro, 2 direita
static float LD_Text( float x, float y, int font, float em, const vec4_t color, const char *text, int align ) {
	const rsFontInfo_t *fi = &rsFontInfo[font];
	float scale = em / fi->em, w;
	vec4_t c;
	if ( !text || !text[0] )
		return 0;
	w = LD_TextW( text, font, em );
	if ( align == 1 )
		x -= w * 0.5f;
	else if ( align == 2 )
		x -= w;
	VectorCopy4( color, c );
	trap->R_Font_DrawString( (int)floorf( x + 0.5f ), (int)floorf( y - LD_BaseOffset( fi, scale ) + 0.5f ), text, c, ld.font[font], -1, scale );
	return w;
}

static float LD_TextFit( float x, float y, int font, float em, const vec4_t color, const char *text, int align, float maxW ) {
	char buf[256];
	int n;
	if ( LD_TextW( text, font, em ) <= maxW )
		return LD_Text( x, y, font, em, color, text, align );
	Q_strncpyz( buf, text, sizeof( buf ) - 4 );
	for ( n = strlen( buf ); n > 0; n-- ) {
		buf[n] = 0;
		Q_strcat( buf, sizeof( buf ), "..." );
		if ( LD_TextW( buf, font, em ) <= maxW )
			break;
		buf[n] = 0;
	}
	return LD_Text( x, y, font, em, color, buf, align );
}

static void LD_TextWrap( float x, float y, float w, float lineH, int font, float em, const vec4_t color, const char *text, int maxLines ) {
	char line[256];
	const char *p = text;
	int lines = 0;
	while ( *p && lines < maxLines ) {
		const char *best = NULL, *q;
		while ( *p == ' ' )
			p++;
		for ( q = p; ; ) {
			const char *e = q;
			int n;
			while ( *e && *e != ' ' )
				e++;
			n = e - p;
			if ( n >= (int)sizeof( line ) )
				n = sizeof( line ) - 1;
			Q_strncpyz( line, p, n + 1 );
			if ( best && LD_TextW( line, font, em ) > w )
				break;
			best = e;
			if ( !*e )
				break;
			q = e + 1;
		}
		Q_strncpyz( line, p, LD_MIN( (int)sizeof( line ), (int)( best - p ) + 1 ) );
		LD_Text( x, y + lines * lineH, font, em, color, line, 0 );
		lines++;
		p = best;
	}
}

static void LD_Color( const vec4_t c, float a, vec4_t out ) {
	out[0] = c[0]; out[1] = c[1]; out[2] = c[2]; out[3] = c[3] * a;
}

static void LD_Pic( float x, float y, float w, float h, const vec4_t c, float a, qhandle_t sh, float s0, float t0, float s1, float t1 ) {
	vec4_t col;
	LD_Color( c, a, col );
	trap->R_SetColor( col );
	trap->R_DrawStretchPic( x, y, w, h, s0, t0, s1, t1, sh );
	trap->R_SetColor( NULL );
}

// retângulo alinhado aos pixels
static void LD_Fill( float x, float y, float w, float h, const vec4_t c, float a ) {
	float x0 = floorf( x * ld.sx + 0.5f ), y0 = floorf( y * ld.sy + 0.5f );
	float x1 = floorf( ( x + w ) * ld.sx + 0.5f ), y1 = floorf( ( y + h ) * ld.sy + 0.5f );
	if ( x1 <= x0 ) x1 = x0 + 1;
	if ( y1 <= y0 ) y1 = y0 + 1;
	LD_Pic( x0 / ld.sx, y0 / ld.sy, ( x1 - x0 ) / ld.sx, ( y1 - y0 ) / ld.sy, c, a, ld.white, 0, 0, 0, 0 );
}

static void LD_Diamond( float cx, float cy, float r, const vec4_t c, float a, qboolean line ) {
	LD_Pic( cx - r * ld.xs, cy - r, 2 * r * ld.xs, 2 * r, c, a, line ? ld.diamondLine : ld.diamond, 0, 0, 1, 1 );
}

static void LD_Emblem( float cx, float cy, float r, float a ) {
	LD_Diamond( cx, cy, r, ldCyan, a, qtrue );
	LD_Diamond( cx, cy, r * 0.6f, ldRed, a, qfalse );
	LD_Fill( cx - r * 1.15f * ld.xs, cy - 1.2f, r * 2.3f * ld.xs, 2.4f, ldWhite, a );
}

// etiqueta "rótulo valor" com contorno fino; devolve a largura
static float LD_Chip( float x, float y, const char *label, const char *value, const vec4_t accent ) {
	float pad = 7.0f * ld.xs, h = 17.0f, w, lw = 0;
	vec4_t c;
	char up[128];
	Q_strncpyz( up, label, sizeof( up ) );
	LD_Upper( up );
	if ( up[0] )
		lw = LD_TextW( up, LDF_CAPS, 6.6f ) + ( value && value[0] ? 5.0f * ld.xs : 0 );
	w = pad * 2 + lw + ( value ? LD_TextW( value, LDF_TEXTB, 8.0f ) : 0 );
	LD_Fill( x, y, w, h, ldInk, 0.62f );
	LD_Fill( x, y, 1.0f / ld.sx * 2.0f, h, accent, 0.9f );
	LD_Color( accent, 0.95f, c );
	if ( up[0] )
		LD_Text( x + pad, y + 11.6f, LDF_CAPS, 6.6f, c, up, 0 );
	if ( value && value[0] ) {
		LD_Color( ldWhite, 0.95f, c );
		LD_Text( x + pad + lw, y + 12.0f, LDF_TEXTB, 8.0f, c, value, 0 );
	}
	return w;
}

// foto 4:3 cobrindo a tela sem distorcer, com aproximação lenta
static void LD_Cover( qhandle_t sh, float imgAspect, float zoom ) {
	float scrA = ld.vw / 480.0f, s0 = 0, t0 = 0, s1 = 1, t1 = 1, cs, ct, hs, ht;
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
	LD_Pic( 0, 0, 640, 480, ldWhite, 1.0f, sh, cs - hs, ct - ht, cs + hs, ct + ht );
}

static const char *LD_GametypeKey( int gt, const char *prefix ) {
	static const char *names[] = { "FFA", "HOLOCRON", "JEDIMASTER", "DUEL", "POWERDUEL", "SINGLE", "TEAM", "SIEGE", "CTF", "CTY" };
	if ( gt < 0 || gt >= (int)ARRAY_LEN( names ) )
		gt = 0;
	return va( "%s%s", prefix, names[gt] );
}

/*
==================
CG_RsDrawLoading

Devolve qfalse com a interface clássica (o CG_DrawInformation original desenha).
==================
*/
qboolean CG_RsDrawLoading( void ) {
	const char *info, *sysInfo, *s;
	char buf[1024], title[256], mapfile[MAX_QPATH];
	qhandle_t shot;
	float x, right, cx, y, t, frac;
	int now, value, valueNOFP, gt = cgs.gametype;
	vec4_t c;

	trap->Cvar_VariableStringBuffer( "ui_rsTheme", buf, sizeof( buf ) );
	if ( !atoi( buf ) )
		return qfalse;
	if ( !LD_Init() )
		return qfalse;
	LD_Screen();
	trap->Cvar_VariableStringBuffer( "ui_rsLang", ld.lang, sizeof( ld.lang ) );

	now = trap->Milliseconds();
	t = ( now - ld.start ) / 1000.0f;
	x = 40.0f * ld.xs;
	right = 640.0f - 40.0f * ld.xs;

	info = CG_ConfigString( CS_SERVERINFO );
	sysInfo = CG_ConfigString( CS_SYSTEMINFO );

	// foto do mapa
	Q_strncpyz( mapfile, Info_ValueForKey( info, "mapname" ), sizeof( mapfile ) );
	shot = trap->R_RegisterShaderNoMip( va( "levelshots/%s", mapfile ) );
	LD_Fill( 0, 0, 640, 480, ldDeep, 1.0f );
	if ( shot ) {
		LD_Cover( shot, 4.0f / 3.0f, 1.04f + 0.04f * LD_MIN( 1.0f, t / 30.0f ) );
	} else {
		shot = trap->R_RegisterShaderNoMip( "gfx/rs/load/duel" );	// mapa sem foto: a arte do Resolve
		if ( shot )
			LD_Cover( shot, 16.0f / 9.0f, 1.02f );
	}
	LD_Pic( 0, 0, 640 * 0.62f, 480, ldInk, 0.88f, ld.gradH, 0, 0, 1, 1 );
	LD_Pic( 0, 480 * 0.45f, 640, 480 * 0.55f, ldInk, 0.95f, ld.gradV, 0, 0, 1, 1 );
	LD_Pic( 0, 0, 640, 480, ldWhite, 0.9f, ld.vignette, 0, 0, 1, 1 );

	// marca no alto
	LD_Emblem( x + 8.0f * ld.xs, 40.0f, 9.0f, 1.0f );
	LD_Color( ldWhite, 0.95f, c );
	LD_Text( x + 22.0f * ld.xs, 44.0f, LDF_DISPB, 13.0f, c, "RESOLVE", 0 );

	// servidor e mensagem do dia (jogo pela rede)
	trap->Cvar_VariableStringBuffer( "sv_running", buf, sizeof( buf ) );
	if ( !atoi( buf ) ) {
		Q_strncpyz( buf, Info_ValueForKey( info, "sv_hostname" ), sizeof( buf ) );
		Q_CleanStr( buf );
		LD_Color( ldWhite, 0.9f, c );
		LD_TextFit( right, 40.0f, LDF_TEXTB, 9.0f, c, buf, 2, 320.0f * ld.xs );
		s = CG_ConfigString( CS_MOTD );
		if ( s[0] ) {
			Q_strncpyz( buf, s, sizeof( buf ) );
			Q_CleanStr( buf );
			LD_Color( ldWhite, 0.6f, c );
			LD_TextFit( right, 53.0f, LDF_TEXT, 7.5f, c, buf, 2, 320.0f * ld.xs );
		}
	}

	// bloco do mapa: CARREGANDO · MODO / nome longo / arquivo
	Q_strncpyz( buf, LD_Str( "RS_LD_LOADING", "Loading" ), sizeof( buf ) );
	LD_Upper( buf );
	LD_Diamond( x + 3.0f * ld.xs, 307.0f, 3.0f, ldCyan, 1.0f, qfalse );
	LD_Color( ldCyan, 1.0f, c );
	cx = x + 11.0f * ld.xs + LD_Text( x + 11.0f * ld.xs, 310.0f, LDF_CAPS, 8.0f, c, buf, 0 );
	Q_strncpyz( buf, LD_Str( LD_GametypeKey( gt, "RS_GT_" ), BG_GetGametypeString( gt ) ), sizeof( buf ) );
	LD_Upper( buf );
	LD_Color( ldWhite, 0.6f, c );
	LD_Text( cx + 8.0f * ld.xs, 310.0f, LDF_CAPS, 8.0f, c, va( "\xb7  %s", buf ), 0 );

	s = CG_ConfigString( CS_MESSAGE );
	Q_strncpyz( title, s[0] ? s : mapfile, sizeof( title ) );
	Q_CleanStr( title );
	LD_Upper( title );
	LD_Color( ldWhite, 1.0f, c );
	LD_TextFit( x - 1.0f * ld.xs, 344.0f, LDF_DISPB, 30.0f, c, title, 0, 460.0f * ld.xs );
	LD_Color( ldWhite, 0.45f, c );
	LD_Text( x, 362.0f, LDF_MONO, 7.5f, c, mapfile, 0 );

	// regras em etiquetas
	y = 374.0f;
	cx = x;
	if ( gt != GT_SIEGE ) {
		value = atoi( Info_ValueForKey( info, "timelimit" ) );
		if ( value )
			cx += 5.0f * ld.xs + LD_Chip( cx, y, LD_Str( "RS_LD_TIMELIMIT", "Time limit" ), va( LD_Str( "RS_LD_MIN", "%i min" ), value ), ldCyan );
		if ( gt < GT_CTF ) {
			value = atoi( Info_ValueForKey( info, ( gt == GT_DUEL || gt == GT_POWERDUEL ) ? "duel_fraglimit" : "fraglimit" ) );
			if ( value )
				cx += 5.0f * ld.xs + LD_Chip( cx, y, LD_Str( ( gt == GT_DUEL || gt == GT_POWERDUEL ) ? "RS_LD_WINS" : "RS_LD_KILLS", "Limit" ), va( "%i", value ), ldCyan );
		}
	}
	if ( gt >= GT_CTF ) {
		value = atoi( Info_ValueForKey( info, "capturelimit" ) );
		if ( value )
			cx += 5.0f * ld.xs + LD_Chip( cx, y, LD_Str( "RS_LD_CAPS", "Capture limit" ), va( "%i", value ), ldCyan );
	}
	if ( gt != GT_SIEGE ) {
		valueNOFP = atoi( Info_ValueForKey( info, "g_forcePowerDisable" ) );
		value = atoi( Info_ValueForKey( info, "g_maxForceRank" ) );
		if ( !valueNOFP ) {
			if ( value <= 0 || value >= NUM_FORCE_MASTERY_LEVELS )
				value = NUM_FORCE_MASTERY_LEVELS - 1;
			cx += 5.0f * ld.xs + LD_Chip( cx, y, LD_Str( "RS_LD_FORCE", "Force" ), LD_Str( va( "RS_FM_%d", value ), "" ), ldCyan );
		} else {
			cx += 5.0f * ld.xs + LD_Chip( cx, y, "", LD_Str( "RS_LD_NOFORCE", "No Force powers" ), ldAmber );
		}
		value = atoi( Info_ValueForKey( info, ( gt == GT_DUEL || gt == GT_POWERDUEL ) ? "g_duelWeaponDisable" : "g_weaponDisable" ) );
		if ( gt != GT_JEDIMASTER && value )
			cx += 5.0f * ld.xs + LD_Chip( cx, y, "", LD_Str( "RS_LD_SABERONLY", "Sabers only" ), ldCyan );
	}
	if ( gt >= GT_TEAM && atoi( Info_ValueForKey( info, "g_forceBasedTeams" ) ) )
		cx += 5.0f * ld.xs + LD_Chip( cx, y, "", LD_Str( "RS_LD_TEAMFORCE", "Force-based teams" ), ldCyan );
	if ( Info_ValueForKey( sysInfo, "sv_cheats" )[0] == '1' )
		cx += 5.0f * ld.xs + LD_Chip( cx, y, "", LD_Str( "RS_LD_CHEATS", "Cheats enabled" ), ldAmber );
	(void)cx;

	// objetivo do modo
	s = LD_Str( LD_GametypeKey( gt, "RS_RULES_" ), "" );
	if ( s[0] ) {
		LD_Color( ldWhite, 0.78f, c );
		LD_TextWrap( x, 410.0f, 330.0f * ld.xs, 11.0f, LDF_TEXT, 8.6f, c, s, 2 );
	}

	// dica do Resolve
	{
		int tip = ( ( now / RS_LD_TIP_MS ) % RS_LD_TIPS ) + 1;
		float tw = 250.0f * ld.xs, tx = right - tw, fade = 1.0f, ph = ( now % RS_LD_TIP_MS ) / (float)RS_LD_TIP_MS;
		const char *tipText = LD_Str( va( "RS_TIP_%d", tip ), "" );
		if ( ph < 0.06f ) fade = ph / 0.06f;
		else if ( ph > 0.94f ) fade = ( 1.0f - ph ) / 0.06f;
		if ( tipText[0] ) {
			LD_Fill( tx - 10.0f * ld.xs, 372.0f, 1.0f / ld.sx, 52.0f, ldCyan, 0.5f );
			Q_strncpyz( buf, LD_Str( "RS_LD_TIP", "Tip" ), sizeof( buf ) );
			LD_Upper( buf );
			LD_Color( ldCyan, 0.9f, c );
			LD_Text( tx, 380.0f, LDF_CAPS, 7.0f, c, buf, 0 );
			LD_Color( ldWhite, 0.82f * fade, c );
			LD_TextWrap( tx, 395.0f, tw, 11.0f, LDF_TEXT, 8.2f, c, tipText, 3 );
		}
	}

	// progresso: o jogo avisa cada etapa (cg.loadLCARSStage de 0 a 9) e o nome do que está carregando
	frac = cg.loadLCARSStage / 8.6f;	// o jogo vai até a etapa 8 e ainda carrega os jogadores depois
	if ( frac > 1.0f )
		frac = 1.0f;
	LD_Fill( 0, 458.0f, 640, 2.0f, ldWhite, 0.10f );
	LD_Fill( 0, 458.0f, 640 * frac, 2.0f, ldCyan, 0.95f );
	LD_Diamond( 640 * frac, 459.0f, 4.0f, ldWhite, 1.0f, qfalse );
	Q_strncpyz( buf, cg.infoScreenText[0] ? cg.infoScreenText : LD_Str( "RS_LD_WAITSNAP", "Waiting for the first snapshot" ), sizeof( buf ) );
	LD_Color( ldWhite, 0.5f, c );
	LD_TextFit( right, 448.0f, LDF_MONO, 7.0f, c, buf, 2, 300.0f * ld.xs );
	LD_Color( ldCyan, 0.9f, c );
	LD_Text( x, 448.0f, LDF_MONO, 7.0f, c, va( "%3i%%", (int)( frac * 100 + 0.5f ) ), 0 );
	return qtrue;
}
