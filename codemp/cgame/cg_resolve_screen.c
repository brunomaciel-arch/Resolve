/*
===========================================================================
RESOLVE 1.3.3 — o resto da tela de jogo

Tudo que o Jedi Academy desenhava por cima da cena e que não é de sabre nem de
veículo: placar de cima, tempo, equipe, avisos, votação, chat, itens, poderes
ativos, conexão, barras de vida embaixo da mira, Siege. Medidas de 1920x1080,
desenho de ui/rs_draw.c e ícones de gen_icons.py.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"
#include "ui/keycodes.h"
#include "ui/rs_draw.h"
#include "ui/rs_icons.h"

qboolean CG_WorldCoordToScreenCoordFloat( vec3_t worldCoord, float *x, float *y );
const char *CG_GetLocationString( const char *loc );	// cg_main.c

// idioma do menu (ui_rsLang)
qboolean CG_RsPT( void ) {
	static int		checked = -1;
	static qboolean	pt = qfalse;
	char			lang[8] = "";

	if ( checked != cg.time ) {
		checked = cg.time;
		trap->Cvar_VariableStringBuffer( "ui_rsLang", lang, sizeof( lang ) );
		pt = !Q_stricmpn( lang, "pt", 2 ) ? qtrue : qfalse;
	}
	return pt;
}
#define SC_L( pt, en )	( CG_RsPT() ? ( pt ) : ( en ) )

// nome curto de uma tecla, como está escrito nela
const char *CG_RsKeyName( int key ) {
	static char	one[2];
	static const struct { int key; const char *pt, *en; } names[] = {
		{ A_SPACE, "ESPAÇO", "SPACE" }, { A_ENTER, "ENTER", "ENTER" }, { A_TAB, "TAB", "TAB" }, { A_SHIFT, "SHIFT", "SHIFT" }, { A_CTRL, "CTRL", "CTRL" },
		{ A_ALT, "ALT", "ALT" }, { A_CAPSLOCK, "CAPS", "CAPS" }, { A_BACKSPACE, "BACKSPACE", "BACKSPACE" }, { A_INSERT, "INSERT", "INSERT" }, { A_DELETE, "DEL", "DEL" },
		{ A_HOME, "HOME", "HOME" }, { A_END, "END", "END" }, { A_PAGE_UP, "PGUP", "PGUP" }, { A_PAGE_DOWN, "PGDN", "PGDN" }, { A_ESCAPE, "ESC", "ESC" },
		{ A_CURSOR_UP, "SETA CIMA", "UP" }, { A_CURSOR_DOWN, "SETA BAIXO", "DOWN" }, { A_CURSOR_LEFT, "SETA ESQ.", "LEFT" }, { A_CURSOR_RIGHT, "SETA DIR.", "RIGHT" },
		{ A_MOUSE1, "MOUSE 1", "MOUSE 1" }, { A_MOUSE2, "MOUSE 2", "MOUSE 2" }, { A_MOUSE3, "MOUSE 3", "MOUSE 3" }, { A_MOUSE4, "MOUSE 4", "MOUSE 4" }, { A_MOUSE5, "MOUSE 5", "MOUSE 5" },
		{ A_MWHEELUP, "RODA CIMA", "WHEEL UP" }, { A_MWHEELDOWN, "RODA BAIXO", "WHEEL DOWN" },
		{ A_F1, "F1", "F1" }, { A_F2, "F2", "F2" }, { A_F3, "F3", "F3" }, { A_F4, "F4", "F4" }, { A_F5, "F5", "F5" }, { A_F6, "F6", "F6" }, { A_F7, "F7", "F7" }, { A_F8, "F8", "F8" },
		{ A_F9, "F9", "F9" }, { A_F10, "F10", "F10" }, { A_F11, "F11", "F11" }, { A_F12, "F12", "F12" },
		{ A_KP_0, "NUM 0", "NUM 0" }, { A_KP_1, "NUM 1", "NUM 1" }, { A_KP_2, "NUM 2", "NUM 2" }, { A_KP_3, "NUM 3", "NUM 3" }, { A_KP_4, "NUM 4", "NUM 4" },
		{ A_KP_5, "NUM 5", "NUM 5" }, { A_KP_6, "NUM 6", "NUM 6" }, { A_KP_7, "NUM 7", "NUM 7" }, { A_KP_8, "NUM 8", "NUM 8" }, { A_KP_9, "NUM 9", "NUM 9" },
		{ A_KP_PLUS, "NUM +", "NUM +" }, { A_KP_MINUS, "NUM -", "NUM -" }, { A_KP_ENTER, "NUM ENTER", "NUM ENTER" }, { A_KP_PERIOD, "NUM .", "NUM ." },
	};
	size_t i;

	for ( i = 0; i < ARRAY_LEN( names ); i++ )
		if ( names[i].key == key )
			return SC_L( names[i].pt, names[i].en );
	if ( key > ' ' && key < 127 ) {
		one[0] = (char)toupper( key );
		return one;
	}
	return key > 0 ? "?" : "";
}

/*
===========================================================================
Peças comuns
===========================================================================
*/

#define SC_RIGHT	1876.0f
#define SC_LEFT		44.0f

static float SC_Scale( void ) {
	return Com_Clamp( 0.25f, 4.0f, rs_hudScale.value );
}

static void SC_View( rsdAlign_t ax, rsdAlign_t ay ) {
	RSD_Screen( cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, qfalse );
	RSD_View( ax, ay, SC_Scale(), 0.0f, 0.0f );
}

static const float *SC_TeamColor( int team ) {
	return team == TEAM_RED ? rsdRed : team == TEAM_BLUE ? rsdBlue : rsdWhite;
}

// o que ocupa o alto da tela, no centro, empilhado: placar, duelo, assistindo, aquecimento
static struct {
	int		frame;
	float	y;
} scTop;

float CG_RsTop( float height ) {
	const int	frame = cg.clientFrame;
	float		y;

	if ( scTop.frame != frame ) {
		scTop.frame = frame;
		scTop.y = 0.0f;
	}
	y = scTop.y;
	scTop.y += height;
	return y;
}

// quadradinho com o nome da tecla; devolve a largura
float CG_RsKeyCap( float x, float y, float h, int key, float alpha ) {
	const char	*name = CG_RsKeyName( key );
	float		w = RSD_TextWidth( RSF_MONO, h * 0.56f, 0.0f, 0, name ) + h * 0.7f;

	if ( w < h )
		w = h;
	RSD_Rect( x, y, w, h, rsdInk, 0.95f * alpha );
	RSD_Frame( x, y, w, h, 1.6f, rsdCyan, alpha );
	RSD_Text( RSF_MONO, h * 0.56f, x + w * 0.5f, y + h * 0.70f, RSD_MID, 0.0f, rsdCyan, alpha, 0, name );
	return w;
}

/*
===========================================================================
Tinta de tela: poderes ativos, água, lava. No JKA era um retângulo liso; aqui
a cor fecha pelas bordas e o centro continua limpo para lutar.
===========================================================================
*/

void CG_RsTint( const vec4_t color ) {
	const float	most = color[0] > color[1] ? ( color[0] > color[2] ? color[0] : color[2] ) : ( color[1] > color[2] ? color[1] : color[2] );
	const float	*to = NULL;
	vec4_t		c;

	if ( color[3] <= 0.0f )
		return;
	// as cores do JKA, na paleta do Resolve
	if ( color[0] >= 0.6f && color[1] >= 0.6f )
		to = rsdAmber;
	else if ( color[0] > color[1] && color[0] > color[2] )
		to = rsdRed;
	else if ( color[1] > color[0] && color[1] > color[2] )
		VectorSet( c, 0.25f, 0.85f, 0.45f );
	else if ( color[2] > color[0] )
		to = rsdBlue;
	else
		VectorSet( c, most, most, most );
	if ( to )
		VectorCopy( to, c );
	c[3] = 1.0f;
	RSD_Screen( cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, qfalse );
	RSD_Full( rsdImg.tint, c, Com_Clamp( 0.0f, 1.0f, color[3] * 1.5f ) );
	RSD_Full( rsdImg.white, c, Com_Clamp( 0.0f, 0.3f, color[3] * 0.22f ) );
}

/*
===========================================================================
Lunetas: disruptor (zoomMode 1) e binóculo (2)
===========================================================================
*/

static void SC_ZoomNumber( float x, float y, rsdAlign_t align, float fov ) {
	const float	normal = tanf( DEG2RAD( 40.0f ) ), now = tanf( DEG2RAD( ( fov > 1.0f ? fov : 1.0f ) * 0.5f ) );

	RSD_Text( RSF_BOLD, 34.0f, x, y, align, 0.0f, rsdWhite, 1.0f, RSD_SHADOW, va( "%.1fx", normal / now ) );
}

extern float zoomFov;

void CG_RsZoomMask( void ) {
	const int	mode = cg.predictedPlayerState.zoomMode;
	const float	cx = 960.0f, cy = 540.0f, r = 430.0f;
	float		l, ri, t, b, f;
	int			i;

	if ( !mode )
		return;
	RSD_Screen( cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, qfalse );
	l = RSD_Left(); ri = RSD_RightEdge(); t = RSD_Top(); b = RSD_Bottom();

	// a borda escura: fora do círculo não se vê. A imagem tem o círculo no centro, os lados completam
	{
		const float s = r * 1.28f;	// metade da imagem

		RSD_Pic( cx - s, cy - s, s * 2.0f, s * 2.0f, trap->R_RegisterShaderNoMip( "gfx/rs/rsd_scope" ), rsdBlack, 1.0f );
		RSD_Rect( l, t, cx - s - l, b - t, rsdBlack, 1.0f );
		RSD_Rect( cx + s, t, ri - cx - s, b - t, rsdBlack, 1.0f );
		RSD_Rect( cx - s, t, s * 2.0f, cy - s - t, rsdBlack, 1.0f );
		RSD_Rect( cx - s, cy + s, s * 2.0f, b - cy - s, rsdBlack, 1.0f );
	}
	RSD_Circle( cx, cy, r, 2.0f, rsdWhite, 0.45f );

	if ( mode == 2 ) {
		const float yaw = AngleNormalize360( cg.refdef.viewangles[YAW] );

		// bússola: uma marca a cada 5 graus, número a cada 15
		for ( i = -7; i <= 7; i++ ) {
			const int	at = ( (int)floorf( ( 360.0f - yaw ) / 5.0f ) + i ) * 5, deg = ( ( at % 360 ) + 360 ) % 360;
			const float	x = cx + ( at - ( 360.0f - yaw ) ) * 9.0f, fade = 1.0f - fabsf( x - cx ) / 320.0f;

			if ( fade <= 0.0f )
				continue;
			RSD_Rect( x - 0.75f, 852.0f, 1.5f, deg % 15 ? 9.0f : 16.0f, rsdWhite, fade );
			if ( !( deg % 15 ) )
				RSD_Text( RSF_MONO, 17.0f, x, 890.0f, RSD_MID, 0.0f, rsdWhite, fade, 0, va( "%03d", deg ) );
		}
		RSD_Tri( cx, 842.0f, 14.0f, 10.0f, (float)M_PI, rsdCyan, 1.0f );
		RSD_Arc( cx, cy, r + 16.0f, (float)M_PI * 1.25f, (float)M_PI * 1.75f, 3.0f, rsdWhite, 0.25f );
		f = Com_Clamp( 0.0f, 1.0f, ( 80.0f - cg.predictedPlayerState.zoomFov ) / 80.0f );
		RSD_Arc( cx, cy, r + 16.0f, (float)M_PI * 1.25f, (float)M_PI * ( 1.25f + 0.5f * f ), 5.0f, rsdCyan, 1.0f );
		SC_ZoomNumber( cx - r - 44.0f, cy + 12.0f, RSD_RIGHT, cg.predictedPlayerState.zoomFov );
		// cantos do quadro
		for ( i = 0; i < 4; i++ ) {
			const float sx = i & 1 ? 1.0f : -1.0f, sy = i & 2 ? 1.0f : -1.0f;
			RSD_Line( cx + sx * 150.0f, cy + sy * 100.0f, cx + sx * 116.0f, cy + sy * 100.0f, 2.0f, rsdWhite, 0.8f );
			RSD_Line( cx + sx * 150.0f, cy + sy * 100.0f, cx + sx * 150.0f, cy + sy * 72.0f, 2.0f, rsdWhite, 0.8f );
		}
		RSD_Disc( cx, cy, 3.0f, rsdCyan, 1.0f );
		RSD_Text( RSF_CAPS, 18.0f, cx, 176.0f, RSD_MID, 0.16f, rsdWhite, 0.85f, RSD_SHADOW, SC_L( "BINÓCULO", "BINOCULARS" ) );
	}
	else {
		const playerState_t	*ps = &cg.snap->ps;
		const int			idx = weaponData[WP_DISRUPTOR].ammoIndex;
		int					max = ammoData[idx].max > 0 ? ammoData[idx].max : 1;
		float				ammo, charge = 0.0f;

		if ( ps->eFlags & EF_DOUBLE_AMMO )
			max *= 2;
		ammo = Com_Clamp( 0.0f, 1.0f, (float)ps->ammo[idx] / max );
		// fios da mira, com o centro livre
		for ( i = 0; i < 4; i++ ) {
			const float a = i * (float)M_PI * 0.5f, dx = sinf( a ), dy = -cosf( a );
			RSD_Line( cx + dx * 34.0f, cy + dy * 34.0f, cx + dx * ( r - 24.0f ), cy + dy * ( r - 24.0f ), 1.5f, rsdWhite, 0.55f );
			RSD_Line( cx + dx * ( r - 60.0f ), cy + dy * ( r - 60.0f ), cx + dx * ( r - 24.0f ), cy + dy * ( r - 24.0f ), 5.0f, rsdWhite, 0.55f );
		}
		for ( i = 1; i <= 4; i++ )
			RSD_Line( cx - 9.0f, cy + i * 44.0f, cx + 9.0f, cy + i * 44.0f, 1.5f, rsdWhite, 0.55f );
		RSD_Disc( cx, cy, 2.6f, rsdRed, 1.0f );
		// zoom à esquerda, munição à direita, carga embaixo
		f = Com_Clamp( 0.0f, 1.0f, ( 50.0f - zoomFov ) / 40.0f );
		RSD_Arc( cx, cy, r + 16.0f, (float)M_PI * 1.25f, (float)M_PI * 1.75f, 3.0f, rsdWhite, 0.25f );
		RSD_Arc( cx, cy, r + 16.0f, (float)M_PI * 1.25f, (float)M_PI * ( 1.25f + 0.5f * f ), 5.0f, rsdCyan, 1.0f );
		SC_ZoomNumber( cx - r - 44.0f, cy + 12.0f, RSD_RIGHT, zoomFov );
		for ( i = 0; i < 10; i++ ) {
			const float a1 = (float)M_PI * ( 0.75f - 0.05f * i ), a0 = a1 - (float)M_PI * 0.05f + 0.02f;
			const qboolean on = ammo * 10.0f > i + 0.05f ? qtrue : qfalse;
			RSD_Arc( cx, cy, r + 16.0f, a0, a1, on ? 6.0f : 3.0f, on ? ( ammo < 0.15f ? rsdRed : rsdCyan ) : rsdWhite, on ? 1.0f : 0.25f );
		}
		RSD_Text( RSF_BOLD, 34.0f, cx + r + 44.0f, cy + 12.0f, RSD_LEFT, 0.0f, ammo < 0.15f ? rsdRed : rsdWhite, 1.0f, RSD_SHADOW, va( "%d", ps->ammo[idx] ) );
		if ( cg.predictedPlayerState.weaponstate == WEAPON_CHARGING_ALT )
			charge = Com_Clamp( 0.0f, 1.0f, ( cg.time - cg.predictedPlayerState.weaponChargeTime ) / 1500.0f );	// 30 cargas de 50 ms
		RSD_Rect( cx - 130.0f, cy + r - 70.0f, 260.0f, 5.0f, rsdInk, 0.8f );
		if ( charge > 0.0f ) {
			RSD_Rect( cx - 130.0f * charge, cy + r - 70.0f, 260.0f * charge, 5.0f, charge >= 1.0f ? rsdRed : rsdAmber, 1.0f );
			RSD_Text( RSF_CAPS, 18.0f, cx, cy + r - 82.0f, RSD_MID, 0.16f, charge >= 1.0f ? rsdRed : rsdAmber, 1.0f, RSD_SHADOW,
				charge >= 1.0f ? SC_L( "CARGA MÁXIMA", "FULL CHARGE" ) : SC_L( "CARREGANDO", "CHARGING" ) );
		}
	}
}

/*
===========================================================================
Alto, à direita: tempo, FPS, líder, equipe, poderes temporários
===========================================================================
*/

static int SC_Fps( void ) {
	static int	times[32], at, previous;
	const int	t = trap->Milliseconds();
	int			i, total = 0;

	times[at++ & 31] = t - previous;
	previous = t;
	for ( i = 0; i < 32; i++ )
		total += times[i];
	return total > 0 ? ( 32000 + total / 2 ) / total : 0;
}

static float SC_InfoLine( float y ) {
	float	x = SC_RIGHT;
	char	buf[32];

	if ( cg_drawTimer.integer ) {
		const int	ms = cg.time - cgs.levelStartTime, sec = ms > 0 ? ms / 1000 : 0;

		Com_sprintf( buf, sizeof( buf ), "%d:%02d", sec / 60, sec % 60 );
		RSD_Text( RSF_MONO, 22.0f, x, y, RSD_RIGHT, 0.0f, rsdWhite, 0.95f, RSD_SHADOW, buf );
		x -= RSD_TextWidth( RSF_MONO, 22.0f, 0.0f, 0, buf ) + 22.0f;
	}
	if ( cg_drawFPS.integer ) {
		RSD_Text( RSF_CAPS, 15.0f, x, y, RSD_RIGHT, 0.1f, rsdWhite, 0.7f, RSD_SHADOW, "FPS" );
		x -= RSD_TextWidth( RSF_CAPS, 15.0f, 0.1f, 0, "FPS" ) + 7.0f;
		Com_sprintf( buf, sizeof( buf ), "%d", SC_Fps() );
		RSD_Text( RSF_MONO, 22.0f, x, y, RSD_RIGHT, 0.0f, rsdWhite, 0.95f, RSD_SHADOW, buf );
		x -= RSD_TextWidth( RSF_MONO, 22.0f, 0.0f, 0, buf ) + 22.0f;
	}
	if ( cg_drawSnapshot.integer )
		RSD_Text( RSF_MONO, 15.0f, x, y, RSD_RIGHT, 0.0f, rsdWhite, 0.8f, RSD_SHADOW, va( "%d  snap %d  cmd %d", cg.snap->serverTime, cg.latestSnapshotNum, cgs.serverCommandSequence ) );
	return x < SC_RIGHT || cg_drawSnapshot.integer ? y + 34.0f : y;
}

// uma linha: legenda, nome e número
static float SC_NameLine( float y, const char *caption, const char *name, const char *value ) {
	float x = SC_RIGHT;

	if ( value && value[0] ) {
		RSD_Text( RSF_BOLD, 24.0f, x, y, RSD_RIGHT, 0.0f, rsdCyan, 1.0f, RSD_SHADOW, value );
		x -= RSD_TextWidth( RSF_BOLD, 24.0f, 0.0f, 0, value ) + 12.0f;
	}
	name = RSD_Fit( RSF_TEXTB, 19.0f, 0.0f, RSD_COLORS, name, 260.0f );
	RSD_Text( RSF_TEXTB, 19.0f, x, y - 1.0f, RSD_RIGHT, 0.0f, rsdWhite, 1.0f, RSD_SHADOW | RSD_COLORS, name );
	x -= RSD_TextWidth( RSF_TEXTB, 19.0f, 0.0f, RSD_COLORS, name ) + 12.0f;
	RSD_Text( RSF_CAPS, 15.0f, x, y - 1.0f, RSD_RIGHT, 0.14f, rsdWhite, 0.75f, RSD_SHADOW, caption );
	return y + 34.0f;
}

static float SC_Leader( float y ) {
	int client;

	if ( !cg_drawEnemyInfo.integer || cg.predictedPlayerState.stats[STAT_HEALTH] <= 0 || cgs.gametype >= GT_TEAM || cgs.gametype == GT_POWERDUEL || cgs.gametype == GT_DUEL )
		return y;
	client = cgs.gametype == GT_JEDIMASTER ? cgs.jediMaster : cgs.duelWinner;
	if ( client < 0 || client >= MAX_CLIENTS || !cgs.clientinfo[client].infoValid )
		return y;
	return SC_NameLine( y, cgs.gametype == GT_JEDIMASTER ? SC_L( "JEDI MASTER", "JEDI MASTER" ) : SC_L( "LÍDER", "LEADER" ), cgs.clientinfo[client].name,
		cgs.gametype == GT_JEDIMASTER ? "" : va( "%d", cgs.scores1 ) );
}

// a equipe: nome, lugar, vida, escudo e arma
static float SC_TeamOverlay( float y ) {
	extern int	sortedTeamPlayers[TEAM_MAXOVERLAY], numSortedTeamPlayers;
	const int	team = cg.snap->ps.persistant[PERS_TEAM];
	const float	w = 430.0f, x = SC_RIGHT - w, row = 34.0f;
	int			i, j, shown = 0;

	if ( !cg_drawTeamOverlay.integer || ( team != TEAM_RED && team != TEAM_BLUE ) )
		return y;
	for ( i = 0; i < numSortedTeamPlayers && shown < TEAM_MAXOVERLAY; i++ ) {
		const clientInfo_t	*ci = &cgs.clientinfo[sortedTeamPlayers[i]];
		const float			t = y + shown * ( row + 3.0f );
		const char			*place;
		float				hp, right = x + w - 14.0f;

		if ( !ci->infoValid || ci->team != team )
			continue;
		hp = Com_Clamp( 0.0f, 1.0f, ci->health / 100.0f );
		RSD_Para( x, t, w, row, 10.0f, rsdInk, 0.62f );
		RSD_Para( x + 1.0f, t, 13.0f, row, 10.0f, SC_TeamColor( team ), 1.0f );
		CG_RsIcon( RS_ICON_WEAPON + ( ci->curWeapon > 0 && ci->curWeapon <= WP_TURRET ? ci->curWeapon : WP_MELEE ), right - 12.0f, t + row * 0.5f, 26.0f, rsdWhite, 0.85f );
		right -= 36.0f;
		RSD_Text( RSF_MONO, 16.0f, right, t + 22.5f, RSD_RIGHT, 0.0f, ci->armor > 0 ? rsdCyan : rsdWhite, ci->armor > 0 ? 1.0f : 0.35f, 0, va( "%d", ci->armor > 0 ? ci->armor : 0 ) );
		right -= 40.0f;
		RSD_Text( RSF_MONO, 16.0f, right, t + 22.5f, RSD_RIGHT, 0.0f, ci->health <= 25 ? rsdRed : rsdWhite, 1.0f, 0, va( "%d", ci->health > 0 ? ci->health : 0 ) );
		right -= 44.0f;
		for ( j = 0; j < PW_NUM_POWERUPS; j++ ) {	// quem leva bandeira ou poder
			if ( ( ci->powerups & ( 1 << j ) ) && BG_FindItemForPowerup( j ) ) {
				CG_RsIcon( j == PW_REDFLAG || j == PW_BLUEFLAG || j == PW_NEUTRALFLAG ? RS_ICON_FLAG : j == PW_YSALAMIRI ? RS_ICON_YSALAMIRI : RS_ICON_BOON, right - 10.0f, t + row * 0.5f, 22.0f,
					j == PW_REDFLAG ? rsdRed : j == PW_BLUEFLAG ? rsdBlue : rsdAmber, 1.0f );
				right -= 26.0f;
			}
		}
		place = CG_GetLocationString( CG_ConfigString( CS_LOCATIONS + ci->location ) );
		if ( place && place[0] && ci->location ) {
			place = RSD_Fit( RSF_TEXT, 14.0f, 0.0f, RSD_STRIP, place, 110.0f );
			RSD_Text( RSF_TEXT, 14.0f, right, t + 22.0f, RSD_RIGHT, 0.0f, rsdWhite, 0.7f, RSD_STRIP, place );
			right -= RSD_TextWidth( RSF_TEXT, 14.0f, 0.0f, RSD_STRIP, place ) + 10.0f;
		}
		RSD_Text( RSF_TEXTB, 16.0f, x + 24.0f, t + 22.5f, RSD_LEFT, 0.0f, rsdWhite, 1.0f, RSD_COLORS, RSD_Fit( RSF_TEXTB, 16.0f, 0.0f, RSD_COLORS, ci->name, right - x - 28.0f ) );
		RSD_Rect( x + 14.0f, t + row - 3.0f, w - 28.0f, 3.0f, rsdInk, 0.8f );
		RSD_Rect( x + 14.0f, t + row - 3.0f, ( w - 28.0f ) * hp, 3.0f, ci->health <= 25 ? rsdRed : rsdWhite, 0.95f );
		shown++;
	}
	return shown ? y + shown * ( row + 3.0f ) + 26.0f : y;
}

// poderes que se pega no mapa, com os segundos que restam
static void SC_Powerups( float y ) {
	static const struct { int pw, icon; const char *pt, *en; } known[] = {
		{ PW_REDFLAG, RS_ICON_FLAG, "BANDEIRA", "FLAG" }, { PW_BLUEFLAG, RS_ICON_FLAG, "BANDEIRA", "FLAG" }, { PW_NEUTRALFLAG, RS_ICON_FLAG, "BANDEIRA", "FLAG" },
		{ PW_CLOAKED, RS_ICON_ITEM + HI_CLOAK, "CAMUFLADO", "CLOAKED" }, { PW_FORCE_ENLIGHTENED_LIGHT, RS_ICON_LIGHT, "ILUMINAÇÃO JEDI", "JEDI ENLIGHTENMENT" },
		{ PW_FORCE_ENLIGHTENED_DARK, RS_ICON_DARK, "ILUMINAÇÃO SITH", "DARK ENLIGHTENMENT" }, { PW_FORCE_BOON, RS_ICON_BOON, "DÁDIVA DA FORÇA", "FORCE BOON" },
		{ PW_YSALAMIRI, RS_ICON_YSALAMIRI, "YSALAMIRI", "YSALAMIRI" }, { PW_SPEED, RS_ICON_FORCE + FP_SPEED, "VELOCIDADE", "SPEED" }, { PW_SPEEDBURST, RS_ICON_FORCE + FP_SPEED, "VELOCIDADE", "SPEED" },
		{ PW_BATTLESUIT, RS_ICON_FORCE + FP_PROTECT, "PROTEÇÃO", "PROTECTION" },
	};
	size_t i;

	for ( i = 0; i < ARRAY_LEN( known ); i++ ) {
		const int	pw = known[i].pw, until = cg.snap->ps.powerups[pw], left = ( until - cg.time + 999 ) / 1000;
		const float	*c = pw == PW_REDFLAG ? rsdRed : pw == PW_BLUEFLAG ? rsdBlue : pw == PW_FORCE_ENLIGHTENED_DARK ? rsdRed : pw == PW_YSALAMIRI ? rsdAmber : rsdCyan;
		float		x = SC_RIGHT;

		if ( until <= cg.time || !BG_FindItemForPowerup( pw ) )
			continue;
		RSD_Dia( x - 24.0f, y + 22.0f, 24.0f, 28.0f, rsdInk, 0.75f );
		RSD_DiaLine( x - 24.0f, y + 22.0f, 24.0f, 28.0f, 1.8f, c, left <= 5 && ( cg.time / 250 & 1 ) ? 0.35f : 1.0f );
		CG_RsIcon( known[i].icon, x - 24.0f, y + 22.0f, 27.0f, rsdWhite, 1.0f );
		x -= 60.0f;
		if ( left < 999 && pw != PW_REDFLAG && pw != PW_BLUEFLAG && pw != PW_NEUTRALFLAG ) {
			RSD_Text( RSF_BOLD, 30.0f, x, y + 32.0f, RSD_RIGHT, 0.0f, left <= 5 ? rsdAmber : rsdWhite, 1.0f, RSD_SHADOW, va( "%d", left ) );
			x -= RSD_TextWidth( RSF_BOLD, 30.0f, 0.0f, 0, va( "%d", left ) ) + 12.0f;
		}
		RSD_Text( RSF_CAPS, 16.0f, x, y + 28.0f, RSD_RIGHT, 0.12f, rsdWhite, 0.85f, RSD_SHADOW, SC_L( known[i].pt, known[i].en ) );
		y += 64.0f;
	}
}

void CG_RsUpperRight( void ) {
	float y = 60.0f;

	if ( !cg.snap )
		return;
	SC_View( RSD_RIGHT, RSD_LEFT );
	if ( ( cgs.gametype >= GT_TEAM || cg.predictedPlayerState.m_iVehicleNum ) && cg_drawRadar.integer )
		y = CG_RsRadar( y );	// deixa a vista como estava
	SC_View( RSD_RIGHT, RSD_LEFT );
	y = SC_InfoLine( y );
	y = SC_Leader( y );
	if ( cgs.gametype >= GT_TEAM )
		y = SC_TeamOverlay( y - 14.0f );
	SC_Powerups( y - 12.0f );
}

/*
===========================================================================
Alto, no centro: placar das equipes e do duelo, assistindo, aquecimento
===========================================================================
*/

static float SC_DuelHealth( int client ) {
	const float h = client == cgs.duelist1 ? cgs.duelist1health : client == cgs.duelist2 ? cgs.duelist2health : 0.0f;
	return Com_Clamp( 0.0f, 1.0f, h / 100.0f );
}

void CG_RsTopScores( void ) {
	const playerState_t *ps = &cg.snap->ps;

	if ( cgs.gametype >= GT_TEAM && cgs.gametype != GT_SIEGE && cg_drawScores.integer ) {
		const float	x = 710.0f, w = 500.0f, h = 50.0f, top = 46.0f + CG_RsTop( 92.0f );
		int			i;

		SC_View( RSD_MID, RSD_LEFT );
		RSD_Para( x, top, w, h, 20.0f, rsdInk, 0.74f );
		RSD_ParaLine( x, top, w, h, 20.0f, 1.2f, rsdWhite, 0.16f );
		for ( i = 0; i < 2; i++ ) {
			const int		team = i ? TEAM_BLUE : TEAM_RED, score = i ? cgs.scores2 : cgs.scores1, flag = i ? cgs.blueflag : cgs.redflag;
			const float		s = i ? 1.0f : -1.0f;
			const rsdAlign_t	out = i ? RSD_RIGHT : RSD_LEFT, in = i ? RSD_LEFT : RSD_RIGHT;

			RSD_Text( RSF_BOLD, 22.0f, 960.0f + s * 206.0f, top + 33.0f, out, 0.08f, SC_TeamColor( team ), 1.0f, RSD_SHADOW,
				i ? SC_L( "AZUL", "BLUE" ) : SC_L( "VERMELHO", "RED" ) );
			RSD_Text( RSF_BOLD, 36.0f, 960.0f + s * 28.0f, top + 38.0f, in, 0.0f, ps->persistant[PERS_TEAM] == team ? rsdCyan : rsdWhite, 1.0f, RSD_SHADOW,
				score == SCORE_NOT_PRESENT ? "-" : va( "%d", score ) );
			if ( ( cgs.gametype == GT_CTF || cgs.gametype == GT_CTY ) && flag > FLAG_ATBASE ) {
				CG_RsIcon( RS_ICON_FLAG, 960.0f + s * 276.0f, top + 25.0f, 34.0f, SC_TeamColor( team ), flag == FLAG_TAKEN ? 0.55f + 0.45f * sinf( cg.time * 0.01f ) : 0.9f );
				RSD_Text( RSF_CAPS, 14.0f, 960.0f + s * 276.0f, top + 62.0f, RSD_MID, 0.1f, rsdWhite, 0.85f, RSD_SHADOW, flag == FLAG_TAKEN ? SC_L( "LEVADA", "TAKEN" ) : SC_L( "NO CHÃO", "DROPPED" ) );
			}
		}
		RSD_Dia( 960.0f, top + 25.0f, 6.0f, 9.0f, rsdWhite, 1.0f );
	}
	else if ( ( cgs.gametype == GT_DUEL || cgs.gametype == GT_POWERDUEL ) && cgs.duelist1 >= 0 && cgs.duelist2 >= 0 && cgs.duelist1 < MAX_CLIENTS && cgs.duelist2 < MAX_CLIENTS ) {
		const qboolean	playing = cgs.clientinfo[ps->clientNum].team != TEAM_SPECTATOR ? qtrue : qfalse;
		int				a = cgs.duelist1, b = cgs.duelist2;
		char			l[MAX_NETNAME * 2 + 8], sa[12], sb[12];
		float			top;

		if ( playing && ps->clientNum == b ) {	// eu sempre à esquerda
			a = cgs.duelist2;
			b = cgs.duelist1;
		}
		Q_strncpyz( l, cgs.clientinfo[b].name, sizeof( l ) );
		if ( cgs.gametype == GT_POWERDUEL && cgs.duelist3 >= 0 && cgs.duelist3 < MAX_CLIENTS ) {
			a = cgs.duelist1;
			Com_sprintf( l, sizeof( l ), "%s^7 + %s", cgs.clientinfo[cgs.duelist2].name, cgs.clientinfo[cgs.duelist3].name );
		}
		Com_sprintf( sa, sizeof( sa ), "%d", cgs.clientinfo[a].score );
		Com_sprintf( sb, sizeof( sb ), "%d", cgs.clientinfo[b].score );
		top = CG_RsVersus( cgs.clientinfo[a].name, l, cgs.gametype == GT_POWERDUEL ? NULL : sa, sb,
			cgs.gametype == GT_POWERDUEL ? "POWER DUEL" : cgs.fraglimit > 0 ? va( SC_L( "DUELO  ·  ATÉ %d", "DUEL  ·  TO %d" ), cgs.fraglimit ) : SC_L( "DUELO", "DUEL" ) );
		// vida dos dois, quando o servidor a mostra (g_showDuelHealths)
		if ( cgs.gametype == GT_DUEL && cgs.showDuelHealths >= ( playing ? 2 : 1 ) ) {
			CG_RsBar( 694.0f, top + 61.0f, 250.0f, 6.0f, SC_DuelHealth( a ), 0.0f, rsdWhite, rsdRed, 0, 1.0f, qtrue );
			CG_RsBar( 976.0f, top + 61.0f, 250.0f, 6.0f, SC_DuelHealth( b ), 0.0f, rsdWhite, rsdRed, 0, 1.0f, qfalse );
		}
	}
}

// caixa alta fina, nome grande embaixo
static void SC_Title( const char *caption, const char *name, float size, const vec4_t color ) {
	const float y = CG_RsTop( size + 52.0f );

	SC_View( RSD_MID, RSD_LEFT );
	RSD_Plate( 960.0f, y + 70.0f, RSD_TextWidth( RSF_BOLD, size, 0.06f, RSD_COLORS, name ) * 0.5f + 150.0f, 66.0f, 0.62f );
	RSD_Text( RSF_CAPS, 17.0f, 960.0f, y + 56.0f, RSD_MID, 0.18f, rsdCyan, 1.0f, RSD_SHADOW | RSD_UPPER, caption );
	RSD_Text( RSF_BOLD, size, 960.0f, y + 62.0f + size * 0.82f, RSD_MID, 0.06f, color, 1.0f, RSD_SHADOW | RSD_COLORS, name );
}

qboolean CG_RsFollow( void ) {
	const int	client = cg.snap->ps.clientNum;
	const char	*s = SC_L( "ASSISTINDO", "FOLLOWING" );

	if ( !( cg.snap->ps.pm_flags & PMF_FOLLOW ) )
		return qfalse;
	if ( cgs.gametype == GT_POWERDUEL && cgs.clientinfo[client].duelTeam == DUELTEAM_LONE )
		s = SC_L( "ASSISTINDO  ·  SOZINHO", "FOLLOWING  ·  ALONE" );
	else if ( cgs.gametype == GT_POWERDUEL && cgs.clientinfo[client].duelTeam == DUELTEAM_DOUBLE )
		s = SC_L( "ASSISTINDO  ·  DUPLA", "FOLLOWING  ·  PAIR" );
	if ( !cg.showScores )
		SC_Title( s, cgs.clientinfo[client].name, 40.0f, rsdWhite );
	return qtrue;
}

const char *CG_RsGametypeName( int gametype ) {
	switch ( gametype ) {
	case GT_FFA:			return SC_L( "Todos contra todos", "Free for all" );
	case GT_HOLOCRON:		return SC_L( "Holocrons", "Holocron FFA" );
	case GT_JEDIMASTER:		return "Jedi Master";
	case GT_DUEL:			return SC_L( "Duelo", "Duel" );
	case GT_POWERDUEL:		return "Power Duel";
	case GT_SINGLE_PLAYER:	return SC_L( "Cooperativo", "Cooperative" );
	case GT_TEAM:			return SC_L( "Equipes", "Team FFA" );
	case GT_SIEGE:			return SC_L( "Cerco", "Siege" );
	case GT_CTF:			return SC_L( "Capturar a bandeira", "Capture the flag" );
	case GT_CTY:			return SC_L( "Capturar o ysalamiri", "Capture the ysalamiri" );
	default:				return "";
	}
}

void CG_RsWarmup( void ) {
	int		sec = cg.warmup;
	float	y, pulse;

	if ( !sec )
		return;
	if ( sec < 0 ) {
		if ( !cg.showScores )
			SC_Title( CG_RsGametypeName( cgs.gametype ), SC_L( "ESPERANDO JOGADORES", "WAITING FOR PLAYERS" ), 34.0f, rsdWhite );
		cg.warmupCount = 0;
		return;
	}
	sec = ( sec - cg.time ) / 1000;
	if ( sec < 0 ) {
		cg.warmup = 0;
		sec = 0;
	}
	if ( sec != cg.warmupCount ) {
		cg.warmupCount = sec;
		if ( cgs.gametype != GT_SIEGE && sec >= 0 && sec <= 2 )
			trap->S_StartLocalSound( sec == 0 ? cgs.media.count1Sound : sec == 1 ? cgs.media.count2Sound : cgs.media.count3Sound, CHAN_ANNOUNCER );
	}
	if ( cg.showScores )
		return;
	y = CG_RsTop( 190.0f );
	pulse = cg.warmup ? ( ( cg.warmup - cg.time ) % 1000 ) / 1000.0f : 0.0f;	// 1 no começo do segundo
	SC_View( RSD_MID, RSD_LEFT );
	RSD_Plate( 960.0f, y + 124.0f, 320.0f, 130.0f, 0.62f );
	RSD_Text( RSF_CAPS, 18.0f, 960.0f, y + 66.0f, RSD_MID, 0.18f, rsdCyan, 1.0f, RSD_SHADOW | RSD_UPPER, va( "%s  ·  %s", CG_RsGametypeName( cgs.gametype ), SC_L( "COMEÇA EM", "STARTS IN" ) ) );
	RSD_Text( RSF_BOLD, sec < 3 ? 96.0f + 26.0f * pulse : 84.0f, 960.0f, y + 150.0f, RSD_MID, 0.0f, sec < 3 ? rsdAmber : rsdWhite, 1.0f, RSD_SHADOW, va( "%d", sec + 1 ) );
}

// espectador livre: como entrar
void CG_RsSpectator( void ) {
	const qboolean duel = ( cgs.gametype == GT_DUEL || cgs.gametype == GT_POWERDUEL ) ? qtrue : qfalse;

	SC_View( RSD_MID, RSD_RIGHT );
	RSD_Plate( 960.0f, 980.0f, 420.0f, 78.0f, 0.66f );
	RSD_Text( RSF_BOLD, 30.0f, 960.0f, 974.0f, RSD_MID, 0.16f, rsdWhite, 1.0f, RSD_SHADOW, SC_L( "ESPECTADOR", "SPECTATOR" ) );
	RSD_Text( RSF_TEXT, 18.0f, 960.0f, 1006.0f, RSD_MID, 0.0f, rsdWhite, 0.85f, RSD_SHADOW, duel ? SC_L( "Esperando a sua vez de lutar", "Waiting for your turn to fight" )
		: SC_L( "Aperte ESC e escolha Entrar no jogo", "Press ESC and choose Join game" ) );
}

/*
===========================================================================
Siege: tempo do objetivo, volta depois da morte, objetivo carregado
===========================================================================
*/

void CG_RsSiegeTimer( int seconds, qboolean mine ) {
	const float y = CG_RsTop( 90.0f );

	SC_View( RSD_MID, RSD_LEFT );
	RSD_Para( 870.0f, y + 46.0f, 180.0f, 50.0f, 18.0f, rsdInk, 0.74f );
	RSD_ParaLine( 870.0f, y + 46.0f, 180.0f, 50.0f, 18.0f, 1.2f, mine ? rsdRed : rsdCyan, 0.6f );
	RSD_Text( RSF_MONO, 28.0f, 960.0f, y + 81.0f, RSD_MID, 0.0f, mine ? rsdRed : rsdCyan, 1.0f, RSD_SHADOW, va( "%d:%02d", seconds / 60, seconds % 60 ) );
	RSD_Text( RSF_CAPS, 15.0f, 960.0f, y + 116.0f, RSD_MID, 0.14f, rsdWhite, 0.85f, RSD_SHADOW, mine ? SC_L( "TEMPO DA SUA EQUIPE", "YOUR TEAM'S TIME" ) : SC_L( "TEMPO DO INIMIGO", "ENEMY'S TIME" ) );
}

void CG_RsSiegeDeathTimer( int seconds ) {
	SC_View( RSD_MID, RSD_RIGHT );
	RSD_Plate( 960.0f, 900.0f, 320.0f, 70.0f, 0.62f );
	RSD_Text( RSF_CAPS, 18.0f, 960.0f, 880.0f, RSD_MID, 0.16f, rsdWhite, 0.9f, RSD_SHADOW, SC_L( "DE VOLTA EM", "BACK IN" ) );
	RSD_Text( RSF_BOLD, 48.0f, 960.0f, 924.0f, RSD_MID, 0.0f, rsdAmber, 1.0f, RSD_SHADOW, va( "%d:%02d", seconds / 60, seconds % 60 ) );
}

// moldura do objetivo carregado; devolve onde o modelo entra, na tela virtual
void CG_RsSiegeItemFrame( float *x, float *y, float *w, float *h ) {
	float x2 = SC_LEFT + 128.0f, y2 = 172.0f;

	SC_View( RSD_LEFT, RSD_LEFT );
	RSD_Rect( SC_LEFT, 44.0f, 128.0f, 128.0f, rsdInk, 0.6f );
	RSD_Frame( SC_LEFT, 44.0f, 128.0f, 128.0f, 1.4f, rsdCyan, 0.7f );
	RSD_Text( RSF_CAPS, 15.0f, SC_LEFT + 64.0f, 192.0f, RSD_MID, 0.12f, rsdWhite, 0.85f, RSD_SHADOW, SC_L( "OBJETIVO", "OBJECTIVE" ) );
	*x = SC_LEFT + 8.0f;
	*y = 52.0f;
	x2 -= 8.0f;
	y2 -= 8.0f;
	RSD_ToVirtual( x, y );
	RSD_ToVirtual( &x2, &y2 );
	*w = x2 - *x;
	*h = y2 - *y;
}

/*
===========================================================================
Esquerda: votação, holocrons, poderes ativos, conexão
===========================================================================
*/

static void SC_VoteText( const char *vote, char *out, int size ) {
	static const struct { const char *cmd, *pt, *en; } known[] = {
		{ "map_restart", "Reiniciar o mapa", "Restart the map" }, { "vstr nextmap", "Próximo mapa", "Next map" }, { "nextmap", "Próximo mapa", "Next map" },
		{ "g_doWarmup", "Aquecimento", "Warmup" }, { "g_gametype", "Modo de jogo:", "Game type:" }, { "map", "Mapa:", "Map:" },
		{ "clientkick", "Expulsar:", "Kick:" }, { "kick", "Expulsar:", "Kick:" }, { "timelimit", "Limite de tempo:", "Time limit:" }, { "fraglimit", "Limite de pontos:", "Point limit:" },
	};
	size_t i;

	for ( i = 0; i < ARRAY_LEN( known ); i++ ) {
		const int len = (int)strlen( known[i].cmd );

		if ( !Q_stricmpn( vote, known[i].cmd, len ) && ( !vote[len] || vote[len] == ' ' ) ) {
			const char *parm = vote[len] ? vote + len + 1 : "";

			if ( !strcmp( known[i].cmd, "clientkick" ) && atoi( parm ) >= 0 && atoi( parm ) < MAX_CLIENTS && cgs.clientinfo[atoi( parm )].infoValid )
				parm = cgs.clientinfo[atoi( parm )].name;
			Com_sprintf( out, size, "%s %s", SC_L( known[i].pt, known[i].en ), parm );
			return;
		}
	}
	Q_strncpyz( out, vote, size );
}

static float SC_VotePanel( float y, const char *title, const char *what, int since, int yes, int no, const char *bindYes, const char *bindNo, qboolean may ) {
	const float	w = 480.0f, h = 104.0f, x = SC_LEFT, left = Com_Clamp( 0.0f, 1.0f, 1.0f - (float)( cg.time - since ) / VOTE_TIME );
	const int	keyYes = trap->Key_GetKey( bindYes ), keyNo = trap->Key_GetKey( bindNo );
	float		cx = x + 22.0f;

	RSD_Rect( x, y, w, h, rsdInk, 0.80f );
	RSD_Rect( x, y, 4.0f, h, rsdCyan, 1.0f );
	RSD_Text( RSF_CAPS, 16.0f, x + 22.0f, y + 26.0f, RSD_LEFT, 0.16f, rsdCyan, 1.0f, 0, title );
	RSD_Text( RSF_MONO, 17.0f, x + w - 18.0f, y + 26.0f, RSD_RIGHT, 0.0f, rsdWhite, 0.85f, 0, va( "%d s", (int)ceilf( left * VOTE_TIME / 1000.0f ) ) );
	RSD_Text( RSF_TEXTB, 20.0f, x + 22.0f, y + 53.0f, RSD_LEFT, 0.0f, rsdWhite, 1.0f, RSD_COLORS, RSD_Fit( RSF_TEXTB, 20.0f, 0.0f, RSD_COLORS, what, w - 44.0f ) );
	if ( may && keyYes > 0 )
		cx += CG_RsKeyCap( cx, y + 67.0f, 26.0f, keyYes, 1.0f ) + 9.0f;
	RSD_Text( RSF_TEXTB, 17.0f, cx, y + 86.0f, RSD_LEFT, 0.0f, rsdWhite, 1.0f, 0, va( "%s  %d", SC_L( "Sim", "Yes" ), yes ) );
	cx += 92.0f;
	if ( may && keyNo > 0 )
		cx += CG_RsKeyCap( cx, y + 67.0f, 26.0f, keyNo, 1.0f ) + 9.0f;
	RSD_Text( RSF_TEXTB, 17.0f, cx, y + 86.0f, RSD_LEFT, 0.0f, rsdWhite, 1.0f, 0, va( "%s  %d", SC_L( "Não", "No" ), no ) );
	if ( may && ( keyYes <= 0 || keyNo <= 0 ) )
		RSD_Text( RSF_TEXT, 15.0f, x + w - 18.0f, y + 86.0f, RSD_RIGHT, 0.0f, rsdWhite, 0.75f, 0, SC_L( "ESC, Votação", "ESC, Vote" ) );
	RSD_Rect( x, y + h - 3.0f, w * left, 3.0f, rsdCyan, 1.0f );
	return y + h + 12.0f;
}

void CG_RsVotes( void ) {
	const int	team = cgs.clientinfo[cg.clientNum].team, t = team == TEAM_RED ? 0 : team == TEAM_BLUE ? 1 : -1;
	char		what[256];
	float		y = 190.0f;

	SC_View( RSD_LEFT, RSD_LEFT );
	if ( cgs.voteTime ) {
		if ( cgs.voteModified ) {
			cgs.voteModified = qfalse;
			trap->S_StartLocalSound( cgs.media.talkSound, CHAN_LOCAL_SOUND );
		}
		SC_VoteText( cgs.voteString, what, sizeof( what ) );
		y = SC_VotePanel( y, SC_L( "VOTAÇÃO", "VOTE" ), what, cgs.voteTime, cgs.voteYes, cgs.voteNo, "vote yes", "vote no", team != TEAM_SPECTATOR ? qtrue : qfalse );
	}
	if ( t >= 0 && cgs.teamVoteTime[t] ) {
		const char *v = cgs.teamVoteString[t], *sp = strchr( v, ' ' );

		cgs.teamVoteModified[t] = qfalse;
		Q_strncpyz( what, v, sizeof( what ) );
		if ( strstr( v, "leader" ) && sp && atoi( sp + 1 ) >= 0 && atoi( sp + 1 ) < MAX_CLIENTS )
			Com_sprintf( what, sizeof( what ), SC_L( "Novo líder: %s", "New leader: %s" ), cgs.clientinfo[atoi( sp + 1 )].name );
		SC_VotePanel( y, SC_L( "VOTAÇÃO DA EQUIPE", "TEAM VOTE" ), what, cgs.teamVoteTime[t], cgs.teamVoteYes[t], cgs.teamVoteNo[t], "teamvote yes", "teamvote no", qtrue );
	}
}

extern int forcePowerSorted[NUM_FORCE_POWERS];

void CG_RsHolocrons( void ) {
	const int	bits = cg.snap->ps.holocronBits;
	float		y = 320.0f;
	int			i;

	if ( !bits || cg.snap->ps.zoomMode || cgs.clientinfo[cg.snap->ps.clientNum].team == TEAM_SPECTATOR )
		return;
	SC_View( RSD_LEFT, RSD_LEFT );
	RSD_Text( RSF_CAPS, 15.0f, SC_LEFT, y - 12.0f, RSD_LEFT, 0.14f, rsdCyan, 1.0f, RSD_SHADOW, "HOLOCRONS" );
	for ( i = 0; i < NUM_FORCE_POWERS; i++ ) {
		const int power = forcePowerSorted[i];

		if ( !( bits & ( 1 << power ) ) )
			continue;
		RSD_Para( SC_LEFT, y, 58.0f, 46.0f, 8.0f, rsdInk, 0.72f );
		RSD_ParaLine( SC_LEFT, y, 58.0f, 46.0f, 8.0f, 1.4f, rsdCyan, 0.8f );
		CG_RsIcon( RS_ICON_FORCE + power, SC_LEFT + 29.0f, y + 23.0f, 34.0f, rsdWhite, 1.0f );
		RSD_Text( RSF_TEXTB, 17.0f, SC_LEFT + 70.0f, y + 29.0f, RSD_LEFT, 0.0f, rsdWhite, 0.9f, RSD_SHADOW, CG_RsForceName( power ) );
		y += 52.0f;
	}
}

// poderes de duração ligados agora, em cima da vida
void CG_RsActivePowers( void ) {
	const int	bits = ( 1 << FP_HEAL ) | ( 1 << FP_SPEED ) | ( 1 << FP_TELEPATHY ) | ( 1 << FP_RAGE ) | ( 1 << FP_PROTECT ) | ( 1 << FP_ABSORB ) | ( 1 << FP_SEE );
	const int	on = cg.snap->ps.fd.forcePowersActive & bits;
	const float	y = rs_hudPosture.integer && rs_hudStyle.integer == 1 ? 890.0f : 904.0f;
	float		x = 106.0f;
	int			i;

	if ( cg.snap->ps.zoomMode || cgs.clientinfo[cg.snap->ps.clientNum].team == TEAM_SPECTATOR || cg.snap->ps.stats[STAT_HEALTH] <= 0 || cg.predictedPlayerState.m_iVehicleNum )
		return;
	RSD_Screen( cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, qfalse );
	RSD_View( RSD_LEFT, RSD_RIGHT, SC_Scale(), rs_hudX.value * 2.25f, rs_hudY.value * 2.25f );
	for ( i = 0; i <= NUM_FORCE_POWERS; i++ ) {
		const qboolean	tired = i == NUM_FORCE_POWERS ? qtrue : qfalse;		// recuperando da fúria
		const int		power = tired ? FP_RAGE : forcePowerSorted[i];
		const float		*c = tired ? rsdAmber : ( power == FP_RAGE ) ? rsdRed : rsdCyan;

		if ( tired ? cg.snap->ps.fd.forceRageRecoveryTime <= cg.time : !( on & ( 1 << power ) ) )
			continue;
		RSD_Para( x, y, 46.0f, 38.0f, 7.0f, rsdInk, 0.76f );
		CG_RsIcon( RS_ICON_FORCE + power, x + 23.0f, y + 19.0f, 30.0f, tired ? rsdAmber : rsdWhite, tired ? 0.8f : 1.0f );
		RSD_Para( x - 1.5f, y + 40.0f, 38.0f, 3.5f, 2.0f, c, 0.7f + 0.3f * sinf( cg.time * 0.006f ) );
		x += 52.0f;
	}
}

/*
===========================================================================
Direita, em cima da arma: combustíveis e barras de tempo
===========================================================================
*/

extern int		cg_genericTimerBar, cg_genericTimerDur;
extern vec4_t	cg_genericTimerColor;

static float SC_Meter( float y, int icon, const char *name, float frac, const vec4_t color ) {
	const float w = 190.0f;

	frac = Com_Clamp( 0.0f, 1.0f, frac );
	RSD_Text( RSF_CAPS, 15.0f, SC_RIGHT - 40.0f, y - 8.0f, RSD_RIGHT, 0.12f, rsdWhite, 0.9f, RSD_SHADOW, name );
	CG_RsBar( SC_RIGHT - 40.0f - w, y, w, 9.0f, frac, 0.0f, frac < 0.2f ? rsdRed : color, rsdRed, 0, 1.0f, qtrue );
	CG_RsIcon( icon, SC_RIGHT - 14.0f, y - 3.0f, 32.0f, rsdWhite, 0.95f );
	return y - 46.0f;
}

void CG_RsMeters( void ) {
	const playerState_t	*ps = &cg.snap->ps;
	float				y = 868.0f;

	if ( ps->stats[STAT_HEALTH] <= 0 || ps->persistant[PERS_TEAM] == TEAM_SPECTATOR || cg.predictedPlayerState.m_iVehicleNum )
		return;
	SC_View( RSD_RIGHT, RSD_RIGHT );
	if ( cg.predictedPlayerState.emplacedIndex > 0 ) {
		const entityState_t *es = &cg_entities[cg.predictedPlayerState.emplacedIndex].currentState;
		if ( es->weapon == WP_NONE && es->maxhealth > 0 )
			y = SC_Meter( y, RS_ICON_ITEM + HI_EWEB, "E-WEB", (float)es->health / es->maxhealth, rsdWhite );
	}
	if ( ps->jetpackFuel < 100 )
		y = SC_Meter( y, RS_ICON_ITEM + HI_JETPACK, SC_L( "MOCHILA A JATO", "JETPACK" ), ps->jetpackFuel / 100.0f, rsdCyan );
	if ( ps->cloakFuel < 100 )
		y = SC_Meter( y, RS_ICON_ITEM + HI_CLOAK, SC_L( "CAMUFLAGEM", "CLOAK" ), ps->cloakFuel / 100.0f, rsdCyan );
	if ( cg_genericTimerBar > cg.time && cg_genericTimerDur > 0 ) {
		vec4_t c;
		VectorCopy( cg_genericTimerColor, c );
		c[3] = 1.0f;
		SC_Meter( y, RS_ICON_CLOCK, SC_L( "TEMPO", "TIME" ), (float)( cg_genericTimerBar - cg.time ) / cg_genericTimerDur, c );
	}
}

/*
===========================================================================
Item pego
===========================================================================
*/

static const char *SC_ItemText( const gitem_t *item, int *icon ) {
	static const struct { int ammo, icon; const char *pt, *en; } ammo[] = {
		{ AMMO_BLASTER, RS_ICON_AMMO, "Células de blaster", "Blaster pack" }, { AMMO_POWERCELL, RS_ICON_AMMO, "Célula de energia", "Power cell" },
		{ AMMO_METAL_BOLTS, RS_ICON_AMMO, "Projéteis metálicos", "Metallic bolts" }, { AMMO_ROCKETS, RS_ICON_MISSILE, "Mísseis", "Rockets" },
		{ AMMO_THERMAL, RS_ICON_WEAPON + WP_THERMAL, "Detonadores térmicos", "Thermal detonators" }, { AMMO_TRIPMINE, RS_ICON_WEAPON + WP_TRIP_MINE, "Minas laser", "Trip mines" },
		{ AMMO_DETPACK, RS_ICON_WEAPON + WP_DET_PACK, "Cargas de demolição", "Det packs" },
	};
	size_t i;

	switch ( item->giType ) {
	case IT_WEAPON:
		*icon = RS_ICON_WEAPON + item->giTag;
		return CG_RsWeaponName( item->giTag );
	case IT_AMMO:
		for ( i = 0; i < ARRAY_LEN( ammo ); i++ )
			if ( ammo[i].ammo == item->giTag ) {
				*icon = ammo[i].icon;
				return SC_L( ammo[i].pt, ammo[i].en );
			}
		*icon = RS_ICON_AMMO;
		return SC_L( "Munição", "Ammo" );
	case IT_ARMOR:
		*icon = RS_ICON_FORCE + FP_PROTECT;
		return item->quantity > 50 ? SC_L( "Escudo grande", "Large shield" ) : SC_L( "Escudo", "Shield" );
	case IT_HEALTH:
		*icon = RS_ICON_FORCE + FP_HEAL;
		return SC_L( "Vida", "Health" );
	case IT_HOLDABLE:
		*icon = RS_ICON_ITEM + item->giTag;
		return CG_RsItemName( item->giTag );
	case IT_TEAM:
		*icon = RS_ICON_FLAG;
		return SC_L( "Bandeira", "Flag" );
	case IT_POWERUP:
	default:
		switch ( item->giTag ) {
		case PW_FORCE_ENLIGHTENED_LIGHT:	*icon = RS_ICON_LIGHT; return SC_L( "Iluminação Jedi", "Jedi enlightenment" );
		case PW_FORCE_ENLIGHTENED_DARK:		*icon = RS_ICON_DARK; return SC_L( "Iluminação Sith", "Dark enlightenment" );
		case PW_FORCE_BOON:					*icon = RS_ICON_BOON; return SC_L( "Dádiva da Força", "Force boon" );
		case PW_YSALAMIRI:					*icon = RS_ICON_YSALAMIRI; return "Ysalamiri";
		default:							*icon = RS_ICON_BOON; return SC_L( "Item", "Item" );
		}
	}
}

void CG_RsPickup( void ) {
	const int	age = cg.time - cg.itemPickupTime;
	const char	*name;
	int			icon = RS_ICON_BOON;
	float		alpha, x, y = 806.0f;

	if ( !cg.itemPickup || !cg.itemPickupTime || age < 0 || age > 3000 || cg.itemPickup >= bg_numItems )
		return;
	name = SC_ItemText( &bg_itemlist[cg.itemPickup], &icon );
	if ( !name[0] )
		return;
	alpha = age < 120 ? age / 120.0f : age > 2500 ? ( 3000 - age ) / 500.0f : 1.0f;
	SC_View( RSD_MID, RSD_RIGHT );
	x = 960.0f - ( RSD_TextWidth( RSF_TEXTB, 21.0f, 0.0f, 0, name ) + 44.0f ) * 0.5f;
	RSD_Plate( 960.0f, y, 260.0f, 40.0f, 0.55f * alpha );
	CG_RsIcon( icon, x + 16.0f, y, 32.0f, rsdCyan, alpha );
	RSD_Text( RSF_TEXTB, 21.0f, x + 44.0f, y + 7.5f, RSD_LEFT, 0.0f, rsdWhite, alpha, RSD_SHADOW, name );
}

/*
===========================================================================
Em volta da mira: vida do alvo, nome, travamento do lança-mísseis
===========================================================================
*/

// barra embaixo da mira; n = quantas já foram desenhadas. x, y na tela virtual
void CG_RsCrossBar( float x, float y, int n, float frac, const vec4_t color, int icon ) {
	const float w = 116.0f;

	if ( frac <= 0.0f )
		return;
	SC_View( RSD_MID, RSD_MID );
	RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
	RSD_FromVirtual( &x, &y );
	RSD_Zoom( x, y, SC_Scale() );
	y += 30.0f + n * 14.0f;
	CG_RsBar( x - w * 0.5f, y, w, 8.0f, frac, 0.0f, color, rsdRed, 0, 1.0f, qfalse );
	if ( icon >= 0 )
		CG_RsIcon( icon, x - w * 0.5f - 20.0f, y + 4.0f, 26.0f, color, 1.0f );
}

// de quem é: do meu time, do outro, ou de ninguém
const vec_t *CG_RsOwnerColor( int teamowner ) {
	if ( !teamowner || cgs.gametype < GT_TEAM )
		return rsdWhite;
	return teamowner == cg.predictedPlayerState.persistant[PERS_TEAM] ? rsdCyan : rsdRed;
}

// quando a mira passa por algo que a Força empurra ou puxa
void CG_RsPushable( float x, float y ) {
	int i;

	SC_View( RSD_MID, RSD_MID );
	RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
	RSD_FromVirtual( &x, &y );
	RSD_Zoom( x, y, SC_Scale() );
	for ( i = 0; i < 4; i++ ) {
		const float a = i * (float)M_PI * 0.5f + (float)M_PI * 0.25f, r = 30.0f + 3.0f * sinf( cg.time * 0.006f );
		RSD_Arc( x, y, r, a - 0.35f, a + 0.35f, 2.4f, rsdCyan, 0.85f );
	}
	RSD_Text( RSF_CAPS, 15.0f, x, y + 62.0f, RSD_MID, 0.12f, rsdCyan, 0.9f, RSD_SHADOW, SC_L( "EMPURRAR OU PUXAR", "PUSH OR PULL" ) );
}

// nome de quem está na mira. relation: 1 aliado, 0 outro, -1 fora do seu duelo
void CG_RsAimedName( const char *name, int client, int relation, qboolean pilot, float alpha ) {
	const entityState_t *es = &cg_entities[client].currentState;

	// quem já está com a barra de Postura na cabeça tem o nome nela
	if ( rs_hudEnemy.integer && rsParams.rs_enable && !pilot && ( es->userInt1 || RS_UnpackPosture( es ) > 0.0f ) && Distance( cg_entities[client].lerpOrigin, cg.refdef.vieworg ) < 650.0f )
		return;
	SC_View( RSD_MID, RSD_MID );
	RSD_Text( RSF_TEXTB, 21.0f, 960.0f, 400.0f, RSD_MID, 0.0f, relation > 0 ? rsdCyan : rsdWhite, relation < 0 ? 0.45f * alpha : alpha, RSD_SHADOW | RSD_COLORS, name );
	if ( pilot )
		RSD_Text( RSF_CAPS, 15.0f, 960.0f, 421.0f, RSD_MID, 0.14f, rsdWhite, 0.8f * alpha, RSD_SHADOW, SC_L( "PILOTO", "PILOT" ) );
	else if ( relation == 0 )	// losango vermelho: adversário
		RSD_Dia( 960.0f, 412.0f, 3.5f, 4.5f, rsdRed, alpha );
}

// travamento do lança-mísseis: oito arcos que se completam em volta do alvo
void CG_RsLock( const vec3_t org, int steps, float radius ) {
	vec3_t	at;
	float	x, y, r;
	int		i;

	VectorCopy( org, at );
	if ( !CG_WorldCoordToScreenCoordFloat( at, &x, &y ) )
		return;
	SC_View( RSD_MID, RSD_MID );
	RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
	RSD_FromVirtual( &x, &y );
	r = radius < 34.0f ? 34.0f : radius > 190.0f ? 190.0f : radius;
	for ( i = 0; i < 8; i++ ) {
		const float	a0 = i * (float)M_PI * 0.25f + 0.07f, a1 = ( i + 1 ) * (float)M_PI * 0.25f - 0.07f;
		RSD_Arc( x, y, r, a0, a1, i < steps ? 8.0f : 4.5f, rsdBlack, 0.4f );
		RSD_Arc( x, y, r, a0, a1, i < steps ? 5.0f : 2.0f, i < steps ? rsdRed : rsdWhite, i < steps ? 1.0f : 0.35f );
	}
	if ( steps >= 8 )
		RSD_Text( RSF_BOLD, 20.0f, x, y - r - 16.0f, RSD_MID, 0.16f, rsdRed, 0.7f + 0.3f * sinf( cg.time * 0.02f ), RSD_SHADOW, SC_L( "TRAVADO", "LOCKED" ) );
}

/*
===========================================================================
Conexão
===========================================================================
*/

#define SC_LAGCOLS	64

static void SC_Disconnected( void ) {
	usercmd_t	cmd;
	float		a;

	if ( cg.mMapChange ) {
		SC_View( RSD_MID, RSD_LEFT );
		RSD_Plate( 960.0f, 262.0f, 480.0f, 90.0f, 0.75f );
		RSD_Text( RSF_BOLD, 34.0f, 960.0f, 262.0f, RSD_MID, 0.12f, rsdWhite, 1.0f, RSD_SHADOW, SC_L( "TROCANDO DE MAPA", "CHANGING MAPS" ) );
		RSD_Text( RSF_TEXT, 19.0f, 960.0f, 294.0f, RSD_MID, 0.0f, rsdWhite, 0.85f, RSD_SHADOW, SC_L( "Só um momento...", "Just a moment..." ) );
		return;
	}
	trap->GetUserCmd( trap->GetCurrentCmdNumber() - CG_RsCmdBackup( trap->GetCurrentCmdNumber() ) + 1, &cmd );	// EternalJK guarda mais comandos
	if ( cmd.serverTime <= cg.snap->ps.commandTime || cmd.serverTime > cg.time )
		return;		// o segundo caso é um map_restart
	a = 0.65f + 0.35f * sinf( trap->Milliseconds() * 0.006f );
	SC_View( RSD_MID, RSD_LEFT );
	RSD_Plate( 960.0f, 262.0f, 480.0f, 90.0f, 0.75f );
	RSD_Dia( 960.0f, 214.0f, 10.0f, 13.0f, rsdAmber, a );
	RSD_Text( RSF_BOLD, 34.0f, 960.0f, 262.0f, RSD_MID, 0.12f, rsdAmber, 1.0f, RSD_SHADOW, SC_L( "CONEXÃO INTERROMPIDA", "CONNECTION INTERRUPTED" ) );
	RSD_Text( RSF_TEXT, 19.0f, 960.0f, 294.0f, RSD_MID, 0.0f, rsdWhite, 0.85f, RSD_SHADOW, SC_L( "O servidor parou de responder.", "The server stopped responding." ) );
}

// cg_lagometer: em cima, o quanto o quadro está adiantado ou atrasado; embaixo, a resposta do servidor
void CG_RsLagometer( void ) {
	const float	w = 192.0f, h = 92.0f, x = SC_RIGHT - 192.0f, y = 600.0f, mid = y + 34.0f, col = w / SC_LAGCOLS;
	int			i;

	if ( cg_lagometer.integer && !cgs.localServer ) {
		SC_View( RSD_RIGHT, RSD_RIGHT );
		RSD_Rect( x, y, w, h, rsdInk, 0.66f );
		RSD_Rect( x, mid, w, 1.0f, rsdWhite, 0.25f );
		for ( i = 0; i < SC_LAGCOLS; i++ ) {
			int		frame, snap, flags;
			float	v;

			CG_RsLagSample( i, &frame, &snap, &flags );
			v = Com_Clamp( -1.0f, 1.0f, frame / 300.0f ) * 26.0f;
			if ( v > 0.0f )
				RSD_Rect( x + w - ( i + 1 ) * col, mid - v, col, v, rsdAmber, 0.95f );
			else if ( v < 0.0f )
				RSD_Rect( x + w - ( i + 1 ) * col, mid, col, -v, rsdBlue, 0.95f );
			if ( snap < 0 )
				RSD_Rect( x + w - ( i + 1 ) * col, y + h - 40.0f, col, 40.0f, rsdRed, 0.95f );	// perdido
			else {
				v = Com_Clamp( 0.0f, 1.0f, snap / 300.0f ) * 40.0f;
				RSD_Rect( x + w - ( i + 1 ) * col, y + h - v, col, v, ( flags & SNAPFLAG_RATE_DELAYED ) ? rsdAmber : rsdCyan, 0.95f );
			}
		}
		if ( cg.snap->ping < 999 )
			RSD_Text( RSF_MONO, 15.0f, x + 6.0f, y + 16.0f, RSD_LEFT, 0.0f, rsdWhite, 0.9f, 0, va( "%d ms", cg.snap->ping ) );
		if ( cg_noPredict.integer || g_synchronousClients.integer )
			RSD_Text( RSF_MONO, 13.0f, x + w - 6.0f, y + 16.0f, RSD_RIGHT, 0.0f, rsdAmber, 0.9f, 0, "sync" );
	}
	SC_Disconnected();
}

/*
===========================================================================
Textos: avisos no centro e chat
===========================================================================
*/

/*
Quebra um texto para caber em width, sem cortar palavra, e chama draw em cada
linha. A cor (^1, ^2...) continua na linha de baixo. Devolve quantas linhas.
*/
static int SC_Wrap( rsdFont_t font, float size, const char *text, float width, int maxLines, char out[][512] ) {
	char	line[512], color[3] = "";
	int		n = 0;

	while ( *text && n < maxLines ) {
		int		len = 0, space = -1, start;
		const char *s = text;

		line[0] = 0;
		if ( color[0] )
			Q_strncpyz( line, color, sizeof( line ) );
		len = start = (int)strlen( line );
		while ( *s && *s != '\n' && len < (int)sizeof( line ) - 2 ) {
			line[len++] = *s++;
			line[len] = 0;
			if ( s[-1] == ' ' )
				space = (int)( s - text );
			if ( RSD_TextWidth( font, size, 0.0f, RSD_COLORS, line ) > width && s - text > 1 ) {
				if ( space > 0 )
					s = text + space;
				else
					s--;
				line[start + ( s - text )] = 0;
				break;
			}
		}
		Q_strncpyz( out[n], line, sizeof( out[n] ) );
		for ( len = 0; line[len]; len++ )
			if ( line[len] == '^' && line[len + 1] >= '0' && line[len + 1] <= '9' ) {
				color[0] = '^';
				color[1] = line[len + 1];
				color[2] = 0;
			}
		n++;
		if ( *s == '\n' )
			s++;
		if ( s == text )	// nunca parado
			s++;
		text = s;
	}
	return n;
}

void CG_RsCenterString( void ) {
	static char	lines[8][512];
	float		*fade, y, wide = 0.0f;
	int			i, n;

	if ( !cg.centerPrintTime || !cg.centerPrint[0] )
		return;
	fade = CG_FadeColor( cg.centerPrintTime, 1000 * cg_centerTime.value );
	if ( !fade )
		return;
	SC_View( RSD_MID, RSD_MID );
	RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
	n = SC_Wrap( RSF_TEXTB, 26.0f, cg.centerPrint, 900.0f, 8, lines );
	while ( n > 0 && !lines[n - 1][0] )
		n--;
	if ( !n )
		return;
	for ( i = 0; i < n; i++ ) {
		const float w = RSD_TextWidth( RSF_TEXTB, 26.0f, 0.0f, RSD_COLORS, lines[i] );
		if ( w > wide )
			wide = w;
	}
	y = cg.centerPrintY * 2.25f - n * 18.0f;
	if ( y < 170.0f )
		y = 170.0f;
	RSD_Plate( 960.0f, y + n * 18.0f, wide * 0.5f + 130.0f, 34.0f + n * 26.0f, 0.55f * fade[3] );
	for ( i = 0; i < n; i++, y += 36.0f )
		RSD_Text( RSF_TEXTB, 26.0f, 960.0f, y + 27.0f, RSD_MID, 0.0f, rsdWhite, fade[3], RSD_SHADOW | RSD_COLORS, lines[i] );
}

#define SC_CHATLINES	12

void CG_RsChat( void ) {
	static char			lines[SC_CHATLINES][512];
	const chatBoxItem_t	*show[MAX_CHATBOX_ITEMS];
	const float			size = 20.0f * Com_Clamp( 0.5f, 3.0f, rs_hudChatScale.value ), pitch = size * 1.42f;
	float				y;
	int					i, j, n = 0;

	if ( !cg_chatBox.integer )
		return;
	for ( i = 0; i < MAX_CHATBOX_ITEMS; i++ ) {
		const chatBoxItem_t *c = &cg.chatItems[i];

		if ( c->time < cg.time || !c->string[0] )
			continue;
		for ( j = n++; j > 0 && show[j - 1]->time > c->time; j-- )
			show[j] = show[j - 1];
		show[j] = c;
	}
	if ( !n )
		return;
	RSD_Screen( cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, qfalse );
	RSD_View( RSD_LEFT, RSD_RIGHT, 1.0f, 0.0f, 0.0f );
	y = cg.scoreBoardShowing ? 1050.0f : cg_chatBoxHeight.integer * 2.25f;
	// de baixo para cima: a mais nova embaixo
	for ( i = n - 1; i >= 0; i-- ) {
		const int	left = show[i]->time - cg.time, count = SC_Wrap( RSF_TEXTB, size, show[i]->string, 820.0f, SC_CHATLINES, lines );
		const float	alpha = left < 600 ? left / 600.0f : 1.0f;

		for ( j = count - 1; j >= 0; j--, y -= pitch ) {
			if ( y < 200.0f )
				return;
			RSD_Rect( SC_LEFT - 12.0f, y - pitch * 0.74f, RSD_TextWidth( RSF_TEXTB, size, 0.0f, RSD_COLORS, lines[j] ) + 24.0f, pitch, rsdInk, 0.42f * alpha );
			RSD_Text( RSF_TEXTB, size, SC_LEFT, y, RSD_LEFT, 0.0f, rsdWhite, alpha, RSD_SHADOW | RSD_COLORS, lines[j] );
		}
		y -= pitch * 0.18f;
	}
}

void CG_ChatBox_AddString( char *text ) {
	chatBoxItem_t *chat = &cg.chatItems[cg.chatItemActive];

	if ( cg_chatBox.integer <= 0 )
		return;
	memset( chat, 0, sizeof( *chat ) );
	Q_strncpyz( chat->string, text, sizeof( chat->string ) );
	chat->time = cg.time + cg_chatBox.integer;
	cg.chatItemActive = ( cg.chatItemActive + 1 ) % MAX_CHATBOX_ITEMS;
}
