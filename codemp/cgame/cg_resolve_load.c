/*
===========================================================================
RESOLVE — tela de carregamento do mapa e placar (cgame)

Foto do mapa cobrindo a tela, nome e modo de jogo, regras do servidor, dica do
Resolve e a barra de progresso; e o placar (TAB). Refeitos na 1.3.3, em medidas de
1920x1080 (ui/rs_draw.c).
Os textos vêm de ui/rs/strings.txt (o mesmo arquivo dos menus), no idioma de ui_rsLang.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/
#include "cg_local.h"
#include "ui/rs_draw.h"
#include "ui/rs_icons.h"
#include "game/bg_saga.h"	// bgSiegeClasses (sinal da classe no placar)

#define RS_LD_STR_MAX	160
#define RS_LD_BUF		36000
#define RS_LD_TIPS		14	// RESOLVE 1.0.4: dica do Photo mode
#define RS_LD_TIP_MS	7000

static struct {
	qboolean	init;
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
		|| !Q_strncmp( k, "RS_FM_", 6 ) || !Q_strncmp( k, "RS_TIP_", 7 ) || !Q_strncmp( k, "RS_TAGLINE", 10 )
		|| !Q_strncmp( k, "RS_SC_", 6 );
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

static void LD_Begin( void ) {
	if ( !ld.init ) {
		ld.init = qtrue;
		ld.start = trap->Milliseconds();
		LD_LoadStrings();
	}
	trap->Cvar_VariableStringBuffer( "ui_rsLang", ld.lang, sizeof( ld.lang ) );
	RSD_Screen( cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, qfalse );
}

/*
===========================================================================
Carregamento
===========================================================================
*/

// foto cobrindo a tela sem distorcer, com aproximação lenta
static void LD_Cover( qhandle_t image, float imageAspect, float zoom ) {
	const float	screen = cgs.glconfig.vidHeight > 0 ? (float)cgs.glconfig.vidWidth / cgs.glconfig.vidHeight : 16.0f / 9.0f;
	const float	hs = 0.5f / zoom * ( screen > imageAspect ? 1.0f : screen / imageAspect ), ht = 0.5f / zoom * ( screen > imageAspect ? imageAspect / screen : 1.0f );

	trap->R_SetColor( NULL );
	trap->R_DrawStretchPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0.5f - hs, 0.5f - ht, 0.5f + hs, 0.5f + ht, image );
}

// losango ciano, miolo vermelho e a lâmina branca
void CG_RsEmblem( float cx, float cy, float r, float alpha ) {
	RSD_DiaLine( cx, cy, r, r, r * 0.17f, rsdCyan, alpha );
	RSD_Dia( cx, cy, r * 0.55f, r * 0.55f, rsdRed, alpha );
	RSD_Para( cx - r * 1.13f, cy - r * 0.10f, r * 2.26f, r * 0.20f, r * 0.2f, rsdWhite, alpha );
}

// legenda em cima, valor embaixo; devolve onde começa o próximo
static float LD_Fact( float x, const char *label, const char *value, const vec4_t color ) {
	float a = RSD_TextWidth( RSF_TEXT, 18.0f, 0.0f, 0, label ), b = RSD_TextWidth( RSF_TEXTB, 24.0f, 0.0f, 0, value );

	RSD_Text( RSF_TEXT, 18.0f, x, 917.0f, RSD_LEFT, 0.0f, rsdWhite, 0.62f, 0, label );
	RSD_Text( RSF_TEXTB, 24.0f, x, 950.0f, RSD_LEFT, 0.0f, color, 1.0f, 0, value );
	return x + ( a > b ? a : b ) + 45.0f;
}

// o que o jogo está carregando, pela etapa (cg.loadLCARSStage)
static const char *LD_Stage( void ) {
	static const struct { const char *pt, *en; } stages[] = {
		{ "Esperando o servidor", "Waiting for the server" }, { "Sons", "Sounds" }, { "Mapa", "Map" }, { "Texturas", "Textures" }, { "Efeitos", "Effects" },
		{ "Itens", "Items" }, { "Armas", "Weapons" }, { "Modelos", "Models" }, { "Personagens", "Characters" }, { "Jogadores", "Players" },
	};
	const int n = Com_Clampi( 0, (int)ARRAY_LEN( stages ) - 1, cg.loadLCARSStage );

	return !Q_stricmp( ld.lang, "pt" ) ? stages[n].pt : stages[n].en;
}

static int LD_Photo( void ) {
	char n[32];	// "número hora"

	trap->Cvar_VariableStringBuffer( "ui_rsLoadPhoto", n, sizeof( n ) );
	return Com_Clampi( 1, RS_LOAD_PHOTOS, atoi( n ) );
}

void CG_DrawInformation( void ) {
	static const char	*force[] = { "", "RS_FM_1", "RS_FM_2", "RS_FM_3", "RS_FM_4", "RS_FM_5", "RS_FM_6", "RS_FM_7" };
	const char			*info = CG_ConfigString( CS_SERVERINFO ), *sys = CG_ConfigString( CS_SYSTEMINFO ), *s;
	qboolean			pt;
	const int			gt = cgs.gametype;
	const qboolean		duel = ( gt == GT_DUEL || gt == GT_POWERDUEL ) ? qtrue : qfalse;
	char				buf[1024], map[MAX_QPATH];
	qhandle_t			shot;
	qboolean			photo = qfalse;
	float				x = 96.0f, frac, l, r;
	int					now, value, i, n;

	LD_Begin();	// lê o idioma
	pt = !Q_stricmp( ld.lang, "pt" ) ? qtrue : qfalse;
	now = trap->Milliseconds();

	Q_strncpyz( map, Info_ValueForKey( info, "mapname" ), sizeof( map ) );
	RSD_Full( rsdImg.white, rsdInk, 1.0f );
	shot = trap->R_RegisterShaderNoMip( va( "levelshots/%s", map ) );
	if ( shot )
		LD_Cover( shot, 4.0f / 3.0f, 1.04f + 0.04f * Com_Clamp( 0.0f, 1.0f, ( now - ld.start ) / 30000.0f ) );
	else if ( ( shot = trap->R_RegisterShaderNoMip( va( "gfx/rs/load/photo%d", LD_Photo() ) ) ) != 0 ) {	// mapa sem foto: a mesma da tela de conexão
		LD_Cover( shot, 16.0f / 9.0f, 1.02f );
		photo = qtrue;
	}
	l = RSD_Left(); r = RSD_RightEdge();
	RSD_Full( rsdImg.white, rsdInk, photo ? 0.06f : 0.22f );	// as fotos já vêm com o acabamento
	RSD_Pic( l, RSD_Top(), ( r - l ) * ( photo ? 0.55f : 0.62f ), RSD_Bottom() - RSD_Top(), rsdImg.gradH, rsdInk, photo ? 0.62f : 0.80f );
	RSD_Pic( l, RSD_Top(), r - l, 260.0f, rsdImg.gradV, rsdInk, 0.80f );	// marca e servidor, em cima, sobre qualquer foto
	RSD_PicST( l, 420.0f, r - l, RSD_Bottom() - 420.0f, 0, 1, 1, 0, rsdImg.gradV, rsdInk, 0.96f );

	// marca
	RSD_View( RSD_LEFT, RSD_LEFT, RSD_PageScale(), 0.0f, 0.0f );
	CG_RsEmblem( 137.0f, 107.0f, 36.0f, 1.0f );
	RSD_Text( RSF_CAPS, 17.0f, 195.0f, 80.0f, RSD_LEFT, 0.16f, rsdWhite, 0.7f, 0, "STAR WARS  ·  JEDI ACADEMY" );
	RSD_Text( RSF_BOLD, 62.0f, 194.0f, 138.0f, RSD_LEFT, 0.02f, rsdWhite, 1.0f, 0, "RESOLVE" );

	// servidor, quando é de outra pessoa
	trap->Cvar_VariableStringBuffer( "sv_running", buf, sizeof( buf ) );
	RSD_View( RSD_RIGHT, RSD_LEFT, RSD_PageScale(), 0.0f, 0.0f );
	if ( !atoi( buf ) ) {
		RSD_Text( RSF_TEXTB, 24.0f, 1824.0f, 103.0f, RSD_RIGHT, 0.0f, rsdWhite, 1.0f, RSD_STRIP, RSD_Fit( RSF_TEXTB, 24.0f, 0.0f, RSD_STRIP, Info_ValueForKey( info, "sv_hostname" ), 760.0f ) );
		for ( i = n = 0; i < MAX_CLIENTS; i++ )
			n += CG_ConfigString( CS_PLAYERS + i )[0] ? 1 : 0;
		value = atoi( Info_ValueForKey( info, "sv_maxclients" ) );
		s = CG_ConfigString( CS_MOTD );
		RSD_Text( RSF_TEXT, 20.0f, 1824.0f, 134.0f, RSD_RIGHT, 0.0f, rsdWhite, 0.78f, 0, va( pt ? "%d de %d jogadores" : "%d of %d players", n, value ) );
		RSD_Text( RSF_TEXT, 18.0f, 1824.0f, 164.0f, RSD_RIGHT, 0.0f, rsdWhite, 0.62f, RSD_STRIP, RSD_Fit( RSF_TEXT, 18.0f, 0.0f, RSD_STRIP, s, 760.0f ) );
	}

	// mapa
	RSD_View( RSD_LEFT, RSD_RIGHT, RSD_PageScale(), 0.0f, 0.0f );
	RSD_Text( RSF_CAPS, 19.0f, 96.0f, 771.0f, RSD_LEFT, 0.14f, rsdCyan, 1.0f, RSD_UPPER, va( "%s  ·  %s", LD_Str( "RS_LD_LOADING", "Loading" ), CG_RsGametypeName( gt ) ) );
	s = CG_ConfigString( CS_MESSAGE );
	if ( !s[0] ) {
		const char *slash = strrchr( map, '/' );
		s = slash ? slash + 1 : map;
	}
	RSD_Text( RSF_BOLD, 88.0f, 93.0f, 857.0f, RSD_LEFT, 0.0f, rsdWhite, 1.0f, RSD_STRIP, RSD_Fit( RSF_BOLD, 88.0f, 0.0f, RSD_STRIP, s, 1080.0f ) );

	// regras da partida
	if ( gt != GT_SIEGE && ( value = atoi( Info_ValueForKey( info, "timelimit" ) ) ) > 0 )
		x = LD_Fact( x, pt ? "Tempo" : "Time", va( "%d min", value ), rsdWhite );
	if ( gt < GT_CTF && ( value = atoi( Info_ValueForKey( info, duel ? "duel_fraglimit" : "fraglimit" ) ) ) > 0 )
		x = LD_Fact( x, duel ? ( pt ? "Vitórias" : "Wins" ) : ( pt ? "Pontos" : "Points" ), va( "%d", value ), rsdWhite );
	if ( gt >= GT_CTF && ( value = atoi( Info_ValueForKey( info, "capturelimit" ) ) ) > 0 )
		x = LD_Fact( x, pt ? "Capturas" : "Captures", va( "%d", value ), rsdWhite );
	if ( gt != GT_SIEGE ) {
		if ( atoi( Info_ValueForKey( info, "g_forcePowerDisable" ) ) )
			x = LD_Fact( x, pt ? "Força" : "Force", pt ? "Sem poderes" : "No powers", rsdAmber );
		else {
			value = atoi( Info_ValueForKey( info, "g_maxForceRank" ) );
			if ( value <= 0 || value >= NUM_FORCE_MASTERY_LEVELS )
				value = NUM_FORCE_MASTERY_LEVELS - 1;
			x = LD_Fact( x, pt ? "Força" : "Force", LD_Str( force[value], "Jedi Master" ), rsdWhite );
		}
		if ( gt != GT_JEDIMASTER && atoi( Info_ValueForKey( info, duel ? "g_duelWeaponDisable" : "g_weaponDisable" ) ) )
			x = LD_Fact( x, pt ? "Armas" : "Weapons", pt ? "Só sabres" : "Sabers only", rsdWhite );
	}
	if ( rsParams.rs_enable && rsParams.rs_pbWindow > 0 )
		x = LD_Fact( x, pt ? "Perfeito" : "Perfect", va( "%d ms", rsParams.rs_pbWindow ), rsdWhite );
	if ( Info_ValueForKey( sys, "sv_cheats" )[0] == '1' )
		LD_Fact( x, "Cheats", pt ? "Ligados" : "On", rsdAmber );

	// dica
	RSD_View( RSD_RIGHT, RSD_RIGHT, RSD_PageScale(), 0.0f, 0.0f );
	{
		const float	phase = ( now % RS_LD_TIP_MS ) / (float)RS_LD_TIP_MS, fade = phase < 0.06f ? phase / 0.06f : phase > 0.94f ? ( 1.0f - phase ) / 0.06f : 1.0f;
		const char	*tip = LD_Str( va( "RS_TIP_%d", ( now / RS_LD_TIP_MS ) % RS_LD_TIPS + 1 ), "" );
		static char	lines[4][512];

		n = RSD_Wrap( RSF_TEXT, 24.0f, tip, 530.0f, 4, lines );
		if ( n ) {
			const float top = 960.0f - 32.0f - n * 33.0f;

			RSD_Rect( 1264.0f, top, 4.0f, 960.0f - top, rsdCyan, 1.0f );
			RSD_Text( RSF_CAPS, 17.0f, 1294.0f, top + 17.0f, RSD_LEFT, 0.16f, rsdCyan, 1.0f, RSD_UPPER, LD_Str( "RS_LD_TIP", "Tip" ) );
			for ( i = 0; i < n; i++ )
				RSD_Text( RSF_TEXT, 24.0f, 1294.0f, top + 56.0f + i * 33.0f, RSD_LEFT, 0.0f, rsdWhite, 0.95f * fade, 0, lines[i] );
		}
	}

	// andamento
	frac = Com_Clamp( 0.0f, 1.0f, cg.loadLCARSStage / 8.6f );	// vai até a etapa 8, e ainda carrega os jogadores depois
	RSD_View( RSD_LEFT, RSD_RIGHT, RSD_PageScale(), 0.0f, 0.0f );
	r = RSD_RightEdge() - 96.0f;
	RSD_Rect( 96.0f, 1010.0f, r - 96.0f, 4.0f, rsdWhite, 0.18f );
	RSD_Para( 96.0f, 1008.0f, 8.0f + ( r - 104.0f ) * frac, 8.0f, 7.0f, rsdCyan, 1.0f );
	RSD_Dia( 100.0f + ( r - 104.0f ) * frac, 1012.0f, 11.0f, 11.0f, rsdWhite, 1.0f );
	RSD_Text( RSF_TEXT, 18.0f, 96.0f, 1050.0f, RSD_LEFT, 0.0f, rsdWhite, 0.85f, 0, LD_Stage() );
	RSD_Text( RSF_MONO, 18.0f, r, 1050.0f, RSD_RIGHT, 0.0f, rsdWhite, 1.0f, 0, va( "%d%%", (int)( frac * 100.0f + 0.5f ) ) );
}

/*
===========================================================================
Placar (TAB, morte e fim de partida)
===========================================================================
*/

int cg_siegeWinTeam = 0;	// cg_servercmds.c e cg_saga.c

#define SB_LEFT		420.0f
#define SB_RIGHT	1500.0f

static qboolean SB_Valid( int i ) {
	return ( cg.scores[i].client >= 0 && cg.scores[i].client < cgs.maxclients && cgs.clientinfo[cg.scores[i].client].infoValid ) ? qtrue : qfalse;
}

static int SB_Count( int team ) {
	int i, n = 0;

	for ( i = 0; i < cg.numScores; i++ )
		n += SB_Valid( i ) && (int)cgs.clientinfo[cg.scores[i].client].team == team;
	return n;
}

static void SB_Row( float y, float h, const score_t *score, int rank, float a ) {
	const clientInfo_t	*ci = &cgs.clientinfo[score->client];
	const qboolean		me = score->client == cg.snap->ps.clientNum ? qtrue : qfalse, duel = ( cgs.gametype == GT_DUEL || cgs.gametype == GT_POWERDUEL ) ? qtrue : qfalse;
	const float			k = h / 46.0f, size = 20.0f * ( k > 0.72f ? k : 0.72f ), num = size * 1.18f, base = y + h * 0.5f + size * 0.36f;
	const char			*tag = NULL, *name;
	float				x;

	if ( me ) {
		RSD_Rect( SB_LEFT, y, SB_RIGHT - SB_LEFT, h, rsdCyan, 0.17f * a );
		RSD_Rect( SB_LEFT, y, 4.0f, h, rsdCyan, a );
	} else
		RSD_Rect( SB_LEFT, y + h - 1.0f, SB_RIGHT - SB_LEFT, 1.0f, rsdWhite, 0.08f * a );
	RSD_Text( RSF_MONO, size * 0.9f, SB_LEFT + 18.0f, base, RSD_LEFT, 0.0f, rsdWhite, 0.65f * a, 0, va( "%d", rank ) );

	x = SB_LEFT + 88.0f;
	name = RSD_Fit( RSF_TEXTB, size, 0.0f, RSD_COLORS, ci->name, 430.0f );
	RSD_Text( RSF_TEXTB, size, x, base, RSD_LEFT, 0.0f, rsdWhite, a, RSD_COLORS, name );
	x += RSD_TextWidth( RSF_TEXTB, size, 0.0f, RSD_COLORS, name ) + 16.0f;
	if ( ci->powerups & ( ( 1 << PW_REDFLAG ) | ( 1 << PW_BLUEFLAG ) | ( 1 << PW_NEUTRALFLAG ) ) ) {
		CG_RsIcon( RS_ICON_FLAG, x + 10.0f, y + h * 0.5f, size * 1.2f, ( ci->powerups & ( 1 << PW_REDFLAG ) ) ? rsdRed : ( ci->powerups & ( 1 << PW_BLUEFLAG ) ) ? rsdBlue : rsdAmber, a );
		x += 30.0f;
	}
	if ( cg.snap->ps.stats[STAT_CLIENTS_READY] & ( 1 << score->client ) )
		tag = LD_Str( "RS_SC_READY", "ready" );
	else if ( cgs.gametype == GT_POWERDUEL && ci->duelTeam == DUELTEAM_LONE )
		tag = CG_RsPT() ? "sozinho" : "alone";
	else if ( cgs.gametype == GT_POWERDUEL && ci->duelTeam == DUELTEAM_DOUBLE )
		tag = CG_RsPT() ? "dupla" : "pair";
	else if ( cgs.gametype == GT_SIEGE && ci->siegeIndex >= 0 && bgSiegeClasses[ci->siegeIndex].name[0] )
		tag = bgSiegeClasses[ci->siegeIndex].name;
	else if ( cg_entities[score->client].currentState.bolt1 && cg_entities[score->client].currentValid )
		tag = CG_RsPT() ? "em duelo" : "in a duel";
	if ( tag )
		RSD_Text( RSF_TEXT, size * 0.86f, x, base, RSD_LEFT, 0.0f, rsdAmber, a, 0, tag );

	if ( score->ping == -1 ) {
		RSD_Text( RSF_TEXT, size * 0.86f, SB_RIGHT - 19.0f, base, RSD_RIGHT, 0.0f, rsdWhite, 0.6f * a, 0, CG_RsPT() ? "entrando..." : "connecting..." );
		return;
	}
	RSD_Text( RSF_MONO, num, 1148.0f, base + 1.0f, RSD_RIGHT, 0.0f, rsdWhite, a, 0, duel ? va( "%d/%d", ci->wins, ci->losses ) : va( "%d", score->score ) );
	if ( cg_scoreboardBots.integer && ci->botSkill != -1 )
		RSD_Text( RSF_MONO, size * 0.94f, 1325.0f, base, RSD_RIGHT, 0.0f, rsdWhite, 0.5f * a, 0, "BOT" );
	else
		RSD_Text( RSF_MONO, size * 0.94f, 1325.0f, base, RSD_RIGHT, 0.0f, score->ping >= 200 ? rsdRed : score->ping >= 120 ? rsdAmber : rsdWhite, a, 0, va( "%d", score->ping ) );
	RSD_Text( RSF_MONO, size * 0.94f, 1481.0f, base, RSD_RIGHT, 0.0f, rsdWhite, 0.85f * a, 0, va( "%d", score->time ) );
}

static float SB_Team( float y, float h, int team, const char *title, const vec4_t color, int score, float a ) {
	int i, rank = 0;

	if ( title ) {
		RSD_Rect( SB_LEFT, y, SB_RIGHT - SB_LEFT, 40.0f, color, 0.16f * a );
		RSD_Rect( SB_LEFT, y, 4.0f, 40.0f, color, a );
		RSD_Text( RSF_BOLD, 24.0f, SB_LEFT + 18.0f, y + 28.5f, RSD_LEFT, 0.1f, color, a, RSD_UPPER, title );
		if ( score != SCORE_NOT_PRESENT )
			RSD_Text( RSF_BOLD, 32.0f, 1148.0f, y + 31.0f, RSD_RIGHT, 0.0f, rsdWhite, a, 0, va( "%d", score ) );
		y += 40.0f;
	}
	for ( i = 0; i < cg.numScores; i++ ) {
		if ( !SB_Valid( i ) || (int)cgs.clientinfo[cg.scores[i].client].team != team )
			continue;
		SB_Row( y, h, &cg.scores[i], ++rank, a );
		y += h;
	}
	return y + ( title ? 16.0f : 0.0f );
}

static void SB_Title( char *big, int size, char *rest, int restSize ) {
	const int gt = cgs.gametype, end = cg.predictedPlayerState.pm_type == PM_INTERMISSION;

	big[0] = rest[0] = 0;
	if ( ( gt == GT_DUEL || gt == GT_POWERDUEL ) && end && cgs.duelWinner >= 0 && cgs.duelWinner < MAX_CLIENTS )
		Com_sprintf( big, size, LD_Str( "RS_SC_DUELWIN", "%s^7 wins the duel" ), cgs.clientinfo[cgs.duelWinner].name );
	else if ( ( gt == GT_DUEL || gt == GT_POWERDUEL ) && cgs.duelist1 >= 0 && cgs.duelist2 >= 0 && cgs.duelist1 < MAX_CLIENTS && cgs.duelist2 < MAX_CLIENTS )
		Com_sprintf( big, size, "%s^7 x %s%s%s", cgs.clientinfo[cgs.duelist1].name, cgs.clientinfo[cgs.duelist2].name,
			gt == GT_POWERDUEL && cgs.duelist3 >= 0 && cgs.duelist3 < MAX_CLIENTS ? "^7 + " : "", gt == GT_POWERDUEL && cgs.duelist3 >= 0 && cgs.duelist3 < MAX_CLIENTS ? cgs.clientinfo[cgs.duelist3].name : "" );
	else if ( gt == GT_SIEGE )
		Q_strncpyz( big, cg_siegeWinTeam == 1 ? LD_Str( "RS_SC_SIEGE1", "Team 1 wins" ) : cg_siegeWinTeam == 2 ? LD_Str( "RS_SC_SIEGE2", "Team 2 wins" ) : CG_RsGametypeName( gt ), size );
	else if ( gt >= GT_TEAM ) {
		if ( cg.teamScores[0] == cg.teamScores[1] )
			Com_sprintf( big, size, LD_Str( "RS_SC_TIED", "Tied at %i" ), cg.teamScores[0] );
		else {
			Q_strncpyz( big, LD_Str( cg.teamScores[0] > cg.teamScores[1] ? "RS_SC_REDLEADS" : "RS_SC_BLUELEADS", "" ), size );
			Com_sprintf( rest, restSize, "%d a %d", cg.teamScores[0] > cg.teamScores[1] ? cg.teamScores[0] : cg.teamScores[1], cg.teamScores[0] > cg.teamScores[1] ? cg.teamScores[1] : cg.teamScores[0] );
			if ( !CG_RsPT() )
				Com_sprintf( rest, restSize, "%d to %d", cg.teamScores[0] > cg.teamScores[1] ? cg.teamScores[0] : cg.teamScores[1], cg.teamScores[0] > cg.teamScores[1] ? cg.teamScores[1] : cg.teamScores[0] );
		}
	}
	else if ( cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR ) {
		Com_sprintf( big, size, CG_RsPT() ? "#%d de %d" : "#%d of %d", ( cg.snap->ps.persistant[PERS_RANK] & ~RANK_TIED_FLAG ) + 1, SB_Count( TEAM_FREE ) );
		Com_sprintf( rest, restSize, CG_RsPT() ? "%d pontos" : "%d points", cg.snap->ps.persistant[PERS_SCORE] );
	}
	else
		Q_strncpyz( big, CG_RsPT() ? "Assistindo" : "Spectating", size );
}

static void CG_RsDrawScoreboard( float a ) {
	const int		gt = cgs.gametype;
	const qboolean	teams = gt >= GT_TEAM ? qtrue : qfalse, duel = ( gt == GT_DUEL || gt == GT_POWERDUEL ) ? qtrue : qfalse;
	const char		*map = Info_ValueForKey( CG_ConfigString( CS_SERVERINFO ), "mapname" ), *slash = strrchr( map, '/' );
	char			big[256], rest[64], names[1024], server[128];
	int				players, spectators, i;
	float			y = 262.0f, h, w;

	LD_Begin();
	RSD_Full( rsdImg.white, rsdInk, 0.80f * a );
	Q_strncpyz( server, Info_ValueForKey( CG_ConfigString( CS_SERVERINFO ), "sv_hostname" ), sizeof( server ) );

	RSD_Text( RSF_CAPS, 17.0f, SB_LEFT, 130.0f, RSD_LEFT, 0.14f, rsdCyan, a, RSD_UPPER | RSD_STRIP, va( "%s  ·  %s%s%s", CG_RsGametypeName( gt ), slash ? slash + 1 : map, server[0] ? "  ·  " : "", server ) );
	SB_Title( big, sizeof( big ), rest, sizeof( rest ) );
	RSD_Text( RSF_BOLD, 56.0f, SB_LEFT, 190.0f, RSD_LEFT, 0.0f, rsdWhite, a, RSD_COLORS, RSD_Fit( RSF_BOLD, 56.0f, 0.0f, RSD_COLORS, big, 800.0f ) );
	if ( rest[0] ) {
		w = RSD_TextWidth( RSF_BOLD, 56.0f, 0.0f, RSD_COLORS, big );
		RSD_Text( RSF_BOLD, 56.0f, SB_LEFT + w + 16.0f, 190.0f, RSD_LEFT, 0.0f, rsdWhite, 0.78f * a, 0, va( "·  %s", rest ) );
	}
	if ( cg.killerName[0] && cg.predictedPlayerState.pm_type != PM_INTERMISSION ) {
		RSD_Text( RSF_TEXT, 20.0f, SB_RIGHT, 160.0f, RSD_RIGHT, 0.0f, rsdWhite, 0.78f * a, 0, LD_Str( "RS_SC_KILLEDBY", "Defeated by" ) );
		RSD_Text( RSF_TEXTB, 24.0f, SB_RIGHT, 193.0f, RSD_RIGHT, 0.0f, rsdAmber, a, RSD_COLORS, RSD_Fit( RSF_TEXTB, 24.0f, 0.0f, RSD_COLORS, cg.killerName, 380.0f ) );
	}

	RSD_Text( RSF_CAPS, 17.0f, SB_LEFT + 88.0f, 247.0f, RSD_LEFT, 0.14f, rsdWhite, 0.75f * a, RSD_UPPER, LD_Str( "RS_SC_NAME", "Player" ) );
	RSD_Text( RSF_CAPS, 17.0f, 1150.0f, 247.0f, RSD_RIGHT, 0.14f, rsdWhite, 0.75f * a, RSD_UPPER, LD_Str( duel ? "RS_SC_WL" : "RS_SC_SCORE", "Points" ) );
	RSD_Text( RSF_CAPS, 17.0f, 1327.0f, 247.0f, RSD_RIGHT, 0.14f, rsdWhite, 0.75f * a, RSD_UPPER, "Ping" );
	RSD_Text( RSF_CAPS, 17.0f, 1483.0f, 247.0f, RSD_RIGHT, 0.14f, rsdWhite, 0.75f * a, RSD_UPPER, "Min" );

	// todo mundo cabe entre o cabeçalho e o pé
	spectators = SB_Count( TEAM_SPECTATOR );
	players = teams ? SB_Count( TEAM_RED ) + SB_Count( TEAM_BLUE ) : SB_Count( TEAM_FREE );
	h = ( 1040.0f - y - ( teams ? 112.0f : 0.0f ) - ( spectators ? 100.0f : 0.0f ) ) / ( players > 0 ? players : 1 );
	h = h > 46.0f ? 46.0f : h < 20.0f ? 20.0f : h;

	if ( teams ) {
		const int first = cg.teamScores[1] > cg.teamScores[0] ? TEAM_BLUE : TEAM_RED;	// quem lidera vem primeiro

		for ( i = 0; i < 2; i++ ) {
			const int team = i ? ( first == TEAM_RED ? TEAM_BLUE : TEAM_RED ) : first;
			if ( SB_Count( team ) )
				y = SB_Team( y, h, team, LD_Str( team == TEAM_RED ? "RS_SC_RED" : "RS_SC_BLUE", team == TEAM_RED ? "Red team" : "Blue team" ), team == TEAM_RED ? rsdRed : rsdBlue,
					gt == GT_SIEGE ? SCORE_NOT_PRESENT : cg.teamScores[team == TEAM_RED ? 0 : 1], a );
		}
	} else
		y = SB_Team( y, h, TEAM_FREE, NULL, rsdCyan, SCORE_NOT_PRESENT, a ) + 16.0f;

	if ( spectators ) {
		static char lines[3][512];
		const char	*title = LD_Str( "RS_SC_SPECTATORS", "Spectators" );
		int			n;

		w = RSD_TextWidth( RSF_CAPS, 18.0f, 0.16f, RSD_UPPER, title );
		RSD_Text( RSF_CAPS, 18.0f, SB_LEFT, y + 33.0f, RSD_LEFT, 0.16f, rsdCyan, a, RSD_UPPER, title );
		RSD_Rect( SB_LEFT + w + 18.0f, y + 27.0f, SB_RIGHT - SB_LEFT - w - 18.0f, 1.0f, rsdWhite, 0.18f * a );
		names[0] = 0;
		for ( i = 0; i < cg.numScores; i++ )
			if ( SB_Valid( i ) && cgs.clientinfo[cg.scores[i].client].team == TEAM_SPECTATOR ) {
				if ( names[0] )
					Q_strcat( names, sizeof( names ), "^7 - " );
				Q_strcat( names, sizeof( names ), cgs.clientinfo[cg.scores[i].client].name );
				if ( duel )
					Q_strcat( names, sizeof( names ), va( "^7 (%d/%d)", cgs.clientinfo[cg.scores[i].client].wins, cgs.clientinfo[cg.scores[i].client].losses ) );
			}
		n = RSD_Wrap( RSF_TEXT, 20.0f, names, SB_RIGHT - SB_LEFT - 36.0f, 3, lines );
		for ( i = 0; i < n; i++ )
			RSD_Text( RSF_TEXT, 20.0f, SB_LEFT + 18.0f, y + 70.0f + i * 28.0f, RSD_LEFT, 0.0f, rsdWhite, 0.85f * a, RSD_COLORS, lines[i] );
	}
}

/*
Quando o placar aparece: segurando a tecla, morto, no fim da partida, e sumindo
aos poucos ao soltar. qtrue = está na tela.
*/
qboolean CG_DrawOldScoreboard( void ) {
	float *fade;

	if ( cl_paused.integer ) {
		cg.deferredPlayerLoading = 0;
		return qfalse;
	}
	if ( cg.warmup && !cg.showScores )
		return qfalse;
	if ( cg.showScores || cg.predictedPlayerState.pm_type == PM_DEAD || cg.predictedPlayerState.pm_type == PM_INTERMISSION )
		CG_RsDrawScoreboard( 1.0f );
	else {
		fade = CG_FadeColor( cg.scoreFadeTime, FADE_TIME );
		if ( !fade ) {
			cg.deferredPlayerLoading = 0;
			cg.killerName[0] = 0;	// na próxima vez que abrir, não diz mais quem derrotou
			return qfalse;
		}
		CG_RsDrawScoreboard( fade[3] );
	}
	// modelos que ficaram para depois
	if ( ++cg.deferredPlayerLoading > 10 )
		CG_LoadDeferredPlayers();
	return qtrue;
}
