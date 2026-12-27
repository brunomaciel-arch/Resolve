/*
===========================================================================
RESOLVE 1.3.0 — dimensões no cliente

O servidor (rs_dim.c) garante que quem está em outra dimensão não esbarra nem
acerta. Aqui o cliente tira da própria tela e do próprio som o que não é da
dimensão dele, num lugar só: a foto do mundo que chega do servidor (snapshot),
antes de qualquer código do jogo a ler.

  - num duelo isolado: sobram você, o adversário e o que é do mapa;
  - Arena (1.3.1): quem está nela só vê quem está nela, e a Principal não a vê;
  - fora dele: os duelistas continuam ali, mas sem corpo sólido, para a
    previsão do seu movimento também atravessar. rs_duelView escolhe se
    aparecem, ficam translúcidos ou somem.

Também ficam aqui o aviso de troca de dimensão, o placar do duelo e as
mensagens automáticas (/rs_msg).

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"

typedef enum { RS_MSG_ENTER, RS_MSG_START, RS_MSG_WIN, RS_MSG_LOSE, RS_MSG_COUNT } rsMsg_t;

static struct {
	byte		dueling[MAX_CLIENTS];	// último estado visto de cada jogador
	// aviso no alto da tela
	char		result[128], title[64], line1[128], line2[128];
	int			bannerTime;
	int			aliveSince;		// 1.3.2: para o aviso do chute
	qboolean	welcome;	// mostrar a Principal assim que entrar no jogo (quem chega como espectador ainda não entrou)
	int			calmUntil, calmShown;
	qboolean	calmHook;		// o aviso é do gancho, não do duelo
	qboolean	calmDim;		// o aviso é da troca de dimensão
	int			wins, losses, opponent;
	// chat na fila
	char		queue[4][MAX_SAY_TEXT + 32];
	int			queueAt[4];
	int			lastSent;
} rd;

#define RS_BANNER_MS	6500

static qboolean RdPT( void ) {
	char lang[8] = "";

	trap->Cvar_VariableStringBuffer( "ui_rsLang", lang, sizeof( lang ) );
	return !Q_stricmpn( lang, "pt", 2 ) ? qtrue : qfalse;
}

// texto no idioma do menu, já em Latin-1 (o código está em UTF-8; as fontes e os nomes dos jogadores não)
static const char *RD_L( const char *pt, const char *en ) {
	static char			buf[8][200];
	static int			next;
	const unsigned char	*in = (const unsigned char *)( RdPT() ? pt : en );
	char				*out = buf[next = ( next + 1 ) & 7];
	int					n = 0;

	while ( *in && n < (int)sizeof( buf[0] ) - 1 ) {
		if ( in[0] == 0xC3 && in[1] ) {
			out[n++] = (char)( in[1] + 0x40 );
			in += 2;
		}
		else
			out[n++] = (char)*in++;
	}
	out[n] = 0;
	return out;
}

static qboolean RdIsolated( void ) {
	return ( rsParams.rs_enable && rsParams.rs_duelIsolate ) ? qtrue : qfalse;
}

/*
===========================================================================
O filtro
===========================================================================
*/

static qboolean RdMine( const snapshot_t *s, int client ) {
	return ( client == s->ps.clientNum || client == s->ps.duelIndex ) ? qtrue : qfalse;
}

// num duelo: o que não é da dupla nem do mapa sai
static qboolean RdKeepInDuel( const snapshot_t *s, const entityState_t *es ) {
	int tag;

	if ( es->number < MAX_CLIENTS && es->eType == ET_PLAYER )
		return RdMine( s, es->number );
	if ( es->eType == ET_NPC )
		return ( s->ps.m_iVehicleNum && es->number == s->ps.m_iVehicleNum ) ? qtrue : qfalse;
	tag = RS_UnpackDimTag( es );
	return ( !tag || RdMine( s, tag - 1 ) ) ? qtrue : qfalse;
}

// 1.3.1: quem está na Arena, um bit por jogador (configstring do servidor)
static unsigned RdArenaMask( void ) {
	const char *cs;

	if ( !rsParams.rs_enable || !rsParams.rs_arena )
		return 0;
	cs = CG_ConfigString( CS_RS_ARENA );
	return ( cs && cs[0] ) ? (unsigned)strtoul( cs, NULL, 16 ) : 0;
}

static qboolean RdInArena( unsigned mask, int client ) {
	return ( client >= 0 && client < MAX_CLIENTS && ( mask & ( 1u << client ) ) ) ? qtrue : qfalse;
}

// está na outra dimensão (Principal x Arena)? O que é do mapa existe nas duas.
static qboolean RdOtherDim( const entityState_t *es, unsigned mask, qboolean mine ) {
	int tag;

	if ( es->number < MAX_CLIENTS && es->eType == ET_PLAYER )
		return RdInArena( mask, es->number ) != mine ? qtrue : qfalse;
	if ( es->eType == ET_NPC )
		return mine;
	tag = RS_UnpackDimTag( es );
	if ( !tag )
		return qfalse;
	return ( tag == RS_DIMTAG_WORLD ? qfalse : RdInArena( mask, tag - 1 ) ) != mine ? qtrue : qfalse;
}

static void RdArenaFilter( snapshot_t *s ) {
	const unsigned	mask = RdArenaMask();
	const qboolean	mine = RdInArena( mask, s->ps.clientNum );
	int				i, n = 0;

	if ( !mask )
		return;
	for ( i = 0; i < s->numEntities; i++ ) {
		if ( RdOtherDim( &s->entities[i], mask, mine ) )
			continue;
		if ( n != i )
			s->entities[n] = s->entities[i];
		n++;
	}
	s->numEntities = n;
}

void CG_RsDimFilter( snapshot_t *s ) {
	const qboolean	ghost = ( rsParams.rs_enable && ( s->ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GHOST ) ) ? qtrue : qfalse;
	const qboolean	watching = ( s->ps.pm_type == PM_SPECTATOR || s->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR ) ? qtrue : qfalse;
	qboolean		hide;
	int				i, n = 0;

	if ( rsParams.rs_enable && ( ghost || !s->ps.duelInProgress ) )
		RdArenaFilter( s );
	if ( !RdIsolated() && !ghost )
		return;
	for ( i = 0; i < s->numEntities; i++ ) {
		const entityState_t *es = &s->entities[i];
		if ( es->number < MAX_CLIENTS && es->eType == ET_PLAYER )
			rd.dueling[es->number] = es->bolt1 ? 1 : 0;
	}
	hide = ( !s->ps.duelInProgress && !watching && rs_duelView.integer == 2 ) ? qtrue : qfalse;

	for ( i = 0; i < s->numEntities; i++ ) {
		entityState_t	*es = &s->entities[i];
		const qboolean	player = ( es->number < MAX_CLIENTS && es->eType == ET_PLAYER ) ? qtrue : qfalse;

		if ( s->ps.duelInProgress && RdIsolated() ) {
			if ( !RdKeepInDuel( s, es ) )
				continue;
		}
		else if ( player ) {
			if ( es->bolt1 && RdIsolated() ) {
				if ( hide )
					continue;
				es->solid = 0;
			}
		}
		else if ( hide && es->eType != ET_NPC && es->eType != ET_BODY ) {
			const int tag = RS_UnpackDimTag( es );
			if ( tag > 0 && tag <= MAX_CLIENTS && rd.dueling[tag - 1] )
				continue;
		}
		// saindo de um duelo em cima de alguém: os dois se atravessam até se separar
		if ( ( player || es->eType == ET_NPC ) && ( ghost || ( player && RS_EntityGhost( es ) ) ) )
			es->solid = 0;
		if ( n != i )
			s->entities[n] = *es;
		n++;
	}
	s->numEntities = n;
}

// como desenhar um duelista visto de fora: qfalse = deixa com o JKA (escuro e com a bolha azul)
qboolean CG_RsDuelistLook( const centity_t *cent, refEntity_t *body ) {
	if ( !RdIsolated() || cg.snap->ps.duelInProgress || !cent->currentState.bolt1 || cent->currentState.number >= MAX_CLIENTS )
		return qfalse;
	if ( body && rs_duelView.integer == 1 && !( cent->currentState.eFlags & EF_DEAD ) ) {
		// silhueta sombreada com cor própria: a transparência normal some com texturas que usam o canal alfa para outra coisa
		body->renderfx &= ~( RF_RGB_TINT | RF_FORCE_ENT_ALPHA );
		body->customShader = trap->R_RegisterShader( "gfx/rs/ghost" );
	}
	return qtrue;
}

/*
===========================================================================
Mensagens automáticas
===========================================================================
*/

static const struct {
	const char	*pt, *en, *cvar, *labelPt, *labelEn;
} rdMsg[RS_MSG_COUNT] = {
	{ "entrar",	"enter",	"rs_msgEnter",		"ao entrar no servidor",	"when joining the server" },
	{ "duelo",	"duel",		"rs_msgDuelStart",	"ao começar um duelo",		"when a duel starts" },
	{ "vencer",	"win",		"rs_msgDuelWin",	"ao vencer um duelo",		"when you win a duel" },
	{ "perder",	"lose",		"rs_msgDuelLose",	"ao perder um duelo",		"when you lose a duel" },
};

static void RdSay( rsMsg_t kind, int opponent, int delay ) {
	const char	*tokens[] = { "{nome}", "{name}" };
	char		text[MAX_CVAR_VALUE_STRING], out[MAX_SAY_TEXT], name[MAX_NETNAME] = "";
	const char	*in;
	int			i, n = 0;

	if ( cg.demoPlayback )
		return;		// numa demo os avisos do servidor passam de novo
	trap->Cvar_VariableStringBuffer( rdMsg[kind].cvar, text, sizeof( text ) );
	if ( opponent >= 0 && opponent < MAX_CLIENTS && cgs.clientinfo[opponent].infoValid ) {
		Q_strncpyz( name, cgs.clientinfo[opponent].name, sizeof( name ) );
		Q_CleanStr( name );
	}
	for ( in = text; *in && n < (int)sizeof( out ) - 1; ) {
		for ( i = 0; i < 2; i++ )
			if ( !Q_stricmpn( in, tokens[i], (int)strlen( tokens[i] ) ) )
				break;
		if ( i < 2 ) {
			const char *p;
			for ( p = name; *p && n < (int)sizeof( out ) - 1; p++ )
				if ( *p != '"' )
					out[n++] = *p;
			in += strlen( tokens[i] );
			continue;
		}
		if ( *in != '"' && (unsigned char)*in >= ' ' )
			out[n++] = *in;
		in++;
	}
	out[n] = 0;
	for ( i = 0; out[i] == ' '; i++ )
		;
	if ( !out[i] )
		return;

	for ( i = 0; i < 4; i++ ) {
		if ( rd.queueAt[i] )
			continue;
		if ( kind != RS_MSG_ENTER && rs_msgDuelTo.integer && opponent >= 0 )
			Com_sprintf( rd.queue[i], sizeof( rd.queue[i] ), "tell %d \"%s\"", opponent, out );
		else
			Com_sprintf( rd.queue[i], sizeof( rd.queue[i] ), "say \"%s\"", out );
		rd.queueAt[i] = trap->Milliseconds() + delay;
		return;
	}
}

// uma por vez e com folga: o servidor joga fora comandos seguidos demais
static void RdQueueRun( void ) {
	const int now = trap->Milliseconds();
	int i, best = -1;

	if ( rd.lastSent && now - rd.lastSent < 1200 )
		return;
	for ( i = 0; i < 4; i++ )
		if ( rd.queueAt[i] && rd.queueAt[i] <= now && ( best < 0 || rd.queueAt[i] < rd.queueAt[best] ) )
			best = i;
	if ( best < 0 )
		return;
	trap->SendClientCommand( rd.queue[best] );
	rd.queueAt[best] = 0;
	rd.lastSent = now;
}

// /rs_msg [entrar|duelo|vencer|perder] [texto | limpar]
void CG_RsMsg_f( void ) {
	char	which[32], text[MAX_CVAR_VALUE_STRING], line[128];
	int		i;

	Q_strncpyz( which, CG_Argv( 1 ), sizeof( which ) );
	for ( i = 0; i < RS_MSG_COUNT; i++ )
		if ( !Q_stricmp( which, rdMsg[i].pt ) || !Q_stricmp( which, rdMsg[i].en ) )
			break;
	if ( i < RS_MSG_COUNT && trap->Cmd_Argc() > 2 ) {
		int a;
		text[0] = 0;
		for ( a = 2; a < trap->Cmd_Argc(); a++ ) {
			if ( a > 2 )
				Q_strcat( text, sizeof( text ), " " );
			Q_strcat( text, sizeof( text ), CG_Argv( a ) );
		}
		if ( !Q_stricmp( text, "limpar" ) || !Q_stricmp( text, "clear" ) )
			text[0] = 0;
		trap->Cvar_Set( rdMsg[i].cvar, text );
	}
	for ( i = 0; i < RS_MSG_COUNT; i++ ) {
		trap->Cvar_VariableStringBuffer( rdMsg[i].cvar, text, sizeof( text ) );
		Com_sprintf( line, sizeof( line ), "^3%s^7 (%s): ", RdPT() ? rdMsg[i].pt : rdMsg[i].en, RdPT() ? rdMsg[i].labelPt : rdMsg[i].labelEn );
		RS_ToAscii( line );		// o console não desenha acentos
		trap->Print( "%s%s\n", line, text[0] ? text : RD_L( "(nenhuma)", "(none)" ) );
	}
	trap->Print( "%s\n", RD_L( "Uso: /rs_msg vencer Boa luta, {nome}!   ou   /rs_msg vencer limpar",
		"Usage: /rs_msg win Good fight, {name}!   or   /rs_msg win clear" ) );
}

/*
===========================================================================
Avisos
===========================================================================
*/

static const char *RdName( int client ) {
	if ( client < 0 || client >= MAX_CLIENTS || !cgs.clientinfo[client].infoValid )
		return RD_L( "o adversário", "your opponent" );
	return cgs.clientinfo[client].name;
}

static void RdBanner( const char *result, const char *title, const char *line1, const char *line2 ) {
	Q_strncpyz( rd.result, result, sizeof( rd.result ) );
	Q_strncpyz( rd.title, title, sizeof( rd.title ) );
	Q_strncpyz( rd.line1, line1, sizeof( rd.line1 ) );
	Q_strncpyz( rd.line2, line2, sizeof( rd.line2 ) );
	rd.bannerTime = cg.time;
}

static void RdArena( const char *result, const char *line2 ) {
	RdBanner( result, RD_L( "DIMENSÃO ARENA", "ARENA DIMENSION" ),
		RD_L( "O mesmo mapa, só com quem entrou aqui. A Principal não vê nem atrapalha.", "The same map, only with those who came in. The Main one can't see or get in the way." ),
		line2 && line2[0] ? line2 : RD_L( "Para voltar: F7, Arena, ou /rs_dim no console.", "To go back: F7, Arena, or /rs_dim in the console." ) );
}

// a dimensão em que estou agora, fora de um duelo
static void RdMain( const char *result ) {
	if ( cg.snap && RdInArena( RdArenaMask(), cg.snap->ps.clientNum ) ) {
		RdArena( result, NULL );
		return;
	}
	RdBanner( result, RD_L( "DIMENSÃO PRINCIPAL", "MAIN DIMENSION" ),
		RD_L( "O combate livre do mapa, com todo mundo.", "The map's open combat, with everyone." ),
		RD_L( "Para um duelo só de vocês dois, desafie alguém com o sabre na mão.", "For a duel with just the two of you, challenge someone with your saber out." ) );
}

/*
rsd dim <0|1> <bots que vão> <bots que ficam> | dimbots <n> | dimwait <ms> | dimduel | nodim | dimhelp (1.3.1, Arena)
rsd <tipo> ...: hello | start <adversário> <vitórias> <derrotas> | win | lose | draw | cancel (iguais) | calm <ms> | hook <ms>
*/
void CG_RsDuelCommand( void ) {
	char			what[16], result[128], text[128];
	const int		opp = atoi( CG_Argv( 2 ) ), wins = atoi( CG_Argv( 3 ) ), losses = atoi( CG_Argv( 4 ) );
	const qboolean	iso = RdIsolated();
	const char		*name;

	Q_strncpyz( what, CG_Argv( 1 ), sizeof( what ) );
	if ( !strcmp( what, "hello" ) ) {
		RdSay( RS_MSG_ENTER, -1, 2000 );
		rd.welcome = qtrue;
		return;
	}
	if ( !strcmp( what, "dim" ) || !strcmp( what, "dimbots" ) ) {
		const int	bots = what[3] ? opp : wins, stay = what[3] ? 0 : losses;

		text[0] = 0;
		if ( bots == 1 )
			Q_strncpyz( text, RD_L( "1 bot veio com você.", "1 bot came with you." ), sizeof( text ) );
		else if ( what[3] && !bots )
			Q_strncpyz( text, RD_L( "Nenhum bot para trazer: todos já estão aqui, ou em duelo.", "No bots to bring: they are all here already, or in a duel." ), sizeof( text ) );
		else if ( bots > 1 )
			Com_sprintf( text, sizeof( text ), RD_L( "%d bots vieram com você.", "%d bots came with you." ), bots );
		else if ( stay > 0 ) {	// os bots não trocam sozinhos: diz onde ficaram e como levar
			if ( stay == 1 )
				Q_strncpyz( text, opp ? RD_L( "1 bot ficou na Principal.", "1 bot stayed in the Main dimension." ) : RD_L( "1 bot ficou na Arena.", "1 bot stayed in the Arena." ), sizeof( text ) );
			else
				Com_sprintf( text, sizeof( text ), opp ? RD_L( "%d bots ficaram na Principal.", "%d bots stayed in the Main dimension." ) : RD_L( "%d bots ficaram na Arena.", "%d bots stayed in the Arena." ), stay );
			Q_strcat( text, sizeof( text ), stay == 1 ? RD_L( " Para levá-lo: F7, Arena.", " To bring it: F7, Arena." ) : RD_L( " Para levá-los: F7, Arena.", " To bring them: F7, Arena." ) );
		}
		rd.calmUntil = 0;
		if ( what[3] )
			RdBanner( text, "", "", "" );
		else if ( opp )
			RdArena( "", text );
		else {
			RdBanner( stay > 0 && bots < 1 ? "" : text, RD_L( "DIMENSÃO PRINCIPAL", "MAIN DIMENSION" ), RD_L( "O combate livre do mapa, com todo mundo.", "The map's open combat, with everyone." ),
				stay > 0 && bots < 1 ? text : RD_L( "Para a Arena: F7, Arena, ou /rs_dim no console.", "To the Arena: F7, Arena, or /rs_dim in the console." ) );
		}
		return;
	}
	if ( !strcmp( what, "nodim" ) || !strcmp( what, "dimduel" ) || !strcmp( what, "dimhelp" ) ) {
		RdBanner( what[0] == 'n' ? RD_L( "A Arena não está disponível aqui (só FFA e Team FFA)", "The Arena is not available here (FFA and Team FFA only)" )
			: what[3] == 'd' ? RD_L( "Termine o duelo antes de trocar de dimensão", "Finish the duel before changing dimensions" )
			: RD_L( "Use /rs_dim arena, /rs_dim principal ou /rs_dim arena 3 (leva 3 bots)", "Use /rs_dim arena, /rs_dim main or /rs_dim arena 3 (brings 3 bots)" ), "", "", "" );
		return;
	}
	if ( !strcmp( what, "calm" ) || !strcmp( what, "hook" ) || !strcmp( what, "dimwait" ) ) {
		rd.calmDim = ( what[0] == 'd' ) ? qtrue : qfalse;
		rd.calmHook = ( what[0] == 'h' ) ? qtrue : qfalse;
		rd.calmUntil = cg.time + opp;
		rd.calmShown = cg.time;
		return;
	}

	CG_RsProfileDuel( what, opp );	// 1.3.1
	name = RdName( opp );
	rd.opponent = opp;
	rd.wins = wins;
	rd.losses = losses;
	rd.calmUntil = 0;
	if ( !strcmp( what, "start" ) ) {
		if ( iso )
			RdBanner( "", RD_L( "DIMENSÃO DO DUELO", "DUEL DIMENSION" ),
				va( RD_L( "Só você e %s^7. Ninguém de fora bate, empurra ou atrapalha.", "Just you and %s^7. Nobody outside can hit, push or get in the way." ), name ),
				rsParams.rs_duelDistance > 0 ? RD_L( "Termina quando um cair. Afastar-se demais cancela.", "It ends when one falls. Moving too far away cancels it." )
					: RD_L( "Termina quando um cair.", "It ends when one falls." ) );
		RdSay( RS_MSG_START, opp, 300 );
		return;
	}
	if ( !strcmp( what, "win" ) ) {
		Com_sprintf( result, sizeof( result ), RD_L( "Você venceu %s^7 (%d x %d)", "You beat %s^7 (%d x %d)" ), name, wins, losses );
		RdSay( RS_MSG_WIN, opp, 1000 );
	}
	else if ( !strcmp( what, "lose" ) ) {
		Com_sprintf( result, sizeof( result ), RD_L( "%s^7 venceu você (%d x %d)", "%s^7 beat you (%d x %d)" ), name, wins, losses );
		RdSay( RS_MSG_LOSE, opp, 1000 );
	}
	else if ( !strcmp( what, "draw" ) )
		Q_strncpyz( result, RD_L( "Empate", "Draw" ), sizeof( result ) );
	else if ( !strcmp( what, "cancel" ) )
		Q_strncpyz( result, RD_L( "Duelo cancelado: vida e escudo como antes", "Duel canceled: health and shield as before" ), sizeof( result ) );
	else
		return;
	if ( iso )
		RdMain( result );
	else
		RdBanner( result, "", "", "" );
}

static float RdScale( void ) {
	const float s = rs_hudScale.value;
	return s < 0.25f ? 0.25f : s > 4.0f ? 4.0f : s;
}

static void RdText( float y, float scale, const vec4_t base, float alpha, const char *text ) {
	vec4_t c;

	VectorCopy4( base, c );
	c[3] *= alpha;
	CG_RsTextPaint( SCREEN_WIDTH * 0.5f - CG_RsTextWidth( text, scale ) * 0.5f, y, scale, c, text );
}

// todo quadro, também como espectador e com a HUD desligada
/*
1.3.2: o chute ganhou tecla própria e ela nasce em branco (o Q, do JKA, já tem função).
Avisa uma vez só, com o jogador vivo e sem outro aviso na tela.
*/
static void RdKickHint( void ) {
	if ( rs_kickHint.integer || !cg.snap || cg.demoPlayback || !RS_KickRule( &cg.snap->ps ) )
		return;
	if ( cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR || cg.snap->ps.stats[STAT_HEALTH] <= 0 || ( cg.snap->ps.pm_flags & PMF_FOLLOW ) ) {
		rd.aliveSince = 0;
		return;
	}
	if ( !rd.aliveSince )
		rd.aliveSince = cg.time;
	if ( cg.time - rd.aliveSince < 9000 || cg.time - rd.bannerTime < 9000 )
		return;
	trap->Cvar_Set( "rs_kickHint", "1" );
	if ( trap->Key_GetKey( "+rs_kick" ) != -1 )
		return;
	RdBanner( "", RD_L( "CHUTE COM TECLA PRÓPRIA", "KICK HAS ITS OWN KEY" ),
		RD_L( "Vale em todos os estilos. O ataque alternativo do bastão agora arremessa.", "It works in every style. The staff's alternate attack now throws." ),
		RD_L( "Escolha a tecla em F7, Teclas (sugestão: X).", "Pick the key in F7, Keys (suggestion: X)." ) );
}

void CG_RsDuelFrame( void ) {
	RdQueueRun();
	RdKickHint();
	if ( rd.welcome && cg.snap && RdIsolated() && cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR ) {
		rd.welcome = qfalse;
		RdMain( "" );
	}
}

void CG_RsDrawDuel( void ) {
	static const vec4_t	white = { 0.95f, 0.965f, 0.98f, 1.0f }, dim = { 0.78f, 0.82f, 0.88f, 0.9f };
	static const vec4_t	amber = { 1.0f, 0.69f, 0.125f, 1.0f }, cyan = { 0.247f, 0.878f, 1.0f, 1.0f };
	const float			s = RdScale();
	const int			age = cg.time - rd.bannerTime;

	if ( !rs_hudDuel.integer || !cg.snap || ( trap->Key_GetCatcher() & KEYCATCH_UI ) )	// por baixo de um menu, só atrapalha
		return;

	if ( rd.bannerTime && age >= 0 && age < RS_BANNER_MS ) {
		const float	alpha = age < 250 ? age / 250.0f : age > RS_BANNER_MS - 700 ? ( RS_BANNER_MS - age ) / 700.0f : 1.0f;
		float		y = 66.0f;
		vec4_t		line;

		if ( rd.result[0] ) {
			RdText( y, 0.95f * s, amber, alpha, rd.result );
			y += 25.0f * s;
		}
		if ( rd.title[0] ) {
			RdText( y, 0.95f * s, white, alpha, rd.title );
			y += 21.0f * s;
			VectorCopy4( cyan, line );
			line[3] = alpha;
			CG_FillRect( SCREEN_WIDTH * 0.5f - 45.0f * s, y, 90.0f * s, 1.0f, line );
			y += 6.0f * s;
			RdText( y, 0.72f * s, dim, alpha, rd.line1 );
			RdText( y + 15.0f * s, 0.72f * s, dim, alpha, rd.line2 );
		}
	}
	else if ( cg.snap->ps.duelInProgress && rsParams.rs_enable && ( cg.snap->ps.pm_flags & PMF_FOLLOW ) )	// assistindo: o placar é dos dois, não meu
		RdText( 34.0f, 0.72f * s, white, 0.9f, va( "%s ^7%s ^7x %s", RD_L( "Duelo:", "Duel:" ), RdName( cg.snap->ps.clientNum ), RdName( cg.snap->ps.duelIndex ) ) );
	else if ( cg.snap->ps.duelInProgress && rsParams.rs_enable )
		RdText( 34.0f, 0.72f * s, white, 0.9f, va( "%s ^7%s   %d x %d", RD_L( "Duelo:", "Duel:" ), RdName( cg.snap->ps.duelIndex ), rd.wins, rd.losses ) );
	else {	// 1.3.1: lembra que está na Arena, e com quantos
		const unsigned	mask = RdArenaMask();
		int				i, n = 0;

		if ( RdInArena( mask, cg.snap->ps.clientNum ) ) {
			for ( i = 0; i < MAX_CLIENTS; i++ )
				n += ( mask >> i ) & 1;
			RdText( 34.0f, 0.72f * s, dim, 0.9f, va( n == 1 ? RD_L( "Arena: só você", "Arena: just you" ) : RD_L( "Arena: %d lutadores", "Arena: %d fighters" ), n ) );
		}
	}

	if ( rd.calmUntil > cg.time && cg.time - rd.calmShown < 2500 && !cg.snap->ps.duelInProgress ) {
		RdText( 300.0f, 0.95f * s, amber, 1.0f, va( rd.calmDim ? RD_L( "TROCAR DE DIMENSÃO EM %d S", "CHANGE DIMENSION IN %d S" ) : rd.calmHook ? RD_L( "GANCHO EM %d S", "GRAPPLE IN %d S" ) : RD_L( "DUELO EM %d S", "DUEL IN %d S" ), ( rd.calmUntil - cg.time + 999 ) / 1000 ) );
		RdText( 300.0f + 20.0f * s, 0.72f * s, dim, 1.0f, rd.calmDim ? RD_L( "Você lutou há pouco: a troca não serve para fugir.", "You were just fighting: changing is not an escape." ) : rd.calmHook ? RD_L( "Você lutou há pouco: o gancho não serve para fugir.", "You were just fighting: the grapple is not an escape." )
			: RD_L( "Você lutou há pouco: espere e desafie de novo.", "You were just fighting: wait, then challenge again." ) );
	}
}

// o nome do adversário no canto já está no nosso placar
qboolean CG_RsDuelLabel( void ) {
	return ( rsParams.rs_enable && rs_hudDuel.integer ) ? qtrue : qfalse;
}

void CG_RsDuelReset( void ) {
	memset( &rd, 0, sizeof( rd ) );
	rd.opponent = -1;
}
