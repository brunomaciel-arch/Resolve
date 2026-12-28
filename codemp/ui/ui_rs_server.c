/*
===========================================================================
RESOLVE 1.3.4 — o menu do servidor (F7, Servidor) e as regras de um servidor dos outros

O servidor manda a quem administra as listas (jogadores, punições, denúncias,
contas); o cgame as deixa em cvars ui_rsList_*, e aqui elas viram linhas. Cada
botão só monta o comando /rs_admin que a pessoa poderia digitar: quem decide se
ele vale é o servidor (game/rs_admin.c).

As linhas de regra do F7 são as mesmas na própria partida e no servidor de outra
pessoa. Lá, o valor mostrado vem do servidor, e mudar manda o pedido a ele; a
configuração de quem joga não é tocada. Sem permissão, o valor aparece como oculto.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod
#include "ui_local.h"
#include "ui_rs.h"
#include "rs_draw.h"
#include "../game/rs_public.h"

void Menu_ShowItemByName( menuDef_t *menu, const char *p, qboolean bShow );	// ui_shared.c

#define RS_SV_MENU		"rsserver"
#define RS_SV_ROWS		64
#define RS_SV_FIELDS	6

static const struct { const char *name, *def; } rsSvRule[] = {
	#define RS_CVAR( name, defVal, flags, desc ) { #name, defVal },
		#include "game/rs_cvars.h"
	#undef RS_CVAR
};

typedef struct svList_s {
	const char	*cvar;
	char		raw[16384], text[16384];
	char		*field[RS_SV_ROWS][RS_SV_FIELDS];
	int			count, sel;
} svList_t;

static svList_t	svPlayers = { "ui_rsList_p" }, svPenalties = { "ui_rsList_b" }, svAccounts = { "ui_rsList_c" }, svReports = { "ui_rsList_d" };
static int		svWho = -1;		// o jogador escolhido, pelo número: a lista muda de ordem
static qboolean	svWatching;

static const char *SvStr( const char *key ) {
	static char	buf[8][256];
	static int	at;

	at = ( at + 1 ) & 7;
	buf[at][0] = 0;
	trap->SE_GetStringTextString( key, buf[at], sizeof( buf[at] ) );
	return buf[at];
}

static qboolean SvPT( void ) {
	char lang[8];

	trap->Cvar_VariableStringBuffer( "ui_rsLang", lang, sizeof( lang ) );
	return lang[0] == 'p' ? qtrue : qfalse;
}

/*
===========================================================================
Regras do servidor em que se está
===========================================================================
*/

// -1 = a própria partida, ou servidor sem este controle: valem as cvars; 0 oculta, 1 só ver, 2 editar
static int SvAccess( void ) {
	uiClientState_t	cs;
	char			running[8];

	trap->Cvar_VariableStringBuffer( "sv_running", running, sizeof( running ) );
	if ( atoi( running ) )
		return -1;
	trap->GetClientState( &cs );
	if ( cs.connState < CA_CONNECTED )
		return -1;
	return (int)trap->Cvar_VariableValue( "ui_rsRulesAccess" );
}

static int SvRule( const char *name ) {
	int i;

	if ( !name || Q_stricmpn( name, "rs_", 3 ) )
		return -1;
	for ( i = 0; i < (int)ARRAY_LEN( rsSvRule ); i++ )
		if ( !Q_stricmp( rsSvRule[i].name, name ) )
			return i;
	return -1;
}

static void SvRuleValue( int rule, char *out, int size ) {
	static char	list[16384];
	const char	*s;

	Q_strncpyz( out, rsSvRule[rule].def, size );
	trap->Cvar_VariableStringBuffer( "ui_rsRules", list, sizeof( list ) );
	for ( s = list; *s; ) {
		const char *bar = strchr( s, '|' ), *eq = strchr( s, '=' );

		if ( !bar )
			break;
		if ( eq && eq < bar && atoi( s ) == rule ) {
			Q_strncpyz( out, eq + 1, Q_min( size, (int)( bar - eq ) ) );
			return;
		}
		s = bar + 1;
	}
}

// 0 = é uma cvar comum; 1 = regra oculta; 2 = regra que só dá para ver; 3 = regra que dá para mudar
int RS_UI_RuleState( const char *name ) {
	const int access = SvRule( name ) >= 0 ? SvAccess() : -1;

	return access < 0 ? 0 : access + 1;
}

void RS_UI_GetCvarString( const char *name, char *out, int size ) {
	const int state = RS_UI_RuleState( name );

	if ( !state )
		trap->Cvar_VariableStringBuffer( name, out, size );
	else if ( state == 1 )
		out[0] = 0;
	else
		SvRuleValue( SvRule( name ), out, size );
}

float RS_UI_GetCvarValue( const char *name ) {
	char value[256];

	if ( !RS_UI_RuleState( name ) )
		return trap->Cvar_VariableValue( name );
	RS_UI_GetCvarString( name, value, sizeof( value ) );
	return atof( value );
}

// troca um valor na nossa cópia, para o menu responder na hora; o servidor confirma em seguida
static void SvRuleGuess( int rule, const char *value ) {
	static char	list[16384], out[16384];
	const char	*s;

	trap->Cvar_VariableStringBuffer( "ui_rsRules", list, sizeof( list ) );
	out[0] = 0;
	for ( s = list; *s; ) {
		const char *bar = strchr( s, '|' );

		if ( !bar )
			break;
		if ( atoi( s ) != rule )
			Q_strncpyz( out + strlen( out ), s, Q_min( (int)( bar - s ) + 2, (int)( sizeof( out ) - strlen( out ) ) ) );
		s = bar + 1;
	}
	if ( strcmp( value, rsSvRule[rule].def ) )
		Q_strcat( out, sizeof( out ), va( "%d=%s|", rule, value ) );
	trap->Cvar_Set( "ui_rsRules", out );
}

static struct { int rule, at; char value[200]; } svPending = { -1, 0, "" };

static void SvFlush( void ) {
	if ( svPending.rule < 0 )
		return;
	trap->Cmd_ExecuteText( EXEC_APPEND, va( "rs_admin set %s \"%s\"\n", rsSvRule[svPending.rule].name, svPending.value ) );
	svPending.rule = -1;
}

void RS_UI_SetCvar( const char *name, const char *value ) {
	const int	state = RS_UI_RuleState( name );
	char		*p;

	if ( !state ) {
		trap->Cvar_Set( name, value );
		return;
	}
	if ( state < 3 )
		return;
	// junta os toques seguidos (texto letra a letra, barra arrastada) num pedido só
	if ( svPending.rule >= 0 && svPending.rule != SvRule( name ) )
		SvFlush();
	svPending.rule = SvRule( name );
	svPending.at = trap->Milliseconds();
	Q_strncpyz( svPending.value, value, sizeof( svPending.value ) );
	for ( p = svPending.value; *p; p++ )
		if ( *p == '"' || *p == '|' || *p == ';' )
			*p = '\'';
	SvRuleGuess( svPending.rule, svPending.value );
}

// preset: na própria partida, o arquivo; no servidor, o pedido
qboolean RS_UI_RemotePreset( int preset ) {
	static const char *const names[] = { "training", "standard", "hardcore" };
	const int access = SvAccess();

	if ( access < 0 )
		return qfalse;
	if ( access == 2 )
		trap->Cmd_ExecuteText( EXEC_APPEND, va( "rs_admin preset %s\n", names[Com_Clampi( 1, 3, preset ) - 1] ) );
	return qtrue;
}

/*
===========================================================================
Listas
===========================================================================
*/

static void SvParse( svList_t *l ) {
	static char	now[16384];
	char		*s, *e;
	int			f;

	trap->Cvar_VariableStringBuffer( l->cvar, now, sizeof( now ) );
	if ( !strcmp( now, l->raw ) )
		return;
	Q_strncpyz( l->raw, now, sizeof( l->raw ) );
	Q_strncpyz( l->text, now, sizeof( l->text ) );
	l->count = 0;
	for ( s = l->text; *s && l->count < RS_SV_ROWS; s = e ) {
		e = strchr( s, '\n' );
		if ( e )
			*e++ = 0;
		else
			e = s + strlen( s );
		for ( f = 0; f < RS_SV_FIELDS; f++ ) {
			char *tab = s ? strchr( s, '\t' ) : NULL;

			l->field[l->count][f] = s ? s : (char *)"";
			if ( tab )
				*tab = 0;
			s = tab ? tab + 1 : NULL;
		}
		l->count++;
	}
	if ( l->sel >= l->count )
		l->sel = l->count ? l->count - 1 : 0;
}

static const char *SvName( int client ) {
	static char	buf[2][MAX_NETNAME];
	static int	at;
	char		info[MAX_INFO_STRING];

	at ^= 1;
	info[0] = 0;
	trap->GetConfigString( CS_PLAYERS + client, info, sizeof( info ) );
	Q_strncpyz( buf[at], Info_ValueForKey( info, "n" ), sizeof( buf[at] ) );
	return buf[at];
}

static int SvRowOf( int client ) {
	int i;

	for ( i = 0; i < svPlayers.count; i++ )
		if ( atoi( svPlayers.field[i][0] ) == client )
			return i;
	return -1;
}

static int SvStatus( int client ) {
	const int row = SvRowOf( client );

	return row < 0 ? 0 : atoi( svPlayers.field[row][2] );
}

static svList_t *SvFeeder( int feeder ) {
	svList_t *l = feeder == FEEDER_RS_PLAYERS ? &svPlayers : feeder == FEEDER_RS_PENALTIES ? &svPenalties
		: feeder == FEEDER_RS_ACCOUNTS ? &svAccounts : feeder == FEEDER_RS_REPORTS ? &svReports : NULL;

	if ( l )
		SvParse( l );
	return l;
}

int UI_RsServerCount( int feeder ) {
	const svList_t *l = SvFeeder( feeder );

	return l ? l->count : 0;
}

int UI_RsServerCurrent( int feeder ) {
	const svList_t *l = SvFeeder( feeder );

	if ( !l )
		return -2;
	if ( feeder == FEEDER_RS_PLAYERS )
		return SvRowOf( svWho );
	return l->count ? l->sel : -1;
}

static const char *SvAgo( const char *seconds ) {
	const int s = atoi( seconds );

	return s < 60 ? SvStr( "RS_SV_NOW" ) : va( SvStr( "RS_SV_AGO" ), RS_AdmDuration( s < 3600 ? s / 60 * 60 : s < 86400 ? s / 3600 * 3600 : s, SvPT() ) );
}

static const char *SvUpper( const char *s ) {
	static char	buf[4][64];
	static int	at;

	at = ( at + 1 ) & 3;
	Q_strncpyz( buf[at], s, sizeof( buf[at] ) );
	buf[at][0] = (char)toupper( (unsigned char)buf[at][0] );
	return buf[at];
}

const char *UI_RsServerText( int feeder, int row, int col ) {
	static const char *const	kinds[] = { "RS_SV_P_BAN", "RS_SV_P_MUTE", "RS_SV_P_FREEZE", "RS_SV_P_DUEL" };
	static char					status[256];
	const svList_t				*l = SvFeeder( feeder );
	char						*const *f;

	if ( !l || row < 0 || row >= l->count )
		return "";
	f = l->field[row];
	switch ( feeder ) {
	case FEEDER_RS_PLAYERS: {
		const int n = atoi( f[0] ), bits = atoi( f[2] );

		if ( col == 0 )
			return f[0];
		if ( col == 1 )
			return SvName( n );
		if ( col == 2 )
			return atoi( f[4] ) ? "Bot" : atoi( f[1] ) ? SvUpper( RS_AdmLevel( atoi( f[1] ), SvPT() ) ) : "-";
		status[0] = 0;
		if ( bits & RS_ST_NOMOD )
			Q_strcat( status, sizeof( status ), va( "%s, ", SvStr( "RS_SV_NOMOD" ) ) );
		if ( bits & RS_ST_MUTE )
			Q_strcat( status, sizeof( status ), va( "%s, ", SvStr( "RS_SV_P_MUTE" ) ) );
		if ( bits & RS_ST_FREEZE )
			Q_strcat( status, sizeof( status ), va( "%s, ", SvStr( "RS_SV_P_FREEZE" ) ) );
		if ( bits & RS_ST_NODUEL )
			Q_strcat( status, sizeof( status ), va( "%s, ", SvStr( "RS_SV_P_DUEL" ) ) );
		if ( bits & RS_ST_GOD )
			Q_strcat( status, sizeof( status ), va( "%s, ", SvStr( "RS_SV_P_GOD" ) ) );
		if ( bits & RS_ST_VANISH )
			Q_strcat( status, sizeof( status ), va( "%s, ", SvStr( "RS_SV_P_VAN" ) ) );
		if ( atoi( f[3] ) )
			Q_strcat( status, sizeof( status ), va( "%s, ", SvStr( "RS_SV_BLOCKED" ) ) );
		if ( status[0] )
			status[strlen( status ) - 2] = 0;
		return status;
	}
	case FEEDER_RS_PENALTIES:
		switch ( col ) {
		case 0:		return f[3];
		case 1:		return SvStr( kinds[Com_Clampi( 0, 3, atoi( f[1] ) )] );
		case 2:		return SvUpper( RS_AdmDuration( atoi( f[2] ), SvPT() ) );
		case 3:		return f[4];
		default:	return f[5];
		}
	case FEEDER_RS_ACCOUNTS:
		switch ( col ) {
		case 0:		return f[0];
		case 1:		return SvUpper( RS_AdmLevel( atoi( f[1] ), SvPT() ) );
		default:	return atoi( f[3] ) ? SvStr( "RS_SV_ONLINE" ) : SvAgo( f[2] );
		}
	case FEEDER_RS_REPORTS:
		switch ( col ) {
		case 0:		return SvAgo( f[0] );
		case 1:		return f[1];
		case 2:		return f[2];
		default:	return f[3];
		}
	}
	return "";
}

void UI_RsServerSelect( int feeder, int row ) {
	svList_t *l = SvFeeder( feeder );

	if ( !l || row < 0 || row >= l->count )
		return;
	l->sel = row;
	if ( feeder == FEEDER_RS_PLAYERS )
		svWho = atoi( l->field[row][0] );
}

/*
===========================================================================
Botões: uiScript rs_sv <ação>
===========================================================================
*/

// texto que a pessoa escreveu, sem o que sairia do comando
static const char *SvTyped( const char *cvar ) {
	static char	buf[2][200];
	static int	at;
	char		*p;

	at ^= 1;
	trap->Cvar_VariableStringBuffer( cvar, buf[at], sizeof( buf[at] ) );
	for ( p = buf[at]; *p; p++ )
		if ( *p == '"' || *p == ';' || *p == '\n' || *p == '\r' )
			*p = '\'';
	return buf[at];
}

static void SvRun( const char *cmd ) {
	trap->Cmd_ExecuteText( EXEC_APPEND, va( "%s\n", cmd ) );
}

void UI_RsServerAct( const char *act ) {
	static const struct { const char *act, *on, *off; int bit; } toggles[] = {
		{ "mute", "mute", "unmute", RS_ST_MUTE }, { "freeze", "freeze", "unfreeze", RS_ST_FREEZE }, { "noduel", "noduel", "duelok", RS_ST_NODUEL } };
	static const char *const direct[] = { "kick", "ban", "warn", "spec", "endduel", "slap", "goto", "bring", "arena", "main", "mod", "admin", "owner" };
	const char	*why = SvTyped( "ui_rsReason" );
	int			i;

	if ( !Q_stricmp( act, "open" ) ) {	// a primeira página: conta para quem ainda não entrou nela, jogadores para quem administra
		menuDef_t		*menu = Menus_FindByName( RS_SV_MENU );
		const qboolean	staff = trap->Cvar_VariableValue( "ui_rsLevel" ) > 0 && !SvTyped( "ui_rsInvite" )[0] ? qtrue : qfalse;
		static const char *const pages[] = { "acc", "players", "pen", "rep", "match", "accs", "set" };

		for ( i = 0; menu && i < (int)ARRAY_LEN( pages ); i++ )
			Menu_ShowItemByName( menu, va( "sv_%s", pages[i] ), i == ( staff ? 1 : 0 ) ? qtrue : qfalse );
		return;
	}
	// conta
	if ( !Q_stricmp( act, "login" ) || !Q_stricmp( act, "code" ) || !Q_stricmp( act, "passwd" ) || !Q_stricmp( act, "logout" ) ) {
		SvRun( va( "rs_account_ui %s", act ) );
		return;
	}
	// sobre o jogador escolhido
	for ( i = 0; i < (int)ARRAY_LEN( toggles ); i++ ) {
		if ( Q_stricmp( act, toggles[i].act ) )
			continue;
		if ( svWho < 0 )
			return;
		if ( SvStatus( svWho ) & toggles[i].bit )
			SvRun( va( "rs_admin %s %d", toggles[i].off, svWho ) );
		else
			SvRun( va( "rs_admin %s %d %s \"%s\"", toggles[i].on, svWho, SvTyped( "ui_rsTime" ), why ) );
		return;
	}
	for ( i = 0; i < (int)ARRAY_LEN( direct ); i++ ) {
		if ( Q_stricmp( act, direct[i] ) )
			continue;
		if ( svWho < 0 )
			return;
		if ( i == 0 )
			SvRun( va( "rs_admin kick %d \"%s\"", svWho, why ) );
		else if ( i == 1 )
			SvRun( va( "rs_admin ban %d %s \"%s\"", svWho, SvTyped( "ui_rsTime" ), why ) );
		else if ( i == 2 ) {
			if ( why[0] )
				SvRun( va( "rs_admin warn %d \"%s\"", svWho, why ) );
		}
		else if ( i == 8 || i == 9 )
			SvRun( va( "rs_admin dim %d %s", svWho, act ) );
		else if ( i >= 10 )
			SvRun( va( "rs_admin invite %d %s", svWho, act ) );
		else
			SvRun( va( "rs_admin %s %d", act, svWho ) );
		return;
	}
	if ( !Q_stricmp( act, "ignore" ) ) {
		if ( svWho >= 0 )
			SvRun( va( "rs_ignore %d", svWho ) );
		return;
	}
	if ( !Q_stricmp( act, "report" ) ) {
		if ( svWho >= 0 && why[0] ) {
			SvRun( va( "rs_report %d \"%s\"", svWho, why ) );
			trap->Cvar_Set( "ui_rsReason", "" );
		}
		return;
	}
	// punições
	if ( !Q_stricmp( act, "pardon" ) ) {
		SvParse( &svPenalties );
		if ( svPenalties.count )
			SvRun( va( "rs_admin pardon %s", svPenalties.field[svPenalties.sel][0] ) );
		return;
	}
	// partida
	if ( !Q_stricmp( act, "map" ) ) {
		if ( UI_RsVoteMap()[0] )
			SvRun( va( "rs_admin map \"%s\" %d", UI_RsVoteMap(), UI_RsVoteGametype() ) );
		return;
	}
	if ( !Q_stricmp( act, "mode" ) ) {
		SvRun( va( "rs_admin mode %d", UI_RsVoteGametype() ) );
		return;
	}
	if ( !Q_stricmp( act, "say" ) ) {
		if ( SvTyped( "ui_rsSay" )[0] ) {
			SvRun( va( "rs_admin say \"%s\"", SvTyped( "ui_rsSay" ) ) );
			trap->Cvar_Set( "ui_rsSay", "" );
		}
		return;
	}
	if ( !Q_stricmp( act, "bots" ) ) {
		SvRun( va( "rs_admin addbot %s %s", SvTyped( "ui_rsBotCount" ), SvTyped( "ui_rsBotLevel" ) ) );
		return;
	}
	// contas
	SvParse( &svAccounts );
	if ( !Q_stricmp( act, "accmod" ) || !Q_stricmp( act, "accadmin" ) || !Q_stricmp( act, "accowner" ) ) {
		if ( svAccounts.count )
			SvRun( va( "rs_admin level \"%s\" %s", svAccounts.field[svAccounts.sel][0], act + 3 ) );
		return;
	}
	if ( !Q_stricmp( act, "accremove" ) || !Q_stricmp( act, "accreset" ) ) {
		if ( svAccounts.count )
			SvRun( va( "rs_admin %s \"%s\"", act + 3, svAccounts.field[svAccounts.sel][0] ) );
		return;
	}
}

/*
===========================================================================
A cada quadro do ui
===========================================================================
*/

void RS_UI_ServerInit( void ) {
	vmCvar_t c;

	trap->Cvar_Register( &c, "ui_rsLevel", "0", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsAccount", "", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsLogged", "0", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsConn", "0", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsRulesAccess", "-1", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsTime", "10m", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsReason", "", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsSay", "", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsGod", "0", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsVanish", "0", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsBotCount", "1", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsBotLevel", "3", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsNewCode", "", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsWho", "", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsRepText", "", CVAR_TEMP );
	trap->Cvar_Register( &c, "ui_rsRemember", "1", CVAR_ARCHIVE );
	trap->Cvar_Register( &c, "ui_rsAccName", "", CVAR_ARCHIVE );
	trap->Cvar_Register( &c, "ui_rsAccPassword", "", CVAR_INTERNAL );
	trap->Cvar_Register( &c, "ui_rsAccCode", "", CVAR_TEMP );
}

static void SvSet( const char *cvar, const char *value ) {
	char now[256];

	trap->Cvar_VariableStringBuffer( cvar, now, sizeof( now ) );
	if ( strcmp( now, value ) )
		trap->Cvar_Set( cvar, value );
}

void RS_UI_ServerFrame( void ) {
	static int		lastLevel = -1, next;
	const int		now = trap->Milliseconds();
	const int		level = (int)trap->Cvar_VariableValue( "ui_rsLevel" );
	const menuDef_t	*menu = Menus_FindByName( RS_SV_MENU );
	qboolean		open;
	uiClientState_t	cs;

	if ( svPending.rule >= 0 && ( now - svPending.at > 600 || now < svPending.at ) )
		SvFlush();
	if ( now < next && now > next - 1000 )
		return;
	next = now + 150;
	trap->GetClientState( &cs );
	SvSet( "ui_rsConn", cs.connState >= CA_ACTIVE ? "1" : "0" );
	SvSet( "ui_rsLogged", level >= RS_LV_HOST ? "2" : trap->Cvar_VariableValue( "ui_rsLevel" ) > 0 ? "1" : "0" );

	open = ( menu && ( menu->window.flags & WINDOW_VISIBLE ) && cs.connState >= CA_ACTIVE ) ? qtrue : qfalse;
	if ( open != svWatching || ( open && level != lastLevel ) ) {
		svWatching = open;
		lastLevel = level;
		if ( cs.connState >= CA_ACTIVE )
			SvRun( open ? "rs_admin watch 15" : "rs_admin watch 0" );
		if ( !open ) {
			SvSet( "ui_rsAccPassword", "" );	// não fica escrita atrás de um menu fechado
			SvSet( "ui_rsNewCode", "" );
		}
	}
	if ( !open )
		return;
	if ( trap->Cvar_VariableValue( "cl_paused" ) )	// na própria partida o menu pausa o jogo, e o servidor não responderia
		trap->Cvar_Set( "cl_paused", "0" );
	SvParse( &svPlayers );
	if ( SvRowOf( svWho ) < 0 )
		svWho = svPlayers.count ? atoi( svPlayers.field[0][0] ) : -1;
	SvSet( "ui_rsWho", svWho >= 0 ? SvName( svWho ) : "" );
	SvParse( &svReports );
	SvSet( "ui_rsRepText", svReports.count ? svReports.field[svReports.sel][3] : "" );
}
