/*
===========================================================================
RESOLVE — HUD e feedback (Fase 3)

  1. Anel de guarda em volta da mira: aparece enquanto o bloqueio está
     pressionado e enche com o tempo. Branco na janela do perfeito, ciano
     no normal, vermelho no ruim.
  2. Barra de Postura (embaixo, no centro): cresce do meio para as pontas,
     como no Sekiro. Branca, âmbar acima de 50, vermelha acima de 80; na
     postura quebrada pisca o texto POSTURA QUEBRADA.
  3. Etiqueta de resultado abaixo da mira (some em rs_hudTextTime ms).
  4. Números flutuando sobre o adversário: quanto a postura dele subiu.
  5. Flash de borda: perfeito (branco-ciano, 120 ms) e postura quebrada
     (vinheta vermelha, 250 ms).
  6. Modo treino (rs_hudTiming 1): tempo exato de cada bloqueio e os
     últimos 10 em cores.
  7. Sons do próprio JKA, um para cada resultado.

Tudo desenhado com a imagem branca do jogo (cgs.media.whiteShader), sem
arte nova. Coordenadas na tela virtual de 640x480.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "ui/menudef.h"
#include "rs_hud.h"

qboolean CG_WorldCoordToScreenCoordFloat( vec3_t worldCoord, float *x, float *y );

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
	int			flashTime;
	int			flashKind;		// 1 = perfeito, 2 = postura quebrada
	float		shownPosture;	// valor desenhado (anda suave até o real)
	int			lastDrawTime;
	sfxHandle_t	sounds[RS_EV_NUM];
	qboolean	mediaLoaded;
} rsHud;

static const vec4_t rsBg		= { RS_COL_BG };
static const vec4_t rsCyan		= { RS_COL_CYAN };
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
Utilidades de desenho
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

static void RS_Rect( float x, float y, float w, float h, const vec4_t color ) {
	trap->R_SetColor( color );
	CG_DrawPic( x, y, w, h, cgs.media.whiteShader );
	trap->R_SetColor( NULL );
}

static void RS_Frame( float x, float y, float w, float h, float t, const vec4_t color ) {
	RS_Rect( x, y, w, t, color );
	RS_Rect( x, y + h - t, w, t, color );
	RS_Rect( x, y, t, h, color );
	RS_Rect( x + w - t, y, t, h, color );
}

static void RS_TextCentered( float x, float y, float scale, const vec4_t color, const char *text, qboolean blink ) {
	vec4_t c;
	int w;

	VectorCopy4( color, c );
	w = CG_Text_Width( text, scale, FONT_SMALL );
	CG_Text_Paint( x - w * 0.5f, y, scale, c, text, 0, 0, blink ? ITEM_TEXTSTYLE_BLINK : ITEM_TEXTSTYLE_SHADOWED, FONT_SMALL );
}

static const float *RS_KindColor( int kind ) {
	switch ( kind ) {
	case RS_EV_PERFECT:	return rsWhite;
	case RS_EV_NORMAL:	return rsCyan;
	case RS_EV_POOR:	return rsRed;
	default:			return rsAmber;
	}
}

/*
===========================================================================
Eventos (EV_RS_COMBAT)
===========================================================================
*/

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
	if ( rsHud.sounds[kind] )
		trap->S_StartSound( cent->lerpOrigin, ENTITYNUM_WORLD, CHAN_AUTO, rsHud.sounds[kind] );

	if ( rs_hudTiming.integer && guardMs >= 0 && kind <= RS_EV_POOR ) {
		Com_sprintf( detail, sizeof( detail ), "%d ms%s%s", guardMs,
			( flags & RS_EVF_HEAVY ) ? " - pesada" : "",
			( flags & RS_EVF_MASHLOCK ) ? " - anti-spam" : "" );
	}

	switch ( kind ) {
	case RS_EV_PERFECT:
	case RS_EV_NORMAL:
	case RS_EV_POOR:
		if ( subject == me ) {
			// eu defendi
			if ( kind == RS_EV_PERFECT )
				Q_strncpyz( buf, "PERFEITO", sizeof( buf ) );
			else
				Com_sprintf( buf, sizeof( buf ), "%s +%d", kind == RS_EV_NORMAL ? "BLOQUEIO" : "RUIM", subjectGain );
			if ( rs_hudText.integer )
				RS_SetLabel( buf, detail, RS_KindColor( kind ), qfalse );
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
				Com_sprintf( buf, sizeof( buf ), "APARADO +%d", otherGain );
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
				RS_SetLabel( "POSTURA QUEBRADA", NULL, rsRed, qtrue );
			rsHud.flashTime = cg.time;
			rsHud.flashKind = 2;
		}
		else {
			RS_AddFloater( subject, "QUEBRADA", rsRed );
		}
		break;

	case RS_EV_DISARM:
		if ( subject == me ) {
			if ( rs_hudText.integer )
				RS_SetLabel( "DESARMADO", "segure ataque para puxar o sabre", rsRed, qtrue );
		}
		else {
			RS_AddFloater( subject, "DESARMADO", rsRed );
		}
		break;

	case RS_EV_CLASH:
		if ( ( subject == me || other == me ) && rs_hudText.integer )
			RS_SetLabel( "CHOQUE", NULL, rsWhite, qfalse );
		break;

	case RS_EV_DECISIVE:
		if ( other == me && rs_hudText.integer )
			RS_SetLabel( "GOLPE DECISIVO", NULL, rsAmber, qfalse );
		break;

	default:
		break;
	}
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
		float	x = cx + cosf( ang ) * radius;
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

		RS_Rect( x - dot * 0.5f, y - dot * 0.5f, dot, dot, c );
		if ( colorblind && t < pb ) {
			float x2 = cx + cosf( ang ) * ( radius + dot * 1.5f );
			float y2 = cy + sinf( ang ) * ( radius + dot * 1.5f );
			RS_Rect( x2 - dot * 0.5f, y2 - dot * 0.5f, dot, dot, c );
		}
	}
}

/*
===========================================================================
2. Barra de Postura
===========================================================================
*/

static void RS_DrawPosture( const playerState_t *ps ) {
	float	scale = RS_Scale();
	float	w = RS_BAR_WIDTH * scale, h = RS_BAR_HEIGHT * scale;
	float	cx = SCREEN_WIDTH * 0.5f + rs_hudX.value;
	float	y = RS_BAR_Y + rs_hudY.value - ( h - RS_BAR_HEIGHT );
	float	x = cx - w * 0.5f;
	int		max = RS_PostureMax();
	int		posture = ps->stats[STAT_RS_POSTURE];
	qboolean broken = RS_PostureBroken( ps );
	float	frac, fillW, dt;
	vec4_t	c;
	const float *col;
	char	num[8];

	if ( !rs_hudPosture.integer )
		return;

	// anda suave até o valor real (sobe rápido, desce devagar)
	dt = ( cg.time - rsHud.lastDrawTime ) * 0.001f;
	if ( dt < 0.0f || dt > 0.5f )
		dt = 0.0f;
	if ( posture > rsHud.shownPosture )
		rsHud.shownPosture += ( posture - rsHud.shownPosture ) * ( dt * 20.0f > 1.0f ? 1.0f : dt * 20.0f );
	else
		rsHud.shownPosture += ( posture - rsHud.shownPosture ) * ( dt * 6.0f > 1.0f ? 1.0f : dt * 6.0f );
	if ( fabsf( rsHud.shownPosture - posture ) < 0.2f )
		rsHud.shownPosture = posture;

	frac = rsHud.shownPosture / (float)max;
	if ( frac < 0.0f )
		frac = 0.0f;
	if ( frac > 1.0f )
		frac = 1.0f;

	if ( broken )
		col = rsRed;
	else if ( frac * 100.0f > 80.0f )
		col = rsRed;
	else if ( frac * 100.0f > 50.0f )
		col = rsAmber;
	else
		col = rsWhite;

	// fundo e moldura
	RS_Rect( x, y, w, h, rsBg );
	RS_SetColor( c, rsDim, 1.0f );
	RS_Frame( x - scale, y - scale, w + 2 * scale, h + 2 * scale, scale, c );

	// cresce do centro para as pontas, como no Sekiro
	fillW = w * frac;
	RS_SetColor( c, col, broken ? ( ( cg.time / 150 ) & 1 ? 1.0f : 0.35f ) : 1.0f );
	if ( fillW > 0.0f )
		RS_Rect( cx - fillW * 0.5f, y, fillW, h, c );

	// marca do meio
	RS_SetColor( c, rsBg, 1.0f );
	RS_Rect( cx - scale * 0.5f, y, scale, h, c );

	// número
	Com_sprintf( num, sizeof( num ), "%d", posture );
	RS_TextCentered( x + w + 14.0f * scale, y - 4.0f * scale, RS_FONT_SCALE_SMALL * scale, col, num, qfalse );

	if ( broken )
		RS_TextCentered( cx, y - 16.0f * scale, RS_FONT_SCALE * scale, rsRed, "POSTURA QUEBRADA", qtrue );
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

	// some no último terço
	alpha = age < life * 2 / 3 ? 1.0f : 1.0f - (float)( age - life * 2 / 3 ) / (float)( life / 3 + 1 );
	RS_SetColor( c, rsHud.label.color, alpha );
	RS_TextCentered( SCREEN_WIDTH * 0.5f, y, RS_FONT_SCALE * scale, c, rsHud.label.text, rsHud.label.blink );

	if ( rsHud.label.detail[0] ) {
		vec4_t d;
		RS_SetColor( d, rsWhite, alpha * 0.8f );
		RS_TextCentered( SCREEN_WIDTH * 0.5f, y + 14.0f * scale, RS_FONT_SCALE_SMALL * scale, d, rsHud.label.detail, qfalse );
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

		if ( !f->text[0] || age < 0 || age > 900 )
			continue;

		cent = &cg_entities[f->entityNum];
		VectorCopy( cent->lerpOrigin, org );
		org[2] += 56.0f + age * 0.02f;	// sobe devagar
		if ( !CG_WorldCoordToScreenCoordFloat( org, &x, &y ) )
			continue;

		alpha = age < 600 ? 1.0f : 1.0f - (float)( age - 600 ) / 300.0f;
		RS_SetColor( c, f->color, alpha );
		RS_TextCentered( x, y, RS_FONT_SCALE * scale, c, f->text, qfalse );
	}
}

static void RS_DrawHistory( void ) {
	float	scale = RS_Scale();
	float	size = 7.0f * scale, gap = 3.0f * scale;
	float	total = RS_HISTORY_SIZE * size + ( RS_HISTORY_SIZE - 1 ) * gap;
	float	x = SCREEN_WIDTH * 0.5f - total * 0.5f + rs_hudX.value;
	float	y = RS_BAR_Y + rs_hudY.value - 30.0f * scale;
	int		i;
	vec4_t	c;

	if ( !rs_hudTiming.integer )
		return;

	for ( i = 0; i < RS_HISTORY_SIZE; i++ ) {
		float bx = x + i * ( size + gap );

		if ( i >= rsHud.historyCount ) {
			RS_SetColor( c, rsDim, 0.6f );
			RS_Frame( bx, y, size, size, scale, c );
			continue;
		}

		if ( rs_hudColorblind.integer ) {
			// perfeito = cheio, normal = só a moldura, ruim = ponto pequeno
			RS_SetColor( c, rsWhite, 1.0f );
			if ( rsHud.history[i].kind == RS_EV_PERFECT )
				RS_Rect( bx, y, size, size, c );
			else if ( rsHud.history[i].kind == RS_EV_NORMAL )
				RS_Frame( bx, y, size, size, scale, c );
			else
				RS_Rect( bx + size * 0.35f, y + size * 0.35f, size * 0.3f, size * 0.3f, c );
		}
		else {
			RS_SetColor( c, RS_KindColor( rsHud.history[i].kind ), 1.0f );
			RS_Rect( bx, y, size, size, c );
		}
	}
}

/*
===========================================================================
5. Flash de borda (chamado logo depois das tintas de tela do JKA)
===========================================================================
*/

void CG_RsDrawFlash( void ) {
	int		age = cg.time - rsHud.flashTime;
	int		life = rsHud.flashKind == 2 ? 250 : 120;
	float	alpha, edge;
	vec4_t	c;
	int		i;

	if ( !rsParams.rs_enable || !rs_hudFlash.integer || !rsHud.flashKind || age < 0 || age > life )
		return;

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
		RS_Rect( 0, edge, edge, SCREEN_HEIGHT - 2 * edge, c );
		RS_Rect( SCREEN_WIDTH - edge, edge, edge, SCREEN_HEIGHT - 2 * edge, c );
	}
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

	RS_DrawRing( ps );
	RS_DrawPosture( ps );
	RS_DrawHistory();
	RS_DrawLabel();
	RS_DrawFloaters();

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
}
