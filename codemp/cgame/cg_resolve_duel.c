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
#include "ui/rs_draw.h"
#include "ui/rs_icons.h"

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
	int			askUntil, askFrom;		// 1.3.3: alguém me chamou para um duelo
	int			sentUntil, sentTo;		// chamei alguém
	// chat na fila
	char		queue[4][MAX_SAY_TEXT + 32];
	int			queueAt[4];
	int			lastSent;
} rd;

#define RS_BANNER_MS	6500
#define RS_ASK_MS		5000	// o mesmo tempo que o servidor espera a resposta (Cmd_EngageDuel_f)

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
	if ( CG_RsVanished( cent->currentState.number ) ) {	// 1.3.4: rs_admin vanish
		if ( body && !( cent->currentState.eFlags & EF_DEAD ) ) {
			body->renderfx &= ~( RF_RGB_TINT | RF_FORCE_ENT_ALPHA );
			body->customShader = trap->R_RegisterShader( "gfx/rs/ghost" );
		}
		return qtrue;
	}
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
rsd <tipo> ...: hello | start <adversário> <vitórias> <derrotas> | win | lose | draw | cancel (iguais) | calm <ms> | hook <ms> | ask <quem me chamou> | asked <quem chamei> (1.3.3)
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

	if ( !strcmp( what, "ask" ) ) {	// 1.3.3
		rd.askFrom = opp;
		rd.askUntil = cg.time + RS_ASK_MS;
		trap->S_StartLocalSound( cgs.media.talkSound, CHAN_LOCAL_SOUND );
		return;
	}
	if ( !strcmp( what, "asked" ) ) {
		rd.sentTo = opp;
		rd.sentUntil = cg.time + RS_ASK_MS;
		rd.calmUntil = 0;
		return;
	}

	CG_RsProfileDuel( what, opp );	// 1.3.1
	name = RdName( opp );
	rd.opponent = opp;
	rd.wins = wins;
	rd.losses = losses;
	rd.calmUntil = rd.askUntil = rd.sentUntil = 0;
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

/*
===========================================================================
Desenho (1.3.3: medidas de 1920x1080, ui/rs_draw.c)
===========================================================================
*/

static float RdScale( void ) {
	return Com_Clamp( 0.25f, 4.0f, rs_hudScale.value );
}

// centro do alto da tela, no tamanho da HUD; a prancha não encolhe em 4:3 além do que já encolhe
static void RdTop( void ) {
	RSD_Screen( cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, qfalse );
	RSD_View( RSD_MID, RSD_LEFT, RdScale(), 0.0f, 0.0f );
}

static void RdText( rsdFont_t font, float size, float y, float track, const vec4_t color, float alpha, const char *text ) {
	RSD_Text( font, size, 960.0f, y, RSD_MID, track, color, alpha, RSD_SHADOW | RSD_COLORS, text );
}

// placa do alto: nomes dos dois lados do losango. score NULL = sem placar. Devolve a altura em que ficou
float CG_RsVersus( const char *left, const char *right, const char *scoreL, const char *scoreR, const char *caption ) {
	const float x = 690.0f, y = 52.0f + CG_RsTop( 100.0f ), w = 540.0f, h = 58.0f, room = scoreL ? 180.0f : 206.0f;

	RdTop();
	RSD_Para( x, y, w, h, 24.0f, rsdInk, 0.74f );
	RSD_ParaLine( x, y, w, h, 24.0f, 1.2f, rsdWhite, 0.16f );
	RSD_Text( RSF_TEXTB, 24.0f, x + 38.0f, y + 38.0f, RSD_LEFT, 0.0f, rsdWhite, 1.0f, RSD_COLORS | RSD_SHADOW, RSD_Fit( RSF_TEXTB, 24.0f, 0.0f, RSD_COLORS, left, room ) );
	RSD_Text( RSF_TEXTB, 24.0f, x + w - 38.0f, y + 38.0f, RSD_RIGHT, 0.0f, rsdWhite, 1.0f, RSD_COLORS | RSD_SHADOW, RSD_Fit( RSF_TEXTB, 24.0f, 0.0f, RSD_COLORS, right, room ) );
	if ( scoreL ) {
		RSD_Text( RSF_BOLD, 38.0f, 925.0f + 9.0f, y + 42.0f, RSD_RIGHT, 0.0f, rsdCyan, 1.0f, RSD_SHADOW, scoreL );
		RSD_Text( RSF_BOLD, 38.0f, 995.0f - 9.0f, y + 42.0f, RSD_LEFT, 0.0f, rsdWhite, 0.85f, RSD_SHADOW, scoreR );
	}
	RSD_Dia( 960.0f, y + 29.0f, 6.0f, 9.0f, rsdWhite, 1.0f );
	if ( caption && caption[0] )
		RSD_Text( RSF_CAPS, 16.0f, 960.0f, y + 87.0f, RSD_MID, 0.14f, rsdWhite, 0.85f, RSD_SHADOW | RSD_UPPER, caption );
	return y;
}

// janela do desafio: quem chama, a tecla que aceita e o tempo que resta. Some em 5 s ou quando o duelo começa
static qboolean RdDrawChallenge( void ) {
	const int	left = rd.askUntil - cg.time;
	const float	x = 660.0f, w = 600.0f, h = 150.0f;
	const int	key = trap->Key_GetKey( "engage_duel" );
	const char	*keyName = key > 0 ? CG_RsKeyName( key ) : "";
	float		in, keyW, y;
	char		buf[160];

	if ( !rd.askUntil || left <= 0 || left > RS_ASK_MS || cg.snap->ps.duelInProgress ) {
		rd.askUntil = 0;
		return qfalse;
	}
	in = Com_Clamp( 0.0f, 1.0f, ( RS_ASK_MS - left ) / 180.0f );
	if ( left < 250 )
		in = left / 250.0f;
	y = 120.0f + CG_RsTop( 250.0f );
	RdTop();
	RSD_Plate( 960.0f, y + 86.0f, 420.0f, 170.0f, 0.6f * in );
	RSD_Para( x, y, w, h, 30.0f, rsdInk, 0.86f * in );
	RSD_ParaLine( x, y, w, h, 30.0f, 1.2f, rsdWhite, 0.18f * in );
	RSD_Para( x + 29.0f, y, w - 29.0f, 4.0f, 1.0f, rsdCyan, in );

	RSD_Dia( x + 82.0f, y + 62.0f, 27.0f, 34.0f, rsdInk, 0.8f * in );
	RSD_DiaLine( x + 82.0f, y + 62.0f, 27.0f, 34.0f, 2.5f, rsdCyan, in );
	CG_RsIcon( RS_ICON_WEAPON + WP_SABER, x + 82.0f, y + 62.0f, 30.0f, rsdWhite, in );

	Com_sprintf( buf, sizeof( buf ), RD_L( "%s^7 chama você para um duelo", "%s^7 calls you to a duel" ), RdName( rd.askFrom ) );
	RSD_Text( RSF_TEXTB, 24.0f, x + 130.0f, y + 56.0f, RSD_LEFT, 0.0f, rsdWhite, in, RSD_COLORS, RSD_Fit( RSF_TEXTB, 24.0f, 0.0f, RSD_COLORS, buf, w - 160.0f ) );
	RSD_Text( RSF_TEXT, 18.0f, x + 130.0f, y + 86.0f, RSD_LEFT, 0.0f, rsdWhite, 0.85f * in, 0,
		RdIsolated() ? RD_L( "Só vocês dois, numa dimensão própria.", "Just the two of you, in your own dimension." ) : RD_L( "Vale até um dos dois cair.", "Until one of you falls." ) );

	if ( keyName[0] ) {
		keyW = RSD_TextWidth( RSF_MONO, 18.0f, 0.0f, 0, keyName ) + 22.0f;
		if ( keyW < 34.0f )
			keyW = 34.0f;
		RSD_Rect( x + 130.0f, y + 100.0f, keyW, 32.0f, rsdInk, in );
		RSD_Frame( x + 130.0f, y + 100.0f, keyW, 32.0f, 1.6f, rsdCyan, in );
		RSD_Text( RSF_MONO, 18.0f, x + 130.0f + keyW * 0.5f, y + 122.5f, RSD_MID, 0.0f, rsdCyan, in, 0, keyName );
		RSD_Text( RSF_TEXTB, 18.0f, x + 142.0f + keyW, y + 122.5f, RSD_LEFT, 0.0f, rsdWhite, in, 0,
			cg.snap->ps.weapon != WP_SABER ? RD_L( "aceitar, com o sabre na mão", "accept, with your saber out" ) : RD_L( "aceitar, olhando para ele", "accept, looking at them" ) );
	}
	else
		RSD_Text( RSF_TEXTB, 18.0f, x + 130.0f, y + 122.5f, RSD_LEFT, 0.0f, rsdAmber, in, 0, RD_L( "Sem tecla para aceitar: F7, Teclas", "No key to accept: F7, Keys" ) );
	RSD_Text( RSF_MONO, 18.0f, x + w - 62.0f, y + 122.5f, RSD_RIGHT, 0.0f, rsdWhite, 0.85f * in, 0, va( "%d s", ( left + 999 ) / 1000 ) );
	RSD_Para( x, y + h, ( w - 30.0f ) * left / (float)RS_ASK_MS, 5.0f, 3.0f, rsdCyan, in );
	return qtrue;
}

static void RdDrawBanner( int age ) {
	const float	alpha = age < 250 ? age / 250.0f : age > RS_BANNER_MS - 700 ? ( RS_BANNER_MS - age ) / 700.0f : 1.0f;
	const float	top = CG_RsTop( rd.title[0] ? 230.0f : 130.0f );
	float		y = 178.0f + top;

	RdTop();
	RSD_Plate( 960.0f, top + ( rd.title[0] ? ( rd.result[0] ? 206.0f : 188.0f ) : 168.0f ), 620.0f, rd.title[0] ? 150.0f : 64.0f, 0.72f * alpha );
	if ( rd.result[0] ) {
		RdText( RSF_BOLD, 32.0f, y, 0.04f, rsdAmber, alpha, rd.result );
		y += 46.0f;
	}
	if ( rd.title[0] ) {
		RdText( RSF_BOLD, 34.0f, y, 0.15f, rsdWhite, alpha, rd.title );
		RSD_Rect( 850.0f, y + 17.0f, 100.0f, 1.5f, rsdCyan, 0.9f * alpha );
		RSD_Rect( 970.0f, y + 17.0f, 100.0f, 1.5f, rsdCyan, 0.9f * alpha );
		RSD_Dia( 960.0f, y + 17.5f, 4.5f, 6.5f, rsdCyan, alpha );
		RdText( RSF_TEXT, 19.0f, y + 48.0f, 0.0f, rsdWhite, 0.92f * alpha, rd.line1 );
		RdText( RSF_TEXT, 19.0f, y + 76.0f, 0.0f, rsdWhite, 0.80f * alpha, rd.line2 );
	}
}

void CG_RsDrawDuel( void ) {
	const int			age = cg.time - rd.bannerTime;
	const playerState_t	*ps;

	if ( !rs_hudDuel.integer || !cg.snap || ( trap->Key_GetCatcher() & KEYCATCH_UI ) )	// por baixo de um menu, só atrapalha
		return;
	ps = &cg.snap->ps;

	if ( RdDrawChallenge() )
		;
	else if ( rd.bannerTime && age >= 0 && age < RS_BANNER_MS && !( ps->duelInProgress && age > 3500 ) )	// no duelo o placar volta logo
		RdDrawBanner( age );
	else if ( ps->duelInProgress && rsParams.rs_enable ) {
		char l[MAX_NETNAME + 4], a[12], b[12];

		Q_strncpyz( l, RdName( ps->clientNum ), sizeof( l ) );
		Com_sprintf( a, sizeof( a ), "%d", rd.wins );
		Com_sprintf( b, sizeof( b ), "%d", rd.losses );
		if ( ps->pm_flags & PMF_FOLLOW )	// assistindo: o placar é dos dois, não meu
			CG_RsVersus( l, RdName( ps->duelIndex ), NULL, NULL, RD_L( "DUELO", "DUEL" ) );
		else
			CG_RsVersus( l, RdName( ps->duelIndex ), a, b, RdIsolated() ? RD_L( "DUELO  ·  DIMENSÃO PRÓPRIA", "DUEL  ·  OWN DIMENSION" ) : RD_L( "DUELO", "DUEL" ) );
	}
	else {	// 1.3.1: lembra que está na Arena, e com quantos
		const unsigned	mask = RdArenaMask();
		int				i, n = 0;

		if ( RdInArena( mask, ps->clientNum ) ) {
			for ( i = 0; i < MAX_CLIENTS; i++ )
				n += ( mask >> i ) & 1;
			RdTop();
			RdText( RSF_CAPS, 18.0f, 78.0f + CG_RsTop( 40.0f ), 0.14f, rsdWhite, 0.9f, va( n == 1 ? RD_L( "ARENA  ·  SÓ VOCÊ", "ARENA  ·  JUST YOU" ) : RD_L( "ARENA  ·  %d LUTADORES", "ARENA  ·  %d FIGHTERS" ), n ) );
		}
	}

	if ( rd.sentUntil > cg.time && !ps->duelInProgress ) {	// quem desafiou: a quem, e até quando
		const int left = rd.sentUntil - cg.time;

		RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
		RSD_Zoom( 960.0f, 780.0f, RdScale() );
		RSD_Plate( 960.0f, 782.0f, 330.0f, 56.0f, 0.6f );
		RdText( RSF_TEXTB, 20.0f, 780.0f, 0.0f, rsdWhite, 1.0f, va( RD_L( "Desafio feito a %s^7", "You challenged %s^7" ), RdName( rd.sentTo ) ) );
		RSD_Rect( 960.0f - 90.0f * left / RS_ASK_MS, 794.0f, 180.0f * left / RS_ASK_MS, 2.0f, rsdCyan, 0.95f );
	}
	else if ( rd.calmUntil > cg.time && cg.time - rd.calmShown < 2500 && !ps->duelInProgress ) {
		RSD_View( RSD_MID, RSD_MID, 1.0f, 0.0f, 0.0f );
		RSD_Zoom( 960.0f, 780.0f, RdScale() );
		RSD_Plate( 960.0f, 784.0f, 380.0f, 74.0f, 0.68f );
		RdText( RSF_BOLD, 30.0f, 776.0f, 0.1f, rsdAmber, 1.0f, va( rd.calmDim ? RD_L( "TROCAR DE DIMENSÃO EM %d S", "CHANGE DIMENSION IN %d S" ) : rd.calmHook ? RD_L( "GANCHO EM %d S", "GRAPPLE IN %d S" ) : RD_L( "DUELO EM %d S", "DUEL IN %d S" ), ( rd.calmUntil - cg.time + 999 ) / 1000 ) );
		RdText( RSF_TEXT, 18.0f, 804.0f, 0.0f, rsdWhite, 0.9f, rd.calmDim ? RD_L( "Você lutou há pouco: a troca não serve para fugir.", "You were just fighting: changing is not an escape." ) : rd.calmHook ? RD_L( "Você lutou há pouco: o gancho não serve para fugir.", "You were just fighting: the grapple is not an escape." )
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
