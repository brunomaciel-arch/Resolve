/*
===========================================================================
RESOLVE — HUD e feedback

  1. Anel de guarda em volta da mira: aparece enquanto o bloqueio está
     pressionado e enche com o tempo. Branco na janela do perfeito, ciano
     no normal, vermelho no ruim.
  2. Barra de Postura:
       rs_hudStyle 1 (padrão): HUD completa do Resolve no lugar da do JKA.
         Canto inferior esquerdo, como no Jedi Fallen Order: a Postura é a
         linha fina em cima da vida, a vida, o escudo e a Força em gomos,
         com um cristal kyber na cor do estilo de luta ao lado. Canto
         inferior direito: estilo do sabre ou munição, e o placar.
       rs_hudStyle 0: HUD do JKA, e a barra de Postura embaixo, no centro,
         crescendo do cristal do meio para as pontas.
     Nas duas, uma marca mostra o ponto em que a Força passa a derrubar.
  3. Etiqueta de resultado abaixo da mira (some em rs_hudTextTime ms).
  4. Números flutuando sobre o adversário: quanto a postura dele subiu.
  5. Flash de borda: perfeito (branco-ciano, 120 ms) e postura quebrada
     (vinheta vermelha, 250 ms).
  6. Modo treino (rs_hudTiming 1): tempo exato de cada bloqueio e os
     últimos 10 em cores.
  7. Sons do próprio JKA, um para cada resultado.

Tudo desenhado com a imagem branca do jogo (cgs.media.whiteShader), sem
arte nova. Coordenadas na tela virtual de 640x480, corrigidas para a
proporção da tela de verdade (16:9, 21:9...): círculos ficam redondos e
nada estica para os lados.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "ui/menudef.h"
#include "rs_hud.h"
#include "../ui/rs_fontpick.h"
#include "ghoul2/G2.h"
#include "qcommon/qfiles.h"	// RESOLVE: STYLE_DROPSHADOW e STYLE_BLINK

qboolean CG_WorldCoordToScreenCoordFloat( vec3_t worldCoord, float *x, float *y );
qboolean BG_SabersOff( playerState_t *ps );

/*
===========================================================================
Estado da HUD
===========================================================================
*/

typedef struct rsLabel_s {
	char	text[32];
	char	detail[48];
	vec4_t	color;
	int		startTime;
	qboolean blink;
} rsLabel_t;

typedef struct rsFloater_s {
	int		entityNum;
	char	text[16];
	vec4_t	color;
	int		startTime;
} rsFloater_t;

typedef struct rsHistory_s {
	int		kind;		// rsEventKind_t (PERFECT, NORMAL, POOR)
	int		guardMs;
} rsHistory_t;

static struct {
	rsLabel_t	label;
	rsFloater_t	floaters[RS_MAX_FLOATERS];
	int			nextFloater;
	rsHistory_t	history[RS_HISTORY_SIZE];
	int			historyCount;
	int			historyTime;	// RESOLVE: hora do último bloqueio do histórico
	int			flashTime;
	int			flashKind;		// 1 = perfeito, 2 = postura quebrada
	float		shownPosture;	// valor desenhado (anda suave até o real)
	float		gainFrom;		// onde a barra estava antes da última subida (realce do ganho)
	int			gainTime;
	int			lastPosture;
	float		healthGhost;	// rastro vermelho do dano recebido
	int			lastHealth;
	int			healthHitTime;
	int			lastActive;		// última vez que algo de combate aconteceu (barra apagada fora de combate)
	int			lastDrawTime;
	sfxHandle_t	sounds[RS_EV_NUM];
	qboolean	mediaLoaded;
} rsHud;

static const vec4_t rsBg		= { RS_COL_BG };
static const vec4_t rsCyan		= { RS_COL_CYAN };
static const vec4_t rsViolet = { 0.74f, 0.52f, 1.0f, 1.0f };
static const vec4_t rsOrange = { 1.0f, 0.48f, 0.16f, 1.0f };
static const vec4_t rsWhite		= { RS_COL_WHITE };
static const vec4_t rsAmber		= { RS_COL_AMBER };
static const vec4_t rsRed		= { RS_COL_RED };
static const vec4_t rsDim		= { RS_COL_DIM };

/*
===========================================================================
Sons (todos já existem no JKA; sons próprios ficam para depois)
===========================================================================
*/

void CG_RsRegisterMedia( void ) {
	memset( rsHud.sounds, 0, sizeof( rsHud.sounds ) );
	rsHud.sounds[RS_EV_PERFECT]		= trap->S_RegisterSound( "sound/weapons/saber/saberblock9.wav" );
	rsHud.sounds[RS_EV_NORMAL]		= trap->S_RegisterSound( "sound/weapons/saber/saberblock3.wav" );
	rsHud.sounds[RS_EV_POOR]		= trap->S_RegisterSound( "sound/weapons/saber/saberhit1.wav" );
	rsHud.sounds[RS_EV_BREAK]		= trap->S_RegisterSound( "sound/weapons/saber/saberhitwall1" );
	rsHud.sounds[RS_EV_DISARM]		= trap->S_RegisterSound( "sound/weapons/saber/bounce1.wav" );
	rsHud.sounds[RS_EV_CLASH]		= trap->S_RegisterSound( "sound/weapons/saber/saberblock5.wav" );
	rsHud.sounds[RS_EV_DECISIVE]	= trap->S_RegisterSound( "sound/weapons/saber/saberhit3.wav" );
	rsHud.mediaLoaded = qtrue;
}


/*
===========================================================================
Proporção da tela

O JKA desenha a HUD numa tela virtual de 640x480 que é esticada para a tela
de verdade. Numa tela 16:9 tudo fica 33% mais largo. Aqui as medidas são
pensadas em 4:3 e cada x é corrigido: a largura é multiplicada por rsF e a
posição fica presa à esquerda, ao centro ou à direita.
===========================================================================
*/

typedef enum { RS_LEFT, RS_CENTER, RS_RIGHT } rsAnchor_t;

static float		rsF = 1.0f;
static rsAnchor_t	rsAnchor = RS_CENTER;

static void RS_UpdateAspect( void ) {
	float w = (float)cgs.glconfig.vidWidth, h = (float)cgs.glconfig.vidHeight;

	rsF = 1.0f;
	if ( w > 0.0f && h > 0.0f )
		rsF = ( (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT ) / ( w / h );
	if ( rsF < 0.3f )
		rsF = 0.3f;
	if ( rsF > 1.5f )
		rsF = 1.5f;
}

// x do desenho (4:3) para x da tela virtual
static float RS_AX( float x ) {
	switch ( rsAnchor ) {
	case RS_LEFT:	return x * rsF;
	case RS_RIGHT:	return SCREEN_WIDTH - ( SCREEN_WIDTH - x ) * rsF;
	default:		return SCREEN_WIDTH * 0.5f + ( x - SCREEN_WIDTH * 0.5f ) * rsF;
	}
}

/*
===========================================================================
Desenho básico
===========================================================================
*/

static float RS_Scale( void ) {
	float s = rs_hudScale.value;

	if ( s < 0.25f )
		s = 0.25f;
	if ( s > 4.0f )
		s = 4.0f;
	return s;
}

static void RS_SetColor( vec4_t out, const vec4_t in, float alpha ) {
	out[0] = in[0];
	out[1] = in[1];
	out[2] = in[2];
	out[3] = in[3] * alpha;
}

// retângulo já na tela virtual
static void RS_Rect( float x, float y, float w, float h, const vec4_t color ) {
	if ( w <= 0.0f || h <= 0.0f || color[3] <= 0.0f )
		return;
	trap->R_SetColor( color );
	CG_DrawPic( x, y, w, h, cgs.media.whiteShader );
	trap->R_SetColor( NULL );
}

// retângulo em medidas de desenho (4:3)
static void RS_DRect( float x, float y, float w, float h, const vec4_t color ) {
	RS_Rect( RS_AX( x ), y, w * rsF, h, color );
}

static void RS_DFrame( float x, float y, float w, float h, float t, const vec4_t color ) {
	RS_DRect( x, y, w, t, color );
	RS_DRect( x, y + h - t, w, t, color );
	RS_DRect( x, y, t, h, color );
	RS_DRect( x + w - t, y, t, h, color );
}

/*
Paralelogramo inclinado: a borda de cima anda "slant" para a direita em
relação à de baixo (negativo inclina para o outro lado). Feito em faixas
finas, porque o JKA só desenha retângulos retos.
*/
static void RS_DPara( float x, float y, float w, float h, float slant, const vec4_t color ) {
	int		rows, i;
	float	step;

	if ( w <= 0.0f || h <= 0.0f )
		return;
	if ( slant == 0.0f ) {
		RS_DRect( x, y, w, h, color );
		return;
	}
	rows = (int)( h * 2.0f + 0.5f );
	if ( rows < 1 )
		rows = 1;
	if ( rows > 32 )
		rows = 32;
	step = h / rows;
	for ( i = 0; i < rows; i++ ) {
		float off = slant * ( 1.0f - ( i + 0.5f ) / rows );
		RS_DRect( x + off, y + i * step, w, step, color );
	}
}

// Losango (cristal kyber) centrado em cx, cy: meia largura rw, meia altura rh.
static void RS_DDiamond( float cx, float cy, float rw, float rh, const vec4_t color ) {
	int		rows, i;
	float	step;

	rows = (int)( rh * 4.0f + 0.5f );
	if ( rows < 2 )
		rows = 2;
	if ( rows > 48 )
		rows = 48;
	step = rh * 2.0f / rows;
	for ( i = 0; i < rows; i++ ) {
		float yy = cy - rh + ( i + 0.5f ) * step;
		float half = rw * ( 1.0f - fabsf( yy - cy ) / rh );
		RS_DRect( cx - half, cy - rh + i * step, half * 2.0f, step, color );
	}
}

static void RS_DDiamondOutline( float cx, float cy, float rw, float rh, float t, const vec4_t color ) {
	int		rows, i;
	float	step;

	rows = (int)( rh * 4.0f + 0.5f );
	if ( rows < 2 )
		rows = 2;
	if ( rows > 48 )
		rows = 48;
	step = rh * 2.0f / rows;
	for ( i = 0; i < rows; i++ ) {
		float yy = cy - rh + ( i + 0.5f ) * step;
		float half = rw * ( 1.0f - fabsf( yy - cy ) / rh );
		RS_DRect( cx - half, cy - rh + i * step, t, step, color );
		RS_DRect( cx + half - t, cy - rh + i * step, t, step, color );
	}
}

// RESOLVE: fontes da interface nova também na HUD (resolve-assets/gen_fonts.py): nítidas e já
// corrigidas para a proporção da tela, como nos menus. Maiúsculas na Rajdhani espaçada,
// números na JetBrains Mono, o resto na Inter. Sem as fontes no pk3, volta à ocr_a do jogo.
static rsFontSet_t rsHudFont[3];		// 0 maiúsculas, 1 números, 2 texto
static const rsFontInfo_t *rsHudInfo[3] = { &rsFontInfo[5], &rsFontInfo[4], &rsFontInfo[2] };	// rs_caps, rs_mono, rs_text
static int rsHudFontKey = -1;
static int rsHudFontEm[3] = { 10, 7, 7 };

static void RS_HudFonts( void ) {
	static const int buckets[] = { 100, 83, 75, 56, 42 };
	float aspect = cgs.glconfig.vidHeight > 0 ? (float)cgs.glconfig.vidWidth / cgs.glconfig.vidHeight : 4.0f / 3.0f;
	float want = 100.0f * ( 4.0f / 3.0f ) / aspect;
	char acf[8];
	int i, best = 0, key;

	// com r_aspectCorrectFonts o motor já aperta o espaçamento: usa as larguras de 4:3
	trap->Cvar_VariableStringBuffer( "r_aspectCorrectFonts", acf, sizeof( acf ) );
	if ( !atoi( acf ) )	// RESOLVE 1.1.0: no EternalJK a mesma correção é cl_ratioFix
		trap->Cvar_VariableStringBuffer( "cl_ratioFix", acf, sizeof( acf ) );
	if ( atoi( acf ) )
		want = 100.0f;
	key = cgs.glconfig.vidWidth * 10000 + cgs.glconfig.vidHeight + ( atoi( acf ) ? 1 : 0 ) * 100000000;

	if ( key == rsHudFontKey )
		return;
	rsHudFontKey = key;
	for ( i = 1; i < 5; i++ ) {
		if ( fabsf( buckets[i] - want ) < fabsf( buckets[best] - want ) )
			best = i;
	}
	for ( i = 0; i < 3; i++ )
		RS_FontLoad( &rsHudFont[i], rsHudInfo[i], buckets[best] );
}

// escolhe a fonte pelo texto: só números e sinais -> mono; tem minúscula -> texto; senão maiúsculas
static int RS_HudFontKind( const char *text ) {
	qboolean digits = qtrue;
	const char *p;
	for ( p = text; *p; p++ ) {
		unsigned char ch = (unsigned char)*p;
		if ( ( ch >= 'a' && ch <= 'z' ) || ch >= 0xDF )
			return 2;
		if ( ( ch >= 'A' && ch <= 'Z' ) || ( ch >= 0xC0 && ch < 0xDF ) )
			digits = qfalse;
	}
	return digits ? 1 : 0;
}

// largura e desenho com as fontes novas; a escala é a mesma da ocr_a (altura da maiúscula ~13,3 x escala)
static const float rsHudEmPerScale[3] = { 22.2f, 18.6f, 18.4f };

static qhandle_t RS_HudPick( int k, float *scale ) {
	char buf[16];

	trap->Cvar_VariableStringBuffer( "r_fontSharpness", buf, sizeof( buf ) );
	return rsHudFont[k].h[RS_FontPick( &rsHudFont[k], rsHudInfo[k], scale, cgs.glconfig.vidHeight / 480.0f, atof( buf ) )];
}

static float RS_HudTextWidth( const char *text, float scale ) {
	int k = RS_HudFontKind( text );
	float sc = rsHudEmPerScale[k] * scale / rsHudFontEm[k];
	qhandle_t h;
	RS_HudFonts();
	if ( !rsHudFont[k].h[0] )
		return CG_Text_Width( text, scale, FONT_SMALL );
	h = RS_HudPick( k, &sc );
	return trap->R_Font_StrLenPixels( text, h, sc );
}

static void RS_HudTextPaint( float x, float y, float scale, vec4_t c, const char *text, qboolean blink ) {
	int k = RS_HudFontKind( text );
	float sc;
	qhandle_t h;
	RS_HudFonts();
	if ( !rsHudFont[k].h[0] ) {
		CG_Text_Paint( x, y, scale, c, text, 0, 0, blink ? ITEM_TEXTSTYLE_BLINK : ITEM_TEXTSTYLE_SHADOWED, FONT_SMALL );
		return;
	}
	sc = rsHudEmPerScale[k] * scale / rsHudFontEm[k];
	h = RS_HudPick( k, &sc );
	// mesma linha de base da ocr_a: maiúscula de ~13,3 x escala a partir do topo
	trap->R_Font_DrawString( (int)( x + 0.5f ), (int)( y + 14.0f * scale - rsHudEmPerScale[k] * scale * ( k == 0 ? 0.94f : 1.0f ) + 0.5f ),
		text, c, h | STYLE_DROPSHADOW | ( blink ? STYLE_BLINK : 0 ), -1, sc );
}

// RESOLVE 1.0.4: as mesmas fontes para o Photo mode (cg_resolve_photo.c)
float CG_RsTextWidth( const char *text, float scale ) {
	return RS_HudTextWidth( text, scale );
}

void CG_RsTextPaint( float x, float y, float scale, vec4_t color, const char *text ) {
	RS_HudTextPaint( x, y, scale, color, text, qfalse );
}

// Texto com x em medidas de desenho. align: 0 esquerda, 1 centro, 2 direita.
static void RS_DText( float x, float y, float scale, const vec4_t color, const char *text, int align, qboolean blink ) {
	vec4_t	c;
	float	sx = RS_AX( x );
	float	w = RS_HudTextWidth( text, scale );

	VectorCopy4( color, c );
	if ( align == 1 )
		sx -= w * 0.5f;
	else if ( align == 2 )
		sx -= w;
	RS_HudTextPaint( sx, y, scale, c, text, blink );
}

static const float *RS_KindColor( int kind ) {
	switch ( kind ) {
	case RS_EV_PERFECT:	return rsWhite;
	case RS_EV_NORMAL:	return rsCyan;
	case RS_EV_POOR:	return rsRed;
	default:			return rsAmber;
	}
}

static const float *RS_PostureColor( float frac, qboolean broken ) {
	if ( broken || frac > 0.8f )
		return rsRed;
	if ( frac > 0.5f )
		return rsAmber;
	return rsWhite;
}

/*
===========================================================================
Eventos (EV_RS_COMBAT)
===========================================================================
*/

// RESOLVE 1.0.3: textos da HUD no idioma do menu (ui_rsLang: "pt" = português, o resto = inglês)
static qboolean RS_HudPT( void ) {
	static int		checked = -1;
	static qboolean	pt = qfalse;
	char			lang[8];

	if ( checked != cg.time ) {
		checked = cg.time;
		lang[0] = 0;
		trap->Cvar_VariableStringBuffer( "ui_rsLang", lang, sizeof( lang ) );
		pt = ( !Q_stricmpn( lang, "pt", 2 ) ) ? qtrue : qfalse;
	}
	return pt;
}
#define RS_L( pt, en )	( RS_HudPT() ? ( pt ) : ( en ) )

static void RS_SetLabel( const char *text, const char *detail, const vec4_t color, qboolean blink ) {
	Q_strncpyz( rsHud.label.text, text, sizeof( rsHud.label.text ) );
	Q_strncpyz( rsHud.label.detail, detail ? detail : "", sizeof( rsHud.label.detail ) );
	VectorCopy4( color, rsHud.label.color );
	rsHud.label.startTime = cg.time;
	rsHud.label.blink = blink;
}

static void RS_AddFloater( int entityNum, const char *text, const vec4_t color ) {
	rsFloater_t *f;

	if ( entityNum < 0 || entityNum >= ENTITYNUM_WORLD )
		return;

	f = &rsHud.floaters[rsHud.nextFloater];
	rsHud.nextFloater = ( rsHud.nextFloater + 1 ) % RS_MAX_FLOATERS;
	f->entityNum = entityNum;
	Q_strncpyz( f->text, text, sizeof( f->text ) );
	VectorCopy4( color, f->color );
	f->startTime = cg.time;
}

static void RS_AddHistory( int kind, int guardMs ) {
	if ( rsHud.historyCount == RS_HISTORY_SIZE ) {
		memmove( &rsHud.history[0], &rsHud.history[1], sizeof( rsHistory_t ) * ( RS_HISTORY_SIZE - 1 ) );
		rsHud.historyCount--;
	}
	rsHud.history[rsHud.historyCount].kind = kind;
	rsHud.history[rsHud.historyCount].guardMs = guardMs;
	rsHud.historyCount++;
	rsHud.historyTime = cg.time;
}

void CG_RsCombatEvent( centity_t *cent ) {
	entityState_t	*es = &cent->currentState;
	int				kind = es->eventParm;
	int				subject = es->otherEntityNum;
	int				other = es->otherEntityNum2;
	int				me = cg.snap ? cg.snap->ps.clientNum : -1;
	int				subjectGain = es->generic1;
	int				otherGain = es->weapon;
	int				flags = es->constantLight;
	int				guardMs = es->time2;
	char			detail[48] = "";
	char			buf[32];

	if ( kind <= RS_EV_NONE || kind >= RS_EV_NUM )
		return;

	if ( !rsHud.mediaLoaded )
		CG_RsRegisterMedia();

	// som no lugar do golpe, para todo mundo ouvir
	// (o tiro aparado já tem o som do JKA; só o perfeito e o ruim levam o nosso)
	if ( rsHud.sounds[kind] && !( kind == RS_EV_NORMAL && ( flags & RS_EVF_SHOT ) ) )
		trap->S_StartSound( cent->lerpOrigin, ENTITYNUM_WORLD, CHAN_AUTO, rsHud.sounds[kind] );

	CG_RsFeelEvent( kind, subject, other, flags );	// 1.3.1
	CG_RsProfileCombat( kind, subject, other, flags );
	if ( kind == RS_EV_SHOTHIT )
		return;
	if ( subject == me || other == me )
		rsHud.lastActive = cg.time;

	if ( rs_hudTiming.integer && guardMs >= 0 && kind <= RS_EV_POOR ) {
		Com_sprintf( detail, sizeof( detail ), "%d ms%s%s", guardMs,
			( flags & RS_EVF_HEAVY ) ? RS_L( " - pesada", " - heavy" ) : "",
			( flags & RS_EVF_MASHLOCK ) ? " - anti-spam" : "" );
	}

	switch ( kind ) {
	case RS_EV_PERFECT:
	case RS_EV_NORMAL:
	case RS_EV_POOR:
		if ( subject == me ) {
			// eu defendi
			if ( kind == RS_EV_PERFECT )
				Q_strncpyz( buf, RS_L( "PERFEITO", "PERFECT" ), sizeof( buf ) );
			else
				Com_sprintf( buf, sizeof( buf ), "%s +%d", kind == RS_EV_NORMAL ? RS_L( "BLOQUEIO", "BLOCK" ) : RS_L( "RUIM", "POOR" ), subjectGain );
			if ( ( flags & RS_EVF_SHOT ) && !detail[0] )	// 1.2.0
				Q_strncpyz( detail, kind == RS_EV_PERFECT ? ( flags & RS_EVF_AIMED ) ? RS_L( "tiro na mira", "shot on target" ) : RS_L( "tiro devolvido mais forte", "shot sent back stronger" ) : RS_L( "tiro", "shot" ), sizeof( detail ) );
			if ( rs_hudText.integer )
				RS_SetLabel( buf, detail, RS_KindColor( kind ), qfalse );
			if ( kind == RS_EV_PERFECT || !( flags & RS_EVF_SHOT ) )	// uma rajada não enche o histórico
				RS_AddHistory( kind, guardMs );
			if ( kind == RS_EV_PERFECT ) {
				rsHud.flashTime = cg.time;
				rsHud.flashKind = 1;
			}
			if ( otherGain > 0 ) {	// a postura de quem me atacou subiu
				Com_sprintf( buf, sizeof( buf ), "+%d", otherGain );
				RS_AddFloater( other, buf, rsAmber );
			}
		}
		else if ( other == me ) {
			// meu golpe foi bloqueado
			if ( kind == RS_EV_PERFECT && rs_hudText.integer ) {
				Com_sprintf( buf, sizeof( buf ), "%s +%d", RS_L( "APARADO", "PARRIED" ), otherGain );
				RS_SetLabel( buf, NULL, rsAmber, qfalse );
			}
			if ( subjectGain > 0 ) {	// a postura dele subiu: estou pressionando
				Com_sprintf( buf, sizeof( buf ), "+%d", subjectGain );
				RS_AddFloater( subject, buf, rsAmber );
			}
		}
		break;

	case RS_EV_BREAK:
		if ( subject == me ) {
			if ( rs_hudText.integer )
				RS_SetLabel( RS_L( "POSTURA QUEBRADA", "POSTURE BROKEN" ), RS_L( "aberto: sem bloquear nem atacar", "open: cannot block or attack" ), rsRed, qtrue );
			rsHud.flashTime = cg.time;
			rsHud.flashKind = 2;
		}
		else {
			RS_AddFloater( subject, RS_L( "POSTURA QUEBRADA", "POSTURE BROKEN" ), rsRed );
		}
		break;

	case RS_EV_DISARM:
		if ( subject == me ) {
			if ( rs_hudText.integer )
				RS_SetLabel( RS_L( "DESARMADO", "DISARMED" ), RS_L( "segure ataque para puxar o sabre", "hold attack to pull your saber back" ), rsRed, qtrue );
		}
		else {
			RS_AddFloater( subject, RS_L( "DESARMADO", "DISARMED" ), rsRed );
		}
		break;

	case RS_EV_CLASH:
		if ( subject == me || other == me ) {
			int mine = ( subject == me ) ? subjectGain : otherGain;
			int theirs = ( subject == me ) ? otherGain : subjectGain;

			if ( rs_hudText.integer ) {
				if ( mine > 0 )
					Com_sprintf( buf, sizeof( buf ), "%s +%d", RS_L( "CHOQUE", "CLASH" ), mine );
				else
					Q_strncpyz( buf, RS_L( "CHOQUE", "CLASH" ), sizeof( buf ) );
				RS_SetLabel( buf, NULL, rsWhite, qfalse );
			}
			if ( theirs > 0 ) {
				Com_sprintf( buf, sizeof( buf ), "+%d", theirs );
				RS_AddFloater( subject == me ? other : subject, buf, rsAmber );
			}
		}
		break;

	case RS_EV_KICK:	// 1.3.2
		if ( subject == me && rs_hudText.integer ) {
			if ( subjectGain > 0 )
				Com_sprintf( buf, sizeof( buf ), "%s +%d", RS_L( "CHUTE", "KICK" ), subjectGain );
			else
				Q_strncpyz( buf, RS_L( "CHUTE", "KICK" ), sizeof( buf ) );
			RS_SetLabel( buf, ( flags & RS_EVF_FELL ) ? RS_L( "uma direção: sai rolando", "any direction: roll away" ) : NULL, rsRed, qfalse );
		}
		else if ( other == me && subjectGain > 0 ) {
			Com_sprintf( buf, sizeof( buf ), "+%d", subjectGain );
			RS_AddFloater( subject, buf, rsAmber );
		}
		break;

	case RS_EV_DECISIVE:
		CG_RsDecisiveHit( subject );	// RESOLVE 1.0.4: se for fatal, o corpo voa mais
		if ( other == me && rs_hudText.integer )
			RS_SetLabel( RS_L( "GOLPE DECISIVO", "DECISIVE BLOW" ), NULL, rsAmber, qfalse );
		break;

	default:
		break;
	}
}

/*
Chute (1.3.2): +rs_kick / -rs_kick repassam para o botão 15, como o +rs_block faz com
o 12. Apertado antes da hora, a tela diz quanto falta: sem isso pareceria que falhou.
*/
void CG_RsKickDown_f( void ) {
	const playerState_t *ps = &cg.predictedPlayerState;

	trap->SendConsoleCommand( va( "+button%i %s %s\n", RS_KICK_BUTTON_INDEX, CG_Argv( 1 ), CG_Argv( 2 ) ) );
	if ( cg.snap && !cg.demoPlayback && rs_hudText.integer && RS_KickRule( ps ) && ps->stats[STAT_HEALTH] > 0 ) {
		const int left = RS_KickWaitMs( ps, ps->commandTime );

		if ( left > 150 ) {
			char buf[32];

			Com_sprintf( buf, sizeof( buf ), RS_L( "em %d,%d s", "in %d.%d s" ), left / 1000, left % 1000 / 100 );
			RS_SetLabel( RS_L( "CHUTE", "KICK" ), buf, rsWhite, qfalse );
		}
	}
}

void CG_RsKickUp_f( void ) {
	trap->SendConsoleCommand( va( "-button%i %s %s\n", RS_KICK_BUTTON_INDEX, CG_Argv( 1 ), CG_Argv( 2 ) ) );
}

/*
===========================================================================
1. Anel de guarda
===========================================================================
*/

static void RS_DrawRing( const playerState_t *ps ) {
	float	scale = RS_Scale();
	float	cx = SCREEN_WIDTH * 0.5f, cy = SCREEN_HEIGHT * 0.5f;
	float	radius = RS_RING_RADIUS * scale;
	float	dot = RS_RING_DOT * scale;
	int		guardMs, pb, nm, span, i;
	qboolean heavy, colorblind = rs_hudColorblind.integer ? qtrue : qfalse;
	vec4_t	c;

	if ( !rs_hudRing.integer || !RS_IsGuarding( ps ) )
		return;

	// ataque rápido carregado: losango âmbar em cima do anel, pulsando
	if ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_QUICKARMED ) {
		float pulse = 0.7f + 0.3f * sinf( cg.time * 0.015f );
		RS_SetColor( c, rsAmber, pulse );
		rsAnchor = RS_CENTER;
		RS_DDiamond( cx, cy - radius - 6.0f * scale, 3.0f * scale, 4.5f * scale, c );
	}

	guardMs = RS_GuardMs( ps );
	heavy = ( ps->stats[STAT_RS_FLAGS] & RS_FLAG_HEAVY ) ? qtrue : qfalse;
	pb = rsParams.rs_pbWindow;
	nm = rsParams.rs_blockNormalMax;
	if ( heavy && rsParams.rs_heavyNormalMax > nm )
		nm = rsParams.rs_heavyNormalMax;
	if ( nm < pb )
		nm = pb;
	span = nm + nm / 4;	// o último quarto do anel é a faixa do ruim
	if ( span < 1 )
		span = 1;

	for ( i = 0; i < RS_RING_SEGMENTS; i++ ) {
		int		t = ( i * span ) / RS_RING_SEGMENTS;
		float	ang = ( (float)i / RS_RING_SEGMENTS ) * 2.0f * M_PI - M_PI * 0.5f;	// começa no topo
		float	x = cx + cosf( ang ) * radius * rsF;	// rsF: redondo em qualquer tela
		float	y = cy + sinf( ang ) * radius;
		const float *zone = t < pb ? rsWhite : ( t <= nm ? rsCyan : rsRed );
		qboolean filled = ( t <= guardMs ) ? qtrue : qfalse;

		// modo daltônico: perfeito = duplo, normal = cheio, ruim = tracejado
		if ( colorblind && t > nm && ( i & 1 ) )
			continue;

		if ( filled )
			RS_SetColor( c, colorblind ? rsWhite : zone, 1.0f );
		else
			RS_SetColor( c, rsDim, 1.0f );

		RS_Rect( x - dot * 0.5f * rsF, y - dot * 0.5f, dot * rsF, dot, c );
		if ( colorblind && t < pb ) {
			float x2 = cx + cosf( ang ) * ( radius + dot * 1.5f ) * rsF;
			float y2 = cy + sinf( ang ) * ( radius + dot * 1.5f );
			RS_Rect( x2 - dot * 0.5f * rsF, y2 - dot * 0.5f, dot * rsF, dot, c );
		}
	}
}

/*
===========================================================================
2. Postura
===========================================================================
*/

// Anda o valor desenhado até o real (sobe rápido, desce devagar) e guarda o realce do ganho.
static void RS_TrackPosture( const playerState_t *ps ) {
	int		posture = ps->stats[STAT_RS_POSTURE];
	float	dt = ( cg.time - rsHud.lastDrawTime ) * 0.001f;

	if ( dt < 0.0f || dt > 0.5f )
		dt = 0.0f;

	if ( posture > rsHud.lastPosture ) {
		rsHud.gainFrom = rsHud.shownPosture < rsHud.lastPosture ? rsHud.shownPosture : rsHud.lastPosture;
		rsHud.gainTime = cg.time;
		rsHud.lastActive = cg.time;
	}
	rsHud.lastPosture = posture;

	if ( posture > rsHud.shownPosture )
		rsHud.shownPosture += ( posture - rsHud.shownPosture ) * ( dt * 20.0f > 1.0f ? 1.0f : dt * 20.0f );
	else
		rsHud.shownPosture += ( posture - rsHud.shownPosture ) * ( dt * 6.0f > 1.0f ? 1.0f : dt * 6.0f );
	if ( fabsf( rsHud.shownPosture - posture ) < 0.2f )
		rsHud.shownPosture = posture;

	if ( posture > 0 || RS_IsGuarding( ps ) || RS_PostureBroken( ps ) )
		rsHud.lastActive = cg.time;
}

// Fora de combate a barra fica apagada ("menos é mais").
static float RS_IdleAlpha( void ) {
	int idle = cg.time - rsHud.lastActive;

	if ( idle < 3000 )
		return 1.0f;
	if ( idle > 4000 )
		return 0.35f;
	return 1.0f - 0.65f * ( idle - 3000 ) / 1000.0f;
}

static float RS_Frac( float v ) {
	float f = v / (float)RS_PostureMax();

	if ( f < 0.0f )
		return 0.0f;
	if ( f > 1.0f )
		return 1.0f;
	return f;
}

// 1.3.1: Postura crítica: a barra treme e deixa um fantasma vermelho. Devolve a força (0 = parada).
static float RS_CriticalJitter( float scale, float *dx, float *dy ) {
	const float	crit = rs_critBar.integer ? CG_RsCritical() : 0.0f;
	const float	t = cg.time * 0.001f, amp = ( 0.5f + 1.5f * crit ) * scale;

	*dx = *dy = 0.0f;
	if ( crit <= 0.0f )
		return 0.0f;
	*dx = amp * 0.6f * ( sinf( t * 71.0f ) + 0.6f * sinf( t * 113.0f + 1.3f ) );
	*dy = amp * 0.5f * ( sinf( t * 89.0f + 0.7f ) + 0.6f * sinf( t * 137.0f ) );
	return crit;
}

// 1.3.1: janela do contra-ataque: um anel que se fecha sobre a mira
static void RS_DrawCounterRing( void ) {
	const float	left = CG_RsCounterLeft(), scale = RS_Scale();
	const float	cx = SCREEN_WIDTH * 0.5f, cy = SCREEN_HEIGHT * 0.5f, end = 8.0f * scale;
	const float	radius = end + ( RS_RING_RADIUS * 1.5f * scale - end ) * left, dot = 1.6f * scale;
	vec4_t		c;
	int			i;

	if ( left <= 0.0f )
		return;
	for ( i = 0; i < 48; i++ ) {
		const float ang = i * ( 2.0f * M_PI / 48.0f );
		RS_SetColor( c, rsAmber, 0.35f );
		if ( !( i & 1 ) )
			RS_Rect( cx + cosf( ang ) * end * rsF - dot * 0.3f * rsF, cy + sinf( ang ) * end - dot * 0.3f, dot * 0.6f * rsF, dot * 0.6f, c );
		RS_SetColor( c, rsAmber, left > 0.25f ? 0.95f : left * 3.8f );
		RS_Rect( cx + cosf( ang ) * radius * rsF - dot * 0.5f * rsF, cy + sinf( ang ) * radius - dot * 0.5f, dot * rsF, dot, c );
	}
}

/*
Barra central (rs_hudStyle 0): duas lâminas finas que saem de um cristal
kyber no meio e crescem para as pontas. Pontas chanfradas, realce branco
do último ganho, marca no ponto em que a Força derruba.
*/
static void RS_DrawPostureCenter( const playerState_t *ps ) {
	float		scale = RS_Scale();
	float		half = RS_POSTURE_HALF * scale, h = RS_POSTURE_H * scale;
	float		cx = SCREEN_WIDTH * 0.5f + rs_hudX.value;
	float		y = RS_BAR_Y + rs_hudY.value - ( h - RS_POSTURE_H );
	float		gap = 7.0f * scale;			// espaço do cristal
	float		slant = h;					// chanfro das pontas
	qboolean	broken = RS_PostureBroken( ps );
	float		frac = broken ? 1.0f : RS_Frac( rsHud.shownPosture );
	float		alpha = broken ? 1.0f : RS_IdleAlpha();
	float		len = half - gap, fill, knock;
	const float	*col = RS_PostureColor( frac, broken );
	vec4_t		c, bg;
	char		num[8];
	float		jx, jy, crit = broken ? 0.0f : RS_CriticalJitter( scale, &jx, &jy );

	rsAnchor = RS_CENTER;
	if ( crit > 0.0f ) {
		cx += jx;
		y += jy;
	}

	// fundo das duas lâminas (chanfradas para fora)
	RS_SetColor( bg, rsBg, alpha );
	RS_DPara( cx - half, y, len, h, slant, bg );
	RS_DPara( cx + gap, y, len, h, -slant, bg );
	// fio de cima
	RS_SetColor( c, rsDim, alpha );
	RS_DRect( cx - half + slant, y - 2.0f * scale, half * 2.0f - slant * 2.0f, 0.6f * scale, c );

	// enchimento do meio para fora
	fill = len * frac;
	if ( crit > 0.0f && fill > 0.0f ) {	// 1.3.1
		RS_SetColor( c, rsRed, 0.45f * crit );
		RS_DPara( cx - gap - fill - jx * 2.5f, y - jy * 2.0f, fill, h, slant, c );
		RS_DPara( cx + gap - jx * 2.5f, y - jy * 2.0f, fill, h, -slant, c );
	}
	RS_SetColor( c, col, alpha * ( broken ? ( ( cg.time / 150 ) & 1 ? 1.0f : 0.45f ) : 1.0f ) );
	if ( fill > 0.0f ) {
		RS_DPara( cx - gap - fill, y, fill, h, slant, c );
		RS_DPara( cx + gap, y, fill, h, -slant, c );
	}

	// realce do último ganho (branco, some em 400 ms)
	if ( !broken && cg.time - rsHud.gainTime < 400 ) {
		float	from = len * RS_Frac( rsHud.gainFrom );
		float	a = 1.0f - ( cg.time - rsHud.gainTime ) / 400.0f;

		if ( fill > from ) {
			RS_SetColor( c, rsWhite, a );
			RS_DPara( cx - gap - fill, y, fill - from, h, slant, c );
			RS_DPara( cx + gap + from, y, fill - from, h, -slant, c );
		}
	}

	// marca da Força
	if ( rsParams.rs_forceKnockPosture > 0 && rsParams.rs_forceKnockPosture < RS_PostureMax() ) {
		knock = len * RS_Frac( (float)rsParams.rs_forceKnockPosture );
		RS_SetColor( c, rsRed, alpha * 0.8f );
		RS_DRect( cx - gap - knock - 0.5f * scale, y - 2.5f * scale, scale, h + 3.5f * scale, c );
		RS_DRect( cx + gap + knock - 0.5f * scale, y - 2.5f * scale, scale, h + 3.5f * scale, c );
	}

	// cristal kyber no meio
	if ( broken ) {
		float pulse = 1.0f + 0.25f * sinf( cg.time * 0.02f );
		RS_SetColor( c, rsRed, 1.0f );
		RS_DDiamond( cx, y + h * 0.5f, 4.5f * scale * pulse, 7.0f * scale * pulse, c );
	}
	else {
		RS_SetColor( c, frac > 0.0f ? col : rsDim, alpha );
		RS_DDiamondOutline( cx, y + h * 0.5f, 4.0f * scale, 6.5f * scale, 0.8f * scale, c );
		if ( frac > 0.0f )
			RS_DDiamond( cx, y + h * 0.5f, 4.0f * scale * frac, 6.5f * scale * frac, c );
	}

	// número
	Com_sprintf( num, sizeof( num ), "%d", ps->stats[STAT_RS_POSTURE] );
	RS_SetColor( c, col, alpha );
	RS_DText( cx + half + 6.0f * scale, y - 4.0f * scale, RS_FONT_SCALE_SMALL * scale, c, num, 0, qfalse );

	if ( broken )
		RS_DText( cx, y - 18.0f * scale, RS_FONT_SCALE * scale, rsRed, RS_L( "POSTURA QUEBRADA", "POSTURE BROKEN" ), 1, qtrue );
}

/*
===========================================================================
HUD completa (rs_hudStyle 1): canto inferior esquerdo e direito
===========================================================================
*/

static const char *RS_StyleName( int style ) {
	switch ( style ) {
	case SS_FAST:	return RS_L( "RAPIDO", "FAST" );
	case SS_MEDIUM:	return RS_L( "MEDIO", "MEDIUM" );
	case SS_STRONG:	return RS_L( "FORTE", "STRONG" );
	case SS_DESANN:	return "DESANN";
	case SS_TAVION:	return "TAVION";
	case SS_DUAL:	return RS_L( "DUPLO", "DUAL" );
	case SS_STAFF:	return RS_L( "BASTAO", "STAFF" );
	default:		return RS_L( "SABRE", "SABER" );
	}
}

static const float *RS_StyleColor( int style ) {
	switch ( style ) {
	case SS_FAST:	return rsCyan;
	case SS_TAVION:	return rsViolet;	// 1.1.0: cor própria, para não confundir com o Rápido
	case SS_MEDIUM:
	case SS_STAFF:	return rsAmber;
	case SS_STRONG:	return rsRed;
	case SS_DESANN:	return rsOrange;	// idem, com o Forte
	default:		return rsWhite;
	}
}

// Barra da esquerda para a direita, com a ponta direita chanfrada.
static void RS_DrawLeftBar( float x, float y, float w, float h, float frac, const float *color, float alpha ) {
	vec4_t	c;
	float	slant = h * 0.8f;

	RS_SetColor( c, rsBg, alpha );
	RS_DPara( x, y, w, h, slant, c );
	if ( frac > 0.0f ) {
		if ( frac > 1.0f )
			frac = 1.0f;
		RS_SetColor( c, color, alpha );
		RS_DPara( x, y, w * frac, h, slant, c );
	}
}

static void RS_DrawLeftCluster( centity_t *cent ) {
	const playerState_t	*ps = &cg.predictedPlayerState;
	float		scale = RS_Scale();
	float		ox = 16.0f + rs_hudX.value, oy = rs_hudY.value;
	float		bx, w = RS_CLUSTER_W * scale;
	int			health = cg.snap->ps.stats[STAT_HEALTH];
	int			maxHealth = cg.snap->ps.stats[STAT_MAX_HEALTH] > 0 ? cg.snap->ps.stats[STAT_MAX_HEALTH] : 100;
	int			armor = cg.snap->ps.stats[STAT_ARMOR];
	int			force = cg.snap->ps.fd.forcePower;
	int			forceMax = cg.snap->ps.fd.forcePowerMax > 0 ? cg.snap->ps.fd.forcePowerMax : 100;
	int			style = cg.snap->ps.fd.saberAnimLevel;
	qboolean	broken = RS_PostureBroken( ps );
	float		pfrac = broken ? 1.0f : RS_Frac( rsHud.shownPosture ), y, hfrac, ghost;
	const float	*pcol = RS_PostureColor( pfrac, broken );
	vec4_t		c;
	char		buf[16];
	int			i;

	rsAnchor = RS_LEFT;

	// base das linhas (de baixo para cima a partir do canto)
	y = RS_CLUSTER_Y + oy - ( scale - 1.0f ) * 40.0f;
	bx = ox + 26.0f * scale;

	// cristal kyber do estilo de luta
	if ( cg.snap->ps.weapon == WP_SABER ) {
		const float *sc = RS_StyleColor( style );
		float dcx = ox + 10.0f * scale, dcy = y + 13.0f * scale;

		RS_SetColor( c, rsBg, 1.0f );
		RS_DDiamond( dcx, dcy, 9.0f * scale, 14.0f * scale, c );
		RS_SetColor( c, sc, BG_SabersOff( &cg.snap->ps ) ? 0.35f : 1.0f );
		RS_DDiamond( dcx, dcy, 5.5f * scale, 9.5f * scale, c );
		RS_SetColor( c, rsWhite, 0.8f );
		RS_DDiamondOutline( dcx, dcy, 9.0f * scale, 14.0f * scale, 0.7f * scale, c );
	}
	else {
		RS_SetColor( c, rsDim, 1.0f );
		RS_DDiamondOutline( ox + 10.0f * scale, y + 13.0f * scale, 9.0f * scale, 14.0f * scale, 0.7f * scale, c );
	}

	// 1) Postura: linha fina em cima da vida (como o block meter do Fallen Order).
	//    Com rs_hudStyle 2 ela fica no centro da tela.
	if ( rs_hudPosture.integer && rs_hudStyle.integer == 1 ) {
		float	ph = 3.0f * scale, py = y - 1.0f * scale;
		float	alpha = broken ? 1.0f : RS_IdleAlpha();
		float	knock, jx, jy, crit = broken ? 0.0f : RS_CriticalJitter( scale, &jx, &jy );
		const float	home = bx;

		if ( crit > 0.0f ) {	// 1.3.1
			RS_SetColor( c, rsRed, 0.45f * crit );
			RS_DPara( bx - jx * 1.5f, py - jy * 2.0f, w * pfrac, ph, ph * 0.8f, c );
			bx += jx;
			py += jy;
		}
		RS_DrawLeftBar( bx, py, w, ph, pfrac, pcol, alpha * ( broken ? ( ( cg.time / 150 ) & 1 ? 1.0f : 0.45f ) : 1.0f ) );
		if ( !broken && cg.time - rsHud.gainTime < 400 ) {
			float from = RS_Frac( rsHud.gainFrom );
			if ( pfrac > from ) {
				RS_SetColor( c, rsWhite, 1.0f - ( cg.time - rsHud.gainTime ) / 400.0f );
				RS_DPara( bx + w * from, py, w * ( pfrac - from ), ph, ph * 0.8f, c );
			}
		}
		if ( rsParams.rs_forceKnockPosture > 0 && rsParams.rs_forceKnockPosture < RS_PostureMax() ) {
			knock = RS_Frac( (float)rsParams.rs_forceKnockPosture );
			RS_SetColor( c, rsRed, alpha * 0.8f );
			RS_DRect( bx + w * knock - 0.5f * scale, py - 1.5f * scale, scale, ph + 3.0f * scale, c );
		}
		if ( broken )
			RS_DText( bx, py - 14.0f * scale, RS_FONT_SCALE_SMALL * scale, rsRed, RS_L( "POSTURA QUEBRADA", "POSTURE BROKEN" ), 0, qtrue );
		else if ( ps->stats[STAT_RS_POSTURE] > 0 ) {
			Com_sprintf( buf, sizeof( buf ), "%d", ps->stats[STAT_RS_POSTURE] );
			RS_SetColor( c, pcol, alpha );
			RS_DText( bx + w + 9.0f * scale, py - 4.5f * scale, RS_FONT_SCALE_TINY * scale, c, buf, 0, qfalse );
		}
		bx = home;
	}

	// 2) Vida, com o rastro vermelho do dano
	{
		float	hh = 8.0f * scale, hy = y + 5.0f * scale;
		const float *hcol = health * 4 <= maxHealth ? rsRed : rsWhite;

		hfrac = (float)health / maxHealth;
		if ( hfrac < 0.0f )
			hfrac = 0.0f;
		ghost = rsHud.healthGhost / maxHealth;
		RS_DrawLeftBar( bx, hy, w, hh, 0.0f, rsWhite, 1.0f );
		if ( ghost > hfrac ) {
			RS_SetColor( c, rsRed, 0.85f );
			RS_DPara( bx + w * hfrac, hy, w * ( ( ghost > 1.0f ? 1.0f : ghost ) - hfrac ), hh, hh * 0.8f, c );
		}
		RS_DrawLeftBar( bx, hy, w, hh, hfrac, hcol, health * 4 <= maxHealth ? ( ( cg.time / 300 ) & 1 ? 1.0f : 0.6f ) : 1.0f );
		Com_sprintf( buf, sizeof( buf ), "%d", health > 0 ? health : 0 );
		RS_DText( bx + w + 9.0f * scale, hy - 2.5f * scale, RS_FONT_SCALE_SMALL * scale, hcol, buf, 0, qfalse );
	}

	// 3) Escudo: fio ciano embaixo da vida
	if ( armor > 0 ) {
		float af = (float)armor / maxHealth;
		if ( af > 1.0f )
			af = 1.0f;
		RS_SetColor( c, rsCyan, 0.9f );
		RS_DRect( bx, y + 14.5f * scale, ( w - 6.4f * scale ) * af, 1.6f * scale, c );
	}

	// 4) Força em gomos
	if ( cg.snap->ps.fd.forcePowersKnown ) {
		float	segs = RS_FORCE_SEGMENTS, gapw = 2.0f * scale, fh = 4.0f * scale, fy = y + 18.5f * scale;
		float	segw = ( w - gapw * ( segs - 1 ) ) / segs;
		float	ff = (float)force / forceMax;

		for ( i = 0; i < RS_FORCE_SEGMENTS; i++ ) {
			float sx = bx + i * ( segw + gapw );
			float part = ff * segs - i;

			if ( part > 1.0f )
				part = 1.0f;
			RS_SetColor( c, rsBg, 1.0f );
			RS_DPara( sx, fy, segw, fh, fh * 0.6f, c );
			if ( part > 0.0f ) {
				RS_SetColor( c, rsCyan, part >= 1.0f ? 1.0f : 0.55f );
				RS_DPara( sx, fy, segw * part, fh, fh * 0.6f, c );
			}
		}
	}
}

/*
===========================================================================
Armas (1.2.0): nome, munição e troca de armas, poderes e itens
===========================================================================
*/

static const char *RS_WeaponName( int weapon ) {
	switch ( weapon ) {
	case WP_STUN_BATON:			return RS_L( "BASTÃO ELÉTRICO", "STUN BATON" );
	case WP_MELEE:				return RS_L( "MÃOS LIVRES", "BARE HANDS" );
	case WP_SABER:				return RS_L( "SABRE DE LUZ", "LIGHTSABER" );
	case WP_BRYAR_PISTOL:		return RS_L( "PISTOLA DL-44", "DL-44 PISTOL" );
	case WP_BLASTER:			return RS_L( "RIFLE E-11", "E-11 RIFLE" );
	case WP_DISRUPTOR:			return RS_L( "DISRUPTOR", "DISRUPTOR" );
	case WP_BOWCASTER:			return RS_L( "BALESTRA WOOKIEE", "BOWCASTER" );
	case WP_REPEATER:			return RS_L( "REPETIDORA IMPERIAL", "IMPERIAL REPEATER" );
	case WP_DEMP2:				return "DEMP 2";
	case WP_FLECHETTE:			return "FLECHETTE";
	case WP_ROCKET_LAUNCHER:	return RS_L( "LANÇA-MÍSSEIS", "ROCKET LAUNCHER" );
	case WP_THERMAL:			return RS_L( "DETONADOR TÉRMICO", "THERMAL DETONATOR" );
	case WP_TRIP_MINE:			return RS_L( "MINA LASER", "TRIP MINE" );
	case WP_DET_PACK:			return RS_L( "CARGA DE DEMOLIÇÃO", "DET PACK" );
	case WP_CONCUSSION:			return RS_L( "RIFLE DE CONCUSSÃO", "CONCUSSION RIFLE" );
	case WP_BRYAR_OLD:			return RS_L( "PISTOLA BRYAR", "BRYAR PISTOL" );
	default:					return "";
	}
}

static void RS_DPic( float x, float y, float w, float h, qhandle_t image, float alpha ) {
	vec4_t c = { 1.0f, 1.0f, 1.0f, 1.0f };

	if ( !image )
		return;
	c[3] = alpha;
	trap->R_SetColor( c );
	CG_DrawPic( RS_AX( x ), y, w * rsF, h, image );
	trap->R_SetColor( NULL );
}

static qboolean RS_WeaponUsesAmmo( int weapon ) {
	return ( weapon > WP_NONE && weapon < WP_NUM_WEAPONS && weapon != WP_SABER && weapon != WP_MELEE && weapon != WP_STUN_BATON
		&& weaponData[weapon].ammoIndex > AMMO_NONE && weaponData[weapon].ammoIndex < AMMO_MAX
		&& ( weaponData[weapon].energyPerShot > 0 || weaponData[weapon].altEnergyPerShot > 0 ) ) ? qtrue : qfalse;	// a DL-44 do multiplayer não gasta
}

#define RS_AMMO_SEGMENTS	10

// Nome, ícone, contagem grande e a barra em segmentos. Vermelho e pulsando quando está acabando.
static void RS_DrawWeaponBlock( int weapon, float rx, float y, float scale ) {
	const playerState_t	*ps = &cg.snap->ps;
	const int			idx = weaponData[weapon].ammoIndex;
	const qboolean		gun = RS_GunRule( &cg.predictedPlayerState ), aiming = RS_GunAiming( &cg.predictedPlayerState );
	vec4_t				c;
	char				buf[32];
	float				af, bw = 84.0f * scale, gap = 1.6f * scale, seg = ( bw - gap * ( RS_AMMO_SEGMENTS - 1 ) ) / RS_AMMO_SEGMENTS;
	int					ammo, max, i, cost, altCost;
	qboolean			low;

	if ( !RS_WeaponUsesAmmo( weapon ) ) {
		RS_SetColor( c, gun && aiming ? rsCyan : rsWhite, gun && !aiming ? 0.6f : 0.95f );
		RS_DText( rx, y + 7.0f * scale, RS_FONT_SCALE * scale, c, RS_WeaponName( weapon ), 2, qfalse );
		if ( weapon == WP_MELEE || gun ) {
			RS_SetColor( c, rsWhite, 0.55f );
			RS_DText( rx, y + 21.0f * scale, RS_FONT_SCALE_TINY * scale, c, weapon == WP_MELEE ? RS_L( "soco e chute", "punch and kick" )
				: RS_L( "munição ilimitada", "unlimited ammo" ), 2, qfalse );
		}
		return;
	}

	ammo = ps->ammo[idx];
	max = ammoData[idx].max > 0 ? ammoData[idx].max : 1;
	if ( ps->eFlags & EF_DOUBLE_AMMO )
		max *= 2;
	af = (float)ammo / max;
	if ( af > 1.0f )
		af = 1.0f;
	cost = weaponData[weapon].energyPerShot;
	altCost = weaponData[weapon].altEnergyPerShot;
	low = ( ammo >= 0 && ( af < 0.15f || ammo < cost * 3 ) ) ? qtrue : qfalse;

	// nome em cima; a arma na mira acende
	RS_SetColor( c, gun && aiming ? rsCyan : rsWhite, gun && !aiming ? 0.6f : 0.95f );
	RS_DText( rx, y + 6.0f * scale, RS_FONT_SCALE_SMALL * scale, c, RS_WeaponName( weapon ), 2, qfalse );

	// contagem (sem limite no servidor = sinal de infinito não existe na fonte do jogo: mostra --)
	if ( ammo < 0 )
		Q_strncpyz( buf, "--", sizeof( buf ) );
	else
		Com_sprintf( buf, sizeof( buf ), "%d", ammo );
	if ( low )
		RS_SetColor( c, rsRed, 0.7f + 0.3f * sinf( cg.time * 0.010f ) );
	else
		RS_SetColor( c, rsWhite, 1.0f );
	RS_DText( rx, y + 15.0f * scale, RS_FONT_SCALE_BIG * scale, c, buf, 2, qfalse );
	RS_DPic( rx - bw, y + 15.0f * scale, 20.0f * scale, 20.0f * scale,
		ammo >= 0 && ammo < cost ? cgs.media.weaponIcons_NA[weapon] : cgs.media.weaponIcons[weapon], gun && !aiming ? 0.6f : 1.0f );

	for ( i = 0; i < RS_AMMO_SEGMENTS; i++ ) {
		const float sx = rx - bw + i * ( seg + gap );
		float		part = ( ammo < 0 ? 1.0f : af ) * RS_AMMO_SEGMENTS - i;

		part = Com_Clamp( 0.0f, 1.0f, part );
		RS_SetColor( c, rsBg, 1.0f );
		RS_DPara( sx, y + 37.0f * scale, seg, 3.0f * scale, 1.6f * scale, c );
		if ( part > 0.0f ) {
			RS_SetColor( c, low ? rsRed : rsCyan, 1.0f );
			RS_DPara( sx, y + 37.0f * scale, seg * part, 3.0f * scale, 1.6f * scale, c );
		}
	}
	// o tiro especial não cabe mais no que sobrou
	if ( ammo >= 0 && ammo >= cost && altCost > ammo && weapon != WP_DISRUPTOR ) {
		RS_SetColor( c, rsAmber, 0.9f );
		RS_DText( rx, y + 43.0f * scale, RS_FONT_SCALE_TINY * scale, c, RS_L( "sem carga para o especial", "not enough for the special shot" ), 2, qfalse );
	}
}

/*
Tira de seleção: uma casa por arma, poder ou item, com a escolhida maior no
meio da atenção. Uma função só para as três listas.
*/
typedef struct rsSlot_s {
	qhandle_t	icon;
	qboolean	chosen, dim;
	int			count;		// -1 = sem número
} rsSlot_t;

#define RS_MAXSLOTS		24

static void RS_DrawSelect( const rsSlot_t *slots, int num, const char *name, int startTime, const vec4_t accent ) {
	const float	scale = RS_Scale() > 1.25f ? 1.25f : RS_Scale();	// a tira inteira tem de caber
	const int	left = startTime + WEAPON_SELECT_TIME - cg.time;
	const float	alpha = left < 250 ? Com_Clamp( 0.0f, 1.0f, left / 250.0f ) : 1.0f;
	float		small = 25.0f * scale, big = 34.0f * scale, gap = 3.0f * scale, x, w, y = 432.0f;
	int			i;
	vec4_t		c;
	char		buf[16];

	if ( num <= 0 || alpha <= 0.0f )
		return;
	RS_UpdateAspect();
	rsAnchor = RS_CENTER;
	w = num * ( small + gap ) - gap + ( big - small );
	if ( w > 420.0f ) {	// muitas: encolhe para não passar dos cantos
		const float k = 420.0f / w;
		small *= k; big *= k; gap *= k; w *= k;
	}
	x = SCREEN_WIDTH * 0.5f - w * 0.5f;
	for ( i = 0; i < num; i++ ) {
		const float	size = slots[i].chosen ? big : small, top = y - size;

		RS_SetColor( c, rsBg, alpha * ( slots[i].chosen ? 1.3f : 0.9f ) );
		if ( c[3] > 0.85f )
			c[3] = 0.85f;
		RS_DRect( x, top, size, size, c );
		RS_DPic( x + size * 0.07f, top + size * 0.07f, size * 0.86f, size * 0.86f, slots[i].icon, alpha * ( slots[i].dim ? 0.3f : ( slots[i].chosen ? 1.0f : 0.75f ) ) );
		if ( slots[i].chosen ) {
			RS_SetColor( c, accent, alpha );
			RS_DRect( x, y + 1.0f * scale, size, 2.0f * scale, c );
		}
		if ( slots[i].count >= 0 ) {
			Com_sprintf( buf, sizeof( buf ), "%d", slots[i].count );
			RS_SetColor( c, slots[i].dim ? rsRed : rsWhite, alpha * ( slots[i].chosen ? 1.0f : 0.6f ) );
			RS_DText( x + size * 0.5f, y + 4.0f * scale, RS_FONT_SCALE_TINY * scale, c, buf, 1, qfalse );
		}
		x += size + gap;
	}
	if ( name && name[0] ) {
		RS_SetColor( c, rsWhite, alpha );
		RS_DText( SCREEN_WIDTH * 0.5f, y - big - 15.0f * scale, RS_FONT_SCALE_SMALL * scale, c, name, 1, qfalse );
	}
	rsAnchor = RS_CENTER;
}

static qboolean RS_SelectOn( void ) {
	return ( rsParams.rs_enable && rs_hudSelect.integer && ( rs_hudStyle.integer == 1 || rs_hudStyle.integer == 2 ) && cg.snap ) ? qtrue : qfalse;
}

static const char *RS_ItemName( const char *classname ) {
	static char	text[128];
	char		key[64];

	Q_strncpyz( key, classname, sizeof( key ) );
	if ( !trap->SE_GetStringTextString( va( "SP_INGAME_%s", Q_strupr( key ) ), text, sizeof( text ) ) )
		return "";
	return text;
}

// qtrue = o Resolve cuidou (o JKA não desenha a dele)
qboolean CG_RsDrawWeaponSelect( void ) {
	static const int	order[] = { WP_STUN_BATON, WP_MELEE, WP_SABER, WP_BRYAR_PISTOL, WP_BRYAR_OLD, WP_BLASTER, WP_DISRUPTOR, WP_BOWCASTER,
		WP_REPEATER, WP_DEMP2, WP_FLECHETTE, WP_CONCUSSION, WP_ROCKET_LAUNCHER, WP_THERMAL, WP_TRIP_MINE, WP_DET_PACK };
	const playerState_t	*ps = &cg.predictedPlayerState;
	rsSlot_t			slots[RS_MAXSLOTS];
	int					i, num = 0;

	if ( !RS_SelectOn() )
		return qfalse;
	if ( ps->emplacedIndex )
		cg.weaponSelectTime = 0;
	if ( cg.weaponSelectTime + WEAPON_SELECT_TIME < cg.time || ps->stats[STAT_HEALTH] <= 0 )
		return qtrue;
	cg.itemPickupTime = 0;	// como no JKA: a troca toma o lugar do aviso de item

	for ( i = 0; i < (int)ARRAY_LEN( order ); i++ ) {
		const int	w = order[i], idx = weaponData[w].ammoIndex;
		qboolean	explosive = ( w == WP_THERMAL || w == WP_TRIP_MINE || w == WP_DET_PACK ) ? qtrue : qfalse;

		if ( !( ps->stats[STAT_WEAPONS] & ( 1 << w ) ) && w != cg.weaponSelect )
			continue;
		if ( explosive && w != WP_DET_PACK && w != cg.weaponSelect && ps->ammo[idx] <= 0 )
			continue;
		CG_RegisterWeapon( w );
		slots[num].count = RS_WeaponUsesAmmo( w ) ? ps->ammo[idx] : -1;
		slots[num].dim = ( slots[num].count >= 0 && slots[num].count < weaponData[w].energyPerShot && slots[num].count < weaponData[w].altEnergyPerShot ) ? qtrue : qfalse;
		if ( explosive )
			slots[num].dim = slots[num].count <= 0 ? qtrue : qfalse;
		slots[num].icon = slots[num].dim && cgs.media.weaponIcons_NA[w] ? cgs.media.weaponIcons_NA[w] : cgs.media.weaponIcons[w];
		slots[num].chosen = ( w == cg.weaponSelect ) ? qtrue : qfalse;
		num++;
	}
	RS_DrawSelect( slots, num, RS_WeaponName( cg.weaponSelect ), cg.weaponSelectTime, rsCyan );
	return qtrue;
}

qboolean ForcePower_Valid( int i );		// cg_draw.c
extern int forcePowerSorted[NUM_FORCE_POWERS];
extern char *showPowersName[];

qboolean CG_RsDrawForceSelect( void ) {
	rsSlot_t	slots[RS_MAXSLOTS];
	int			i, num = 0;

	if ( !RS_SelectOn() )
		return qfalse;
	if ( cg.snap->ps.stats[STAT_HEALTH] <= 0 )
		return qtrue;
	if ( cg.forceSelectTime + WEAPON_SELECT_TIME < cg.time ) {
		cg.forceSelect = cg.snap->ps.fd.forcePowerSelected;
		return qtrue;
	}
	if ( !cg.snap->ps.fd.forcePowersKnown || cg.forceSelect < 0 || cg.forceSelect >= NUM_FORCE_POWERS )
		return qtrue;

	for ( i = 0; i < NUM_FORCE_POWERS && num < RS_MAXSLOTS; i++ ) {
		const int power = forcePowerSorted[i];

		if ( !ForcePower_Valid( power ) )
			continue;
		slots[num].icon = cgs.media.forcePowerIcons[power];
		slots[num].chosen = ( power == cg.forceSelect ) ? qtrue : qfalse;
		slots[num].dim = qfalse;
		slots[num].count = -1;
		num++;
	}
	RS_DrawSelect( slots, num, showPowersName[cg.forceSelect] ? CG_GetStringEdString( "SP_INGAME", showPowersName[cg.forceSelect] ) : "", cg.forceSelectTime, rsCyan );
	return qtrue;
}

qboolean CG_RsDrawInvenSelect( void ) {
	const int	have = cg.snap ? cg.snap->ps.stats[STAT_HOLDABLE_ITEMS] : 0;
	rsSlot_t	slots[RS_MAXSLOTS];
	int			i, num = 0;

	if ( !RS_SelectOn() )
		return qfalse;
	if ( cg.snap->ps.stats[STAT_HEALTH] <= 0 || cg.invenSelectTime + WEAPON_SELECT_TIME < cg.time || !cg.snap->ps.stats[STAT_HOLDABLE_ITEM] || !have )
		return qtrue;
	if ( cg.itemSelect == -1 )
		cg.itemSelect = bg_itemlist[cg.snap->ps.stats[STAT_HOLDABLE_ITEM]].giTag;

	for ( i = 0; i < HI_NUM_HOLDABLE && num < RS_MAXSLOTS; i++ ) {
		if ( !( have & ( 1 << i ) ) || !cgs.media.invenIcons[i] || !BG_IsItemSelectable( &cg.predictedPlayerState, i ) )
			continue;
		slots[num].icon = cgs.media.invenIcons[i];
		slots[num].chosen = ( i == cg.itemSelect ) ? qtrue : qfalse;
		slots[num].dim = qfalse;
		slots[num].count = -1;
		num++;
	}
	i = BG_GetItemIndexByTag( cg.itemSelect, IT_HOLDABLE );
	RS_DrawSelect( slots, num, i > 0 ? RS_ItemName( bg_itemlist[i].classname ) : "", cg.invenSelectTime, rsCyan );
	return qtrue;
}

/*
===========================================================================
Mira de cada arma de fogo (1.2.0)

Em volta do ponto, só com a arma erguida. O tamanho é o de verdade: correndo,
ela abre até onde o tiro pode ir (rs_gunRunSpread). O arco de fora é a carga
do tiro que se segura (pistola, balestra, DEMP 2).
===========================================================================
*/

static const char *RS_ReticleImage( int weapon ) {
	switch ( weapon ) {
	case WP_BRYAR_PISTOL: case WP_BRYAR_OLD:	return "gfx/rs/reticle_pistol";
	case WP_DISRUPTOR:							return "gfx/rs/reticle_precise";
	case WP_BOWCASTER:							return "gfx/rs/reticle_bow";
	case WP_REPEATER:							return "gfx/rs/reticle_auto";
	case WP_DEMP2:								return "gfx/rs/reticle_ion";
	case WP_FLECHETTE:							return "gfx/rs/reticle_wide";
	case WP_ROCKET_LAUNCHER: case WP_CONCUSSION:	return "gfx/rs/reticle_heavy";
	default:									return "gfx/rs/reticle_rifle";
	}
}

static int RS_ChargeMs( const playerState_t *ps ) {
	switch ( ps->weapon ) {
	case WP_BRYAR_PISTOL: case WP_BRYAR_OLD: case WP_BOWCASTER:	return 1000;	// 5 cargas de 200 ms
	case WP_DEMP2:												return 2100;	// 3 cargas de 700 ms
	default:													return 0;
	}
}

#define RS_RETICLE_RADIUS	20.0f
#define RS_CHARGE_DOTS		40

void CG_RsDrawReticle( float cx, float cy ) {
	const playerState_t	*ps = &cg.predictedPlayerState;
	const float			aim = CG_RsGunAimFrac(), open = CG_RsGunOpenFrac();
	const float			spread = Com_Clamp( 0.0f, 30.0f, (float)rsParams.rs_gunRunSpread );
	float				radius, size, half;
	int					full;
	vec4_t				c;

	if ( !rs_aimReticle.integer || aim <= 0.0f || !( RS_GunRule( ps ) || CG_RsPistolView() ) || cg.refdef.fov_y <= 0.0f )
		return;
	RS_UpdateAspect();

	half = 240.0f / tanf( DEG2RAD( cg.refdef.fov_y ) * 0.5f );	// pixels virtuais por tangente
	radius = RS_RETICLE_RADIUS * RS_Scale() + open * half * tanf( DEG2RAD( spread ) );
	radius *= 1.0f + 0.5f * ( 1.0f - aim );	// chega fechando
	size = radius * 2.0f / 0.86f;			// a forma vai até 86% da imagem

	VectorCopy4( rsWhite, c );
	c[3] = aim * ( 0.9f - 0.35f * open );
	trap->R_SetColor( c );
	CG_DrawPic( cx - size * 0.5f * rsF, cy - size * 0.5f, size * rsF, size, trap->R_RegisterShaderNoMip( RS_ReticleImage( CG_RsPistolView() ? WP_BRYAR_PISTOL : ps->weapon ) ) );
	trap->R_SetColor( NULL );

	full = RS_ChargeMs( ps );
	if ( full > 0 && ( ps->weaponstate == WEAPON_CHARGING || ps->weaponstate == WEAPON_CHARGING_ALT ) ) {
		const float	f = Com_Clamp( 0.0f, 1.0f, (float)( cg.time - ps->weaponChargeTime ) / full );
		const float	r = radius + 5.0f, dot = 1.8f;
		int			i;

		for ( i = 0; i < RS_CHARGE_DOTS; i++ ) {
			const float	at = (float)i / RS_CHARGE_DOTS, ang = at * 2.0f * M_PI - M_PI * 0.5f;

			if ( at < f )
				RS_SetColor( c, rsAmber, f >= 1.0f ? 0.75f + 0.25f * sinf( cg.time * 0.02f ) : 1.0f );
			else
				RS_SetColor( c, rsDim, 0.8f );
			RS_Rect( cx + cosf( ang ) * r * rsF - dot * 0.5f * rsF, cy + sinf( ang ) * r - dot * 0.5f, dot * rsF, dot, c );
		}
	}
}

static void RS_DrawRightCluster( centity_t *cent ) {
	float	scale = RS_Scale();
	float	rx = 624.0f, y = RS_CLUSTER_Y + rs_hudY.value - ( scale - 1.0f ) * 40.0f;
	int		weapon = cg.snap->ps.weapon;
	vec4_t	c;
	char	buf[32];

	rsAnchor = RS_RIGHT;
	if ( RS_WeaponUsesAmmo( weapon ) )	// 1.2.0: nome, contagem e barra são mais altos que o estilo do sabre
		y -= 20.0f * scale;

	// placar
	if ( cgs.gametype == GT_DUEL )
		Com_sprintf( buf, sizeof( buf ), "%s %d/%d", RS_L( "PLACAR", "SCORE" ), cg.snap->ps.persistant[PERS_SCORE], cgs.fraglimit );
	else if ( cgs.gametype != GT_POWERDUEL )
		Com_sprintf( buf, sizeof( buf ), "%s %d", RS_L( "PONTOS", "POINTS" ), cg.snap->ps.persistant[PERS_SCORE] );
	else
		buf[0] = 0;
	if ( buf[0] ) {
		RS_SetColor( c, rsWhite, 0.7f );
		RS_DText( rx, y - 4.0f * scale, RS_FONT_SCALE_TINY * scale, c, buf, 2, qfalse );
	}

	if ( RS_PistolAiming( &cg.predictedPlayerState ) ) {	// 1.2.2: pistola na mão esquerda
		RS_SetColor( c, rsCyan, 0.95f );
		RS_DText( rx, y + 7.0f * scale, RS_FONT_SCALE * scale, c, RS_WeaponName( WP_BRYAR_PISTOL ), 2, qfalse );
		RS_SetColor( c, rsWhite, 0.55f );
		RS_DText( rx, y + 21.0f * scale, RS_FONT_SCALE_TINY * scale, c, RS_L( "munição ilimitada", "unlimited ammo" ), 2, qfalse );
	}
	else if ( weapon == WP_SABER ) {
		int			style = cg.snap->ps.fd.saberAnimLevel;
		qboolean	off = BG_SabersOff( &cg.snap->ps ), pistol = RS_PistolForm( &cg.predictedPlayerState );

		RS_SetColor( c, RS_StyleColor( style ), off ? 0.4f : 1.0f );
		RS_DText( rx, y + 7.0f * scale, RS_FONT_SCALE * scale, c, pistol ? "SABER & BLASTER PISTOL" : RS_StyleName( style ), 2, qfalse );
		RS_SetColor( c, rsWhite, 0.55f );
		RS_DText( rx, y + 21.0f * scale, RS_FONT_SCALE_TINY * scale, c, off ? RS_L( "sabre desligado", "saber off" )
			: pistol ? ( style == SS_DESANN ? "Desann" : "Tavion" ) : RS_L( "estilo de luta", "fighting style" ), 2, qfalse );
	}
	else if ( weapon > WP_NONE && weapon < WP_NUM_WEAPONS )
		RS_DrawWeaponBlock( weapon, rx, y, scale );
}

/*
CG_RsDrawFullHUD

Chamado no começo de CG_DrawHUD. Com rs_hudStyle 1 desenha a HUD do
Resolve e devolve qtrue (o JKA não desenha a dele).
*/
qboolean CG_RsDrawFullHUD( centity_t *cent ) {
	if ( !rsParams.rs_enable || ( rs_hudStyle.integer != 1 && rs_hudStyle.integer != 2 ) || !cg.snap )
		return qfalse;
	if ( cg.predictedPlayerState.pm_type == PM_SPECTATOR )
		return qtrue;

	RS_UpdateAspect();
	RS_DrawLeftCluster( cent );
	RS_DrawRightCluster( cent );
	rsAnchor = RS_CENTER;
	return qtrue;
}

/*
===========================================================================
3. Etiqueta, 4. números flutuando, 6. histórico
===========================================================================
*/

static void RS_DrawLabel( void ) {
	float	scale = RS_Scale();
	int		life = rs_hudTextTime.integer > 0 ? rs_hudTextTime.integer : 600;
	int		age = cg.time - rsHud.label.startTime;
	float	alpha;
	float	y = SCREEN_HEIGHT * 0.5f + RS_LABEL_Y_OFFSET * scale;
	vec4_t	c;

	if ( !rsHud.label.text[0] || age < 0 || age > life )
		return;

	rsAnchor = RS_CENTER;
	// some no último terço
	alpha = age < life * 2 / 3 ? 1.0f : 1.0f - (float)( age - life * 2 / 3 ) / (float)( life / 3 + 1 );
	RS_SetColor( c, rsHud.label.color, alpha );
	RS_DText( SCREEN_WIDTH * 0.5f, y, RS_FONT_SCALE * scale, c, rsHud.label.text, 1, rsHud.label.blink );

	if ( rsHud.label.detail[0] ) {
		vec4_t d;
		RS_SetColor( d, rsWhite, alpha * 0.8f );
		RS_DText( SCREEN_WIDTH * 0.5f, y + 14.0f * scale, RS_FONT_SCALE_SMALL * scale, d, rsHud.label.detail, 1, qfalse );
	}
}

static void RS_DrawFloaters( void ) {
	float	scale = RS_Scale();
	int		i;

	for ( i = 0; i < RS_MAX_FLOATERS; i++ ) {
		rsFloater_t	*f = &rsHud.floaters[i];
		int			age = cg.time - f->startTime;
		centity_t	*cent;
		vec3_t		org;
		float		x, y, alpha;
		vec4_t		c;
		int			w;

		if ( !f->text[0] || age < 0 || age > 900 )
			continue;

		cent = &cg_entities[f->entityNum];
		VectorCopy( cent->lerpOrigin, org );
		org[2] += 66.0f + age * 0.02f;	// sobe devagar, acima da barra de postura dele
		if ( !CG_WorldCoordToScreenCoordFloat( org, &x, &y ) )
			continue;

		alpha = age < 600 ? 1.0f : 1.0f - (float)( age - 600 ) / 300.0f;
		RS_SetColor( c, f->color, alpha );
		w = RS_HudTextWidth( f->text, RS_FONT_SCALE * scale );
		RS_HudTextPaint( x - w * 0.5f, y, RS_FONT_SCALE * scale, c, f->text, qfalse );
	}
}

static void RS_DrawHistory( void ) {
	float	scale = RS_Scale();
	float	size = 7.0f * scale, gap = 3.0f * scale;
	float	total = RS_HISTORY_SIZE * size + ( RS_HISTORY_SIZE - 1 ) * gap;
	float	x = SCREEN_WIDTH * 0.5f - total * 0.5f;
	float	y = RS_HISTORY_Y;
	int		i;
	vec4_t	c;

	float	alpha = 1.0f;

	if ( !rs_hudTiming.integer )
		return;
	// RESOLVE: sem nenhum bloqueio ainda, as 10 molduras vazias pareciam letras faltando;
	// o histórico aparece no primeiro bloqueio e some rs_hudTimingHold segundos depois do último
	if ( !rsHud.historyCount )
		return;
	if ( rs_hudTimingHold.value > 0 ) {
		int hold = (int)( rs_hudTimingHold.value * 1000.0f );
		int age = cg.time - rsHud.historyTime;
		if ( age < 0 || age > hold )
			return;
		if ( age > hold - 600 )
			alpha = (float)( hold - age ) / 600.0f;
	}

	rsAnchor = RS_CENTER;
	for ( i = 0; i < RS_HISTORY_SIZE; i++ ) {
		float bx = x + i * ( size + gap );

		if ( i >= rsHud.historyCount ) {
			RS_SetColor( c, rsDim, 0.6f * alpha );
			RS_DFrame( bx, y, size, size, scale, c );
			continue;
		}

		if ( rs_hudColorblind.integer ) {
			// perfeito = cheio, normal = só a moldura, ruim = ponto pequeno
			RS_SetColor( c, rsWhite, alpha );
			if ( rsHud.history[i].kind == RS_EV_PERFECT )
				RS_DRect( bx, y, size, size, c );
			else if ( rsHud.history[i].kind == RS_EV_NORMAL )
				RS_DFrame( bx, y, size, size, scale, c );
			else
				RS_DRect( bx + size * 0.35f, y + size * 0.35f, size * 0.3f, size * 0.3f, c );
		}
		else {
			RS_SetColor( c, RS_KindColor( rsHud.history[i].kind ), alpha );
			RS_DRect( bx, y, size, size, c );
		}
	}
}

/*
===========================================================================
Barra de Postura sobre a cabeça dos outros (rs_hudEnemy)

O servidor manda a postura de cada jogador e NPC em 7 bits do
entityState (RS_PackPosture). A barra só aparece com a postura acima de 0
ou quebrada, até 700 unidades, e só se a cabeça estiver à vista.
===========================================================================
*/

static void RS_DrawEnemyBars( void ) {
	float	scale = RS_Scale();
	int		i, me = cg.snap->ps.clientNum;

	rsAnchor = RS_CENTER;
	for ( i = 0; i < cg.snap->numEntities; i++ ) {
		entityState_t	*es = &cg.snap->entities[i];
		centity_t		*cent;
		vec3_t			head;
		trace_t			tr;
		float			x, y, frac, half, h, fill;
		qboolean		broken;
		const float		*col;
		vec4_t			c;

		if ( es->eType != ET_PLAYER && es->eType != ET_NPC )
			continue;
		if ( es->number == me || ( es->eFlags & EF_DEAD ) )
			continue;

		cent = &cg_entities[es->number];
		broken = cent->currentState.userInt1 ? qtrue : qfalse;
		frac = broken ? 1.0f : RS_UnpackPosture( &cent->currentState );
		if ( frac <= 0.0f )
			continue;

		VectorCopy( cent->lerpOrigin, head );
		head[2] += 50.0f;
		if ( Distance( head, cg.refdef.vieworg ) > 700.0f )
			continue;
		CG_Trace( &tr, cg.refdef.vieworg, NULL, NULL, head, me, CONTENTS_SOLID );
		if ( tr.fraction < 1.0f )
			continue;	// atrás de uma parede
		if ( !CG_WorldCoordToScreenCoordFloat( head, &x, &y ) )
			continue;

		half = 16.0f * scale;
		h = 2.5f * scale;
		col = RS_PostureColor( frac, broken );
		fill = half * frac;

		RS_SetColor( c, rsBg, 1.0f );
		RS_DRect( x - half, y, half * 2.0f, h, c );
		RS_SetColor( c, col, broken ? ( ( cg.time / 150 ) & 1 ? 1.0f : 0.45f ) : 1.0f );
		RS_DRect( x - fill, y, fill * 2.0f, h, c );
		if ( rsParams.rs_forceKnockPosture > 0 && rsParams.rs_forceKnockPosture < RS_PostureMax() ) {
			float knock = half * RS_Frac( (float)rsParams.rs_forceKnockPosture );
			RS_SetColor( c, rsRed, 0.8f );
			RS_DRect( x - knock - 0.4f * scale, y - scale, 0.8f * scale, h + 2.0f * scale, c );
			RS_DRect( x + knock - 0.4f * scale, y - scale, 0.8f * scale, h + 2.0f * scale, c );
		}
		RS_SetColor( c, broken ? rsRed : col, 1.0f );
		RS_DDiamond( x, y + h * 0.5f, 2.0f * scale, 3.2f * scale, c );
		if ( broken )
			RS_DText( x, y - 11.0f * scale, RS_FONT_SCALE_TINY * scale, rsRed, RS_L( "QUEBRADA", "BROKEN" ), 1, qfalse );
	}
}

/*
===========================================================================
5. Flash de borda (chamado logo depois das tintas de tela do JKA)
===========================================================================
*/

void CG_RsDrawFlash( void ) {
	int		age = cg.time - rsHud.flashTime;
	const qboolean onCross = ( rs_hudFlash.integer == 2 ) ? qtrue : qfalse;	// 1.1.1: na mira
	int		life = onCross ? ( rsHud.flashKind == 2 ? 400 : 280 ) : ( rsHud.flashKind == 2 ? 250 : 120 );
	float	alpha, edge;
	vec4_t	c;
	int		i;

	if ( !rsParams.rs_enable || !rs_hudFlash.integer || !rsHud.flashKind || age < 0 || age > life )
		return;

	if ( onCross ) {
		CG_RsCrosshairFlash( (float)age / (float)life, rsHud.flashKind == 2 ? rsRed : rsCyan );
		return;
	}
	alpha = 1.0f - (float)age / (float)life;

	// três faixas cada vez mais claras para dentro: uma vinheta sem gradiente de verdade
	for ( i = 0; i < 3; i++ ) {
		float a = alpha * ( rsHud.flashKind == 2 ? 0.45f : 0.35f ) / ( i + 1 );
		edge = 10.0f + i * 10.0f;

		if ( rsHud.flashKind == 2 )
			RS_SetColor( c, rsRed, a );
		else
			RS_SetColor( c, i == 0 ? rsWhite : rsCyan, a );

		RS_Rect( 0, 0, SCREEN_WIDTH, edge, c );
		RS_Rect( 0, SCREEN_HEIGHT - edge, SCREEN_WIDTH, edge, c );
		RS_Rect( 0, edge, edge * rsF, SCREEN_HEIGHT - 2 * edge, c );
		RS_Rect( SCREEN_WIDTH - edge * rsF, edge, edge * rsF, SCREEN_HEIGHT - 2 * edge, c );
	}
}

/*
1.3.0: braço jogado para trás por um perfeito. A pose dura rs_pbOpenTime em
qualquer estilo. Nas animações BOTH_V* os primeiros quadros são os mais abertos
e o resto é a volta: esticar tudo por igual fazia a pessoa parecer pronta bem
antes da hora. O começo segura a pose aberta, e a volta sai um pouco mais
lenta que a normal e termina junto com o tempo.
*/
static qboolean RS_IsOpenAnim( int anim ) {
	return ( ( anim >= BOTH_V1_BR_S1 && anim <= BOTH_V1_B__S1 )
		|| ( anim >= BOTH_V6_BR_S6 && anim <= BOTH_V6_B__S6 )
		|| ( anim >= BOTH_V7_BR_S7 && anim <= BOTH_V7_B__S7 ) ) ? qtrue : qfalse;
}

#define RS_OPEN_HOLD	0.15f	// parte da animação que fica na pose aberta (em V1_BL e V6_BR ela já fecha no 3º quadro)

// Velocidade das duas partes. Devolve quanto dura a primeira, em ms (0 = não mexe).
static int RS_OpenAnimPlan( const animation_t *animData, float *hold, float *back ) {
	float	length = animData->numFrames * fabsf( (float)animData->frameLerp );
	float	total = rsParams.rs_pbOpenTime * 0.97f;
	float	backMs;

	if ( rsParams.rs_pbOpenTime <= 0 || length <= 0.0f )
		return 0;
	backMs = length * ( 1.0f - RS_OPEN_HOLD ) * 1.2f;
	if ( backMs < 300.0f )
		backMs = 300.0f;
	if ( backMs > total * 0.55f )
		backMs = total * 0.55f;
	*back = length * ( 1.0f - RS_OPEN_HOLD ) / backMs;
	*hold = length * RS_OPEN_HOLD / ( total - backMs );
	return (int)( total - backMs );
}

// Chamado a cada quadro com a animação do tronco (ou das pernas) em andamento.
void CG_RsOpenAnimFrame( centity_t *cent, lerpFrame_t *lf, int anim, qboolean torsoOnly ) {
	const char	*bone = torsoOnly ? "lower_lumbar" : "model_root";
	animation_t	*a = lf->animation;
	float		hold, back, frame = 0.0f, mult;
	int			ms;

	if ( !lf->rsOpenTime || !a || !cent->ghoul2 || !rsParams.rs_enable )
		return;
	if ( !RS_IsOpenAnim( anim ) || a->frameLerp <= 0 || cent->noLumbar || ( ms = RS_OpenAnimPlan( a, &hold, &back ) ) <= 0 ) {
		lf->rsOpenTime = 0;
		return;
	}
	if ( cg.time - lf->rsOpenTime < ms )
		return;
	lf->rsOpenTime = 0;		// a volta: do quadro em que está, mais depressa
	mult = torsoOnly ? lf->animationTorsoSpeed : lf->animationSpeed;
	trap->G2API_GetBoneFrame( cent->ghoul2, bone, cg.time, &frame, NULL, 0 );
	if ( frame < a->firstFrame || frame > a->firstFrame + a->numFrames )
		frame = a->firstFrame + a->numFrames * RS_OPEN_HOLD;
	trap->G2API_SetBoneAnim( cent->ghoul2, 0, bone, a->firstFrame, a->firstFrame + a->numFrames, BONE_ANIM_OVERRIDE_FREEZE,
		50.0f / a->frameLerp * back * mult, cg.time, frame, 0 );
	if ( torsoOnly )
		trap->G2API_SetBoneAnim( cent->ghoul2, 0, "Motion", a->firstFrame, a->firstFrame + a->numFrames, BONE_ANIM_OVERRIDE_FREEZE,
			50.0f / a->frameLerp * back * mult, cg.time, frame, 0 );
}

/*
===========================================================================
Postura quebrada: a animação do sabre jogado para cima dura a quebra toda.
===========================================================================
*/

float CG_RsBreakAnimSpeed( centity_t *cent, int anim, animation_t *animData ) {
	float lengthMs, target;

	if ( !rsParams.rs_enable || !cent || !animData )
		return 1.0f;
	if ( RS_IsOpenAnim( anim ) ) {
		float hold, back;
		return RS_OpenAnimPlan( animData, &hold, &back ) ? hold : 1.0f;
	}
	if ( !cent->currentState.userInt1 )
		return 1.0f;
	if ( anim != RS_BREAK_ANIM || rsParams.rs_breakMode == RS_BREAK_KNOCKDOWN )
		return 1.0f;

	lengthMs = animData->numFrames * fabsf( (float)animData->frameLerp );
	target = rsParams.rs_breakTime * 0.9f;
	if ( lengthMs <= 0.0f || target <= lengthMs )
		return 1.0f;
	if ( lengthMs / target < 0.1f )
		return 0.1f;
	return lengthMs / target;
}

/*
===========================================================================
Entrada: chamado em CG_Draw2D, com o jogador vivo e sem placar aberto
===========================================================================
*/

void CG_RsDrawHUD( void ) {
	const playerState_t *ps = &cg.predictedPlayerState;

	if ( !rsParams.rs_enable )
		return;

	RS_UpdateAspect();
	RS_TrackPosture( ps );

	// rastro do dano na vida
	if ( cg.snap ) {
		int health = cg.snap->ps.stats[STAT_HEALTH];

		if ( health < rsHud.lastHealth )
			rsHud.healthHitTime = cg.time;
		if ( health > rsHud.healthGhost || cg.time - rsHud.lastDrawTime > 500 )
			rsHud.healthGhost = health;
		else if ( cg.time - rsHud.healthHitTime > 400 ) {
			rsHud.healthGhost -= ( cg.time - rsHud.lastDrawTime ) * 0.06f;
			if ( rsHud.healthGhost < health )
				rsHud.healthGhost = health;
		}
		rsHud.lastHealth = health;
	}

	RS_DrawRing( ps );
	RS_DrawCounterRing();	// 1.3.1
	if ( rs_hudPosture.integer && rs_hudStyle.integer != 1 )
		RS_DrawPostureCenter( ps );	// 0 (HUD do JKA) e 2 (HUD completa com a Postura no centro)
	if ( rs_hudEnemy.integer && cg.snap )
		RS_DrawEnemyBars();
	RS_DrawHistory();
	RS_DrawLabel();
	RS_DrawFloaters();

	rsAnchor = RS_CENTER;
	rsHud.lastDrawTime = cg.time;
}

// Limpa a HUD ao (re)conectar ou trocar de mapa.
void CG_RsResetHUD( void ) {
	sfxHandle_t sounds[RS_EV_NUM];
	qboolean loaded = rsHud.mediaLoaded;

	memcpy( sounds, rsHud.sounds, sizeof( sounds ) );
	memset( &rsHud, 0, sizeof( rsHud ) );
	memcpy( rsHud.sounds, sounds, sizeof( sounds ) );
	rsHud.mediaLoaded = loaded;
	rsHud.lastActive = -100000;
}
