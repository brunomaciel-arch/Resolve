/*
===========================================================================
RESOLVE 1.3.4 — o lado do jogador na administração do servidor (rs_admin.c)

  - conta: /rs_login, /rs_logout, /rs_code, /rs_passwd e os botões do menu;
  - avisos: em linha, ou grandes no alto da tela, no idioma de cada um;
  - listas e regras que o servidor manda a quem administra: ficam em cvars
    ui_rs..., que o menu lê (ui_rs_server.c).

A senha não sai daqui: o que viaja é uma prova de que a pessoa a conhece
(game/rs_sha.h). "Lembrar neste computador" guarda a chave da conta daquele
servidor em rs_logins.txt; ela não serve em nenhum outro.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"
#include "ui/rs_draw.h"
#include "game/rs_sha.h"

#define RS_LOGIN_FILE	"rs_logins.txt"
#define RS_NOTICE_MS	9000
#define RS_LIST_MAX		16384
#define RS_QUEUE		12		// comandos esperando a vez
#define RS_QUEUE_LEN	700
#define RS_QUEUE_TRIES	8

static struct {
	// conversa do login
	char		name[24], pass[64], key[RS_SHA_HEX], salt[33];
	qboolean	triedSaved, useKey, remember;
	int			level;
	// aviso grande
	char		head[64], text[400];
	int			time;
	qboolean	alert;
	int			lastLang;
	// lista chegando em pedaços
	char		list[RS_LIST_MAX], rules[RS_LIST_MAX];
	// comandos a caminho do servidor
	char		queue[RS_QUEUE][RS_QUEUE_LEN];
	int			queued, seq, tries, sentAt;
	int			state;			// RS_ST_GOD e RS_ST_VANISH meus
	unsigned	vanished;		// quem está invisível (só chega a quem administra)
	qboolean	hasQueue;		// o servidor entende "rsq"
} ra;

static qboolean RaPT( void ) {
	char lang[8] = "";

	trap->Cvar_VariableStringBuffer( "ui_rsLang", lang, sizeof( lang ) );
	return !Q_stricmpn( lang, "pt", 2 ) ? qtrue : qfalse;
}
#define RA_L( pt, en )	( RaPT() ? ( pt ) : ( en ) )

static void RaPrint( const char *text ) {
	char line[600];

	Q_strncpyz( line, text, sizeof( line ) - 8 );
	RS_ToAscii( line );
	trap->Print( "^3RESOLVE:^7 %s\n", line );
}

static void RaNotice( const char *head, const char *text, qboolean alert ) {
	Q_strncpyz( ra.head, head, sizeof( ra.head ) );
	Q_strncpyz( ra.text, text, sizeof( ra.text ) );
	ra.alert = alert;
	ra.time = cg.time;
	trap->S_StartLocalSound( cgs.media.talkSound, CHAN_LOCAL_SOUND );
}

static void RaCvar( const char *name, const char *value ) {
	vmCvar_t c;

	trap->Cvar_Register( &c, name, "", CVAR_TEMP );
	if ( strcmp( c.string, value ) || strlen( value ) >= sizeof( c.string ) - 1 )
		trap->Cvar_Set( name, value );
}

static void RaForget( char *s ) {
	memset( s, 0, strlen( s ) );
}

/*
===========================================================================
Fila de comandos. Com sv_floodProtect 1 (o padrão dos servidores), o motor joga fora, sem
avisar, todo comando que chega menos de 1 s depois de outro, e o login são dois seguidos.
Então cada um vai numerado ("rsq <número> <comando>"), o servidor confirma ("rsa ok <número>"),
e o que não foi confirmado vai de novo. Repetido não roda duas vezes: rs_admin.c, Cmd_RsQueue_f.
===========================================================================
*/

static int RaGap( void ) {
	int v;

	if ( cgs.localServer )
		return 0;
	v = atoi( Info_ValueForKey( CG_ConfigString( CS_SERVERINFO ), "sv_floodProtect" ) );
	return v <= 0 ? 0 : ( v == 1 ? 1000 : v ) + 60;
}

static void RaPop( void ) {
	int i;

	for ( i = 1; i < ra.queued; i++ )
		Q_strncpyz( ra.queue[i - 1], ra.queue[i], sizeof( ra.queue[0] ) );
	if ( ra.queued > 0 )
		memset( ra.queue[--ra.queued], 0, sizeof( ra.queue[0] ) );
	ra.tries = 0;
	ra.seq++;
}

static void RaPump( void ) {
	const int now = trap->Milliseconds();

	if ( !ra.queued || !cg.snap )
		return;
	if ( ra.sentAt && now >= ra.sentAt && now - ra.sentAt < ( ra.tries ? Q_max( RaGap(), 1060 ) : RaGap() ) )
		return;		// esperando a resposta, ou a vez
	if ( ra.tries >= RS_QUEUE_TRIES ) {
		while ( ra.queued )
			RaPop();
		RaPrint( RA_L( "O servidor não respondeu. Tente de novo.", "The server did not answer. Try again." ) );
		return;
	}
	ra.tries++;
	ra.sentAt = now;
	trap->SendClientCommand( va( "rsq %d %s", ra.seq, ra.queue[0] ) );
}

static void RaSend( const char *cmd ) {
	if ( !ra.hasQueue ) {	// servidor até a 1.3.3
		trap->SendClientCommand( cmd );
		return;
	}
	if ( ra.queued > ( ra.tries ? 1 : 0 ) && !strncmp( cmd, "rs_admin \"watch\"", 16 ) && !strncmp( ra.queue[ra.queued - 1], "rs_admin \"watch\"", 16 ) )
		ra.queued--;		// abriu e fechou o menu antes da vez: só o último interessa
	if ( ra.queued == RS_QUEUE ) {
		RaPrint( RA_L( "Comandos demais de uma vez.", "Too many commands at once." ) );
		return;
	}
	Q_strncpyz( ra.queue[ra.queued++], cmd, sizeof( ra.queue[0] ) );
	RaPump();
}

// rs_admin, rs_report e rs_ignore, do console ou do menu: vão pela fila, com cada palavra entre aspas
void CG_RsForward_f( void ) {
	char	line[RS_QUEUE_LEN], arg[256], *p;
	int		i;

	if ( cg.demoPlayback )
		return;
	Q_strncpyz( line, CG_Argv( 0 ), sizeof( line ) );
	Q_strlwr( line );
	for ( i = 1; i < trap->Cmd_Argc(); i++ ) {
		Q_strncpyz( arg, CG_Argv( i ), sizeof( arg ) );
		for ( p = arg; *p; p++ )
			if ( *p == '"' )
				*p = '\'';
		Q_strcat( line, sizeof( line ) - 1, va( " \"%s\"", arg ) );
	}
	RaSend( line );
}

/*
===========================================================================
Contas guardadas neste computador: "endereço|conta|sal|chave", uma por servidor
===========================================================================
*/

static void RaServer( char *out, int size ) {
	char *p;

	trap->Cvar_VariableStringBuffer( "cl_currentServerAddress", out, size );
	Q_strlwr( out );
	for ( p = out; *p; p++ )
		if ( *p == '|' || (unsigned char)*p <= ' ' )
			*p = '_';
}

static int RaReadFile( char *buf, int size ) {
	fileHandle_t	f = 0;
	int				len = trap->FS_Open( RS_LOGIN_FILE, &f, FS_READ );

	buf[0] = 0;
	if ( !f )
		return 0;
	if ( len >= size )
		len = size - 1;
	if ( len > 0 )
		trap->FS_Read( buf, len, f );
	else
		len = 0;
	buf[len] = 0;
	trap->FS_Close( f );
	return len;
}

// troca (ou tira, com key NULL) a linha deste servidor
static void RaRemember( const char *name, const char *salt, const char *key ) {
	static char		old[16384];
	char			server[128], line[400];
	const char		*s, *e;
	fileHandle_t	f = 0;

	RaServer( server, sizeof( server ) );
	if ( !server[0] )
		return;
	if ( !RaReadFile( old, sizeof( old ) ) && !key )
		return;
	trap->FS_Open( RS_LOGIN_FILE, &f, FS_WRITE );
	if ( !f )
		return;
	if ( key ) {
		Com_sprintf( line, sizeof( line ), "%s|%s|%s|%s\n", server, name, salt, key );
		trap->FS_Write( line, strlen( line ), f );
	}
	for ( s = old; *s; s = e ) {
		e = strchr( s, '\n' );
		e = e ? e + 1 : s + strlen( s );
		if ( strncmp( s, server, strlen( server ) ) || s[strlen( server )] != '|' )
			trap->FS_Write( s, e - s, f );
	}
	trap->FS_Close( f );
}

static qboolean RaRecall( void ) {
	static char	buf[16384];
	char		server[128], name[24], salt[33], key[RS_SHA_HEX];
	const char	*s;

	RaServer( server, sizeof( server ) );
	if ( !server[0] || !RaReadFile( buf, sizeof( buf ) ) )
		return qfalse;
	for ( s = buf; s && *s; s = strchr( s, '\n' ) ? strchr( s, '\n' ) + 1 : NULL ) {
		if ( strncmp( s, server, strlen( server ) ) || s[strlen( server )] != '|' )
			continue;
		if ( sscanf( s + strlen( server ) + 1, "%23[^|]|%32[^|]|%64[0-9a-f]", name, salt, key ) != 3 || strlen( key ) != RS_SHA_HEX - 1 )
			continue;
		Q_strncpyz( ra.name, name, sizeof( ra.name ) );
		Q_strncpyz( ra.salt, salt, sizeof( ra.salt ) );
		Q_strncpyz( ra.key, key, sizeof( ra.key ) );
		return qtrue;
	}
	return qfalse;
}

/*
===========================================================================
Entrar, criar conta, trocar a senha
===========================================================================
*/

static qboolean RaRemote( void ) {
	if ( cg.demoPlayback || !cg.snap )
		return qfalse;
	return qtrue;
}

static void RaLogin( const char *name, const char *pass ) {
	if ( !RaRemote() )
		return;
	if ( !name[0] || !pass[0] ) {
		RaPrint( RA_L( "Uso: /rs_login <conta> <senha>", "Usage: /rs_login <account> <password>" ) );
		return;
	}
	Q_strncpyz( ra.name, name, sizeof( ra.name ) );
	Q_strncpyz( ra.pass, pass, sizeof( ra.pass ) );
	ra.useKey = qfalse;
	RaSend( va( "rs_auth hello \"%s\"", ra.name ) );
}

static void RaCode( const char *code, const char *name, const char *pass ) {
	char msg[200];

	if ( !RaRemote() )
		return;
	if ( !code[0] || !pass[0] ) {
		RaPrint( RA_L( "Uso: /rs_code <código> <conta> <senha>", "Usage: /rs_code <code> <account> <password>" ) );
		return;
	}
	if ( strlen( pass ) < 6 ) {
		RS_AdmFormat( "shortpass", RaPT(), 0, NULL, msg, sizeof( msg ) );
		RaPrint( msg );
		RaNotice( "", msg, qtrue );
		return;
	}
	Q_strncpyz( ra.pass, pass, sizeof( ra.pass ) );
	RaSend( va( "rs_auth code \"%s\" \"%s\"", code, name ) );
}

static void RaPasswd( const char *pass ) {
	if ( !RaRemote() )
		return;
	if ( strlen( pass ) < 6 ) {
		char msg[200];

		RS_AdmFormat( "shortpass", RaPT(), 0, NULL, msg, sizeof( msg ) );
		RaPrint( msg );
		RaNotice( "", msg, qtrue );
		return;
	}
	Q_strncpyz( ra.pass, pass, sizeof( ra.pass ) );
	RaSend( "rs_auth passwd" );
}

static void RaLogout( void ) {
	if ( !RaRemote() )
		return;
	RaRemember( NULL, NULL, NULL );
	RaSend( "rs_auth out" );
}

void CG_RsLogin_f( void ) {
	char name[64];

	Q_strncpyz( name, CG_Argv( 1 ), sizeof( name ) );
	RaLogin( name, CG_Argv( 2 ) );
}

void CG_RsCode_f( void ) {
	char code[64], name[64];

	Q_strncpyz( code, CG_Argv( 1 ), sizeof( code ) );
	Q_strncpyz( name, CG_Argv( 2 ), sizeof( name ) );
	RaCode( code, name, CG_Argv( 3 ) );
}

void CG_RsPasswd_f( void ) {
	RaPasswd( CG_Argv( 1 ) );
}

void CG_RsLogout_f( void ) {
	RaLogout();
}

// do menu: os campos chegam por cvars, para a senha não passar pelo console
void CG_RsAccountUI_f( void ) {
	char what[16], name[64], pass[64], code[64];

	Q_strncpyz( what, CG_Argv( 1 ), sizeof( what ) );
	trap->Cvar_VariableStringBuffer( "ui_rsAccName", name, sizeof( name ) );
	trap->Cvar_VariableStringBuffer( "ui_rsAccPassword", pass, sizeof( pass ) );
	trap->Cvar_VariableStringBuffer( "ui_rsAccCode", code, sizeof( code ) );
	trap->Cvar_Set( "ui_rsAccPassword", "" );
	if ( !strcmp( what, "login" ) )
		RaLogin( name, pass );
	else if ( !strcmp( what, "code" ) )
		RaCode( code, name, pass );
	else if ( !strcmp( what, "passwd" ) )
		RaPasswd( pass );
	else if ( !strcmp( what, "logout" ) )
		RaLogout();
	RaForget( pass );
}

static void RaRememberNow( const char *key ) {
	char on[8];

	trap->Cvar_VariableStringBuffer( "ui_rsRemember", on, sizeof( on ) );
	Q_strncpyz( ra.key, key, sizeof( ra.key ) );
	ra.remember = atoi( on ) ? qtrue : qfalse;
}

/*
===========================================================================
O que o servidor manda: "rsa ..."
===========================================================================
*/

static void RaText( qboolean banner ) {
	const char	*argv[4];
	char		arg[4][200], text[600], code[32];
	const int	argc = Com_Clampi( 0, 4, trap->Cmd_Argc() - 3 );
	int			i;

	Q_strncpyz( code, CG_Argv( 2 ), sizeof( code ) );
	for ( i = 0; i < 4; i++ ) {
		Q_strncpyz( arg[i], i < argc ? CG_Argv( 3 + i ) : "", sizeof( arg[i] ) );
		argv[i] = arg[i];
	}
	if ( !RS_AdmFormat( code, RaPT(), argc, argv, text, sizeof( text ) ) )
		return;
	RaPrint( text );
	if ( banner )
		RaNotice( !strcmp( code, "report" ) ? RA_L( "DENÚNCIA", "REPORT" ) : RA_L( "SERVIDOR", "SERVER" ), text, qfalse );
}

void CG_RsAdminCommand( void ) {
	char what[16];

	Q_strncpyz( what, CG_Argv( 1 ), sizeof( what ) );
	if ( !strcmp( what, "ok" ) ) {
		if ( ra.queued && ra.tries && atoi( CG_Argv( 2 ) ) == ra.seq ) {
			RaPop();
			RaPump();
		}
		return;
	}
	if ( !strcmp( what, "m" ) || !strcmp( what, "b" ) ) {
		RaText( what[0] == 'b' ? qtrue : qfalse );
		return;
	}
	if ( !strcmp( what, "say" ) || !strcmp( what, "warn" ) || !strcmp( what, "hello" ) ) {
		const char *head = what[0] == 's' ? RA_L( "AVISO DO SERVIDOR", "SERVER NOTICE" ) : what[0] == 'w' ? RA_L( "AVISO PARA VOCÊ", "NOTICE FOR YOU" ) : RA_L( "BEM-VINDO", "WELCOME" );
		char		text[400];

		Q_strncpyz( text, CG_Argv( 2 ), sizeof( text ) );
		RaNotice( head, text, what[0] == 'w' ? qtrue : qfalse );
		trap->Print( "^3%s^7\n", text );
		return;
	}
	if ( !strcmp( what, "state" ) ) {	// rsa state <meus bits> <máscara de invisíveis>
		ra.state = atoi( CG_Argv( 2 ) );
		ra.vanished = (unsigned)strtoul( CG_Argv( 3 ), NULL, 16 );
		RaCvar( "ui_rsGod", ( ra.state & RS_ST_GOD ) ? "1" : "0" );
		RaCvar( "ui_rsVanish", ( ra.state & RS_ST_VANISH ) ? "1" : "0" );
		return;
	}
	if ( !strcmp( what, "me" ) ) {
		char account[24];

		ra.level = atoi( CG_Argv( 2 ) );
		Q_strncpyz( account, CG_Argv( 3 ), sizeof( account ) );
		RaCvar( "ui_rsLevel", va( "%d", ra.level ) );
		RaCvar( "ui_rsAccount", account );
		RaCvar( "ui_rsOwned", CG_Argv( 4 ) );
		RaCvar( "ui_rsReports", CG_Argv( 5 ) );
		if ( account[0] ) {
			RaCvar( "ui_rsInvite", "" );
			trap->Cvar_Set( "ui_rsAccCode", "" );
			if ( ra.key[0] && ra.salt[0] && ra.remember )
				RaRemember( account, ra.salt, ra.key );
			ra.remember = qfalse;
			RaForget( ra.key );
		}
		else if ( !ra.triedSaved && !cg.demoPlayback && ra.level < RS_LV_HOST ) {	// entra sozinho, se a pessoa pediu para lembrar
			ra.triedSaved = qtrue;
			if ( RaRecall() ) {
				ra.useKey = qtrue;
				RaSend( va( "rs_auth hello \"%s\"", ra.name ) );
			}
		}
		return;
	}
	if ( !strcmp( what, "salt" ) ) {	// o servidor deu o sal da conta e um número sorteado
		char salt[33], nonce[33], key[RS_SHA_HEX], stored[RS_SHA_HEX], proof[RS_SHA_HEX];

		Q_strncpyz( salt, CG_Argv( 2 ), sizeof( salt ) );
		Q_strncpyz( nonce, CG_Argv( 3 ), sizeof( nonce ) );
		if ( cg.demoPlayback )
			return;
		if ( ra.useKey ) {
			ra.useKey = qfalse;
			if ( strcmp( salt, ra.salt ) ) {	// a senha mudou, ou a conta não existe mais
				RaRemember( NULL, NULL, NULL );
				RaForget( ra.key );
				return;
			}
			Q_strncpyz( key, ra.key, sizeof( key ) );
			ra.key[0] = 0;	// já está guardada
		}
		else {
			if ( !ra.pass[0] )
				return;
			RS_PassKey( salt, ra.pass, key );
			RaForget( ra.pass );
			Q_strncpyz( ra.salt, salt, sizeof( ra.salt ) );
			RaRememberNow( key );
		}
		RS_KeyStored( key, stored );
		if ( RS_KeyMask( key, stored, nonce, proof ) )
			RaSend( va( "rs_auth proof %s", proof ) );
		RaForget( key );
		return;
	}
	if ( !strcmp( what, "bad" ) ) {
		RaForget( ra.key );
		ra.remember = qfalse;
		return;
	}
	if ( !strcmp( what, "newsalt" ) ) {	// código aceito: cria a chave da senha nova e manda só o resumo dela
		char salt[33], key[RS_SHA_HEX], stored[RS_SHA_HEX];

		if ( !ra.pass[0] || cg.demoPlayback )
			return;
		Q_strncpyz( salt, CG_Argv( 2 ), sizeof( salt ) );
		RS_PassKey( salt, ra.pass, key );
		RaForget( ra.pass );
		Q_strncpyz( ra.salt, salt, sizeof( ra.salt ) );
		RaRememberNow( key );
		RS_KeyStored( key, stored );
		RaForget( key );
		RaSend( va( "rs_auth set %s", stored ) );
		return;
	}
	if ( !strcmp( what, "invite" ) ) {
		RaCvar( "ui_rsInvite", CG_Argv( 2 ) );
		RaCvar( "ui_rsInviteLevel", CG_Argv( 3 ) );
		trap->Cvar_Set( "ui_rsAccCode", CG_Argv( 2 ) );
		return;
	}
	if ( !strcmp( what, "code" ) ) {
		RaCvar( "ui_rsNewCode", CG_Argv( 2 ) );
		return;
	}
	if ( !strcmp( what, "list" ) ) {	// rsa list <p|b|c|d> <pedaço> <último> "..."
		char which[4];

		Q_strncpyz( which, CG_Argv( 2 ), sizeof( which ) );
		if ( atoi( CG_Argv( 3 ) ) == 0 )
			ra.list[0] = 0;
		{
			const int last = atoi( CG_Argv( 4 ) );

			Q_strcat( ra.list, sizeof( ra.list ), CG_Argv( 5 ) );
			if ( last )
				RaCvar( va( "ui_rsList_%s", which ), ra.list );
		}
		return;
	}
	if ( !strcmp( what, "rules" ) ) {	// rsa rules <acesso> <pedaço> <último> "i=v|..."
		char access[4];
		int	 last;

		Q_strncpyz( access, CG_Argv( 2 ), sizeof( access ) );
		if ( atoi( CG_Argv( 3 ) ) == 0 )
			ra.rules[0] = 0;
		last = atoi( CG_Argv( 4 ) );
		Q_strcat( ra.rules, sizeof( ra.rules ), CG_Argv( 5 ) );
		if ( last ) {
			RaCvar( "ui_rsRules", ra.rules );
			RaCvar( "ui_rsRulesAccess", access );
		}
		return;
	}
}

/*
===========================================================================
Quadro e desenho
===========================================================================
*/

void CG_RsAdminReset( void ) {
	static const char *const clear[] = { "ui_rsAccount", "ui_rsInvite", "ui_rsNewCode", "ui_rsList_p", "ui_rsList_b", "ui_rsList_c", "ui_rsList_d", "ui_rsRules" };
	rsParams_t	p;
	vmCvar_t	c;
	int			i;

	memset( &ra, 0, sizeof( ra ) );
	for ( i = 0; i < (int)ARRAY_LEN( clear ); i++ )
		RaCvar( clear[i], "" );
	RaCvar( "ui_rsLevel", "0" );
	RaCvar( "ui_rsReports", "0" );
	RaCvar( "ui_rsGod", "0" );
	RaCvar( "ui_rsVanish", "0" );
	RaCvar( "ui_rsOwned", "1" );
	// até a 1.3.3 (e no JKA comum) o servidor não controla quem vê as regras: -1
	ra.hasQueue = RS_ParamsUnpack( &p, CG_ConfigString( CS_RS_RULES ) );
	RaCvar( "ui_rsRulesAccess", ra.hasQueue ? "0" : "-1" );
	ra.seq = 1 + ( trap->Milliseconds() & 0xfffff );
	trap->Cvar_Register( &c, "ui_rsRemember", "1", CVAR_ARCHIVE );
	trap->Cvar_Register( &c, "ui_rsAccName", "", CVAR_ARCHIVE );
	trap->Cvar_Register( &c, "ui_rsAccPassword", "", CVAR_INTERNAL );
	trap->Cvar_Register( &c, "ui_rsAccCode", "", CVAR_TEMP );
}

// o servidor responde no idioma do jogador (só listas e ajuda; o resto é traduzido aqui)
void CG_RsAdminFrame( void ) {
	const int pt = RaPT() ? 2 : 1;

	if ( pt != ra.lastLang ) {
		ra.lastLang = pt;
		trap->Cvar_Set( "rs_clang", pt == 2 ? "pt" : "en" );
	}
	RaPump();
}

// está invisível para os outros? (para mim ele é um vulto)
qboolean CG_RsVanished( int num ) {
	return ( num >= 0 && num < MAX_CLIENTS && ( ( ra.vanished & ( 1u << num ) ) || ( cg.snap && num == cg.snap->ps.clientNum && ( ra.state & RS_ST_VANISH ) && !( cg.snap->ps.pm_flags & PMF_FOLLOW ) ) ) ) ? qtrue : qfalse;
}

// lembrete de que se está invencível ou invisível: fácil de esquecer ligado
void CG_RsDrawState( void ) {
	char text[64] = "";

	if ( !ra.state || !cg.snap || ( cg.snap->ps.pm_flags & PMF_FOLLOW ) || cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR )
		return;
	if ( ra.state & RS_ST_GOD )
		Q_strcat( text, sizeof( text ), RA_L( "INVENCÍVEL", "INVINCIBLE" ) );
	if ( ra.state & RS_ST_VANISH )
		Q_strcat( text, sizeof( text ), va( "%s%s", text[0] ? "  ·  " : "", RA_L( "INVISÍVEL", "INVISIBLE" ) ) );
	RSD_Screen( cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, qfalse );
	RSD_View( RSD_MID, RSD_RIGHT, Com_Clamp( 0.5f, 2.0f, rs_hudScale.value ), 0.0f, 0.0f );
	RSD_Plate( 960.0f, 1050.0f, RSD_TextWidth( RSF_CAPS, 20.0f, 0.16f, 0, text ) * 0.5f + 60.0f, 34.0f, 0.75f );
	RSD_Text( RSF_CAPS, 20.0f, 960.0f, 1056.0f, RSD_MID, 0.16f, rsdAmber, 1.0f, RSD_SHADOW, text );
}

void CG_RsDrawNotice( void ) {
	const int	age = cg.time - ra.time;
	float		a, y, h, w = 0.0f, tw;
	char		line[4][512];
	int			i, n;

	if ( !ra.time || age < 0 || age >= RS_NOTICE_MS || ( trap->Key_GetCatcher() & KEYCATCH_UI ) )
		return;
	a = age < 220 ? age / 220.0f : age > RS_NOTICE_MS - 700 ? ( RS_NOTICE_MS - age ) / 700.0f : 1.0f;
	RSD_Screen( cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, qfalse );
	RSD_View( RSD_MID, RSD_LEFT, Com_Clamp( 0.5f, 2.0f, rs_hudScale.value ), 0.0f, 0.0f );
	n = RSD_Wrap( RSF_TEXTB, 23.0f, ra.text, 720.0f, 4, line );
	if ( n < 1 )
		return;
	for ( i = 0; i < n; i++ ) {
		tw = RSD_TextWidth( RSF_TEXTB, 23.0f, 0.0f, RSD_COLORS, line[i] );
		if ( tw > w )
			w = tw;
	}
	w = Com_Clamp( 380.0f, 800.0f, w + 96.0f );
	h = ( ra.head[0] ? 62.0f : 30.0f ) + n * 32.0f;
	y = 210.0f - ( 1.0f - Com_Clamp( 0.0f, 1.0f, age / 220.0f ) ) * 14.0f;
	RSD_Plate( 960.0f, y + h * 0.5f, w * 0.62f, h, 0.55f * a );
	RSD_Para( 960.0f - w * 0.5f, y, w, h, 26.0f, rsdInk, 0.88f * a );
	RSD_ParaLine( 960.0f - w * 0.5f, y, w, h, 26.0f, 1.2f, rsdWhite, 0.18f * a );
	RSD_Para( 960.0f - w * 0.5f + 25.0f, y, w - 25.0f, 4.0f, 1.0f, ra.alert ? rsdAmber : rsdCyan, a );
	if ( ra.head[0] ) {
		RSD_Text( RSF_CAPS, 17.0f, 960.0f, y + 32.0f, RSD_MID, 0.16f, ra.alert ? rsdAmber : rsdCyan, a, 0, ra.head );
		y += 32.0f;
	}
	for ( i = 0; i < n; i++ )
		RSD_Text( RSF_TEXTB, 23.0f, 960.0f, y + 32.0f + i * 32.0f, RSD_MID, 0.0f, rsdWhite, a, RSD_COLORS, line[i] );
}
