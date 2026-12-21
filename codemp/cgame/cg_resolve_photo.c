/*
===========================================================================
RESOLVE — câmera em terceira pessoa e Photo mode (1.0.4)

Câmera de jogo
  As cvars de câmera do JKA (cg_thirdPersonRange, ...VertOffset,
  ...HorzOffset, ...Angle, ...PitchOffset, ...CameraDamp, ...TargetDamp)
  ficam livres para o jogador; a câmera de ombro (HorzOffset) deixou de ser
  cheat. O servidor limita a distância e o ombro (rs_camMaxRange,
  rs_camMaxSide), e a câmera não atravessa parede. Presets: /rs_cam.

Photo mode (/rs_photo, F8 nas teclas recomendadas)
  Câmera livre ou em órbita, lente em mm, inclinação, filtros de cor,
  vinheta, grão, faixas de cinema, guias de composição, até 3 luzes,
  brilho das lâminas, esconder você e os outros, marca d'água, 3 memórias
  de enquadramento, foto em JPG ou PNG sem a interface, e um caminho de
  câmera que vira vídeo curto (AVI do próprio motor, comando "video").
  Congela de verdade em demos (cl_freezeDemo) e no próprio jogo contra bots
  (cl_paused: o motor pausa o servidor local quando só há um humano).
  Em servidor de outra pessoa não congela, e a câmera fica perto do jogador
  (rs_photoMaxRange); o servidor pode desligar o modo (rs_photoOnline 0).

Nada aqui mexe no motor: só cvars e comandos que ele já tem.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"
#include "rs_hud.h"
#include "ui/keycodes.h"

#define RS_PH_PATHMAX		16
#define RS_PH_LIGHTS		3
#define RS_PH_MEMS			3
#define RS_PH_FOV_MIN		6.0f
#define RS_PH_FOV_MAX		110.0f
#define RS_PH_ROLL_SPEED	40.0f		// graus por segundo com Q/E
#define RS_PH_BOX			4.0f		// meia caixa da câmera contra paredes

typedef struct {
	vec3_t	org;
	vec3_t	ang;
	float	fovY;
} rsCamKey_t;

typedef enum {
	RS_FREEZE_NONE,
	RS_FREEZE_DEMO,			// cl_freezeDemo
	RS_FREEZE_PAUSE			// cl_paused com o servidor local pausado
} rsFreeze_t;

typedef enum {
	RS_PLAY_NONE,
	RS_PLAY_PREVIEW,
	RS_PLAY_RECORD
} rsPlay_t;

// cores das luzes de estúdio
static const struct { const char *pt, *en; float r, g, b; } rsPhLightColors[] = {
	{ "Branca",	"White",	1.00f, 1.00f, 1.00f },
	{ "Quente",	"Warm",		1.00f, 0.72f, 0.42f },
	{ "Fria",	"Cool",		0.55f, 0.75f, 1.00f },
	{ "Sith",	"Sith",		1.00f, 0.15f, 0.12f },
	{ "Jedi",	"Jedi",		0.20f, 0.55f, 1.00f },
	{ "Verde",	"Green",	0.25f, 1.00f, 0.35f },
	{ "Roxa",	"Purple",	0.72f, 0.30f, 1.00f }
};
#define RS_PH_NUMCOLORS ( (int)ARRAY_LEN( rsPhLightColors ) )

// filtros: até duas passadas de mistura sobre a tela inteira
typedef enum { RS_BL_NONE, RS_BL_MUL, RS_BL_ADD, RS_BL_DBL } rsBlend_t;
static const struct { const char *pt, *en; struct { rsBlend_t b; float r, g, bl; } pass[2]; } rsPhFilters[] = {
	{ "Nenhum",	"None",		{ { RS_BL_NONE, 0, 0, 0 },				{ RS_BL_NONE, 0, 0, 0 } } },
	{ "Quente",	"Warm",		{ { RS_BL_MUL, 1.00f, 0.90f, 0.74f },	{ RS_BL_ADD, 0.045f, 0.025f, 0.0f } } },
	{ "Frio",	"Cool",		{ { RS_BL_MUL, 0.80f, 0.91f, 1.00f },	{ RS_BL_ADD, 0.0f, 0.01f, 0.035f } } },
	{ "Sépia",	"Sepia",	{ { RS_BL_MUL, 0.98f, 0.80f, 0.58f },	{ RS_BL_ADD, 0.07f, 0.05f, 0.03f } } },
	{ "Noir",	"Noir",		{ { RS_BL_MUL, 0.70f, 0.73f, 0.78f },	{ RS_BL_DBL, 0.56f, 0.56f, 0.56f } } },
	{ "Sith",	"Sith",		{ { RS_BL_MUL, 1.00f, 0.52f, 0.50f },	{ RS_BL_ADD, 0.06f, 0.0f, 0.0f } } },
	{ "Jedi",	"Jedi",		{ { RS_BL_MUL, 0.62f, 0.82f, 1.00f },	{ RS_BL_ADD, 0.0f, 0.02f, 0.06f } } },
	{ "Vívido",	"Vivid",	{ { RS_BL_DBL, 0.60f, 0.60f, 0.60f },	{ RS_BL_NONE, 0, 0, 0 } } }
};
#define RS_PH_NUMFILTERS ( (int)ARRAY_LEN( rsPhFilters ) )

// proporções das faixas de cinema (largura / altura)
static const struct { const char *pt, *en; float ratio; } rsPhBars[] = {
	{ "Nenhuma",		"None",			0.0f },
	{ "2.39:1",			"2.39:1",		2.39f },
	{ "1.85:1",			"1.85:1",		1.85f },
	{ "4:3",			"4:3",			4.0f / 3.0f },
	{ "1:1",			"1:1",			1.0f },
	{ "Vertical 9:16",	"Vertical 9:16", 9.0f / 16.0f }
};
#define RS_PH_NUMBARS ( (int)ARRAY_LEN( rsPhBars ) )

// lentes em mm (35 mm, altura do quadro 24 mm)
static const int rsPhLenses[] = { 12, 16, 20, 24, 28, 35, 50, 70, 85, 105, 135, 200 };
#define RS_PH_NUMLENSES ( (int)ARRAY_LEN( rsPhLenses ) )

// linhas do painel
typedef enum {
	RS_ROW_LENS, RS_ROW_ROLL, RS_ROW_SPEED, RS_ROW_MODE, RS_ROW_TARGET,
	RS_ROW_FILTER, RS_ROW_VIGNETTE, RS_ROW_GRAIN, RS_ROW_BARS, RS_ROW_GUIDE,
	RS_ROW_LIGHT, RS_ROW_LIGHTCOLOR, RS_ROW_LIGHTPOWER, RS_ROW_GLOW,
	RS_ROW_SELF, RS_ROW_OTHERS, RS_ROW_MARK, RS_ROW_FORMAT,
	RS_ROW_PATH, RS_ROW_DURATION, RS_ROW_VIDEOTIME, RS_ROW_PREVIEW, RS_ROW_RECORD,
	RS_ROW_SHOT,
	RS_ROW_COUNT
} rsPhRow_t;

static struct {
	qboolean	active;
	rsFreeze_t	freeze;
	int			pauseWait;			// quadros esperando o servidor local pausar
	qboolean	online;				// servidor de outra pessoa

	vec3_t		org, ang;			// ang[ROLL] = inclinação
	float		fovY;				// campo de visão vertical
	float		fovStart;			// o da câmera do jogo, para o R
	qboolean	orbit;
	int			target;				// cliente da órbita
	float		orbitDist;

	int			lastMs;
	float		mdx, mdy;
	float		sens, mYaw, mPitch;

	qboolean	panel;
	int			row;

	int			shot;				// contagem regressiva da foto (quadros sem interface)
	char		shotFile[MAX_QPATH];
	char		jpegQuality[16];

	char		msg[160];
	int			msgMs;

	rsCamKey_t	mem[RS_PH_MEMS];
	qboolean	memOk[RS_PH_MEMS];

	rsCamKey_t	path[RS_PH_PATHMAX];
	int			pathN;
	rsPlay_t	play;
	float		playMs;
	qboolean	videoLive;			// vídeo com o tempo andando (só em demo)
	int			videoUnfrozen;		// o que foi descongelado para o vídeo
	char		videoFile[MAX_QPATH];
	char		aviFps[16];
	qboolean	playStarted;		// o primeiro quadro do caminho é o ponto 1, sem avançar
	qboolean	seq;				// fora de demo: quadros JPG em vez do AVI do motor
	int			seqFrame;
	int			hideUi;				// quadros sem interface depois de gravar (o último quadro gravado sai limpo)

	vec3_t		lightOrg[RS_PH_LIGHTS];
	int			lightColor[RS_PH_LIGHTS];
	float		lightPower[RS_PH_LIGHTS];
	int			lightN, lightNext;
	int			curColor;
	float		curPower;

	float		glow, glowSaved;
	qboolean	glowTouched;

	qboolean	hideSelf, hideOthers;
	int			step;				// demo: quadros andando antes de congelar de novo
	int			grainSeed;
} ph;

static qhandle_t rsPhShMul, rsPhShAdd, rsPhShDbl, rsPhShVignette, rsPhShGrain, rsPhShDiamond;

/*
===========================================================================
Utilidades
===========================================================================
*/

static int RS_PhCvarInt( const char *name ) {
	char buf[32];
	trap->Cvar_VariableStringBuffer( name, buf, sizeof( buf ) );
	return atoi( buf );
}

static float RS_PhCvarFloat( const char *name ) {
	char buf[32];
	trap->Cvar_VariableStringBuffer( name, buf, sizeof( buf ) );
	return (float)atof( buf );
}

static qboolean RS_PhPT( void ) {
	char lang[8];
	lang[0] = 0;
	trap->Cvar_VariableStringBuffer( "ui_rsLang", lang, sizeof( lang ) );
	return !Q_stricmpn( lang, "pt", 2 ) ? qtrue : qfalse;
}
#define RS_PL( pt, en )	( RS_PhPT() ? ( pt ) : ( en ) )

// textos do código estão em UTF-8; as fontes do Resolve desenham Latin-1
static void RS_PhLatin1( const char *in, char *out, int size ) {
	int o = 0;
	const unsigned char *p = (const unsigned char *)in;

	while ( *p && o < size - 1 ) {
		if ( p[0] == 0xC2 && p[1] ) {
			out[o++] = (char)p[1];
			p += 2;
		} else if ( p[0] == 0xC3 && p[1] ) {
			out[o++] = (char)( p[1] + 0x40 );
			p += 2;
		} else if ( p[0] >= 0x80 ) {
			// fora do Latin-1: pula a sequência inteira
			p++;
			while ( ( *p & 0xC0 ) == 0x80 )
				p++;
		} else {
			out[o++] = (char)*p++;
		}
	}
	out[o] = 0;
}

static void RS_PhMessage( const char *fmt, ... ) {
	va_list ap;
	char text[160];

	va_start( ap, fmt );
	Q_vsnprintf( text, sizeof( text ), fmt, ap );
	va_end( ap );
	Q_strncpyz( ph.msg, text, sizeof( ph.msg ) );
	ph.msgMs = trap->Milliseconds();
}

static float RS_PhLensMM( float fovY ) {
	return 12.0f / tanf( DEG2RAD( fovY ) * 0.5f );
}

static float RS_PhFovFromMM( float mm ) {
	return RAD2DEG( 2.0f * atanf( 12.0f / mm ) );
}

static qboolean RS_PhLocalServer( void ) {
	return RS_PhCvarInt( "sv_running" ) ? qtrue : qfalse;
}

static int RS_PhSelf( void ) {
	return cg.snap ? cg.snap->ps.clientNum : cg.clientNum;
}

static void RS_PhTargetPos( int client, vec3_t out ) {
	centity_t *cent;

	if ( client < 0 || client >= MAX_CLIENTS )
		client = RS_PhSelf();
	cent = &cg_entities[client];
	if ( client == RS_PhSelf() && !cg.demoPlayback && cg.snap ) {
		VectorCopy( cg.predictedPlayerState.origin, out );
	} else {
		VectorCopy( cent->lerpOrigin, out );
	}
	out[2] += 24.0f;
}

static qboolean RS_PhTargetValid( int client ) {
	if ( client < 0 || client >= MAX_CLIENTS )
		return qfalse;
	if ( client == RS_PhSelf() )
		return qtrue;
	if ( !cgs.clientinfo[client].infoValid || !cg_entities[client].currentValid )
		return qfalse;
	return qtrue;
}

// âncora do limite de distância: onde o jogador (ou quem a demo segue) está
static void RS_PhAnchor( vec3_t out ) {
	if ( cg.snap ) {
		VectorCopy( cg.demoPlayback ? cg.snap->ps.origin : cg.predictedPlayerState.origin, out );
		out[2] += cg.snap->ps.viewheight;
	} else {
		VectorCopy( ph.org, out );
	}
}

static float RS_PhMaxRange( void ) {
	if ( ph.online )
		return (float)( rsParams.rs_photoMaxRange > 0 ? rsParams.rs_photoMaxRange : 160 );
	return rs_photoRange.value > 0.0f ? rs_photoRange.value : 0.0f;
}

static void RS_PhClampRange( vec3_t org ) {
	vec3_t anchor, d;
	float max = RS_PhMaxRange(), len;

	if ( max <= 0.0f )
		return;
	RS_PhAnchor( anchor );
	VectorSubtract( org, anchor, d );
	len = VectorLength( d );
	if ( len > max ) {
		VectorScale( d, max / len, d );
		VectorAdd( anchor, d, org );
	}
}

// move a câmera sem atravessar parede, deslizando nos eixos quando bate
static void RS_PhMove( vec3_t org, const vec3_t delta ) {
	static const vec3_t mins = { -RS_PH_BOX, -RS_PH_BOX, -RS_PH_BOX };
	static const vec3_t maxs = { RS_PH_BOX, RS_PH_BOX, RS_PH_BOX };
	trace_t tr;
	vec3_t end;
	int i;

	VectorAdd( org, delta, end );
	CG_Trace( &tr, org, mins, maxs, end, RS_PhSelf(), MASK_SOLID );
	if ( !tr.startsolid && tr.fraction >= 1.0f ) {
		VectorCopy( end, org );
		return;
	}
	if ( tr.startsolid ) {	// já dentro de algo (raro): deixa sair
		VectorCopy( end, org );
		return;
	}
	for ( i = 0; i < 3; i++ ) {
		vec3_t axisEnd;
		if ( delta[i] == 0.0f )
			continue;
		VectorCopy( org, axisEnd );
		axisEnd[i] += delta[i];
		CG_Trace( &tr, org, mins, maxs, axisEnd, RS_PhSelf(), MASK_SOLID );
		VectorCopy( tr.endpos, org );
	}
}

/*
===========================================================================
Câmera de jogo (terceira pessoa)
===========================================================================
*/

float CG_RsCamRange( float want ) {
	float max = (float)rsParams.rs_camMaxRange;

	if ( max > 0.0f && fabsf( want ) > max )
		return want < 0.0f ? -max : max;
	return want;
}

float CG_RsCamSide( float want ) {
	float max = (float)rsParams.rs_camMaxSide;

	if ( max >= 0.0f && fabsf( want ) > max )
		return want < 0.0f ? -max : max;
	return want;
}

// o tempo parou (pausa, demo congelada, menu): a suavização da câmera não anda, então ela
// vai direto para a posição pedida, senão mudar a distância no menu não apareceria
qboolean CG_RsCamFrozen( void ) {
	static int lastTime = -1, same = 0;

	if ( cg.time == lastTime ) {
		if ( same < 1000 )
			same++;
	} else {
		same = 0;
		lastTime = cg.time;
	}
	return same >= 2 ? qtrue : qfalse;
}

// /rs_cam [padrao|ombro|cinematica|duelo]
void CG_RsCam_f( void ) {
	static const char *presets[] = { "padrao", "ombro", "cinematica", "duelo" };
	const char *arg = CG_Argv( 1 );
	int i;

	for ( i = 0; i < (int)ARRAY_LEN( presets ); i++ ) {
		if ( !Q_stricmp( arg, presets[i] ) ) {
			trap->SendConsoleCommand( va( "exec resolve_cam_%s.cfg\n", presets[i] ) );
			return;
		}
	}
	trap->Print( "^3RESOLVE^7 /rs_cam padrao | ombro | cinematica | duelo\n" );
	trap->Print( "  distancia %s (limite do servidor %d), altura %s, ombro %s (limite %d), angulo %s, inclinacao %s\n",
		cg_thirdPersonRange.string, rsParams.rs_camMaxRange, cg_thirdPersonVertOffset.string, cg_thirdPersonHorzOffset.string,
		rsParams.rs_camMaxSide, cg_thirdPersonAngle.string, cg_thirdPersonPitchOffset.string );
}

/*
===========================================================================
Entrar e sair
===========================================================================
*/

qboolean CG_RsPhotoActive( void ) {
	return ph.active;
}

static void RS_PhSetGlow( float v ) {
	if ( v < 0.25f ) v = 0.25f;
	if ( v > 4.0f ) v = 4.0f;
	ph.glow = v;
	ph.glowTouched = qtrue;
	trap->Cvar_Set( "r_DynamicGlowIntensity", va( "%.2f", v ) );
}

static void RS_PhStopPlay( qboolean finished ) {
	if ( ph.play == RS_PLAY_RECORD ) {
		if ( ph.seq ) {
			if ( finished )
				RS_PhMessage( RS_PL( "%d quadros JPG em screenshots/%s/", "%d JPG frames in screenshots/%s/" ), ph.seqFrame, ph.videoFile );
		} else {
			trap->SendConsoleCommand( "stopvideo\n" );
			if ( ph.aviFps[0] )
				trap->Cvar_Set( "cl_aviFrameRate", ph.aviFps );
			if ( finished )
				RS_PhMessage( "%s videos/%s.avi", RS_PL( "Vídeo salvo em", "Video saved to" ), ph.videoFile );
		}
		ph.hideUi = 3;
	}
	ph.seq = qfalse;
	ph.playStarted = qfalse;
	// o tempo que andou para o vídeo volta a parar
	if ( ph.videoUnfrozen == RS_FREEZE_DEMO )
		trap->Cvar_Set( "cl_freezeDemo", "1" );
	else if ( ph.videoUnfrozen == RS_FREEZE_PAUSE )
		trap->Cvar_Set( "cl_paused", "1" );
	ph.videoUnfrozen = RS_FREEZE_NONE;
	ph.play = RS_PLAY_NONE;
	ph.playMs = 0;
}

void CG_RsPhotoExit( void ) {
	if ( !ph.active )
		return;
	RS_PhStopPlay( qfalse );
	if ( ph.freeze == RS_FREEZE_DEMO || cg.demoPlayback )
		trap->Cvar_Set( "cl_freezeDemo", "0" );
	if ( ph.freeze == RS_FREEZE_PAUSE || ph.pauseWait )
		trap->Cvar_Set( "cl_paused", "0" );
	if ( ph.jpegQuality[0] )
		trap->Cvar_Set( "r_screenshotJpegQuality", ph.jpegQuality );
	ph.jpegQuality[0] = 0;
	if ( ph.glowTouched )
		trap->Cvar_Set( "r_DynamicGlowIntensity", va( "%.2f", ph.glowSaved ) );
	trap->Key_SetCatcher( trap->Key_GetCatcher() & ~KEYCATCH_CGAME );
	ph.active = qfalse;
	ph.freeze = RS_FREEZE_NONE;
	ph.pauseWait = 0;
	ph.shot = 0;
}

static void RS_PhEnter( void ) {
	qboolean local = RS_PhLocalServer();

	if ( !cg.snap ) {
		return;
	}
	ph.online = ( !cg.demoPlayback && !local ) ? qtrue : qfalse;
	if ( ph.online && !rsParams.rs_photoOnline ) {
		CG_CenterPrint( RS_PL( "Photo mode desligado neste servidor", "Photo mode is off on this server" ), SCREEN_HEIGHT * 0.30f, BIGCHAR_WIDTH );
		return;
	}

	rsPhShMul		= trap->R_RegisterShaderNoMip( "gfx/rs/photo_mul" );
	rsPhShAdd		= trap->R_RegisterShaderNoMip( "gfx/rs/photo_add" );
	rsPhShDbl		= trap->R_RegisterShaderNoMip( "gfx/rs/photo_dbl" );
	rsPhShVignette	= trap->R_RegisterShaderNoMip( "gfx/rs/photo_vignette" );
	rsPhShGrain		= trap->R_RegisterShaderNoMip( "gfx/rs/photo_grain" );
	rsPhShDiamond	= trap->R_RegisterShaderNoMip( "gfx/rs/diamond" );

	// começa exatamente onde a câmera do jogo estava
	VectorCopy( cg.refdef.vieworg, ph.org );
	VectorCopy( cg.refdef.viewangles, ph.ang );
	ph.ang[ROLL] = 0.0f;
	ph.fovY = cg.refdef.fov_y > 1.0f ? cg.refdef.fov_y : 59.0f;
	ph.fovStart = ph.fovY;
	ph.orbit = qfalse;
	ph.target = RS_PhSelf();
	{
		vec3_t t;
		RS_PhTargetPos( ph.target, t );
		ph.orbitDist = Distance( t, ph.org );
		if ( ph.orbitDist < 40.0f )
			ph.orbitDist = 90.0f;
	}
	ph.mdx = ph.mdy = 0.0f;
	ph.sens = RS_PhCvarFloat( "sensitivity" );
	ph.mYaw = RS_PhCvarFloat( "m_yaw" );
	ph.mPitch = RS_PhCvarFloat( "m_pitch" );
	if ( ph.sens <= 0.0f ) ph.sens = 5.0f;
	if ( ph.mYaw == 0.0f ) ph.mYaw = 0.022f;
	if ( ph.mPitch == 0.0f ) ph.mPitch = 0.022f;
	ph.lastMs = trap->Milliseconds();
	ph.panel = qtrue;
	ph.shot = 0;
	ph.play = RS_PLAY_NONE;
	ph.step = 0;
	ph.glowSaved = RS_PhCvarFloat( "r_DynamicGlowIntensity" );
	ph.glow = ph.glowSaved > 0.0f ? ph.glowSaved : 1.13f;
	ph.glowTouched = qfalse;
	if ( ph.curPower <= 0.0f )
		ph.curPower = 300.0f;
	ph.jpegQuality[0] = 0;
	ph.active = qtrue;

	// congelar: demo e o próprio jogo com um humano só (o motor pausa o servidor local)
	ph.freeze = RS_FREEZE_NONE;
	ph.pauseWait = 0;
	if ( cg.demoPlayback ) {
		trap->Cvar_Set( "cl_freezeDemo", "1" );
		ph.freeze = RS_FREEZE_DEMO;
	} else if ( local ) {
		trap->Cvar_Set( "cl_paused", "1" );
		ph.pauseWait = 1;
	}

	trap->Key_SetCatcher( trap->Key_GetCatcher() | KEYCATCH_CGAME );
	RS_PhMessage( "%s", RS_PL( "Photo mode: Esc para sair", "Photo mode: Esc to leave" ) );
}

// /rs_photo: liga e desliga
void CG_RsPhoto_f( void ) {
	if ( ph.active )
		CG_RsPhotoExit();
	else
		RS_PhEnter();
}

/*
===========================================================================
Foto, memórias, caminho de câmera
===========================================================================
*/

static void RS_PhFileName( char *out, int size ) {
	qtime_t t;
	char map[MAX_QPATH];
	const char *base = COM_SkipPath( cgs.mapname );

	COM_StripExtension( base, map, sizeof( map ) );
	trap->RealTime( &t );
	Com_sprintf( out, size, "resolve_%s_%04d-%02d-%02d_%02d-%02d-%02d", map[0] ? map : "mapa",
		t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec );
}

static void RS_PhTakeShot( void ) {
	if ( ph.shot || ph.play )
		return;
	RS_PhFileName( ph.shotFile, sizeof( ph.shotFile ) );
	ph.shot = 5;	// quadros sem interface antes e depois da captura
}

// chamada a cada quadro: some com a interface, captura, e mostra onde ficou
static void RS_PhShotFrame( void ) {
	if ( !ph.shot )
		return;
	ph.shot--;
	if ( ph.shot == 3 ) {
		if ( rs_photoFormat.integer == 1 ) {
			trap->SendConsoleCommand( va( "screenshot_png %s\n", ph.shotFile ) );
		} else {
			if ( !ph.jpegQuality[0] )
				trap->Cvar_VariableStringBuffer( "r_screenshotJpegQuality", ph.jpegQuality, sizeof( ph.jpegQuality ) );
			trap->Cvar_Set( "r_screenshotJpegQuality", "95" );
			trap->SendConsoleCommand( va( "screenshot %s\n", ph.shotFile ) );
		}
	} else if ( ph.shot == 0 ) {
		RS_PhMessage( "%s screenshots/%s.%s", RS_PL( "Foto salva em", "Photo saved to" ), ph.shotFile,
			rs_photoFormat.integer == 1 ? "png" : "jpg" );
	}
}

static void RS_PhSaveKey( rsCamKey_t *k ) {
	VectorCopy( ph.org, k->org );
	VectorCopy( ph.ang, k->ang );
	k->fovY = ph.fovY;
}

static void RS_PhLoadKey( const rsCamKey_t *k ) {
	VectorCopy( k->org, ph.org );
	VectorCopy( k->ang, ph.ang );
	ph.fovY = k->fovY;
	ph.orbit = qfalse;
}

static void RS_PhAddPathPoint( void ) {
	if ( ph.pathN >= RS_PH_PATHMAX ) {
		RS_PhMessage( RS_PL( "Caminho cheio (%d pontos)", "Path is full (%d points)" ), RS_PH_PATHMAX );
		return;
	}
	RS_PhSaveKey( &ph.path[ph.pathN] );
	// ângulos sem voltas: o próximo ponto gira pelo caminho mais curto em relação ao anterior
	if ( ph.pathN > 0 ) {
		int i;
		for ( i = 0; i < 3; i++ ) {
			float prev = ph.path[ph.pathN - 1].ang[i];
			ph.path[ph.pathN].ang[i] = prev + AngleNormalize180( ph.path[ph.pathN].ang[i] - prev );
		}
	}
	ph.pathN++;
	RS_PhMessage( RS_PL( "Ponto %d do caminho", "Path point %d" ), ph.pathN );
}

static float RS_PhCatmull( float p0, float p1, float p2, float p3, float t ) {
	float t2 = t * t, t3 = t2 * t;
	return 0.5f * ( 2.0f * p1 + ( -p0 + p2 ) * t + ( 2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3 ) * t2 + ( -p0 + 3.0f * p1 - 3.0f * p2 + p3 ) * t3 );
}

// posição no caminho em u de 0 a 1, com começo e fim suaves
static void RS_PhPathEval( const rsCamKey_t *keys, int n, float u, rsCamKey_t *out ) {
	float s, f;
	int seg, i;
	const rsCamKey_t *k0, *k1, *k2, *k3;

	if ( n <= 0 )
		return;
	if ( n == 1 ) {
		*out = keys[0];
		return;
	}
	if ( u < 0.0f ) u = 0.0f;
	if ( u > 1.0f ) u = 1.0f;
	u = u * u * ( 3.0f - 2.0f * u );	// suaviza a entrada e a saída
	s = u * ( n - 1 );
	seg = (int)s;
	if ( seg >= n - 1 )
		seg = n - 2;
	f = s - seg;
	k1 = &keys[seg];
	k2 = &keys[seg + 1];
	k0 = seg > 0 ? &keys[seg - 1] : k1;
	k3 = seg + 2 < n ? &keys[seg + 2] : k2;
	for ( i = 0; i < 3; i++ ) {
		out->org[i] = RS_PhCatmull( k0->org[i], k1->org[i], k2->org[i], k3->org[i], f );
		out->ang[i] = RS_PhCatmull( k0->ang[i], k1->ang[i], k2->ang[i], k3->ang[i], f );
	}
	out->fovY = RS_PhCatmull( k0->fovY, k1->fovY, k2->fovY, k3->fovY, f );
	if ( out->fovY < RS_PH_FOV_MIN ) out->fovY = RS_PH_FOV_MIN;
	if ( out->fovY > RS_PH_FOV_MAX ) out->fovY = RS_PH_FOV_MAX;
}

static void RS_PhStartPlay( qboolean record ) {
	if ( ph.pathN < 2 ) {
		RS_PhMessage( "%s", RS_PL( "Marque pelo menos 2 pontos com K", "Mark at least 2 points with K" ) );
		return;
	}
	if ( ph.shot || ph.play )
		return;
	// o gravador de AVI do motor só funciona tocando demo; contra bots, com a cena congelada, cada
	// quadro vira um JPG (o tempo não anda, então a demora para gravar não aparece no vídeo)
	if ( record && !cg.demoPlayback && ph.freeze != RS_FREEZE_PAUSE ) {
		RS_PhMessage( "%s", RS_PL( "Vídeo: grave uma demo (/record) e use o Photo mode nela, ou jogue contra bots",
			"Video: record a demo (/record) and use Photo mode on it, or play against bots" ) );
		return;
	}
	ph.playMs = 0;
	ph.playStarted = qfalse;
	ph.orbit = qfalse;
	ph.videoUnfrozen = RS_FREEZE_NONE;
	ph.seq = qfalse;
	ph.seqFrame = 0;
	if ( record ) {
		int fps = Com_Clampi( 10, 60, rs_photoVideoFps.integer );
		RS_PhFileName( ph.videoFile, sizeof( ph.videoFile ) );
		if ( cg.demoPlayback ) {
			trap->Cvar_VariableStringBuffer( "cl_aviFrameRate", ph.aviFps, sizeof( ph.aviFps ) );
			trap->Cvar_Set( "cl_aviFrameRate", va( "%d", fps ) );
			trap->SendConsoleCommand( va( "video %s\n", ph.videoFile ) );
		} else {
			ph.seq = qtrue;
			if ( !ph.jpegQuality[0] )
				trap->Cvar_VariableStringBuffer( "r_screenshotJpegQuality", ph.jpegQuality, sizeof( ph.jpegQuality ) );
			trap->Cvar_Set( "r_screenshotJpegQuality", "95" );
		}
		ph.play = RS_PLAY_RECORD;
	} else {
		ph.play = RS_PLAY_PREVIEW;
	}
	// vídeo com o tempo andando (demo): solta a demo só enquanto o caminho toca
	if ( ph.videoLive && ph.freeze == RS_FREEZE_DEMO ) {
		trap->Cvar_Set( "cl_freezeDemo", "0" );
		ph.videoUnfrozen = RS_FREEZE_DEMO;
	}
}

static void RS_PhAddLight( void ) {
	int i = ph.lightNext;

	VectorCopy( ph.org, ph.lightOrg[i] );
	ph.lightColor[i] = ph.curColor;
	ph.lightPower[i] = ph.curPower;
	ph.lightNext = ( i + 1 ) % RS_PH_LIGHTS;
	if ( ph.lightN < RS_PH_LIGHTS )
		ph.lightN++;
	RS_PhMessage( RS_PL( "Luz %d colocada aqui", "Light %d placed here" ), i + 1 );
}

static int RS_PhNextTarget( int from, int dir ) {
	int i, c = from;

	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		c = ( c + dir + MAX_CLIENTS ) % MAX_CLIENTS;
		if ( RS_PhTargetValid( c ) )
			return c;
	}
	return RS_PhSelf();
}

/*
===========================================================================
Painel: valores e mudanças
===========================================================================
*/

static qboolean RS_PhRowEnabled( int row ) {
	switch ( row ) {
	case RS_ROW_TARGET:		return ph.orbit;
	case RS_ROW_VIDEOTIME:	return ph.freeze == RS_FREEZE_DEMO;
	case RS_ROW_GLOW:		return RS_PhCvarInt( "r_DynamicGlow" ) ? qtrue : qfalse;
	default:				return qtrue;
	}
}

static void RS_PhSetCvarInt( const char *name, int v, int lo, int hi, qboolean wrap ) {
	if ( v < lo ) v = wrap ? hi : lo;
	if ( v > hi ) v = wrap ? lo : hi;
	trap->Cvar_Set( name, va( "%d", v ) );
}

static void RS_PhLens( int dir ) {
	float mm = RS_PhLensMM( ph.fovY );
	int i, best = 0;

	for ( i = 0; i < RS_PH_NUMLENSES; i++ ) {
		if ( fabsf( rsPhLenses[i] - mm ) < fabsf( rsPhLenses[best] - mm ) )
			best = i;
	}
	// já fora de uma lente da lista: vai para a mais próxima na direção pedida
	if ( dir > 0 && rsPhLenses[best] <= mm + 0.5f ) best++;
	else if ( dir < 0 && rsPhLenses[best] >= mm - 0.5f ) best--;
	if ( best < 0 ) best = 0;
	if ( best >= RS_PH_NUMLENSES ) best = RS_PH_NUMLENSES - 1;
	ph.fovY = RS_PhFovFromMM( (float)rsPhLenses[best] );
}

static void RS_PhChange( int row, int dir ) {
	switch ( row ) {
	case RS_ROW_LENS:		RS_PhLens( dir ); break;
	case RS_ROW_ROLL:
		ph.ang[ROLL] = 5.0f * roundf( ( ph.ang[ROLL] + 5.0f * dir ) / 5.0f );
		if ( ph.ang[ROLL] > 90.0f ) ph.ang[ROLL] = 90.0f;
		if ( ph.ang[ROLL] < -90.0f ) ph.ang[ROLL] = -90.0f;
		break;
	case RS_ROW_SPEED:		RS_PhSetCvarInt( "rs_photoSpeed", rs_photoSpeed.integer + 40 * dir, 40, 1200, qfalse ); break;
	case RS_ROW_MODE:
		ph.orbit = !ph.orbit;
		if ( ph.orbit ) {
			vec3_t t;
			RS_PhTargetPos( ph.target, t );
			ph.orbitDist = Distance( t, ph.org );
			if ( ph.orbitDist < 24.0f ) ph.orbitDist = 90.0f;
		}
		break;
	case RS_ROW_TARGET:		ph.target = RS_PhNextTarget( ph.target, dir ); break;
	case RS_ROW_FILTER:		RS_PhSetCvarInt( "rs_photoFilter", rs_photoFilter.integer + dir, 0, RS_PH_NUMFILTERS - 1, qtrue ); break;
	case RS_ROW_VIGNETTE:	RS_PhSetCvarInt( "rs_photoVignette", rs_photoVignette.integer + 10 * dir, 0, 100, qfalse ); break;
	case RS_ROW_GRAIN:		RS_PhSetCvarInt( "rs_photoGrain", rs_photoGrain.integer + dir, 0, 2, qtrue ); break;
	case RS_ROW_BARS:		RS_PhSetCvarInt( "rs_photoBars", rs_photoBars.integer + dir, 0, RS_PH_NUMBARS - 1, qtrue ); break;
	case RS_ROW_GUIDE:		RS_PhSetCvarInt( "rs_photoGuide", rs_photoGuide.integer + dir, 0, 3, qtrue ); break;
	case RS_ROW_LIGHT:
		if ( dir > 0 ) RS_PhAddLight();
		else if ( ph.lightN ) { ph.lightN = 0; ph.lightNext = 0; RS_PhMessage( "%s", RS_PL( "Luzes apagadas", "Lights removed" ) ); }
		break;
	case RS_ROW_LIGHTCOLOR:
		ph.curColor = ( ph.curColor + dir + RS_PH_NUMCOLORS ) % RS_PH_NUMCOLORS;
		if ( ph.lightN ) ph.lightColor[( ph.lightNext + RS_PH_LIGHTS - 1 ) % RS_PH_LIGHTS] = ph.curColor;
		break;
	case RS_ROW_LIGHTPOWER:
		ph.curPower += 50.0f * dir;
		if ( ph.curPower < 50.0f ) ph.curPower = 50.0f;
		if ( ph.curPower > 1500.0f ) ph.curPower = 1500.0f;
		if ( ph.lightN ) ph.lightPower[( ph.lightNext + RS_PH_LIGHTS - 1 ) % RS_PH_LIGHTS] = ph.curPower;
		break;
	case RS_ROW_GLOW:		RS_PhSetGlow( ph.glow + 0.25f * dir ); break;
	case RS_ROW_SELF:		ph.hideSelf = !ph.hideSelf; break;
	case RS_ROW_OTHERS:		ph.hideOthers = !ph.hideOthers; break;
	case RS_ROW_MARK:		RS_PhSetCvarInt( "rs_photoMark", !rs_photoMark.integer, 0, 1, qfalse ); break;
	case RS_ROW_FORMAT:		RS_PhSetCvarInt( "rs_photoFormat", !rs_photoFormat.integer, 0, 1, qfalse ); break;
	case RS_ROW_PATH:
		if ( dir > 0 ) RS_PhAddPathPoint();
		else if ( ph.pathN ) { ph.pathN--; RS_PhMessage( RS_PL( "Caminho: %d pontos", "Path: %d points" ), ph.pathN ); }
		break;
	case RS_ROW_DURATION:	RS_PhSetCvarInt( "rs_photoVideoTime", rs_photoVideoTime.integer + dir, 2, 20, qfalse ); break;
	case RS_ROW_VIDEOTIME:	ph.videoLive = !ph.videoLive; break;
	case RS_ROW_PREVIEW:	RS_PhStartPlay( qfalse ); break;
	case RS_ROW_RECORD:		RS_PhStartPlay( qtrue ); break;
	case RS_ROW_SHOT:		RS_PhTakeShot(); break;
	default:				break;
	}
}

// texto e valor de cada linha (Latin-1 já convertido pelo desenho)
static void RS_PhRowText( int row, const char **label, char *val, int size ) {
	qboolean pt = RS_PhPT();
	val[0] = 0;
	switch ( row ) {
	case RS_ROW_LENS:
		*label = pt ? "Lente" : "Lens";
		Com_sprintf( val, size, "%d mm  (%d°)", (int)( RS_PhLensMM( ph.fovY ) + 0.5f ), (int)( ph.fovY + 0.5f ) );
		break;
	case RS_ROW_ROLL:		*label = pt ? "Inclinação" : "Roll"; Com_sprintf( val, size, "%d°", (int)roundf( ph.ang[ROLL] ) ); break;
	case RS_ROW_SPEED:		*label = pt ? "Velocidade" : "Speed"; Com_sprintf( val, size, "%d", rs_photoSpeed.integer ); break;
	case RS_ROW_MODE:		*label = pt ? "Câmera" : "Camera"; Q_strncpyz( val, ph.orbit ? ( pt ? "Órbita" : "Orbit" ) : ( pt ? "Livre" : "Free" ), size ); break;
	case RS_ROW_TARGET:
		*label = pt ? "Alvo da órbita" : "Orbit target";
		if ( ph.target == RS_PhSelf() )
			Q_strncpyz( val, pt ? "Você" : "You", size );
		else {
			Q_strncpyz( val, cgs.clientinfo[ph.target].name, size );
			Q_CleanStr( val );
		}
		break;
	case RS_ROW_FILTER:
		*label = pt ? "Filtro" : "Filter";
		Q_strncpyz( val, pt ? rsPhFilters[Com_Clampi( 0, RS_PH_NUMFILTERS - 1, rs_photoFilter.integer )].pt
			: rsPhFilters[Com_Clampi( 0, RS_PH_NUMFILTERS - 1, rs_photoFilter.integer )].en, size );
		break;
	case RS_ROW_VIGNETTE:	*label = pt ? "Vinheta" : "Vignette"; Com_sprintf( val, size, "%d%%", rs_photoVignette.integer ); break;
	case RS_ROW_GRAIN:
		*label = pt ? "Grão de filme" : "Film grain";
		Q_strncpyz( val, rs_photoGrain.integer == 2 ? ( pt ? "Forte" : "Strong" ) : rs_photoGrain.integer == 1 ? ( pt ? "Leve" : "Light" ) : ( pt ? "Desligado" : "Off" ), size );
		break;
	case RS_ROW_BARS:
		*label = pt ? "Faixas de cinema" : "Letterbox";
		Q_strncpyz( val, pt ? rsPhBars[Com_Clampi( 0, RS_PH_NUMBARS - 1, rs_photoBars.integer )].pt
			: rsPhBars[Com_Clampi( 0, RS_PH_NUMBARS - 1, rs_photoBars.integer )].en, size );
		break;
	case RS_ROW_GUIDE: {
		static const char *gpt[] = { "Nenhum", "Terços", "Proporção áurea", "Centro" };
		static const char *gen[] = { "None", "Thirds", "Golden ratio", "Center" };
		*label = pt ? "Guia (só na tela)" : "Guide (screen only)";
		Q_strncpyz( val, ( pt ? gpt : gen )[Com_Clampi( 0, 3, rs_photoGuide.integer )], size );
		break;
	}
	case RS_ROW_LIGHT:		*label = pt ? "Pôr luz aqui  (Enter)" : "Place light here  (Enter)"; Com_sprintf( val, size, "%d/%d", ph.lightN, RS_PH_LIGHTS ); break;
	case RS_ROW_LIGHTCOLOR:	*label = pt ? "Cor da luz" : "Light color"; Q_strncpyz( val, pt ? rsPhLightColors[ph.curColor].pt : rsPhLightColors[ph.curColor].en, size ); break;
	case RS_ROW_LIGHTPOWER:	*label = pt ? "Força da luz" : "Light power"; Com_sprintf( val, size, "%d", (int)ph.curPower ); break;
	case RS_ROW_GLOW:
		*label = pt ? "Brilho das lâminas" : "Blade glow";
		if ( RS_PhRowEnabled( row ) ) Com_sprintf( val, size, "%.2f", ph.glow );
		else Q_strncpyz( val, pt ? "brilho dinâmico desligado" : "dynamic glow is off", size );
		break;
	case RS_ROW_SELF:		*label = pt ? "Você" : "You"; Q_strncpyz( val, ph.hideSelf ? ( pt ? "Escondido" : "Hidden" ) : ( pt ? "Visível" : "Visible" ), size ); break;
	case RS_ROW_OTHERS:		*label = pt ? "Outros personagens" : "Other characters"; Q_strncpyz( val, ph.hideOthers ? ( pt ? "Escondidos" : "Hidden" ) : ( pt ? "Visíveis" : "Visible" ), size ); break;
	case RS_ROW_MARK:		*label = pt ? "Marca RESOLVE" : "RESOLVE mark"; Q_strncpyz( val, rs_photoMark.integer ? ( pt ? "Ligada" : "On" ) : ( pt ? "Desligada" : "Off" ), size ); break;
	case RS_ROW_FORMAT:		*label = pt ? "Formato da foto" : "Photo format"; Q_strncpyz( val, rs_photoFormat.integer == 1 ? "PNG" : "JPG", size ); break;
	case RS_ROW_PATH:		*label = pt ? "Pontos do caminho  (K)" : "Path points  (K)"; Com_sprintf( val, size, "%d/%d", ph.pathN, RS_PH_PATHMAX ); break;
	case RS_ROW_DURATION:	*label = pt ? "Duração do vídeo" : "Video length"; Com_sprintf( val, size, "%d s", rs_photoVideoTime.integer ); break;
	case RS_ROW_VIDEOTIME:
		*label = pt ? "Tempo no vídeo" : "Time in video";
		if ( ph.freeze != RS_FREEZE_DEMO ) Q_strncpyz( val, ph.freeze == RS_FREEZE_PAUSE ? ( pt ? "congelado" : "frozen" ) : ( pt ? "só em demo" : "demos only" ), size );
		else Q_strncpyz( val, ph.videoLive ? ( pt ? "Andando" : "Running" ) : ( pt ? "Congelado" : "Frozen" ), size );
		break;
	case RS_ROW_PREVIEW:	*label = pt ? "Prévia do caminho  (L)" : "Preview path  (L)"; break;
	case RS_ROW_RECORD:		*label = pt ? "Gravar vídeo  (V)" : "Record video  (V)"; break;
	case RS_ROW_SHOT:		*label = pt ? "Tirar foto  (clique)" : "Take photo  (click)"; break;
	default:				*label = ""; break;
	}
}

/*
===========================================================================
Teclado e mouse (KEYCATCH_CGAME)
===========================================================================
*/

static qboolean RS_PhKeyIs( int key, int low ) {
	return ( key == low || key == low - A_LOW_A + A_CAP_A ) ? qtrue : qfalse;
}

static qboolean RS_PhCtrl( void ) {
	return ( trap->Key_IsDown( A_CTRL ) || trap->Key_IsDown( A_CTRL2 ) ) ? qtrue : qfalse;
}

qboolean CG_RsPhotoKey( int key, qboolean down ) {
	int toggle;

	if ( !ph.active )
		return qfalse;
	if ( !down )
		return qtrue;

	// durante a prévia ou o vídeo, qualquer tecla interrompe
	if ( ph.play ) {
		RS_PhStopPlay( qfalse );
		RS_PhMessage( "%s", RS_PL( "Caminho interrompido", "Path stopped" ) );
		return qtrue;
	}

	toggle = trap->Key_GetKey( "rs_photo" );
	if ( key == toggle && key > 0 ) {
		CG_RsPhotoExit();
		return qtrue;
	}

	if ( key == A_MOUSE1 || key == A_PRINTSCREEN || key == A_F12 ) {
		RS_PhTakeShot();
		return qtrue;
	}
	if ( key == A_MOUSE2 || key == A_TAB ) {
		ph.panel = !ph.panel;
		return qtrue;
	}
	if ( key == A_MWHEELUP || key == A_MWHEELDOWN ) {
		float step = ph.fovY * 0.06f;
		if ( ph.orbit && RS_PhCtrl() ) {
			ph.orbitDist *= key == A_MWHEELUP ? 0.9f : 1.1f;
			return qtrue;
		}
		ph.fovY += key == A_MWHEELUP ? -step : step;
		if ( ph.fovY < RS_PH_FOV_MIN ) ph.fovY = RS_PH_FOV_MIN;
		if ( ph.fovY > RS_PH_FOV_MAX ) ph.fovY = RS_PH_FOV_MAX;
		return qtrue;
	}
	if ( key == A_CURSOR_UP || key == A_CURSOR_DOWN ) {
		int d = key == A_CURSOR_UP ? -1 : 1, i;
		ph.panel = qtrue;
		for ( i = 0; i < RS_ROW_COUNT; i++ ) {
			ph.row = ( ph.row + d + RS_ROW_COUNT ) % RS_ROW_COUNT;
			if ( RS_PhRowEnabled( ph.row ) )
				break;
		}
		return qtrue;
	}
	if ( key == A_CURSOR_LEFT || key == A_CURSOR_RIGHT ) {
		ph.panel = qtrue;
		if ( RS_PhRowEnabled( ph.row ) )
			RS_PhChange( ph.row, key == A_CURSOR_LEFT ? -1 : 1 );
		return qtrue;
	}
	if ( key == A_ENTER || key == A_KP_ENTER ) {
		if ( RS_PhRowEnabled( ph.row ) )
			RS_PhChange( ph.row, 1 );
		return qtrue;
	}
	if ( key == A_BACKSPACE ) {
		if ( ph.row == RS_ROW_LIGHT || ph.row == RS_ROW_PATH )
			RS_PhChange( ph.row, -1 );
		return qtrue;
	}
	if ( key >= A_1 && key <= A_3 ) {
		int m = key - A_1;
		if ( RS_PhCtrl() ) {
			RS_PhSaveKey( &ph.mem[m] );
			ph.memOk[m] = qtrue;
			RS_PhMessage( RS_PL( "Enquadramento %d guardado", "Framing %d saved" ), m + 1 );
		} else if ( ph.memOk[m] ) {
			RS_PhLoadKey( &ph.mem[m] );
			RS_PhMessage( RS_PL( "Enquadramento %d", "Framing %d" ), m + 1 );
		} else {
			RS_PhMessage( RS_PL( "Ctrl+%d guarda este enquadramento", "Ctrl+%d saves this framing" ), m + 1 );
		}
		return qtrue;
	}
	if ( key == A_PERIOD ) {
		if ( ph.freeze == RS_FREEZE_DEMO ) {
			trap->Cvar_Set( "cl_freezeDemo", "0" );
			ph.step = 2;
		}
		return qtrue;
	}
	if ( RS_PhKeyIs( key, A_LOW_F ) ) { RS_PhChange( RS_ROW_MODE, 1 ); return qtrue; }
	if ( RS_PhKeyIs( key, A_LOW_T ) ) { ph.target = RS_PhNextTarget( ph.target, 1 ); if ( !ph.orbit ) RS_PhChange( RS_ROW_MODE, 1 ); return qtrue; }
	if ( RS_PhKeyIs( key, A_LOW_K ) ) { RS_PhAddPathPoint(); return qtrue; }
	if ( RS_PhKeyIs( key, A_LOW_L ) ) { RS_PhStartPlay( qfalse ); return qtrue; }
	if ( RS_PhKeyIs( key, A_LOW_V ) ) { RS_PhStartPlay( qtrue ); return qtrue; }
	if ( RS_PhKeyIs( key, A_LOW_R ) ) { ph.ang[ROLL] = 0.0f; ph.fovY = ph.fovStart; RS_PhMessage( "%s", RS_PL( "Lente e inclinação de volta ao normal", "Lens and roll reset" ) ); return qtrue; }
	if ( RS_PhKeyIs( key, A_LOW_H ) ) { ph.hideSelf = !ph.hideSelf; return qtrue; }
	return qtrue;
}

qboolean CG_RsPhotoMouse( int dx, int dy ) {
	if ( !ph.active )
		return qfalse;
	ph.mdx += dx;
	ph.mdy += dy;
	return qtrue;
}

// tecla do comando do jogador, ou a letra padrão se o comando não tiver tecla
static qboolean RS_PhHeld( const char *bind, int low ) {
	if ( bind && bind[0] ) {
		int k = trap->Key_GetKey( bind );
		if ( k > 0 && trap->Key_IsDown( k ) )
			return qtrue;
	}
	if ( low && ( trap->Key_IsDown( low ) || trap->Key_IsDown( low - A_LOW_A + A_CAP_A ) ) )
		return qtrue;
	return qfalse;
}

/*
===========================================================================
Quadro: estado, movimento, vista
===========================================================================
*/

// antes de CG_CalcViewValues: decide se o próprio personagem aparece
void CG_RsPhotoFrame( void ) {
	int now, dt;
	float sec, playStep;

	if ( !ph.active )
		return;

	// Esc (o motor tira a captura de teclas) ou um menu aberto: sai
	if ( !( trap->Key_GetCatcher() & KEYCATCH_CGAME ) || ( trap->Key_GetCatcher() & KEYCATCH_UI ) ) {
		CG_RsPhotoExit();
		return;
	}

	// o motor só pausa o servidor local com um humano: confere se pausou
	if ( ph.pauseWait ) {
		if ( RS_PhCvarInt( "sv_paused" ) ) {
			ph.freeze = RS_FREEZE_PAUSE;
			ph.pauseWait = 0;
		} else if ( ++ph.pauseWait > 12 ) {
			trap->Cvar_Set( "cl_paused", "0" );
			ph.pauseWait = 0;
			RS_PhMessage( "%s", RS_PL( "Há outro jogador no seu servidor: a cena não congela", "Another player is on your server: the scene won't freeze" ) );
		}
	}

	// demo: '.' anda dois quadros e congela de novo
	if ( ph.step && --ph.step == 0 && ph.freeze == RS_FREEZE_DEMO )
		trap->Cvar_Set( "cl_freezeDemo", "1" );

	cg.renderingThirdPerson = ph.hideSelf ? qfalse : qtrue;

	now = trap->Milliseconds();
	dt = now - ph.lastMs;
	ph.lastMs = now;
	if ( ph.play == RS_PLAY_RECORD ) {
		// gravando: o motor grava um quadro por desenho, em intervalos fixos
		int fps = rs_photoVideoFps.integer;
		if ( fps < 10 ) fps = 10;
		if ( fps > 60 ) fps = 60;
		dt = 1000 / fps;
	}
	if ( dt < 0 ) dt = 0;
	if ( dt > 100 ) dt = 100;
	sec = dt * 0.001f;
	playStep = (float)dt;
	if ( ph.play == RS_PLAY_RECORD )
		playStep = 1000.0f / Com_Clampi( 10, 60, rs_photoVideoFps.integer );	// exato, sem arredondar o quadro
	ph.grainSeed++;

	RS_PhShotFrame();

	if ( ph.hideUi > 0 )
		ph.hideUi--;

	if ( ph.play ) {
		rsCamKey_t k;
		float total = 1000.0f * Com_Clampi( 2, 20, rs_photoVideoTime.integer );
		if ( ph.playStarted )
			ph.playMs += playStep;
		ph.playStarted = qtrue;
		ph.mdx = ph.mdy = 0.0f;
		if ( ph.playMs > total + 0.5f ) {
			RS_PhPathEval( ph.path, ph.pathN, 1.0f, &k );
			RS_PhLoadKey( &k );
			RS_PhStopPlay( qtrue );
			return;
		}
		RS_PhPathEval( ph.path, ph.pathN, ph.playMs / total, &k );
		RS_PhLoadKey( &k );
		// quadros JPG: o comando roda no começo do próximo quadro e lê este, já desenhado sem interface
		if ( ph.play == RS_PLAY_RECORD && ph.seq )
			trap->SendConsoleCommand( va( "screenshot %s/%04d\n", ph.videoFile, ++ph.seqFrame ) );
		return;
	}

	// mouse
	ph.ang[YAW] -= ph.mdx * ph.sens * ph.mYaw;
	ph.ang[PITCH] += ph.mdy * ph.sens * ph.mPitch;
	ph.mdx = ph.mdy = 0.0f;
	if ( ph.ang[PITCH] > 89.0f ) ph.ang[PITCH] = 89.0f;
	if ( ph.ang[PITCH] < -89.0f ) ph.ang[PITCH] = -89.0f;
	ph.ang[YAW] = AngleNormalize360( ph.ang[YAW] );

	// inclinação
	if ( RS_PhHeld( NULL, A_LOW_Q ) ) ph.ang[ROLL] -= RS_PH_ROLL_SPEED * sec;
	if ( RS_PhHeld( NULL, A_LOW_E ) ) ph.ang[ROLL] += RS_PH_ROLL_SPEED * sec;
	if ( ph.ang[ROLL] > 90.0f ) ph.ang[ROLL] = 90.0f;
	if ( ph.ang[ROLL] < -90.0f ) ph.ang[ROLL] = -90.0f;

	{
		float speed = (float)Com_Clampi( 20, 2000, rs_photoSpeed.integer );
		float f = 0, s = 0, u = 0;
		if ( trap->Key_IsDown( A_SHIFT ) || trap->Key_IsDown( A_SHIFT2 ) ) speed *= 3.0f;
		if ( RS_PhCtrl() ) speed *= 0.25f;
		if ( RS_PhHeld( "+forward", A_LOW_W ) ) f += 1;
		if ( RS_PhHeld( "+back", A_LOW_S ) ) f -= 1;
		if ( RS_PhHeld( "+moveright", A_LOW_D ) ) s += 1;
		if ( RS_PhHeld( "+moveleft", A_LOW_A ) ) s -= 1;
		if ( RS_PhHeld( "+moveup", 0 ) || trap->Key_IsDown( A_SPACE ) ) u += 1;
		if ( RS_PhHeld( "+movedown", A_LOW_C ) ) u -= 1;

		if ( ph.orbit ) {
			vec3_t target, fwd, want, d;
			trace_t tr;
			static const vec3_t mins = { -RS_PH_BOX, -RS_PH_BOX, -RS_PH_BOX };
			static const vec3_t maxs = { RS_PH_BOX, RS_PH_BOX, RS_PH_BOX };

			if ( !RS_PhTargetValid( ph.target ) )
				ph.target = RS_PhSelf();
			ph.ang[YAW] += s * 60.0f * sec;
			ph.ang[PITCH] -= u * 45.0f * sec;
			ph.orbitDist -= f * speed * sec;
			if ( ph.orbitDist < 24.0f ) ph.orbitDist = 24.0f;
			if ( ph.orbitDist > 2048.0f ) ph.orbitDist = 2048.0f;
			RS_PhTargetPos( ph.target, target );
			AngleVectors( ph.ang, fwd, NULL, NULL );
			VectorMA( target, -ph.orbitDist, fwd, want );
			CG_Trace( &tr, target, mins, maxs, want, ph.target, MASK_SOLID );
			VectorCopy( tr.endpos, ph.org );
			RS_PhClampRange( ph.org );
			// olha sempre para o alvo, mesmo depois de encostar na parede ou no limite
			VectorSubtract( target, ph.org, d );
			if ( VectorLength( d ) > 1.0f ) {
				float roll = ph.ang[ROLL];
				vectoangles( d, ph.ang );
				ph.ang[PITCH] = AngleNormalize180( ph.ang[PITCH] );
				ph.ang[ROLL] = roll;
			}
		} else if ( f || s || u ) {
			vec3_t fwd, right, delta;
			float len;
			AngleVectors( ph.ang, fwd, right, NULL );
			VectorScale( fwd, f, delta );
			VectorMA( delta, s, right, delta );
			delta[2] += u;
			len = VectorNormalize( delta );
			if ( len > 0.0f ) {
				VectorScale( delta, speed * sec, delta );
				RS_PhMove( ph.org, delta );
				RS_PhClampRange( ph.org );
			}
		}
	}
}

// depois de CG_CalcViewValues: troca a vista pela da câmera do Photo mode
void CG_RsPhotoView( void ) {
	float x;

	if ( !ph.active )
		return;
	VectorCopy( ph.org, cg.refdef.vieworg );
	VectorCopy( ph.ang, cg.refdef.viewangles );
	AnglesToAxis( ph.ang, cg.refdef.viewaxis );
	cg.refdef.fov_y = ph.fovY;
	x = cg.refdef.height / tanf( DEG2RAD( ph.fovY ) * 0.5f );
	cg.refdef.fov_x = RAD2DEG( atanf( cg.refdef.width / x ) ) * 2.0f;
	cg.refdef.viewContents = CG_PointContents( ph.org, -1 );
}

void CG_RsPhotoAddLights( void ) {
	int i;

	if ( !ph.active )
		return;
	for ( i = 0; i < ph.lightN; i++ ) {
		int c = ph.lightColor[i];
		trap->R_AddLightToScene( ph.lightOrg[i], ph.lightPower[i], rsPhLightColors[c].r, rsPhLightColors[c].g, rsPhLightColors[c].b );
	}
}

// esconder personagens: qtrue = não desenhar este
qboolean CG_RsPhotoHidePlayer( centity_t *cent ) {
	if ( !ph.active || !ph.hideOthers )
		return qfalse;
	return cent->currentState.number != RS_PhSelf() ? qtrue : qfalse;
}

/*
===========================================================================
Desenho 2D: efeitos da imagem (entram na foto) e o painel (não entra)
===========================================================================
*/

static float rsPhF = 1.0f;	// 4:3 -> tela de verdade

static void RS_PhAspect( void ) {
	float w = (float)cgs.glconfig.vidWidth, h = (float)cgs.glconfig.vidHeight;
	rsPhF = ( w > 0.0f && h > 0.0f ) ? ( (float)SCREEN_WIDTH / SCREEN_HEIGHT ) / ( w / h ) : 1.0f;
	if ( rsPhF < 0.3f ) rsPhF = 0.3f;
	if ( rsPhF > 1.5f ) rsPhF = 1.5f;
}

static void RS_PhFill( float x, float y, float w, float h, float r, float g, float b, float a ) {
	vec4_t c;
	if ( w <= 0.0f || h <= 0.0f || a <= 0.0f )
		return;
	c[0] = r; c[1] = g; c[2] = b; c[3] = a;
	trap->R_SetColor( c );
	trap->R_DrawStretchPic( x, y, w, h, 0, 0, 1, 1, cgs.media.whiteShader );
	trap->R_SetColor( NULL );
}

static void RS_PhText( float x, float y, float scale, const vec4_t color, const char *text, int align ) {
	char buf[256];
	vec4_t c;
	float w;

	RS_PhLatin1( text, buf, sizeof( buf ) );
	VectorCopy4( color, c );
	w = CG_RsTextWidth( buf, scale );
	if ( align == 1 ) x -= w * 0.5f;
	else if ( align == 2 ) x -= w;
	CG_RsTextPaint( x, y, scale, c, buf );
}

static void RS_PhDrawImageEffects( void ) {
	int f = Com_Clampi( 0, RS_PH_NUMFILTERS - 1, rs_photoFilter.integer ), i;
	float vig = Com_Clampi( 0, 100, rs_photoVignette.integer ) / 100.0f;
	float ratio = rsPhBars[Com_Clampi( 0, RS_PH_NUMBARS - 1, rs_photoBars.integer )].ratio;

	// filtro de cor
	for ( i = 0; i < 2; i++ ) {
		qhandle_t sh = 0;
		vec4_t c;
		switch ( rsPhFilters[f].pass[i].b ) {
		case RS_BL_MUL:	sh = rsPhShMul; break;
		case RS_BL_ADD:	sh = rsPhShAdd; break;
		case RS_BL_DBL:	sh = rsPhShDbl; break;
		default:		break;
		}
		if ( !sh )
			continue;
		c[0] = rsPhFilters[f].pass[i].r; c[1] = rsPhFilters[f].pass[i].g; c[2] = rsPhFilters[f].pass[i].bl; c[3] = 1.0f;
		trap->R_SetColor( c );
		trap->R_DrawStretchPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0, 1, 1, sh );
		trap->R_SetColor( NULL );
	}

	// vinheta
	if ( vig > 0.0f && rsPhShVignette ) {
		vec4_t c = { 1, 1, 1, 1 };
		c[3] = vig;
		trap->R_SetColor( c );
		trap->R_DrawStretchPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0, 1, 1, rsPhShVignette );
		trap->R_SetColor( NULL );
	}

	// grão: a textura de ruído repetida, deslocada a cada quadro
	if ( rs_photoGrain.integer > 0 && rsPhShGrain ) {
		vec4_t c = { 1, 1, 1, 1 };
		float s = ( ( ph.grainSeed * 7919 ) % 997 ) / 997.0f, t = ( ( ph.grainSeed * 104729 ) % 991 ) / 991.0f;
		float tiles = cgs.glconfig.vidWidth > 0 ? cgs.glconfig.vidWidth / 256.0f : 5.0f;
		float tilesY = cgs.glconfig.vidHeight > 0 ? cgs.glconfig.vidHeight / 256.0f : 3.0f;
		c[3] = rs_photoGrain.integer == 2 ? 0.5f : 0.25f;
		trap->R_SetColor( c );
		trap->R_DrawStretchPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, s, t, s + tiles, t + tilesY, rsPhShGrain );
		trap->R_SetColor( NULL );
	}

	// faixas de cinema na proporção da tela de verdade
	if ( ratio > 0.0f && cgs.glconfig.vidHeight > 0 ) {
		float screen = (float)cgs.glconfig.vidWidth / cgs.glconfig.vidHeight;
		if ( ratio > screen ) {
			float h = SCREEN_HEIGHT * ( 1.0f - screen / ratio ) * 0.5f;
			RS_PhFill( 0, 0, SCREEN_WIDTH, h, 0, 0, 0, 1 );
			RS_PhFill( 0, SCREEN_HEIGHT - h, SCREEN_WIDTH, h, 0, 0, 0, 1 );
		} else if ( ratio < screen ) {
			float w = SCREEN_WIDTH * ( 1.0f - ratio / screen ) * 0.5f;
			RS_PhFill( 0, 0, w, SCREEN_HEIGHT, 0, 0, 0, 1 );
			RS_PhFill( SCREEN_WIDTH - w, 0, w, SCREEN_HEIGHT, 0, 0, 0, 1 );
		}
	}

	// marca d'água
	if ( rs_photoMark.integer ) {
		static const vec4_t mark = { 0.949f, 0.965f, 0.980f, 0.78f };
		float x = SCREEN_WIDTH - 14.0f * rsPhF, y = SCREEN_HEIGHT - 24.0f, w;
		if ( ratio > 0.0f && cgs.glconfig.vidHeight > 0 ) {
			float screen = (float)cgs.glconfig.vidWidth / cgs.glconfig.vidHeight;
			if ( ratio > screen ) y -= SCREEN_HEIGHT * ( 1.0f - screen / ratio ) * 0.5f;
			else if ( ratio < screen ) x -= SCREEN_WIDTH * ( 1.0f - ratio / screen ) * 0.5f;
		}
		w = CG_RsTextWidth( "RESOLVE", 0.42f );
		RS_PhText( x, y, 0.42f, mark, "RESOLVE", 2 );
		if ( rsPhShDiamond ) {
			vec4_t cy = { RS_COL_CYAN };
			cy[3] = 0.9f;
			trap->R_SetColor( cy );
			trap->R_DrawStretchPic( x - w - 12.0f * rsPhF, y + 2.0f, 8.0f * rsPhF, 8.0f, 0, 0, 1, 1, rsPhShDiamond );
			trap->R_SetColor( NULL );
		}
	}
}

static void RS_PhDrawGuide( void ) {
	int g = rs_photoGuide.integer;
	float a = 0.35f, t = 0.6f;

	if ( g == 1 || g == 2 ) {
		float k = g == 1 ? 1.0f / 3.0f : 0.381966f;
		RS_PhFill( SCREEN_WIDTH * k, 0, t, SCREEN_HEIGHT, 1, 1, 1, a );
		RS_PhFill( SCREEN_WIDTH * ( 1.0f - k ), 0, t, SCREEN_HEIGHT, 1, 1, 1, a );
		RS_PhFill( 0, SCREEN_HEIGHT * k, SCREEN_WIDTH, t, 1, 1, 1, a );
		RS_PhFill( 0, SCREEN_HEIGHT * ( 1.0f - k ), SCREEN_WIDTH, t, 1, 1, 1, a );
	} else if ( g == 3 ) {
		RS_PhFill( SCREEN_WIDTH * 0.5f - 8.0f * rsPhF, SCREEN_HEIGHT * 0.5f, 16.0f * rsPhF, t, 1, 1, 1, 0.6f );
		RS_PhFill( SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f - 8.0f, t * rsPhF, 16.0f, 1, 1, 1, 0.6f );
	}
}

// pontos do caminho de câmera na tela
qboolean CG_WorldCoordToScreenCoordFloat( vec3_t worldCoord, float *x, float *y );
static void RS_PhDrawPath( void ) {
	int i;
	vec4_t amber = { RS_COL_AMBER };

	for ( i = 0; i < ph.pathN; i++ ) {
		float x, y;
		vec3_t p;
		VectorCopy( ph.path[i].org, p );
		if ( !CG_WorldCoordToScreenCoordFloat( p, &x, &y ) )
			continue;
		if ( rsPhShDiamond ) {
			trap->R_SetColor( amber );
			trap->R_DrawStretchPic( x - 4.0f * rsPhF, y - 4.0f, 8.0f * rsPhF, 8.0f, 0, 0, 1, 1, rsPhShDiamond );
			trap->R_SetColor( NULL );
		}
		RS_PhText( x + 6.0f * rsPhF, y - 6.0f, 0.36f, amber, va( "%d", i + 1 ), 0 );
	}
}

static void RS_PhDrawPanel( void ) {
	static const vec4_t white = { RS_COL_WHITE }, dim = { 0.949f, 0.965f, 0.980f, 0.55f }, cyan = { RS_COL_CYAN }, amber = { RS_COL_AMBER };
	static const struct { int row; const char *pt, *en; } heads[] = {
		{ RS_ROW_LENS, "CÂMERA", "CAMERA" }, { RS_ROW_FILTER, "IMAGEM", "IMAGE" }, { RS_ROW_LIGHT, "LUZ", "LIGHT" },
		{ RS_ROW_SELF, "CENA", "SCENE" }, { RS_ROW_PATH, "VÍDEO", "VIDEO" }, { RS_ROW_SHOT, "", "" }
	};
	float w = 214.0f * rsPhF, x = SCREEN_WIDTH - w - 10.0f * rsPhF, y = 30.0f, rowH = 12.2f;
	float pad = 8.0f * rsPhF;
	int i, h = 0;
	qboolean pt = RS_PhPT();
	float top = y;

	// fundo
	RS_PhFill( x, top - 6.0f, w, ( RS_ROW_COUNT + 5 ) * rowH + 16.0f, 0.043f, 0.059f, 0.078f, 0.78f );
	RS_PhFill( x, top - 6.0f, 2.0f * rsPhF, ( RS_ROW_COUNT + 5 ) * rowH + 16.0f, RS_COL_CYAN );

	for ( i = 0; i < RS_ROW_COUNT; i++ ) {
		const char *label = "";
		char val[96];
		qboolean on = RS_PhRowEnabled( i ), sel = ( i == ph.row );
		vec4_t lc, vc;

		if ( h < (int)ARRAY_LEN( heads ) && heads[h].row == i ) {
			if ( heads[h].pt[0] ) {
				y += 3.0f;
				RS_PhText( x + pad, y, 0.33f, cyan, pt ? heads[h].pt : heads[h].en, 0 );
				y += rowH;
			} else {
				y += 5.0f;
			}
			h++;
		}
		RS_PhRowText( i, &label, val, sizeof( val ) );
		VectorCopy4( on ? white : dim, lc );
		VectorCopy4( on ? ( sel ? amber : cyan ) : dim, vc );
		if ( !on ) { lc[3] = 0.35f; vc[3] = 0.35f; }
		if ( sel )
			RS_PhFill( x + 2.0f * rsPhF, y - 1.5f, w - 2.0f * rsPhF, rowH, 0.247f, 0.878f, 1.0f, 0.16f );
		if ( i == RS_ROW_SHOT ) {
			RS_PhFill( x + pad, y - 1.0f, w - pad * 2.0f, rowH + 1.0f, sel ? 1.0f : 0.247f, sel ? 0.69f : 0.878f, sel ? 0.125f : 1.0f, sel ? 0.95f : 0.85f );
			RS_PhText( x + w * 0.5f, y, 0.37f, colorBlack, label, 1 );
		} else {
			RS_PhText( x + pad, y, 0.36f, lc, label, 0 );
			if ( val[0] )
				RS_PhText( x + w - pad, y, 0.36f, vc, val, 2 );
		}
		y += rowH;
	}
}

static void RS_PhDrawStatus( void ) {
	static const vec4_t white = { RS_COL_WHITE }, cyan = { RS_COL_CYAN }, red = { RS_COL_RED }, dim = { 0.949f, 0.965f, 0.980f, 0.7f };
	qboolean pt = RS_PhPT();
	const char *state;
	float x = 12.0f * rsPhF;

	RS_PhText( x, 12.0f, 0.46f, white, "PHOTO MODE", 0 );
	switch ( ph.freeze ) {
	case RS_FREEZE_DEMO:	state = pt ? "Demo congelada  ·  . avança um quadro" : "Demo frozen  ·  . steps one frame"; break;
	case RS_FREEZE_PAUSE:	state = pt ? "Cena congelada" : "Scene frozen"; break;
	default:				state = ph.pauseWait ? ( pt ? "Congelando..." : "Freezing..." ) : ( pt ? "Ao vivo: o jogo continua" : "Live: the game goes on" ); break;
	}
	RS_PhText( x, 26.0f, 0.32f, ph.freeze ? cyan : red, state, 0 );

	if ( ph.panel ) {
		const char *h1 = pt
			? "WASD mover  ·  Espaço / C subir e descer  ·  Shift rápido  ·  Ctrl devagar  ·  Mouse olhar  ·  Roda lente  ·  Q / E inclinar  ·  R volta ao normal"
			: "WASD move  ·  Space / C up and down  ·  Shift fast  ·  Ctrl slow  ·  Mouse look  ·  Wheel lens  ·  Q / E roll  ·  R reset";
		const char *h2 = pt
			? "Clique foto  ·  F órbita  ·  T alvo  ·  1-3 enquadramentos (Ctrl+1-3 guarda)  ·  Setas painel  ·  Botão direito esconde o painel  ·  Esc sair"
			: "Click photo  ·  F orbit  ·  T target  ·  1-3 framings (Ctrl+1-3 saves)  ·  Arrows panel  ·  Right button hides the panel  ·  Esc leave";
		RS_PhFill( 0, SCREEN_HEIGHT - 26.0f, SCREEN_WIDTH, 26.0f, 0.043f, 0.059f, 0.078f, 0.72f );
		RS_PhText( SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT - 23.0f, 0.31f, dim, h1, 1 );
		RS_PhText( SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT - 12.0f, 0.31f, dim, h2, 1 );
	}

	if ( ph.msg[0] && trap->Milliseconds() - ph.msgMs < 3500 ) {
		float a = 1.0f - ( trap->Milliseconds() - ph.msgMs - 2500 ) / 1000.0f;
		vec4_t c;
		VectorCopy4( white, c );
		if ( a < 1.0f ) c[3] = a > 0.0f ? a : 0.0f;
		RS_PhText( SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT - 60.0f, 0.46f, c, ph.msg, 1 );
	}
}

// chamada no começo de CG_Draw2D; qtrue = o Photo mode desenhou e o resto da HUD não aparece
qboolean CG_RsPhotoDraw2D( void ) {
	if ( !ph.active )
		return qfalse;
	RS_PhAspect();
	RS_PhDrawImageEffects();

	// a foto e o vídeo não levam a interface
	if ( ph.shot || ph.play == RS_PLAY_RECORD || ph.hideUi )
		return qtrue;
	if ( ph.play == RS_PLAY_PREVIEW ) {
		static const vec4_t amber = { RS_COL_AMBER };
		RS_PhText( 12.0f * rsPhF, 12.0f, 0.40f, amber, RS_PL( "PRÉVIA DO CAMINHO  ·  qualquer tecla para", "PATH PREVIEW  ·  any key stops" ), 0 );
		return qtrue;
	}
	RS_PhDrawGuide();
	RS_PhDrawPath();
	if ( ph.panel )
		RS_PhDrawPanel();
	RS_PhDrawStatus();
	return qtrue;
}

/*
===========================================================================
Para os testes fora do jogo
===========================================================================
*/

#ifdef RS_PHOTO_TEST
void *CG_RsPhotoTestState( void ) { return &ph; }
int CG_RsPhotoTestRow( void ) { return ph.row; }
void CG_RsPhotoTestSet( int row, int freeze, int pathN ) { ph.row = row; ph.freeze = (rsFreeze_t)freeze; ph.pathN = pathN; }
void CG_RsPhotoTestPath( const float *keys, int n, float u, float *out ) {	// keys: n x 7 (org, ang, fov)
	rsCamKey_t k[RS_PH_PATHMAX], o;
	int i;
	for ( i = 0; i < n && i < RS_PH_PATHMAX; i++ ) {
		VectorCopy( keys + i * 7, k[i].org ); VectorCopy( keys + i * 7 + 3, k[i].ang ); k[i].fovY = keys[i * 7 + 6];
	}
	RS_PhPathEval( k, n, u, &o );
	VectorCopy( o.org, out ); VectorCopy( o.ang, out + 3 ); out[6] = o.fovY;
}
#endif
