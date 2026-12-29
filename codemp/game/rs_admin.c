/*
===========================================================================
RESOLVE 1.3.4 — administração do servidor

Contas (moderador, admin, dono) criadas por convite, punições, comandos de quem
administra, denúncias, antispam, rotação de mapas e quem pode ver ou editar as
regras.

Arquivos, na pasta do mod (fs_homepath/fs_game):
  rs_accounts.txt    contas e convites; senha nenhuma, só o resumo da chave
  rs_penalties.txt   banidos, silenciados, congelados e proibidos de duelar
  rs_reports.txt     denúncias (só acrescenta)
  rs_admin.log       quem fez o quê (só acrescenta)
  rs_rotation.txt    rotação de mapas, escrita pelo dono
  rs_owner_code.txt  o código do primeiro dono, enquanto não houver um

São abertos direto no disco, e não pelo sistema de arquivos do jogo: lá um pk3
de mapa com um "rs_accounts.txt" dentro passaria na frente do de verdade.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#ifdef _WIN32
	#define _CRT_RAND_S		// rand_s: sorteio do sistema
	#include <stdlib.h>
#endif
#include <time.h>
#include "g_local.h"
#include "rs_main.h"
#include "rs_sha.h"

char *ConcatArgs( int start );	// g_cmds.c

// quando o comando vem pela fila do cgame ("rsq <número> <comando> ..."), as palavras dele começam na 3ª
static int rsArg0;
#define AdmArgc()				( trap->Argc() - rsArg0 )
#define AdmArgv( n, buf, size )	trap->Argv( rsArg0 + ( n ), buf, size )
#define AdmConcat( n )			ConcatArgs( rsArg0 + ( n ) )

#define RS_MAX_ACC			64
#define RS_MAX_CODES		32
#define RS_MAX_PUN			512
#define RS_MAX_REPORTS		40
#define RS_ACC_NAME			24
#define RS_FREEZE_DEFAULT	300		// segundos
#define RS_MOD_GRACE		10000	// ms para o cliente dizer que versão usa

typedef enum rsPunType_e {
	RS_PUN_BAN,
	RS_PUN_MUTE,
	RS_PUN_FREEZE,
	RS_PUN_DUEL,
	RS_PUN_NUM
} rsPunType_t;

static const char *const rsPunName[RS_PUN_NUM] = { "ban", "mute", "freeze", "duelban" };
static const char *const rsPunLift[RS_PUN_NUM] = { "unban", "unmute", "unfreeze", "unduelban" };

typedef struct rsAccount_s {
	char	name[RS_ACC_NAME], salt[33], key[RS_SHA_HEX];	// key: o resumo da chave
	int		level;
	int		made, last;		// horas (segundos desde 1970)
} rsAccount_t;

typedef struct rsCode_s {
	char	hash[RS_SHA_HEX];
	char	reset[RS_ACC_NAME];	// vazio = conta nova; senão, a conta que troca de senha
	char	by[RS_ACC_NAME];
	int		level, until;
} rsCode_t;

typedef struct rsPenalty_s {
	int		id, type, made, until, ipUntil;		// until 0 = sem prazo
	char	guid[33], ip[48], name[MAX_NETNAME], by[MAX_NETNAME], reason[96];
} rsPenalty_t;

typedef struct rsReport_s {
	int		when;
	char	from[MAX_NETNAME], about[MAX_NETNAME], text[128];
} rsReport_t;

// o que o servidor sabe de cada jogador além do JKA
typedef struct rsMember_s {
	int			level;			// rsLevel_t
	char		account[RS_ACC_NAME];
	unsigned	ignores;		// um bit por jogador que ele bloqueou
	int			until[RS_PUN_NUM];		// segundos desde 1970; -1 = sem prazo; 0 = nada
	char		reason[RS_PUN_NUM][96];
	// login em andamento
	char		pendName[RS_ACC_NAME], nonce[33], pendSalt[33], pendCode[RS_SHA_HEX];
	int			fails, lockUntil;	// ms de level.time não servem: trocam com o mapa
	// chat
	int			said[16], saidAt, spamUntil, spamStep, spamNotice;
	char		lastSaid[96];
	int			same;
	int			lastReport;
	// ausente
	int			activeAt;
	usercmd_t	lastCmd;
	qboolean	welcomed;
	int			modNotice, joinedAt;
	qboolean	dropped;		// expulso ou banido agora
	int			rulesSent;		// soma do que já foi mandado das regras (0 = nada)
	int			listsWanted;	// bits das listas abertas no menu dele
	qboolean	god, vanish;	// rs_admin god e vanish
	int			lastSeq;		// último comando da fila dele que rodou
} rsMember_t;

static rsAccount_t	rsAcc[RS_MAX_ACC];
static int			rsAccN;
static rsCode_t		rsCodes[RS_MAX_CODES];
static int			rsCodeN;
static rsPenalty_t	rsPun[RS_MAX_PUN];
static int			rsPunN, rsPunNext;
static rsReport_t	rsRep[RS_MAX_REPORTS];
static int			rsRepN;
static rsMember_t	rsMem[MAX_CLIENTS];
static char			rsOwnerCode[16];

#define RS_LIST_PLAYERS		1
#define RS_LIST_PENALTIES	2
#define RS_LIST_ACCOUNTS	4
#define RS_LIST_REPORTS		8

/*
===========================================================================
Utilidades
===========================================================================
*/

static int RS_Now( void ) {
	return (int)time( NULL );
}

static const char *RS_AdmPath( const char *file ) {
	static char	path[MAX_OSPATH * 2];
	char		home[MAX_OSPATH], game[MAX_QPATH];

	trap->Cvar_VariableStringBuffer( "fs_homepath", home, sizeof( home ) );
	if ( !home[0] )
		trap->Cvar_VariableStringBuffer( "fs_basepath", home, sizeof( home ) );
	trap->Cvar_VariableStringBuffer( "fs_game", game, sizeof( game ) );
	Com_sprintf( path, sizeof( path ), "%s/%s/%s", home[0] ? home : ".", game[0] ? game : "base", file );
	return path;
}

// grava num arquivo novo e só então troca: faltar luz no meio não apaga as contas
static FILE *RS_AdmWrite( const char *file ) {
	return fopen( RS_AdmPath( va( "%s.new", file ) ), "wb" );
}

static void RS_AdmCommit( FILE *f, const char *file ) {
	char		from[MAX_OSPATH * 2], to[MAX_OSPATH * 2];
	qboolean	ok;

	if ( !f ) {
		trap->Print( "^1RESOLVE:^7 nao foi possivel gravar %s\n", RS_AdmPath( file ) );
		return;
	}
	ok = !ferror( f ) ? qtrue : qfalse;
	if ( fclose( f ) )
		ok = qfalse;
	Q_strncpyz( from, RS_AdmPath( va( "%s.new", file ) ), sizeof( from ) );
	Q_strncpyz( to, RS_AdmPath( file ), sizeof( to ) );
	if ( !ok ) {
		remove( from );
		trap->Print( "^1RESOLVE:^7 nao foi possivel gravar %s\n", to );
		return;
	}
#ifdef _WIN32
	remove( to );	// no Windows, rename não substitui
#endif
	if ( rename( from, to ) )
		trap->Print( "^1RESOLVE:^7 nao foi possivel gravar %s\n", to );
}

static FILE *RS_AdmRead( const char *file ) {
	FILE *f = fopen( RS_AdmPath( file ), "rb" );

	if ( !f )	// caiu entre apagar e trocar
		f = fopen( RS_AdmPath( va( "%s.new", file ) ), "rb" );
	return f;
}

// tira o que quebraria um comando do servidor, um arquivo ou uma lista nossa
static void RS_AdmClean( char *s ) {
	for ( ; *s; s++ ) {
		if ( *s == '"' )
			*s = '\'';
		else if ( *s == '|' )
			*s = '/';
		else if ( *s == ';' )
			*s = ',';
		else if ( (unsigned char)*s < ' ' || *s == 127 )
			*s = ' ';
	}
}

// próximo campo de "a|b|c"; devolve o resto, ou NULL
static char *RS_AdmField( char *s, char *out, int size ) {
	char *bar;

	if ( !s ) {
		out[0] = 0;
		return NULL;
	}
	bar = strchr( s, '|' );
	if ( bar )
		*bar = 0;
	Q_strncpyz( out, s, size );
	return bar ? bar + 1 : NULL;
}

static void QDECL RS_AdmLog( const char *fmt, ... ) {
	char		text[512], when[32];
	const time_t now = time( NULL );
	va_list		ap;
	FILE		*f;

	va_start( ap, fmt );
	Q_vsnprintf( text, sizeof( text ), fmt, ap );
	va_end( ap );
	strftime( when, sizeof( when ), "%Y-%m-%d %H:%M:%S", localtime( &now ) );
	Q_StripColor( text );
	f = fopen( RS_AdmPath( "rs_admin.log" ), "ab" );
	if ( f ) {
		fprintf( f, "%s  %s\r\n", when, text );
		fclose( f );
	}
}

/*
Sorteio para sal, número do login e códigos: o do sistema. Se ele faltar, junta o que
houver de imprevisível no servidor.
*/
static void RS_AdmRandom( byte *out, int n ) {
	static unsigned	count;
	rsSha_t			s;
	byte			d[RS_SHA_BYTES], sys[RS_SHA_BYTES];
	void			*timer;
	int				i, t;

	memset( sys, 0, sizeof( sys ) );
#ifdef _WIN32
	for ( i = 0; i + 4 <= RS_SHA_BYTES; i += 4 ) {
		unsigned v = 0;

		rand_s( &v );
		memcpy( sys + i, &v, 4 );
	}
#else
	{
		FILE *f = fopen( "/dev/urandom", "rb" );

		if ( f ) {
			if ( fread( sys, 1, sizeof( sys ), f ) != sizeof( sys ) )
				trap->Print( "RESOLVE: /dev/urandom\n" );
			fclose( f );
		}
	}
#endif
	trap->PrecisionTimerStart( &timer );
	t = trap->Milliseconds();
	RS_ShaInit( &s );
	RS_ShaAdd( &s, sys, sizeof( sys ) );
	RS_ShaAdd( &s, &t, sizeof( t ) );
	i = RS_Now();
	RS_ShaAdd( &s, &i, sizeof( i ) );
	count++;
	RS_ShaAdd( &s, &count, sizeof( count ) );
	RS_ShaAdd( &s, &level.time, sizeof( level.time ) );
	for ( i = 0; i < MAX_CLIENTS && level.clients; i++ )
		RS_ShaAdd( &s, level.clients[i].ps.viewangles, sizeof( vec3_t ) );
	i = trap->PrecisionTimerEnd( timer );
	RS_ShaAdd( &s, &i, sizeof( i ) );
	RS_ShaDone( &s, d );
	memcpy( out, d, n < RS_SHA_BYTES ? n : RS_SHA_BYTES );
}

static void RS_AdmRandomHex( char out[33] ) {
	byte d[16];

	RS_AdmRandom( d, sizeof( d ) );
	RS_ShaHex( d, sizeof( d ), out );
}

// XXXX-XXXX, sem letras que se confundem
static void RS_AdmNewCode( char out[16] ) {
	static const char	set[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
	byte				d[8];
	int					i, n = 0;

	RS_AdmRandom( d, sizeof( d ) );
	for ( i = 0; i < 8; i++ ) {
		if ( i == 4 )
			out[n++] = '-';
		out[n++] = set[d[i] & 31];
	}
	out[n] = 0;
}

// o código como a pessoa digitou: maiúsculas, com ou sem traço
static void RS_AdmCodeHash( const char *typed, char hash[RS_SHA_HEX] ) {
	char	clean[16];
	int		n = 0;

	for ( ; *typed && n < 15; typed++ )
		if ( isalnum( (unsigned char)*typed ) )
			clean[n++] = (char)toupper( (unsigned char)*typed );
	clean[n] = 0;
	RS_ShaText( "code", clean, hash );
}

static void RS_AdmBareIP( const char *ip, char *out, int size ) {
	const char	*first = strchr( ip, ':' );
	char		*colon;

	Q_strncpyz( out, ip, size );
	if ( first && !strchr( first + 1, ':' ) ) {	// IPv4 com porta
		colon = strchr( out, ':' );
		if ( colon )
			*colon = 0;
	}
}

// rede da própria casa
static qboolean RS_AdmLocalIP( const char *ip ) {
	int a = 0, b = 0;

	if ( sscanf( ip, "%d.%d.", &a, &b ) != 2 )
		return qfalse;
	return ( a == 127 || a == 10 || ( a == 192 && b == 168 ) || ( a == 172 && b >= 16 && b < 32 ) ) ? qtrue : qfalse;
}

static qboolean RS_AdmGoodGuid( const char *guid ) {
	return ( strlen( guid ) >= 16 && Q_stricmp( guid, "NOGUID" ) ) ? qtrue : qfalse;
}

static qboolean RS_AdmIsBot( const gentity_t *ent ) {
	return ( ent->r.svFlags & SVF_BOT ) ? qtrue : qfalse;
}

static qboolean RS_AdmHere( int n ) {
	return ( n >= 0 && n < level.maxclients && g_entities[n].inuse && g_entities[n].client && g_entities[n].client->pers.connected == CON_CONNECTED ) ? qtrue : qfalse;
}

static const char *RS_AdmName( int n ) {
	if ( n < 0 )
		return "servidor";
	return level.clients[n].pers.netname;
}

static int RS_AdmLevelOf( int n ) {
	return n < 0 ? RS_LV_HOST : rsMem[n].level;
}

// o cliente dele é o Resolve desta versão?
static qboolean RS_AdmHasMod( int n ) {
	char info[MAX_INFO_STRING];

	if ( n < 0 || RS_AdmIsBot( &g_entities[n] ) )
		return qtrue;
	trap->GetUserinfo( n, info, sizeof( info ) );
	return !strcmp( Info_ValueForKey( info, "rs_client" ), RS_NET_VERSION ) ? qtrue : qfalse;
}

// é um Resolve de outra versão? Até a 1.3.3 o cliente não dizia qual, mas toda versão desde a 1.1.0 manda alguma opção rs_*
static qboolean RS_AdmAnyMod( int n ) {
	char info[MAX_INFO_STRING];

	trap->GetUserinfo( n, info, sizeof( info ) );
	return strstr( info, "\\rs_" ) ? qtrue : qfalse;
}

// quem hospeda a partida no próprio PC
static qboolean RS_AdmIsHost( int n ) {
	char info[MAX_INFO_STRING];

	if ( dedicated.integer || n != 0 )
		return qfalse;
	trap->GetUserinfo( n, info, sizeof( info ) );
	return !strcmp( Info_ValueForKey( info, "ip" ), "localhost" ) ? qtrue : qfalse;
}

/*
===========================================================================
Avisos
===========================================================================
*/

// monta o comando "rsa <tipo> código a b c d". Os argumentos já vêm limpos
static void RS_AdmSend( int to, char kind, const char *code, const char *a, const char *b, const char *c, const char *d ) {
	const char	*argv[4];
	char		text[MAX_STRING_CHARS], arg[4][200];
	int			i, argc = 0;

	argv[0] = a; argv[1] = b; argv[2] = c; argv[3] = d;
	for ( i = 0; i < 4; i++ ) {
		Q_strncpyz( arg[i], argv[i] ? argv[i] : "", sizeof( arg[i] ) );
		RS_AdmClean( arg[i] );
		argv[i] = arg[i];
		if ( arg[i][0] )
			argc = i + 1;
	}
	if ( to < 0 || !RS_AdmHasMod( to ) ) {	// janela do servidor, ou cliente que não conhece "rsa"
		if ( !RS_AdmFormat( code, ( to < 0 ? rs_lang.string[0] != 'e' : qfalse ) ? qtrue : qfalse, 4, argv, text, sizeof( text ) - 16 ) )
			return;
		RS_ToAscii( text );
		if ( to < 0 )
			trap->Print( "^3RESOLVE:^7 %s\n", text );
		else
			trap->SendServerCommand( to, va( "print \"%s\n\"", text ) );
		return;
	}
	Com_sprintf( text, sizeof( text ), "rsa %c %s", kind, code );
	for ( i = 0; i < argc; i++ )
		Q_strcat( text, sizeof( text ), va( " \"%s\"", arg[i] ) );
	trap->SendServerCommand( to, text );
}

// m = linha; b = aviso grande no alto da tela
#define RS_Tell( to, code, a, b, c )	RS_AdmSend( to, 'm', code, a, b, c, NULL )
#define RS_Banner( to, code, a, b, c )	RS_AdmSend( to, 'b', code, a, b, c, NULL )

// para todos de minLevel para cima e para a janela do servidor, menos "except" (que recebe um aviso só dele)
static void RS_AdmBroadcast( char kind, int minLevel, int except, const char *code, const char *a, const char *b, const char *c, const char *d ) {
	const char	*in[4];
	char		arg[4][200];
	int			i;

	in[0] = a; in[1] = b; in[2] = c; in[3] = d;
	for ( i = 0; i < 4; i++ )	// cópias: quem chama usa va(), que reaproveita a memória
		Q_strncpyz( arg[i], in[i] ? in[i] : "", sizeof( arg[i] ) );
	for ( i = 0; i < level.maxclients; i++ )
		if ( i != except && RS_AdmHere( i ) && !RS_AdmIsBot( &g_entities[i] ) && rsMem[i].level >= minLevel )
			RS_AdmSend( i, kind, code, arg[0], arg[1], arg[2], arg[3] );
	if ( dedicated.integer )
		RS_AdmSend( -1, kind, code, arg[0], arg[1], arg[2], arg[3] );
}
#define RS_AdmAll( code, a, b, c, d )					RS_AdmBroadcast( 'm', RS_LV_NONE, -1, code, a, b, c, d )
#define RS_AdmStaff( kind, minLevel, code, a, b, c )	RS_AdmBroadcast( kind, minLevel, -1, code, a, b, c, NULL )

/*
===========================================================================
Arquivos
===========================================================================
*/

static void RS_AdmSaveAccounts( void ) {
	FILE	*f = RS_AdmWrite( "rs_accounts.txt" );
	int		i;

	if ( f ) {
		fprintf( f, "// RESOLVE - contas do servidor. Nao edite com o servidor aberto. Aqui nao ha senhas.\n" );
		for ( i = 0; i < rsAccN; i++ )
			fprintf( f, "acc|%s|%d|%s|%s|%d|%d\n", rsAcc[i].name, rsAcc[i].level, rsAcc[i].salt, rsAcc[i].key, rsAcc[i].made, rsAcc[i].last );
		for ( i = 0; i < rsCodeN; i++ )
			fprintf( f, "code|%s|%d|%d|%s|%s\n", rsCodes[i].hash, rsCodes[i].level, rsCodes[i].until, rsCodes[i].reset, rsCodes[i].by );
	}
	RS_AdmCommit( f, "rs_accounts.txt" );
}

static void RS_AdmLoadAccounts( void ) {
	FILE	*f = RS_AdmRead( "rs_accounts.txt" );
	char	line[512], tag[16], num[16], *s;

	rsAccN = rsCodeN = 0;
	if ( !f )
		return;
	while ( fgets( line, sizeof( line ), f ) ) {
		line[strcspn( line, "\r\n" )] = 0;
		s = RS_AdmField( line, tag, sizeof( tag ) );
		if ( !strcmp( tag, "acc" ) && rsAccN < RS_MAX_ACC ) {
			rsAccount_t *a = &rsAcc[rsAccN];

			memset( a, 0, sizeof( *a ) );
			s = RS_AdmField( s, a->name, sizeof( a->name ) );
			s = RS_AdmField( s, num, sizeof( num ) );	a->level = Com_Clampi( RS_LV_MOD, RS_LV_OWNER, atoi( num ) );
			s = RS_AdmField( s, a->salt, sizeof( a->salt ) );
			s = RS_AdmField( s, a->key, sizeof( a->key ) );
			s = RS_AdmField( s, num, sizeof( num ) );	a->made = atoi( num );
			RS_AdmField( s, num, sizeof( num ) );		a->last = atoi( num );
			if ( a->name[0] && strlen( a->key ) == RS_SHA_HEX - 1 )
				rsAccN++;
		}
		else if ( !strcmp( tag, "code" ) && rsCodeN < RS_MAX_CODES ) {
			rsCode_t *c = &rsCodes[rsCodeN];

			memset( c, 0, sizeof( *c ) );
			s = RS_AdmField( s, c->hash, sizeof( c->hash ) );
			s = RS_AdmField( s, num, sizeof( num ) );	c->level = Com_Clampi( RS_LV_MOD, RS_LV_OWNER, atoi( num ) );
			s = RS_AdmField( s, num, sizeof( num ) );	c->until = atoi( num );
			s = RS_AdmField( s, c->reset, sizeof( c->reset ) );
			RS_AdmField( s, c->by, sizeof( c->by ) );
			if ( strlen( c->hash ) == RS_SHA_HEX - 1 && c->until > RS_Now() )
				rsCodeN++;
		}
	}
	fclose( f );
}

static void RS_AdmSavePenalties( void ) {
	FILE	*f = RS_AdmWrite( "rs_penalties.txt" );
	int		i;

	if ( f ) {
		fprintf( f, "// RESOLVE - punicoes. Para retirar: /rs_admin pardon <numero>, ou o menu F7, Servidor\n" );
		for ( i = 0; i < rsPunN; i++ )
			fprintf( f, "%d|%s|%d|%d|%d|%s|%s|%s|%s|%s\n", rsPun[i].id, rsPunName[rsPun[i].type], rsPun[i].made, rsPun[i].until, rsPun[i].ipUntil,
				rsPun[i].guid, rsPun[i].ip, rsPun[i].name, rsPun[i].by, rsPun[i].reason );
	}
	RS_AdmCommit( f, "rs_penalties.txt" );
}

static void RS_AdmLoadPenalties( void ) {
	FILE	*f = RS_AdmRead( "rs_penalties.txt" );
	char	line[512], num[16], *s;
	int		t;

	rsPunN = 0;
	rsPunNext = 1;
	if ( !f )
		return;
	while ( fgets( line, sizeof( line ), f ) && rsPunN < RS_MAX_PUN ) {
		rsPenalty_t *p = &rsPun[rsPunN];

		line[strcspn( line, "\r\n" )] = 0;
		if ( line[0] == '/' || !line[0] )
			continue;
		memset( p, 0, sizeof( *p ) );
		s = RS_AdmField( line, num, sizeof( num ) );	p->id = atoi( num );
		s = RS_AdmField( s, num, sizeof( num ) );
		for ( t = 0; t < RS_PUN_NUM && strcmp( num, rsPunName[t] ); t++ )
			;
		s = RS_AdmField( s, num, sizeof( num ) );		p->made = atoi( num );
		s = RS_AdmField( s, num, sizeof( num ) );		p->until = atoi( num );
		s = RS_AdmField( s, num, sizeof( num ) );		p->ipUntil = atoi( num );
		s = RS_AdmField( s, p->guid, sizeof( p->guid ) );
		s = RS_AdmField( s, p->ip, sizeof( p->ip ) );
		s = RS_AdmField( s, p->name, sizeof( p->name ) );
		s = RS_AdmField( s, p->by, sizeof( p->by ) );
		RS_AdmField( s, p->reason, sizeof( p->reason ) );
		p->type = t;
		if ( t == RS_PUN_NUM || p->id <= 0 )
			continue;
		if ( p->id >= rsPunNext )
			rsPunNext = p->id + 1;
		rsPunN++;
	}
	fclose( f );
}

static void RS_AdmLoadReports( void ) {
	FILE	*f = RS_AdmRead( "rs_reports.txt" );
	char	line[512], num[16], *s;

	rsRepN = 0;
	if ( !f )
		return;
	while ( fgets( line, sizeof( line ), f ) ) {
		rsReport_t r;

		line[strcspn( line, "\r\n" )] = 0;
		memset( &r, 0, sizeof( r ) );
		s = RS_AdmField( line, num, sizeof( num ) );	r.when = atoi( num );
		s = RS_AdmField( s, r.from, sizeof( r.from ) );
		s = RS_AdmField( s, r.about, sizeof( r.about ) );
		RS_AdmField( s, r.text, sizeof( r.text ) );
		if ( !r.when )
			continue;
		if ( rsRepN == RS_MAX_REPORTS )
			memmove( rsRep, rsRep + 1, sizeof( rsRep[0] ) * --rsRepN );
		rsRep[rsRepN++] = r;
	}
	fclose( f );
}

/*
===========================================================================
Contas
===========================================================================
*/

static rsAccount_t *RS_AdmFind( const char *name ) {
	int i;

	for ( i = 0; i < rsAccN; i++ )
		if ( !Q_stricmp( rsAcc[i].name, name ) )
			return &rsAcc[i];
	return NULL;
}

static int RS_AdmOwners( void ) {
	int i, n = 0;

	for ( i = 0; i < rsAccN; i++ )
		n += rsAcc[i].level == RS_LV_OWNER;
	return n;
}

static qboolean RS_AdmGoodName( const char *s ) {
	const int n = strlen( s );

	return ( n >= 2 && n <= 20 && strspn( s, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_" ) == (size_t)n ) ? qtrue : qfalse;
}

/*
O que passa de um mapa para o outro (o módulo recomeça do zero): só quem está
logado e quem ele bloqueou. O nível sai sempre da conta, então remover a conta
vale na hora.
*/
static void RS_AdmSessionSave( int n ) {
	const rsMember_t *m = &rsMem[n];

	trap->Cvar_Set( va( "rs_sess%d", n ), m->account[0] || m->ignores || m->god || m->vanish ? va( "%s %u %d", m->account[0] ? m->account : "-", m->ignores, ( m->god ? 1 : 0 ) | ( m->vanish ? 2 : 0 ) ) : "" );
}

static void RS_AdmSessionLoad( int n ) {
	rsMember_t	*m = &rsMem[n];
	char		s[64], acc[64];
	rsAccount_t	*a;
	vmCvar_t	c;
	int			state = 0;

	trap->Cvar_Register( &c, va( "rs_sess%d", n ), "", CVAR_ROM | CVAR_INTERNAL );
	trap->Cvar_VariableStringBuffer( va( "rs_sess%d", n ), s, sizeof( s ) );
	acc[0] = 0;
	if ( sscanf( s, "%63s %u %d", acc, &m->ignores, &state ) < 1 )
		return;
	m->god = ( state & 1 ) ? qtrue : qfalse;
	m->vanish = ( state & 2 ) ? qtrue : qfalse;
	a = RS_AdmFind( acc );
	if ( a ) {
		Q_strncpyz( m->account, a->name, sizeof( m->account ) );
		m->level = a->level;
	}
	m->welcomed = qtrue;
}

// conta ao cliente quem ele é aqui, para o menu
static void RS_AdmTellMe( int n ) {
	if ( RS_AdmHere( n ) && !RS_AdmIsBot( &g_entities[n] ) && RS_AdmHasMod( n ) )
		trap->SendServerCommand( n, va( "rsa me %d \"%s\" %d %d", rsMem[n].level, rsMem[n].account, rsAccN && RS_AdmOwners() ? 1 : 0, rsParams.rs_reports ? 1 : 0 ) );
}

/*
Invencível e invisível: a pessoa recebe os dela (o lembrete na tela), e quem administra
recebe quem está invisível, para vê-lo como um vulto. "rsa state <meus bits> <máscara>"
*/
static void RS_AdmTellState( void ) {
	unsigned	mask = 0;
	int			i;

	for ( i = 0; i < level.maxclients; i++ )
		if ( RS_AdmHere( i ) && rsMem[i].vanish )
			mask |= 1u << i;
	for ( i = 0; i < level.maxclients; i++ )
		if ( RS_AdmHere( i ) && !RS_AdmIsBot( &g_entities[i] ) && RS_AdmHasMod( i ) )
			trap->SendServerCommand( i, va( "rsa state %d %x", ( rsMem[i].god ? RS_ST_GOD : 0 ) | ( rsMem[i].vanish ? RS_ST_VANISH : 0 ), rsMem[i].level >= RS_LV_MOD ? mask : 0u ) );
}

qboolean RS_AdminVanished( int n ) {
	return ( n >= 0 && n < MAX_CLIENTS && rsMem[n].vanish ) ? qtrue : qfalse;
}

qboolean RS_AdminHides( int n, const gentity_t *from ) {
	const int me = from - g_entities;

	return ( RS_AdminVanished( n ) && n != me && ( me < 0 || me >= MAX_CLIENTS || rsMem[me].level < RS_LV_MOD ) ) ? qtrue : qfalse;
}

// no duelo, não: seria trapaça contra quem aceitou
qboolean RS_AdminGod( const gentity_t *ent ) {
	return ( ent && ent->client && ent->s.number < MAX_CLIENTS && rsMem[ent->s.number].god && !ent->client->ps.duelInProgress ) ? qtrue : qfalse;
}

/*
A entidade de quem está invisível, e o que é dele (tiros, sons, efeitos, corpo), só vai para
quem administra. É o servidor que não manda: nem um cliente alterado vê.
*/
void RS_AdminVeil( gentity_t *e, int owner ) {
	int i;

	if ( !RS_AdminVanished( owner ) ) {
		if ( e->r.svFlags & SVF_BROADCASTCLIENTS ) {	// deixou de ser
			e->r.svFlags &= ~SVF_BROADCASTCLIENTS;
			e->r.broadcastClients[0] = e->r.broadcastClients[1] = 0u;
		}
		return;
	}
	e->r.svFlags |= SVF_BROADCASTCLIENTS;
	e->r.broadcastClients[0] = e->r.broadcastClients[1] = 0u;
	for ( i = 0; i < level.maxclients; i++ )
		if ( i == owner || ( RS_AdmHere( i ) && rsMem[i].level >= RS_LV_MOD ) )
			e->r.broadcastClients[i / 32] |= 1u << ( i % 32 );
}

static void RS_AdmSetLevel( int n, const char *account, int lv ) {
	rsMember_t *m = &rsMem[n];

	Q_strncpyz( m->account, account, sizeof( m->account ) );
	m->level = RS_AdmIsHost( n ) ? RS_LV_HOST : lv;
	m->rulesSent = 0;
	if ( m->level < RS_LV_ADMIN )
		m->god = m->vanish = qfalse;	// saiu da conta, ou perdeu o nível
	RS_AdmSessionSave( n );
	RS_AdmTellMe( n );
	RS_AdmTellState();
}

// a conta mudou de nível ou sumiu: vale na hora para quem está logado nela
static void RS_AdmRefreshAccount( const char *name ) {
	const rsAccount_t	*a = RS_AdmFind( name );
	int					i;

	for ( i = 0; i < level.maxclients; i++ ) {
		if ( !RS_AdmHere( i ) || !rsMem[i].account[0] || Q_stricmp( rsMem[i].account, name ) )
			continue;
		RS_AdmSetLevel( i, a ? a->name : "", a ? a->level : RS_LV_NONE );
		if ( a )
			RS_Banner( i, "youlevel", va( "%d", a->level ), NULL, NULL );
		else
			RS_Banner( i, "yougone", NULL, NULL, NULL );
	}
}

static qboolean RS_AdmLocked( int n ) {
	const int left = rsMem[n].lockUntil - RS_Now();

	if ( left <= 0 )
		return qfalse;
	RS_Tell( n, "locked", va( "%d", left ), NULL, NULL );
	return qtrue;
}

/*
Cada erro faz esperar, em dobro a partir do quinto. Vale para o endereço, e não só
para a conexão: sair e voltar não zera.
*/
static struct { char ip[48]; int fails, until; } rsTries[64];

static void RS_AdmTries( int n, qboolean fail ) {
	char	ip[48];
	int		i, old = 0, slot = -1;

	RS_AdmBareIP( level.clients[n].sess.IP, ip, sizeof( ip ) );
	for ( i = 0; i < (int)ARRAY_LEN( rsTries ); i++ ) {
		if ( !strcmp( rsTries[i].ip, ip ) ) {
			slot = i;
			break;
		}
		if ( rsTries[i].until < rsTries[old].until )
			old = i;
	}
	if ( slot < 0 ) {
		if ( !fail )
			return;
		slot = old;
		Q_strncpyz( rsTries[slot].ip, ip, sizeof( rsTries[slot].ip ) );
		rsTries[slot].fails = 0;
	}
	if ( !fail ) {
		rsTries[slot].fails = 0;
		return;
	}
	rsTries[slot].fails++;
	rsTries[slot].until = RS_Now() + 1;
	if ( rsTries[slot].fails >= 5 )
		rsTries[slot].until = RS_Now() + Q_min( 3600, 30 << Q_min( 7, rsTries[slot].fails - 5 ) );
	rsMem[n].lockUntil = rsTries[slot].fails >= 5 ? rsTries[slot].until : 0;
}

static void RS_AdmTriesLoad( int n ) {
	char	ip[48];
	int		i;

	RS_AdmBareIP( level.clients[n].sess.IP, ip, sizeof( ip ) );
	for ( i = 0; i < (int)ARRAY_LEN( rsTries ); i++ )
		if ( rsTries[i].ip[0] && !strcmp( rsTries[i].ip, ip ) && rsTries[i].fails >= 5 )
			rsMem[n].lockUntil = rsTries[i].until;
}

static rsCode_t *RS_AdmFindCode( const char *hash ) {
	int i;

	for ( i = 0; i < rsCodeN; i++ )
		if ( !strcmp( rsCodes[i].hash, hash ) && ( !rsCodes[i].until || rsCodes[i].until > RS_Now() ) )
			return &rsCodes[i];
	return NULL;
}

static void RS_AdmDropCode( rsCode_t *c ) {
	const int i = c - rsCodes;

	memmove( c, c + 1, sizeof( *c ) * ( rsCodeN - i - 1 ) );
	rsCodeN--;
}

// código novo, para uma conta nova (reset vazio) ou para trocar a senha de uma
static void RS_AdmMakeCode( int lv, const char *reset, const char *by, char out[16] ) {
	rsCode_t	*c;
	int			i;

	for ( i = 0; i < rsCodeN; ) {	// os vencidos, e o de antes para a mesma conta
		if ( ( rsCodes[i].until && rsCodes[i].until <= RS_Now() ) || ( reset[0] && !Q_stricmp( rsCodes[i].reset, reset ) ) )
			RS_AdmDropCode( &rsCodes[i] );
		else
			i++;
	}
	if ( rsCodeN == RS_MAX_CODES )
		RS_AdmDropCode( &rsCodes[0] );
	c = &rsCodes[rsCodeN++];
	memset( c, 0, sizeof( *c ) );
	RS_AdmNewCode( out );
	RS_AdmCodeHash( out, c->hash );
	Q_strncpyz( c->reset, reset, sizeof( c->reset ) );
	Q_strncpyz( c->by, by, sizeof( c->by ) );
	c->level = lv;
	c->until = rsParams.rs_codeDays > 0 ? RS_Now() + rsParams.rs_codeDays * 86400 : 0;
	RS_AdmSaveAccounts();
}

/*
Servidor dedicado sem dono: mostra um código na janela dele, em toda abertura de
mapa, e o deixa num arquivo (servidor sem janela, num VPS). Só na memória e ali:
quem consegue ler um ou outro já manda no servidor. Fechar e abrir não troca o
código; "rs_admin code owner" na janela do servidor troca (fresh).
*/
static void RS_AdmOwnerCode( qboolean fresh ) {
	vmCvar_t	c;
	FILE		*f;

	if ( !dedicated.integer )
		return;
	trap->Cvar_Register( &c, "rs_ownerCode", "", CVAR_ROM | CVAR_INTERNAL );
	if ( RS_AdmOwners() ) {
		if ( rsOwnerCode[0] || c.string[0] ) {
			rsOwnerCode[0] = 0;
			trap->Cvar_Set( "rs_ownerCode", "" );
			remove( RS_AdmPath( "rs_owner_code.txt" ) );
		}
		return;
	}
	if ( !fresh && !c.string[0] ) {	// servidor reaberto: o de antes, que alguém pode ter anotado
		char line[32] = "";

		f = RS_AdmRead( "rs_owner_code.txt" );
		if ( f ) {
			if ( !fgets( line, sizeof( line ), f ) )
				line[0] = 0;
			fclose( f );
			line[strcspn( line, "\r\n" )] = 0;
		}
		if ( strlen( line ) == 9 && line[4] == '-' ) {
			Q_strncpyz( c.string, line, sizeof( c.string ) );
			trap->Cvar_Set( "rs_ownerCode", line );
		}
	}
	if ( !fresh && c.string[0] )
		Q_strncpyz( rsOwnerCode, c.string, sizeof( rsOwnerCode ) );
	else {
		RS_AdmNewCode( rsOwnerCode );
		trap->Cvar_Set( "rs_ownerCode", rsOwnerCode );
		f = fopen( RS_AdmPath( "rs_owner_code.txt" ), "wb" );
		if ( f ) {
			fprintf( f, "%s\r\n", rsOwnerCode );
			fclose( f );
		}
	}
	RS_AdmSend( -1, 'm', "ownercode", rsOwnerCode, NULL, NULL, NULL );
}

/*
/rs_auth, a conversa do login. Quem fala é o cgame (cg_resolve_admin.c), a partir de
/rs_login, /rs_code ou do menu:

  hello <conta>            -> rsa salt <sal> <sorteado>
  proof <prova>            -> rsa me ...
  code <código> <conta>    -> rsa newsalt <sal> <conta>
  set <resumo da chave>    -> cria a conta, ou troca a senha
  passwd                   -> como "code", para a conta em que já se está
  out
*/
void Cmd_RsAuth_f( gentity_t *ent ) {
	const int	n = ent - g_entities;
	rsMember_t	*m = &rsMem[n];
	char		what[16], a[96], b[96];
	rsAccount_t	*acc;

	if ( RS_AdmIsBot( ent ) )
		return;
	AdmArgv( 1, what, sizeof( what ) );
	AdmArgv( 2, a, sizeof( a ) );
	AdmArgv( 3, b, sizeof( b ) );

	if ( !strcmp( what, "out" ) ) {
		if ( m->account[0] ) {
			RS_AdmSetLevel( n, "", RS_LV_NONE );
			RS_Banner( n, "out", NULL, NULL, NULL );
		}
		return;
	}
	if ( RS_AdmLocked( n ) )
		return;

	if ( !strcmp( what, "hello" ) ) {
		char salt[RS_SHA_HEX];

		if ( !RS_AdmGoodName( a ) ) {
			RS_Banner( n, "badlogin", NULL, NULL, NULL );
			return;
		}
		Q_strncpyz( m->pendName, a, sizeof( m->pendName ) );
		RS_AdmRandomHex( m->nonce );
		acc = RS_AdmFind( a );
		if ( acc )
			Q_strncpyz( salt, acc->salt, sizeof( salt ) );
		else {	// nome que não existe: um sal qualquer, sempre o mesmo, para não entregar quais existem
			static char secret[33];

			if ( !secret[0] )
				RS_AdmRandomHex( secret );
			Q_strlwr( a );
			RS_ShaText( secret, a, salt );
			salt[32] = 0;
		}
		trap->SendServerCommand( n, va( "rsa salt %s %s", salt, m->nonce ) );
		return;
	}
	if ( !strcmp( what, "proof" ) ) {
		char key[RS_SHA_HEX], stored[RS_SHA_HEX];

		acc = m->pendName[0] ? RS_AdmFind( m->pendName ) : NULL;
		if ( acc && m->nonce[0] && RS_KeyMask( a, acc->key, m->nonce, key ) ) {
			RS_KeyStored( key, stored );
			if ( !strcmp( stored, acc->key ) ) {
				m->nonce[0] = m->pendName[0] = 0;
				m->fails = 0;
				RS_AdmTries( n, qfalse );
				acc->last = RS_Now();
				RS_AdmSaveAccounts();
				RS_AdmSetLevel( n, acc->name, acc->level );
				RS_Banner( n, "in", va( "%d", acc->level ), acc->name, NULL );
				RS_AdmLog( "login   %s (%s) [%s]", acc->name, RS_AdmName( n ), level.clients[n].sess.IP );
				return;
			}
		}
		m->nonce[0] = 0;	// cada sorteado vale uma vez
		RS_AdmTries( n, qtrue );
		RS_AdmLog( "login recusado: %s (%s) [%s]", m->pendName, RS_AdmName( n ), level.clients[n].sess.IP );
		trap->SendServerCommand( n, "rsa bad" );
		RS_Banner( n, "badlogin", NULL, NULL, NULL );
		return;
	}
	if ( !strcmp( what, "code" ) || !strcmp( what, "passwd" ) ) {
		char		hash[RS_SHA_HEX], own[RS_SHA_HEX];
		rsCode_t	*c;

		m->pendCode[0] = 0;
		if ( what[0] == 'p' ) {
			if ( !m->account[0] || !RS_AdmFind( m->account ) )
				return;
			Q_strncpyz( m->pendCode, "self", sizeof( m->pendCode ) );
			Q_strncpyz( m->pendName, m->account, sizeof( m->pendName ) );
		}
		else {
			RS_AdmCodeHash( a, hash );
			c = RS_AdmFindCode( hash );
			if ( !c ) {
				own[0] = 0;
				if ( rsOwnerCode[0] )
					RS_AdmCodeHash( rsOwnerCode, own );
				if ( !own[0] || strcmp( own, hash ) ) {
					RS_AdmTries( n, qtrue );
					RS_Banner( n, "badcode", NULL, NULL, NULL );
					return;
				}
			}
			if ( c && c->reset[0] )
				Q_strncpyz( b, c->reset, sizeof( b ) );
			else if ( !RS_AdmGoodName( b ) ) {
				RS_Banner( n, "badname", NULL, NULL, NULL );
				return;
			}
			else if ( RS_AdmFind( b ) ) {
				RS_Banner( n, "taken", NULL, NULL, NULL );
				return;
			}
			Q_strncpyz( m->pendCode, hash, sizeof( m->pendCode ) );
			Q_strncpyz( m->pendName, b, sizeof( m->pendName ) );
		}
		RS_AdmRandomHex( m->pendSalt );
		trap->SendServerCommand( n, va( "rsa newsalt %s \"%s\"", m->pendSalt, m->pendName ) );
		return;
	}
	if ( !strcmp( what, "set" ) ) {
		byte		check[RS_SHA_BYTES];
		char		own[RS_SHA_HEX];
		rsCode_t	*c = NULL;
		int			lv = RS_LV_OWNER;
		qboolean	self = !strcmp( m->pendCode, "self" ) ? qtrue : qfalse;

		if ( !m->pendCode[0] || !m->pendSalt[0] || !RS_ShaUnhex( a, check ) )
			return;
		if ( !self ) {
			c = RS_AdmFindCode( m->pendCode );
			if ( c )
				lv = c->level;
			else {
				own[0] = 0;
				if ( rsOwnerCode[0] )
					RS_AdmCodeHash( rsOwnerCode, own );
				if ( !own[0] || strcmp( own, m->pendCode ) ) {
					RS_Banner( n, "badcode", NULL, NULL, NULL );
					return;
				}
			}
		}
		acc = RS_AdmFind( m->pendName );
		if ( acc && !self && !( c && c->reset[0] ) ) {
			RS_Banner( n, "taken", NULL, NULL, NULL );
			return;
		}
		if ( !acc ) {
			if ( self || ( c && c->reset[0] ) ) {
				RS_Banner( n, "badcode", NULL, NULL, NULL );
				return;
			}
			if ( rsAccN == RS_MAX_ACC ) {
				RS_Banner( n, "full", NULL, NULL, NULL );
				return;
			}
			acc = &rsAcc[rsAccN++];
			memset( acc, 0, sizeof( *acc ) );
			Q_strncpyz( acc->name, m->pendName, sizeof( acc->name ) );
			acc->level = lv;
			acc->made = RS_Now();
			RS_AdmLog( "conta criada: %s, %s, por %s (%s) [%s]", acc->name, RS_AdmLevel( lv, qtrue ), c ? c->by : "codigo de dono", RS_AdmName( n ), level.clients[n].sess.IP );
			RS_Banner( n, "created", va( "%d", lv ), acc->name, NULL );
		}
		else {
			RS_AdmLog( "senha trocada: %s (%s) [%s]", acc->name, RS_AdmName( n ), level.clients[n].sess.IP );
			RS_Banner( n, "newpass", NULL, NULL, NULL );
		}
		Q_strncpyz( acc->salt, m->pendSalt, sizeof( acc->salt ) );
		Q_strncpyz( acc->key, a, sizeof( acc->key ) );
		acc->last = RS_Now();
		if ( c )
			RS_AdmDropCode( c );
		RS_AdmSaveAccounts();
		m->pendCode[0] = m->pendSalt[0] = m->pendName[0] = 0;
		RS_AdmTries( n, qfalse );
		RS_AdmSetLevel( n, acc->name, acc->level );
		RS_AdmOwnerCode( qfalse );	// já há dono: o código some
		return;
	}
}

/*
===========================================================================
Punições
===========================================================================
*/

static qboolean RS_PunActive( const rsPenalty_t *p ) {
	return ( !p->until || p->until > RS_Now() ) ? qtrue : qfalse;
}

static qboolean RS_PunMatches( const rsPenalty_t *p, const char *guid, const char *ip ) {
	if ( !RS_PunActive( p ) )
		return qfalse;
	if ( RS_AdmGoodGuid( p->guid ) && RS_AdmGoodGuid( guid ) && !Q_stricmp( p->guid, guid ) )
		return qtrue;
	if ( RS_AdmGoodGuid( p->guid ) && RS_AdmLocalIP( ip ) )
		return qfalse;	// a mesma casa: todos têm endereços assim, e o identificador já separa
	return ( p->ip[0] && !strcmp( p->ip, ip ) && ( !p->ipUntil || p->ipUntil > RS_Now() ) ) ? qtrue : qfalse;
}

// confere as punições de quem está aqui (entrou, ou uma delas mudou)
static void RS_PunApply( int n ) {
	rsMember_t	*m = &rsMem[n];
	char		ip[48];
	int			i;

	memset( m->until, 0, sizeof( m->until ) );
	if ( !level.clients[n].pers.connected || RS_AdmIsHost( n ) )
		return;
	RS_AdmBareIP( level.clients[n].sess.IP, ip, sizeof( ip ) );
	for ( i = 0; i < rsPunN; i++ ) {
		const rsPenalty_t	*p = &rsPun[i];
		const int			until = p->until ? p->until : -1;

		if ( !RS_PunMatches( p, level.clients[n].pers.guid, ip ) )
			continue;
		if ( !m->until[p->type] || until < 0 || ( m->until[p->type] > 0 && until > m->until[p->type] ) ) {
			m->until[p->type] = until;
			Q_strncpyz( m->reason[p->type], p->reason, sizeof( m->reason[0] ) );
		}
	}
}

// bots não têm identificador nem endereço: a punição deles vive só na memória
static void RS_PunAdd( int by, int target, int type, int seconds, const char *reason ) {
	gclient_t	*c = &level.clients[target];
	rsPenalty_t	*p;
	int			i;

	if ( RS_AdmIsBot( &g_entities[target] ) ) {
		rsMem[target].until[type] = seconds ? RS_Now() + seconds : -1;
		return;
	}
	for ( i = 0; i < rsPunN; )	// as vencidas saem; a nova substitui a mesma de antes
		if ( !RS_PunActive( &rsPun[i] ) || ( rsPun[i].type == type && RS_AdmGoodGuid( c->pers.guid ) && !Q_stricmp( rsPun[i].guid, c->pers.guid ) ) )
			rsPun[i] = rsPun[--rsPunN];
		else
			i++;
	if ( rsPunN == RS_MAX_PUN )
		memmove( rsPun, rsPun + 1, sizeof( rsPun[0] ) * --rsPunN );
	p = &rsPun[rsPunN++];
	memset( p, 0, sizeof( *p ) );
	p->id = rsPunNext++;
	p->type = type;
	p->made = RS_Now();
	p->until = seconds ? p->made + seconds : 0;
	p->ipUntil = rsParams.rs_banIpHours > 0 ? p->made + rsParams.rs_banIpHours * 3600 : 0;
	Q_strncpyz( p->guid, RS_AdmGoodGuid( c->pers.guid ) ? c->pers.guid : "", sizeof( p->guid ) );
	RS_AdmBareIP( c->sess.IP, p->ip, sizeof( p->ip ) );
	Q_strncpyz( p->name, c->pers.netname, sizeof( p->name ) );
	Q_strncpyz( p->by, by >= 0 && rsMem[by].account[0] ? rsMem[by].account : RS_AdmName( by ), sizeof( p->by ) );
	Q_strncpyz( p->reason, reason, sizeof( p->reason ) );
	RS_AdmClean( p->guid );
	RS_AdmClean( p->ip );
	RS_AdmClean( p->name );
	RS_AdmClean( p->by );
	RS_AdmClean( p->reason );
	RS_AdmSavePenalties();
	RS_PunApply( target );
}

static qboolean RS_PunIs( const gentity_t *ent, int type ) {
	const int n = ent->s.number;
	int until;

	if ( n < 0 || n >= MAX_CLIENTS )
		return qfalse;
	until = rsMem[n].until[type];
	return ( until < 0 || until > RS_Now() ) ? qtrue : qfalse;
}

static const char *RS_PunLeft( int n, int type ) {
	const int until = rsMem[n].until[type];

	return va( "%d", until < 0 ? 0 : Q_max( 1, until - RS_Now() ) );
}

qboolean RS_AdminFrozen( const gentity_t *ent ) {
	return ( ent && ent->client && ent->s.number < MAX_CLIENTS && rsMem[ent->s.number].until[RS_PUN_FREEZE] && RS_PunIs( ent, RS_PUN_FREEZE ) ) ? qtrue : qfalse;
}

/*
===========================================================================
Listas para o menu de quem administra: "rsa list <qual> <pedaço> <último> "linha|...""
Os campos de cada linha são separados por \t, e as linhas por \n: nenhum dos dois passa
pelo RS_AdmClean.
===========================================================================
*/

typedef struct rsSend_s {
	int			to, part;
	const char	*which;
	char		buf[900];
	qboolean	done;
} rsSend_t;

static void RS_ListFlush( rsSend_t *s, qboolean last ) {
	trap->SendServerCommand( s->to, va( "rsa list %s %d %d \"%s\"", s->which, s->part++, last, s->buf ) );
	s->buf[0] = 0;
}

static void QDECL RS_ListRow( rsSend_t *s, const char *fmt, ... ) {
	char	row[420], *p;
	va_list	ap;

	va_start( ap, fmt );
	Q_vsnprintf( row, sizeof( row ), fmt, ap );
	va_end( ap );
	for ( p = row; *p; p++ )
		if ( *p == '"' )
			*p = '\'';
	if ( strlen( s->buf ) + strlen( row ) + 2 >= sizeof( s->buf ) )
		RS_ListFlush( s, qfalse );
	Q_strcat( s->buf, sizeof( s->buf ), row );
	Q_strcat( s->buf, sizeof( s->buf ), "\n" );
}

static int RS_AdmStatusBits( int i ) {
	const gentity_t *e = &g_entities[i];

	return ( RS_PunIs( e, RS_PUN_MUTE ) ? RS_ST_MUTE : 0 ) | ( RS_PunIs( e, RS_PUN_FREEZE ) ? RS_ST_FREEZE : 0 )
		| ( rsMem[i].god ? RS_ST_GOD : 0 ) | ( rsMem[i].vanish ? RS_ST_VANISH : 0 ) | ( RS_PunIs( e, RS_PUN_DUEL ) ? RS_ST_NODUEL : 0 ) | ( RS_AdmHasMod( i ) ? 0 : RS_ST_NOMOD );
}

static void RS_AdmSendLists( int n ) {
	const int	lv = rsMem[n].level, want = rsMem[n].listsWanted;
	rsSend_t	s;
	int			i;

	if ( !RS_AdmHere( n ) || !want || !RS_AdmHasMod( n ) )
		return;
	if ( want & RS_LIST_PLAYERS ) {
		memset( &s, 0, sizeof( s ) );
		s.to = n;
		s.which = "p";
		for ( i = 0; i < level.maxclients; i++ )
			if ( RS_AdmHere( i ) )	// quem não administra só recebe quem ele mesmo bloqueou
				RS_ListRow( &s, "%d\t%d\t%d\t%d\t%d", i, lv >= RS_LV_MOD ? rsMem[i].level : 0, lv >= RS_LV_MOD ? RS_AdmStatusBits( i ) : 0,
					( rsMem[n].ignores >> i ) & 1, RS_AdmIsBot( &g_entities[i] ) ? 1 : 0 );
		RS_ListFlush( &s, qtrue );
	}
	if ( lv < RS_LV_MOD )
		return;
	if ( want & RS_LIST_PENALTIES ) {
		int left = 60;

		memset( &s, 0, sizeof( s ) );
		s.to = n;
		s.which = "b";
		for ( i = rsPunN - 1; i >= 0 && left > 0; i-- ) {	// as mais novas primeiro
			if ( !RS_PunActive( &rsPun[i] ) )
				continue;
			RS_ListRow( &s, "%d\t%d\t%d\t%s\t%s\t%s", rsPun[i].id, rsPun[i].type, rsPun[i].until ? Q_max( 1, rsPun[i].until - RS_Now() ) : 0,
				rsPun[i].name, rsPun[i].by, rsPun[i].reason );
			left--;
		}
		RS_ListFlush( &s, qtrue );
	}
	if ( want & RS_LIST_REPORTS ) {
		memset( &s, 0, sizeof( s ) );
		s.to = n;
		s.which = "d";
		for ( i = rsRepN - 1; i >= 0; i-- )
			RS_ListRow( &s, "%d\t%s\t%s\t%s", Q_max( 0, RS_Now() - rsRep[i].when ), rsRep[i].from, rsRep[i].about, rsRep[i].text );
		RS_ListFlush( &s, qtrue );
	}
	if ( ( want & RS_LIST_ACCOUNTS ) && lv >= RS_LV_OWNER ) {
		memset( &s, 0, sizeof( s ) );
		s.to = n;
		s.which = "c";
		for ( i = 0; i < rsAccN; i++ ) {
			int j, on = 0;

			for ( j = 0; j < level.maxclients; j++ )
				if ( RS_AdmHere( j ) && !Q_stricmp( rsMem[j].account, rsAcc[i].name ) )
					on = 1;
			RS_ListRow( &s, "%s\t%d\t%d\t%d", rsAcc[i].name, rsAcc[i].level, Q_max( 0, RS_Now() - rsAcc[i].last ), on );
		}
		RS_ListFlush( &s, qtrue );
	}
}

// algo mudou: quem está com o menu aberto recebe de novo
static void RS_AdmListsChanged( int which ) {
	int i;

	for ( i = 0; i < level.maxclients; i++ ) {
		const int old = rsMem[i].listsWanted;

		if ( !( old & which ) )
			continue;
		rsMem[i].listsWanted = old & which;
		RS_AdmSendLists( i );
		rsMem[i].listsWanted = old;
	}
}

/*
===========================================================================
Regras: quem vê e quem edita
===========================================================================
*/

// 0 = não vê; 1 = vê; 2 = edita
int RS_AdminRulesAccess( int n ) {
	if ( RS_AdmLevelOf( n ) >= RS_LV_OWNER )
		return 2;
	return ( rsParams.rs_infoPublic || RS_AdmLevelOf( n ) >= RS_LV_ADMIN ) ? 1 : 0;
}

void RS_AdminRulesHidden( int n ) {
	RS_Tell( n, "hidden", NULL, NULL, NULL );
}

// "rsa rules <acesso> <pedaço> <último> "posição=valor|..."", só o que difere do padrão
static void RS_AdmSendRules( int n ) {
	const int	access = RS_AdminRulesAccess( n );
	static char	text[8192];
	char		part[900];
	const char	*name, *def, *val;
	int			i, sum = 1 + access, k = 0;
	char		*s, *bar;

	if ( RS_AdmIsHost( n ) || !RS_AdmHasMod( n ) )
		return;		// quem hospeda lê as próprias cvars
	text[0] = 0;
	for ( i = 0; access && RS_RuleAt( i, &name, &def, &val, NULL ); i++ ) {
		if ( strcmp( val, def ) ) {
			char clean[200];

			Q_strncpyz( clean, val, sizeof( clean ) );
			RS_AdmClean( clean );
			Q_strcat( text, sizeof( text ), va( "%d=%s|", i, clean ) );
		}
	}
	for ( s = text; *s; s++ )
		sum = sum * 31 + (unsigned char)*s;
	if ( !sum )
		sum = 1;
	if ( sum == rsMem[n].rulesSent )
		return;
	rsMem[n].rulesSent = sum;
	s = text;
	do {
		Q_strncpyz( part, s, sizeof( part ) );
		if ( strlen( s ) >= sizeof( part ) ) {	// corta depois do último valor inteiro
			bar = strrchr( part, '|' );
			if ( bar )
				bar[1] = 0;
		}
		s += strlen( part );
		trap->SendServerCommand( n, va( "rsa rules %d %d %d \"%s\"", access, k++, *s ? 0 : 1, part ) );
	} while ( *s );
}

static void RS_AdmSetRule( int by, const char *rule, const char *value ) {
	const char	*name, *def, *val;
	int			flags, i;
	char		clean[200];

	if ( !Q_stricmpn( rule, "rs_", 3 ) )
		rule += 3;
	for ( i = 0; RS_RuleAt( i, &name, &def, &val, &flags ); i++ )
		if ( !Q_stricmp( name + 3, rule ) )
			break;
	if ( !RS_RuleAt( i, &name, &def, &val, &flags ) || !( flags & CVAR_ARCHIVE ) ) {
		RS_Tell( by, "norule", rule, NULL, NULL );
		return;
	}
	Q_strncpyz( clean, value, sizeof( clean ) );
	RS_AdmClean( clean );
	if ( Q_stricmp( name, "rs_welcome" ) && Q_stricmp( name, "rs_lang" )
		&& ( !clean[0] || strlen( clean ) > 9 || strspn( clean, "0123456789.-" ) != strlen( clean ) ) ) {
		RS_Tell( by, "badvalue", clean, NULL, NULL );
		return;
	}
	if ( strcmp( val, clean ) ) {
		RS_AdmLog( "%s: regra %s de %s para %s", RS_AdmName( by ), name, val, clean );
		trap->Cvar_Set( name, clean );
	}
	RS_Tell( by, "saved", name, clean[0] ? clean : "-", NULL );
}

/*
===========================================================================
Comandos: rs_admin <ação> ..., no jogo ou na janela do servidor
===========================================================================
*/

// "10m", "2h", "7d", "30s", "0" (sem prazo); só número = minutos. -1 = não é duração
static int RS_AdmParseTime( const char *s ) {
	char	*end;
	long	v;

	if ( !s[0] )
		return -1;
	if ( !Q_stricmp( s, "perm" ) || !Q_stricmp( s, "forever" ) )
		return 0;
	v = strtol( s, &end, 10 );
	if ( end == s || v < 0 || v > 1000000 )
		return -1;
	if ( !end[0] || !Q_stricmp( end, "m" ) || !Q_stricmp( end, "min" ) )
		v *= 60;
	else if ( !Q_stricmp( end, "h" ) )
		v *= 3600;
	else if ( !Q_stricmp( end, "d" ) )
		v *= 86400;
	else if ( Q_stricmp( end, "s" ) )
		return -1;
	return (int)( v > 10 * 365 * 86400L ? 10 * 365 * 86400L : v );
}

// por número, nome ou pedaço do nome; -1 = ninguém (e já avisou)
static int RS_AdmPick( int by, const char *s ) {
	char	want[MAX_NETNAME], have[MAX_NETNAME];
	int		i, found = -1;

	Q_strncpyz( want, s, sizeof( want ) );
	Q_StripColor( want );
	if ( want[0] && strspn( want, "0123456789" ) == strlen( want ) && RS_AdmHere( atoi( want ) ) )
		return atoi( want );
	Q_strlwr( want );
	for ( i = 0; want[0] && i < level.maxclients; i++ ) {
		if ( !RS_AdmHere( i ) )
			continue;
		Q_strncpyz( have, level.clients[i].pers.netname, sizeof( have ) );
		Q_StripColor( have );
		Q_strlwr( have );
		if ( !strcmp( have, want ) )
			return i;
		if ( strstr( have, want ) )
			found = found == -1 ? i : -2;
	}
	if ( found >= 0 )
		return found;
	RS_Tell( by, found == -2 ? "many" : "noplayer", s, NULL, NULL );
	return -1;
}

// pode agir sobre ele? Ninguém mexe com quem hospeda, nem com quem tem o mesmo nível
static int RS_AdmTarget( int by, const char *s ) {
	const int n = RS_AdmPick( by, s );

	if ( n < 0 )
		return -1;
	if ( RS_AdmIsHost( n ) && n != by ) {
		RS_Tell( by, "local", RS_AdmName( n ), NULL, NULL );
		return -1;
	}
	if ( n != by && RS_AdmLevelOf( by ) <= rsMem[n].level ) {
		RS_Tell( by, "higher", RS_AdmName( n ), NULL, NULL );
		return -1;
	}
	return n;
}

static qboolean RS_AdmPlaying( int n ) {
	return ( RS_AdmHere( n ) && level.clients[n].sess.sessionTeam != TEAM_SPECTATOR && g_entities[n].health > 0 && !( level.clients[n].ps.pm_flags & PMF_FOLLOW ) ) ? qtrue : qfalse;
}

static qboolean RS_AdmEndDuel( int n ) {
	gentity_t	*ent = &g_entities[n], *opp;

	if ( !ent->client->ps.duelInProgress )
		return qfalse;
	opp = &g_entities[ent->client->ps.duelIndex];
	if ( !opp->inuse || !opp->client || !opp->client->ps.duelInProgress || opp->client->ps.duelIndex != n )
		opp = NULL;
	RS_DuelCancelled( ent, opp );
	ent->client->ps.duelInProgress = 0;
	G_AddEvent( ent, EV_PRIVATE_DUEL, 0 );
	if ( opp ) {
		opp->client->ps.duelInProgress = 0;
		G_AddEvent( opp, EV_PRIVATE_DUEL, 0 );
	}
	return qtrue;
}

// ao lado de alguém, onde o corpo cabe e há chão
static qboolean RS_AdmSpotNear( const gentity_t *mover, const gentity_t *near, vec3_t out ) {
	static const float	yaw[] = { 0, 45, -45, 90, -90, 135, -135, 180 };
	vec3_t				ang, dir, to, down, mins = { -15, -15, DEFAULT_MINS_2 }, maxs = { 15, 15, DEFAULT_MAXS_2 };
	const vec3_t		wideMins = { -20, -20, DEFAULT_MINS_2 }, wideMaxs = { 20, 20, DEFAULT_MAXS_2 + 4 };
	trace_t				tr;
	int					i, r;

	for ( r = 64; r <= 128; r += 64 ) {
		for ( i = 0; i < (int)ARRAY_LEN( yaw ); i++ ) {
			VectorSet( ang, 0, near->client->ps.viewangles[YAW] + yaw[i], 0 );
			AngleVectors( ang, dir, NULL, NULL );
			VectorMA( near->client->ps.origin, r, dir, to );
			to[2] += 8;
			trap->Trace( &tr, near->client->ps.origin, mins, maxs, to, near->s.number, MASK_PLAYERSOLID, qfalse, 0, 0 );
			if ( tr.startsolid || tr.allsolid || tr.fraction < 1.0f )
				continue;
			trap->Trace( &tr, to, wideMins, wideMaxs, to, mover->s.number, MASK_PLAYERSOLID, qfalse, 0, 0 );	// com folga: o TeleportPlayer mata quem ele encosta
			if ( tr.startsolid || tr.allsolid )
				continue;
			VectorCopy( to, down );
			down[2] -= 160;
			trap->Trace( &tr, to, mins, maxs, down, mover->s.number, MASK_PLAYERSOLID, qfalse, 0, 0 );
			if ( tr.fraction == 1.0f && near->client->ps.groundEntityNum != ENTITYNUM_NONE )
				continue;	// beira de um buraco
			VectorCopy( tr.fraction < 1.0f ? tr.endpos : to, out );
			return qtrue;
		}
	}
	return qfalse;
}

static qboolean RS_AdmMoveTo( int by, int mover, int near ) {
	gentity_t	*m = &g_entities[mover], *t = &g_entities[near];
	vec3_t		spot, dir, ang;

	if ( !RS_AdmSpotNear( m, t, spot ) ) {
		RS_Tell( by, "noroom", RS_AdmName( near ), NULL, NULL );
		return qfalse;
	}
	RS_AdmEndDuel( mover );
	if ( m->client->ps.m_iVehicleNum ) {
		gentity_t *veh = &g_entities[m->client->ps.m_iVehicleNum];

		if ( veh->inuse && veh->m_pVehicle )
			veh->m_pVehicle->m_pVehicleInfo->Eject( veh->m_pVehicle, (bgEntity_t *)m, qtrue );
	}
	RS_AdminDim( m, level.clients[near].pers.rsDim );
	VectorSubtract( t->client->ps.origin, spot, dir );
	vectoangles( dir, ang );
	ang[PITCH] = ang[ROLL] = 0;
	RS_DimActor( m );	// o clarão da chegada é dele: de quem está invisível, os outros não veem
	TeleportPlayer( m, spot, ang );
	RS_DimActor( NULL );
	VectorClear( m->client->ps.velocity );
	return qtrue;
}

static qboolean RS_AdmMapExists( const char *map ) {
	fileHandle_t	f = 0;
	int				len;

	if ( !map[0] || strlen( map ) >= MAX_QPATH - 10 || strstr( map, ".." )
		|| strspn( map, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-/+!()." ) != strlen( map ) )
		return qfalse;
	len = trap->FS_Open( va( "maps/%s.bsp", map ), &f, FS_READ );
	if ( f )
		trap->FS_Close( f );
	return len > 0 ? qtrue : qfalse;
}

static int RS_AdmGametype( const char *s ) {
	static const struct { const char *name; int gt; } modes[] = {
		{ "ffa", GT_FFA }, { "holocron", GT_HOLOCRON }, { "jedimaster", GT_JEDIMASTER }, { "duel", GT_DUEL }, { "powerduel", GT_POWERDUEL },
		{ "team", GT_TEAM }, { "tffa", GT_TEAM }, { "siege", GT_SIEGE }, { "ctf", GT_CTF }, { "cty", GT_CTY } };
	int i;

	for ( i = 0; i < (int)ARRAY_LEN( modes ); i++ )
		if ( !Q_stricmp( s, modes[i].name ) )
			return modes[i].gt;
	if ( s[0] && strspn( s, "0123456789" ) == strlen( s ) )
		for ( i = 0; i < (int)ARRAY_LEN( modes ); i++ )
			if ( atoi( s ) == modes[i].gt )
				return modes[i].gt;
	return -1;
}

static void RS_AdmGoMap( const char *map, int gt ) {
	if ( gt >= 0 && gt != level.gametype )
		trap->SendConsoleCommand( EXEC_APPEND, va( "set g_gametype %d\n", gt ) );
	trap->SendConsoleCommand( EXEC_APPEND, va( "map \"%s\"\n", map ) );
}

/*
Rotação: rs_rotation.txt, uma linha por mapa: "mapa [min-max] [modo]". Escolhe o próximo da
lista, depois do atual, em que o número de pessoas cabe. Devolve qfalse se não há.
*/
static qboolean RS_AdmNextMap( char *map, int size, int *gt ) {
	FILE		*f = RS_AdmRead( "rs_rotation.txt" );
	char		line[256], now[MAX_QPATH], best[MAX_QPATH] = "", a[MAX_QPATH], b[32], c[32];
	int			people = 0, i, at = 0, last, bestGt = -1, first = -1, pick = -1;
	vmCvar_t	pos;

	if ( !f )
		return qfalse;
	for ( i = 0; i < level.maxclients; i++ )
		people += level.clients[i].pers.connected != CON_DISCONNECTED && !RS_AdmIsBot( &g_entities[i] );
	trap->Cvar_VariableStringBuffer( "mapname", now, sizeof( now ) );
	trap->Cvar_Register( &pos, "rs_rotationAt", "-1", CVAR_ROM | CVAR_INTERNAL );
	last = pos.integer;
	while ( fgets( line, sizeof( line ), f ) ) {
		int		min = 0, max = MAX_CLIENTS, mode = -1, n;
		char	*slash = strstr( line, "//" );

		if ( slash )
			*slash = 0;
		a[0] = b[0] = c[0] = 0;
		n = sscanf( line, "%63s %31s %31s", a, b, c );
		if ( n < 1 )
			continue;
		if ( n > 1 && sscanf( b, "%d-%d", &min, &max ) != 2 ) {
			if ( isdigit( (unsigned char)b[0] ) )
				min = atoi( b );	// "8" ou "8+" = a partir de 8
			else
				Q_strncpyz( c, b, sizeof( c ) );
		}
		if ( c[0] )
			mode = RS_AdmGametype( c );
		at++;
		if ( last < 0 && !Q_stricmp( a, now ) )
			last = at - 1;	// servidor recém-aberto: segue a partir do mapa atual
		if ( people < min || people > max || !RS_AdmMapExists( a ) )
			continue;
		// o primeiro depois de onde paramos; senão, o primeiro da lista
		if ( first < 0 || ( pick <= last && at - 1 > last ) ) {
			if ( first < 0 )
				first = at - 1;
			if ( pick < 0 || ( pick <= last && at - 1 > last ) ) {
				pick = at - 1;
				Q_strncpyz( best, a, sizeof( best ) );
				bestGt = mode;
			}
		}
	}
	fclose( f );
	if ( pick < 0 )
		return qfalse;
	trap->Cvar_Set( "rs_rotationAt", va( "%d", pick ) );
	// linha sem modo: o modo do servidor, e não o que a linha de antes pôs (um mapa de FFA ficaria em CTF)
	trap->Cvar_Register( &pos, "rs_rotationMode", "-1", CVAR_ROM | CVAR_INTERNAL );
	if ( bestGt >= 0 && pos.integer < 0 )
		trap->Cvar_Set( "rs_rotationMode", va( "%d", level.gametype ) );
	else if ( bestGt < 0 && pos.integer >= 0 ) {
		bestGt = pos.integer;
		trap->Cvar_Set( "rs_rotationMode", "-1" );
	}
	Q_strncpyz( map, best, size );
	*gt = bestGt;
	return qtrue;
}

// fim de partida. qtrue = o Resolve já escolheu o próximo mapa
qboolean RS_AdminExitLevel( void ) {
	char	map[MAX_QPATH];
	int		gt;

	if ( !dedicated.integer || !rsParams.rs_rotation || !RS_AdmNextMap( map, sizeof( map ), &gt ) )
		return qfalse;
	RS_AdmGoMap( map, gt );
	return qtrue;
}

static void RS_AdmPunish( int by, int type, const char *who, const char *time, const char *reason, int defSec ) {
	const int	n = RS_AdmTarget( by, who );
	int			sec = RS_AdmParseTime( time );
	char		name[MAX_NETNAME], why[96];

	if ( n < 0 )
		return;
	Q_strncpyz( why, reason, sizeof( why ) );
	if ( sec < 0 ) {	// "rs_admin mute fulano xingou": sem duração, tudo é motivo
		if ( time[0] )
			Com_sprintf( why, sizeof( why ), "%s%s%s", time, reason[0] ? " " : "", reason );
		sec = defSec;
	}
	if ( RS_AdmIsHost( n ) || ( n == by && by >= 0 ) ) {
		RS_Tell( by, RS_AdmIsHost( n ) ? "local" : "higher", RS_AdmName( n ), NULL, NULL );
		return;
	}
	Q_strncpyz( name, RS_AdmName( n ), sizeof( name ) );
	if ( type == RS_PUN_BAN && RS_AdmIsBot( &g_entities[n] ) ) {	// bot não volta: basta expulsar
		RS_AdmAll( "kick", name, RS_AdmName( by ), why, NULL );
		trap->DropClient( n, "was kicked" );
		return;
	}
	RS_PunAdd( by, n, type, sec, why );
	RS_AdmLog( "%s: %s %s [%s] (%s) %s%s%s", RS_AdmName( by ), rsPunName[type], name, level.clients[n].sess.IP, level.clients[n].pers.guid,
		RS_AdmDuration( sec, qtrue ), why[0] ? ": " : "", why );
	RS_AdmBroadcast( 'm', RS_LV_NONE, type == RS_PUN_BAN ? -1 : n, rsPunName[type], name, RS_AdmName( by ), va( "%d", sec ), why );
	switch ( type ) {
	case RS_PUN_BAN:
		rsMem[n].dropped = qtrue;
		trap->DropClient( n, va( "banned / banido%s%s", why[0] ? ": " : "", why ) );
		break;
	case RS_PUN_MUTE:
		RS_Banner( n, "youmute", va( "%d", sec ), why, NULL );
		break;
	case RS_PUN_FREEZE:
		RS_AdmEndDuel( n );
		RS_GrappleDrop( &g_entities[n] );
		RS_Banner( n, "youfreeze", va( "%d", sec ), why, NULL );
		break;
	case RS_PUN_DUEL:
		RS_AdmEndDuel( n );
		RS_Banner( n, "youduelban", va( "%d", sec ), why, NULL );
		break;
	}
	RS_AdmListsChanged( RS_LIST_PLAYERS | RS_LIST_PENALTIES );
}

static void RS_AdmLiftId( int by, int i ) {
	const int	type = rsPun[i].type;
	char		name[MAX_NETNAME];
	int			n;

	Q_strncpyz( name, rsPun[i].name, sizeof( name ) );
	RS_AdmLog( "%s: %s %s", RS_AdmName( by ), rsPunLift[type], name );
	rsPun[i] = rsPun[--rsPunN];
	RS_AdmSavePenalties();
	for ( n = 0; n < level.maxclients; n++ )
		if ( RS_AdmHere( n ) && !RS_AdmIsBot( &g_entities[n] ) )
			RS_PunApply( n );
	RS_AdmAll( rsPunLift[type], name, RS_AdmName( by ), NULL, NULL );
	RS_AdmListsChanged( RS_LIST_PLAYERS | RS_LIST_PENALTIES );
}

static void RS_AdmLift( int by, int type, const char *who ) {
	const int	n = RS_AdmTarget( by, who );
	char		ip[48];
	int			i;

	if ( n < 0 )
		return;
	if ( RS_AdmIsBot( &g_entities[n] ) && rsMem[n].until[type] ) {
		rsMem[n].until[type] = 0;
		RS_AdmAll( rsPunLift[type], RS_AdmName( n ), RS_AdmName( by ), NULL, NULL );
		RS_AdmListsChanged( RS_LIST_PLAYERS );
		return;
	}
	RS_AdmBareIP( level.clients[n].sess.IP, ip, sizeof( ip ) );
	for ( i = rsPunN - 1; i >= 0; i-- ) {
		if ( rsPun[i].type == type && RS_PunMatches( &rsPun[i], level.clients[n].pers.guid, ip ) ) {
			RS_AdmLiftId( by, i );
			return;
		}
	}
	RS_Tell( by, "nopun", RS_AdmName( n ), NULL, NULL );
}

typedef enum rsAct_e {
	A_LIST, A_KICK, A_BAN, A_BANS, A_PARDON, A_MUTE, A_UNMUTE, A_FREEZE, A_UNFREEZE, A_NODUEL, A_DUELOK, A_SPEC, A_TEAM, A_WARN,
	A_SAY, A_SLAP, A_ENDDUEL, A_DIM, A_REPORTS, A_GOTO, A_BRING, A_MAP, A_MODE, A_RESTART, A_NEXT, A_ADDBOT, A_KICKBOTS, A_VOTES, A_INFO,
	A_SET, A_PRESET, A_INVITE, A_CODE, A_ACCOUNTS, A_LEVEL, A_REMOVE, A_RESET, A_REVOKE, A_WATCH, A_GOD, A_VANISH
} rsAct_t;

static const struct {
	const char	*name;
	rsAct_t		act;
	int			level, args;	// args: quantos são obrigatórios
	const char	*use, *pt, *en;
} rsActs[] = {
	{ "list",		A_LIST,		RS_LV_MOD,		0, "list",								"quem esta no servidor, com numero e nivel",		"who is on the server, with number and level" },
	{ "say",		A_SAY,		RS_LV_MOD,		1, "say <text>",						"aviso grande na tela de todos",					"large notice on everyone's screen" },
	{ "warn",		A_WARN,		RS_LV_MOD,		2, "warn <player> <text>",				"aviso grande na tela de um jogador",				"large notice on one player's screen" },
	{ "kick",		A_KICK,		RS_LV_MOD,		1, "kick <player> [reason]",			"expulsa",											"kicks" },
	{ "mute",		A_MUTE,		RS_LV_MOD,		1, "mute <player> [10m] [reason]",		"sem chat",											"no chat" },
	{ "unmute",		A_UNMUTE,	RS_LV_MOD,		1, "unmute <player>",					"volta a falar",									"can talk again" },
	{ "freeze",		A_FREEZE,	RS_LV_MOD,		1, "freeze <player> [5m] [reason]",		"parado no lugar, sem causar nem levar dano",		"stuck in place, neither dealing nor taking damage" },
	{ "unfreeze",	A_UNFREEZE,	RS_LV_MOD,		1, "unfreeze <player>",					"descongela",										"unfreezes" },
	{ "noduel",		A_NODUEL,	RS_LV_MOD,		1, "noduel <player> [1d] [reason]",		"nao desafia nem aceita duelos",					"can neither challenge nor accept duels" },
	{ "duelok",		A_DUELOK,	RS_LV_MOD,		1, "duelok <player>",					"pode duelar de novo",								"can duel again" },
	{ "endduel",	A_ENDDUEL,	RS_LV_MOD,		1, "endduel <player>",					"encerra o duelo dele",								"ends their duel" },
	{ "spec",		A_SPEC,		RS_LV_MOD,		1, "spec <player>",						"manda para espectador",							"moves to spectator" },
	{ "team",		A_TEAM,		RS_LV_MOD,		2, "team <player> <red|blue|free>",		"muda a equipe",									"changes the team" },
	{ "dim",		A_DIM,		RS_LV_MOD,		2, "dim <player> <main|arena>",			"muda de dimensao",									"changes the dimension" },
	{ "slap",		A_SLAP,		RS_LV_MOD,		1, "slap <player>",						"tapa sem dano",									"slap with no damage" },
	{ "bans",		A_BANS,		RS_LV_MOD,		0, "bans",								"punicoes ativas, com numero",						"active penalties, with number" },
	{ "reports",	A_REPORTS,	RS_LV_MOD,		0, "reports",							"ultimas denuncias",								"latest reports" },
	{ "ban",		A_BAN,		RS_LV_ADMIN,	1, "ban <player> [7d] [reason]",		"bane (sem duracao: 1 dia; 0 = sem prazo)",			"bans (no duration: 1 day; 0 = no end)" },
	{ "pardon",		A_PARDON,	RS_LV_MOD,		1, "pardon <number>",					"retira uma punicao da lista",						"lifts a penalty from the list" },
	{ "goto",		A_GOTO,		RS_LV_ADMIN,	1, "goto <player>",						"vai ate o jogador",								"go to the player" },
	{ "bring",		A_BRING,	RS_LV_ADMIN,	1, "bring <player>",					"traz o jogador",									"brings the player" },
	{ "god",		A_GOD,		RS_LV_ADMIN,	0, "god [on|off]",						"voce nao leva dano, menos em duelo",				"you take no damage, except in duels" },
	{ "vanish",		A_VANISH,	RS_LV_ADMIN,	0, "vanish [on|off]",					"so quem administra ve voce",						"only the staff sees you" },
	{ "map",		A_MAP,		RS_LV_ADMIN,	1, "map <map> [mode]",					"troca o mapa e, se quiser, o modo",				"changes the map and, if you want, the mode" },
	{ "mode",		A_MODE,		RS_LV_ADMIN,	1, "mode <ffa|team|duel|powerduel|ctf|siege>", "troca o modo, no mesmo mapa",				"changes the mode, same map" },
	{ "restart",	A_RESTART,	RS_LV_ADMIN,	0, "restart",							"reinicia o mapa",									"restarts the map" },
	{ "next",		A_NEXT,		RS_LV_ADMIN,	0, "next",								"proximo mapa da rotacao",							"next map in the rotation" },
	{ "addbot",		A_ADDBOT,	RS_LV_ADMIN,	0, "addbot [how many] [level 1-5]",		"coloca bots",										"adds bots" },
	{ "kickbots",	A_KICKBOTS,	RS_LV_ADMIN,	0, "kickbots",							"tira todos os bots",								"removes every bot" },
	{ "votes",		A_VOTES,	RS_LV_ADMIN,	1, "votes <on|off|cancel>",				"libera, desliga ou cancela votacoes",				"allows, turns off or cancels votes" },
	{ "info",		A_INFO,		RS_LV_ADMIN,	1, "info <on|off>",						"mostra ou esconde as regras dos jogadores",		"shows or hides the rules from players" },
	{ "set",		A_SET,		RS_LV_OWNER,	1, "set <rule> <value>",				"muda uma regra (rs_...)",							"changes a rule (rs_...)" },
	{ "preset",		A_PRESET,	RS_LV_OWNER,	1, "preset <standard|training|hardcore>",	"aplica um preset de regras",					"applies a rule preset" },
	{ "invite",		A_INVITE,	RS_LV_OWNER,	2, "invite <player> <mod|admin|owner>",	"convida quem esta online",							"invites someone who is online" },
	{ "code",		A_CODE,		RS_LV_OWNER,	1, "code <mod|admin|owner>",			"codigo para mandar a alguem",						"code to send to someone" },
	{ "accounts",	A_ACCOUNTS,	RS_LV_OWNER,	0, "accounts",							"contas e niveis",									"accounts and levels" },
	{ "level",		A_LEVEL,	RS_LV_OWNER,	2, "level <account> <mod|admin|owner>",	"muda o nivel de uma conta",						"changes an account's level" },
	{ "revoke",		A_REVOKE,	RS_LV_OWNER,	0, "revoke",							"cancela os convites e codigos ainda nao usados",	"cancels invites and codes not used yet" },
	{ "remove",		A_REMOVE,	RS_LV_OWNER,	1, "remove <account>",					"remove uma conta",									"removes an account" },
	{ "reset",		A_RESET,	RS_LV_OWNER,	1, "reset <account>",					"codigo para quem esqueceu a senha",				"code for someone who forgot the password" },
	{ "watch",		A_WATCH,	RS_LV_NONE,		0, "watch",								NULL,												NULL },	// do menu: manda as listas
};

static int RS_AdmLevelByName( const char *s ) {
	if ( !Q_stricmpn( s, "mod", 3 ) || !strcmp( s, "1" ) )
		return RS_LV_MOD;
	if ( !Q_stricmpn( s, "adm", 3 ) || !strcmp( s, "2" ) )
		return RS_LV_ADMIN;
	if ( !Q_stricmpn( s, "own", 3 ) || !strcmp( s, "3" ) )
		return RS_LV_OWNER;
	return 0;
}

// texto no idioma de quem pediu, sem passar por rs_admin_text.h (listas e ajuda)
static qboolean RS_AdmPt( int n ) {
	char info[MAX_INFO_STRING];

	if ( n < 0 )
		return rs_lang.string[0] != 'e' ? qtrue : qfalse;
	trap->GetUserinfo( n, info, sizeof( info ) );
	return Info_ValueForKey( info, "rs_clang" )[0] == 'p' ? qtrue : qfalse;
}

static void QDECL RS_AdmLine( int n, const char *fmt, ... ) {
	char	text[900];
	va_list	ap;

	va_start( ap, fmt );
	Q_vsnprintf( text, sizeof( text ), fmt, ap );
	va_end( ap );
	if ( n < 0 )
		trap->Print( "%s\n", text );
	else {
		char *p;

		for ( p = text; *p; p++ )
			if ( *p == '"' )
				*p = '\'';
		trap->SendServerCommand( n, va( "print \"%s\n\"", text ) );
	}
}

static void RS_AdmHelp( int n ) {
	const qboolean	pt = RS_AdmPt( n );
	char			block[900] = "";
	int				i, lv = RS_LV_MOD;

	RS_AdmLine( n, pt ? "^3RESOLVE^7 rs_admin <acao> ...  (<jogador> = numero, nome ou parte dele; tempo: 30s, 10m, 2h, 7d ou 0 = sem prazo)"
		: "^3RESOLVE^7 rs_admin <action> ...  (<player> = number, name or part of it; time: 30s, 10m, 2h, 7d or 0 = no end)" );
	for ( ; lv <= RS_LV_OWNER && lv <= RS_AdmLevelOf( n ); lv++ ) {
		Q_strcat( block, sizeof( block ), va( "^5%s\n", RS_AdmLevel( lv, pt ) ) );
		for ( i = 0; i < (int)ARRAY_LEN( rsActs ); i++ ) {
			if ( rsActs[i].level != lv )
				continue;
			if ( strlen( block ) > 780 ) {
				block[strlen( block ) - 1] = 0;
				RS_AdmLine( n, "%s", block );
				block[0] = 0;
			}
			Q_strcat( block, sizeof( block ), va( "  ^3%-36s^7 %s\n", rsActs[i].use, pt ? rsActs[i].pt : rsActs[i].en ) );
		}
	}
	if ( block[0] ) {
		block[strlen( block ) - 1] = 0;
		RS_AdmLine( n, "%s", block );
	}
}

static void RS_AdmDo( int by ) {
	char		what[32], a[MAX_TOKEN_CHARS], b[MAX_TOKEN_CHARS], rest1[256], rest2[256], rest3[256];
	const int	argc = AdmArgc(), lv = RS_AdmLevelOf( by );
	int			i, n, k;

	AdmArgv( 1, what, sizeof( what ) );
	AdmArgv( 2, a, sizeof( a ) );
	AdmArgv( 3, b, sizeof( b ) );
	Q_strncpyz( rest1, argc > 2 ? AdmConcat( 2 ) : "", sizeof( rest1 ) );
	Q_strncpyz( rest2, argc > 3 ? AdmConcat( 3 ) : "", sizeof( rest2 ) );
	Q_strncpyz( rest3, argc > 4 ? AdmConcat( 4 ) : "", sizeof( rest3 ) );
	RS_AdmClean( rest1 );
	RS_AdmClean( rest2 );
	RS_AdmClean( rest3 );

	if ( !what[0] || !Q_stricmp( what, "help" ) ) {
		if ( lv < RS_LV_MOD )
			RS_Tell( by, "nolevel", va( "%d", RS_LV_MOD ), NULL, NULL );
		else
			RS_AdmHelp( by );
		return;
	}
	for ( i = 0; i < (int)ARRAY_LEN( rsActs ); i++ )
		if ( !Q_stricmp( what, rsActs[i].name ) )
			break;
	if ( i == (int)ARRAY_LEN( rsActs ) ) {
		RS_Tell( by, "nocmd", what, NULL, NULL );
		return;
	}
	if ( lv < rsActs[i].level ) {
		RS_Tell( by, rsActs[i].level == RS_LV_OWNER ? "onlyowner" : "nolevel", va( "%d", rsActs[i].level ), NULL, NULL );
		return;
	}
	if ( argc - 2 < rsActs[i].args ) {
		RS_Tell( by, "usage", rsActs[i].use, NULL, NULL );
		return;
	}

	switch ( rsActs[i].act ) {
	case A_WATCH:
		if ( by >= 0 ) {
			rsMem[by].listsWanted = atoi( a );
			RS_AdmSendLists( by );
		}
		return;
	case A_GOD:
	case A_VANISH: {
		const qboolean	vanish = rsActs[i].act == A_VANISH ? qtrue : qfalse;
		qboolean		*flag, want;

		if ( by < 0 ) {	// a janela do servidor não é ninguém no mapa
			RS_Tell( by, "yourself", NULL, NULL, NULL );
			return;
		}
		flag = vanish ? &rsMem[by].vanish : &rsMem[by].god;
		want = !Q_stricmp( a, "on" ) || !strcmp( a, "1" ) ? qtrue : !Q_stricmp( a, "off" ) || !strcmp( a, "0" ) ? qfalse : !*flag;
		if ( want && vanish ) {
			const playerState_t *ps = &level.clients[by].ps;

			if ( ps->duelInProgress || ps->m_iVehicleNum || ps->powerups[PW_REDFLAG] || ps->powerups[PW_BLUEFLAG] || ps->isJediMaster ) {
				RS_Tell( by, "novanish", NULL, NULL, NULL );
				return;
			}
		}
		if ( *flag != want ) {
			*flag = want;
			if ( vanish && want ) {
				RS_GrappleDrop( &g_entities[by] );
				for ( n = 0; n < level.maxclients; n++ )	// quem assistia pelos olhos dele
					if ( RS_AdmHere( n ) && level.clients[n].sess.spectatorState == SPECTATOR_FOLLOW && level.clients[n].sess.spectatorClient == by && RS_AdminHides( by, &g_entities[n] ) )
						StopFollowing( &g_entities[n] );
			}
			RS_AdmSessionSave( by );
			RS_AdmLog( "%s: %s %s", RS_AdmName( by ), rsActs[i].name, want ? "on" : "off" );
			RS_AdmTellState();
			RS_AdmListsChanged( RS_LIST_PLAYERS );
		}
		RS_Tell( by, vanish ? ( want ? "vanishon" : "vanishoff" ) : ( want ? "godon" : "godoff" ), NULL, NULL, NULL );
		return;
	}
	case A_LIST:
		for ( n = 0; n < level.maxclients; n++ ) {
			char ip[48];

			if ( !RS_AdmHere( n ) )
				continue;
			RS_AdmBareIP( level.clients[n].sess.IP, ip, sizeof( ip ) );
			k = RS_AdmStatusBits( n );
			RS_AdmLine( by, "%2d  %s^7  %s%s%s%s%s%s%s%s%s%s", n, RS_AdmName( n ), RS_AdmIsBot( &g_entities[n] ) ? "bot" : RS_AdmLevel( rsMem[n].level, RS_AdmPt( by ) ),
				rsMem[n].account[0] ? ", " : "", rsMem[n].account, ( k & RS_ST_MUTE ) ? ", mute" : "", ( k & RS_ST_FREEZE ) ? ", freeze" : "", ( k & RS_ST_NODUEL ) ? ", noduel" : "", ( k & RS_ST_GOD ) ? ", god" : "", ( k & RS_ST_VANISH ) ? ", vanish" : "",
				( k & RS_ST_NOMOD ) ? ( RS_AdmPt( by ) ? ", sem o mod" : ", no mod" ) : "", lv >= RS_LV_ADMIN && !RS_AdmIsBot( &g_entities[n] ) ? va( "  [%s]", ip ) : "" );
		}
		return;
	case A_SAY:
		RS_AdmLog( "%s: aviso: %s", RS_AdmName( by ), rest1 );
		for ( n = 0; n < level.maxclients; n++ ) {
			if ( !RS_AdmHere( n ) || RS_AdmIsBot( &g_entities[n] ) )
				continue;
			if ( RS_AdmHasMod( n ) )
				trap->SendServerCommand( n, va( "rsa say \"%s\"", rest1 ) );
			else
				trap->SendServerCommand( n, va( "cp \"%s\"", rest1 ) );
		}
		if ( by < 0 )
			trap->Print( "%s\n", rest1 );
		return;
	case A_WARN:
		n = RS_AdmTarget( by, a );
		if ( n < 0 )
			return;
		RS_AdmLog( "%s: aviso para %s: %s", RS_AdmName( by ), RS_AdmName( n ), rest2 );
		trap->SendServerCommand( n, RS_AdmHasMod( n ) ? va( "rsa warn \"%s\"", rest2 ) : va( "cp \"%s\"", rest2 ) );
		return;
	case A_KICK:
		n = RS_AdmTarget( by, a );
		if ( n < 0 || n == by )
			return;
		RS_AdmLog( "%s: kick %s [%s]%s%s", RS_AdmName( by ), RS_AdmName( n ), level.clients[n].sess.IP, rest2[0] ? ": " : "", rest2 );
		RS_AdmAll( "kick", RS_AdmName( n ), RS_AdmName( by ), rest2, NULL );
		rsMem[n].dropped = qtrue;
		trap->DropClient( n, va( "kicked / expulso%s%s", rest2[0] ? ": " : "", rest2 ) );
		return;
	case A_BAN:			RS_AdmPunish( by, RS_PUN_BAN, a, b, rest3, 86400 );					return;
	case A_MUTE:		RS_AdmPunish( by, RS_PUN_MUTE, a, b, rest3, 600 );					return;
	case A_FREEZE:		RS_AdmPunish( by, RS_PUN_FREEZE, a, b, rest3, RS_FREEZE_DEFAULT );	return;
	case A_NODUEL:		RS_AdmPunish( by, RS_PUN_DUEL, a, b, rest3, 86400 );				return;
	case A_UNMUTE:		RS_AdmLift( by, RS_PUN_MUTE, a );									return;
	case A_UNFREEZE:	RS_AdmLift( by, RS_PUN_FREEZE, a );									return;
	case A_DUELOK:		RS_AdmLift( by, RS_PUN_DUEL, a );									return;
	case A_PARDON:
		for ( k = 0; k < rsPunN; k++ )
			if ( rsPun[k].id == atoi( a[0] == '#' ? a + 1 : a ) )
				break;
		if ( k == rsPunN )
			RS_Tell( by, "nopun", a, NULL, NULL );
		else if ( rsPun[k].type == RS_PUN_BAN && lv < RS_LV_ADMIN )
			RS_Tell( by, "nolevel", va( "%d", RS_LV_ADMIN ), NULL, NULL );
		else
			RS_AdmLiftId( by, k );
		return;
	case A_BANS:
		for ( k = 0, n = 0; k < rsPunN; k++ ) {
			if ( !RS_PunActive( &rsPun[k] ) )
				continue;
			RS_AdmLine( by, "^3#%d^7  %s  %s^7  %s  (%s)%s%s", rsPun[k].id, rsPunName[rsPun[k].type], rsPun[k].name,
				RS_AdmDuration( rsPun[k].until ? Q_max( 1, rsPun[k].until - RS_Now() ) : 0, RS_AdmPt( by ) ), rsPun[k].by, rsPun[k].reason[0] ? ": " : "", rsPun[k].reason );
			if ( ++n >= 40 )
				break;
		}
		if ( !n )
			RS_AdmLine( by, RS_AdmPt( by ) ? "Nenhuma punicao ativa." : "No active penalties." );
		return;
	case A_REPORTS:
		for ( k = Q_max( 0, rsRepN - 20 ); k < rsRepN; k++ )
			RS_AdmLine( by, "%s: %s^7 > %s^7: %s", RS_AdmDuration( Q_max( 1, RS_Now() - rsRep[k].when ), RS_AdmPt( by ) ), rsRep[k].from, rsRep[k].about, rsRep[k].text );
		if ( !rsRepN )
			RS_AdmLine( by, RS_AdmPt( by ) ? "Nenhuma denuncia." : "No reports." );
		return;
	case A_SPEC:
		n = RS_AdmTarget( by, a );
		if ( n < 0 )
			return;
		RS_AdmEndDuel( n );
		SetTeam( &g_entities[n], "spectator" );
		RS_AdmLog( "%s: spec %s", RS_AdmName( by ), RS_AdmName( n ) );
		RS_AdmAll( "spec", RS_AdmName( n ), RS_AdmName( by ), NULL, NULL );
		return;
	case A_TEAM:
		n = RS_AdmTarget( by, a );
		if ( n < 0 )
			return;
		RS_AdmEndDuel( n );
		SetTeam( &g_entities[n], b );
		RS_AdmLog( "%s: team %s %s", RS_AdmName( by ), RS_AdmName( n ), b );
		RS_AdmAll( "team", RS_AdmName( n ), RS_AdmName( by ), NULL, NULL );
		return;
	case A_ENDDUEL:
		n = RS_AdmTarget( by, a );
		if ( n < 0 )
			return;
		if ( !RS_AdmEndDuel( n ) ) {
			RS_Tell( by, "noduel", RS_AdmName( n ), NULL, NULL );
			return;
		}
		RS_AdmLog( "%s: endduel %s", RS_AdmName( by ), RS_AdmName( n ) );
		RS_AdmAll( "endduel", RS_AdmName( n ), RS_AdmName( by ), NULL, NULL );
		return;
	case A_DIM:
		n = RS_AdmTarget( by, a );
		if ( n < 0 )
			return;
		i = !Q_stricmpn( b, "ar", 2 ) || !strcmp( b, "1" );
		if ( !RS_AdmPlaying( n ) ) {
			RS_Tell( by, "notplaying", RS_AdmName( n ), NULL, NULL );
			return;
		}
		RS_AdmEndDuel( n );
		if ( !RS_AdminDim( &g_entities[n], i ) ) {
			RS_Tell( by, "noarena", NULL, NULL, NULL );
			return;
		}
		RS_AdmLog( "%s: dim %s %s", RS_AdmName( by ), RS_AdmName( n ), i ? "arena" : "main" );
		RS_AdmAll( i ? "toarena" : "tomain", RS_AdmName( n ), RS_AdmName( by ), NULL, NULL );
		return;
	case A_SLAP: {
		gentity_t *t;

		n = RS_AdmTarget( by, a );
		if ( n < 0 )
			return;
		if ( !RS_AdmPlaying( n ) ) {
			RS_Tell( by, "notplaying", RS_AdmName( n ), NULL, NULL );
			return;
		}
		t = &g_entities[n];
		t->client->ps.velocity[0] += flrand( -1.0f, 1.0f ) * 260.0f;
		t->client->ps.velocity[1] += flrand( -1.0f, 1.0f ) * 260.0f;
		t->client->ps.velocity[2] += 240.0f;
		t->client->ps.groundEntityNum = ENTITYNUM_NONE;
		G_Sound( t, CHAN_BODY, G_SoundIndex( va( "sound/weapons/melee/punch%d.mp3", Q_irand( 1, 4 ) ) ) );
		if ( BG_KnockDownable( &t->client->ps ) ) {
			t->client->ps.forceHandExtend = HANDEXTEND_KNOCKDOWN;
			t->client->ps.forceHandExtendTime = level.time + 1100;
			t->client->ps.forceDodgeAnim = 0;
			t->client->ps.quickerGetup = qtrue;
		}
		RS_AdmLog( "%s: slap %s", RS_AdmName( by ), RS_AdmName( n ) );
		RS_AdmAll( "slap", RS_AdmName( n ), RS_AdmName( by ), NULL, NULL );
		return;
	}
	case A_GOTO:
	case A_BRING:
		if ( by < 0 ) {
			RS_Tell( by, "yourself", NULL, NULL, NULL );
			return;
		}
		n = rsActs[i].act == A_GOTO ? RS_AdmPick( by, a ) : RS_AdmTarget( by, a );
		if ( n < 0 || n == by )
			return;
		if ( !RS_AdmPlaying( by ) ) {
			RS_Tell( by, "yourself", NULL, NULL, NULL );
			return;
		}
		if ( !RS_AdmPlaying( n ) ) {
			RS_Tell( by, "notplaying", RS_AdmName( n ), NULL, NULL );
			return;
		}
		if ( rsActs[i].act == A_GOTO ) {
			if ( RS_AdmMoveTo( by, by, n ) ) {
				RS_Tell( by, "goto", RS_AdmName( n ), NULL, NULL );
				RS_AdmLog( "%s: goto %s", RS_AdmName( by ), RS_AdmName( n ) );
			}
		}
		else if ( RS_AdmMoveTo( by, n, by ) ) {
			RS_Tell( n, "brought", RS_AdmName( by ), NULL, NULL );
			RS_AdmLog( "%s: bring %s", RS_AdmName( by ), RS_AdmName( n ) );
		}
		return;
	case A_MAP:
		if ( !RS_AdmMapExists( a ) && RS_AdmMapExists( va( "mp/%s", a ) ) )
			Q_strncpyz( a, va( "mp/%s", a ), sizeof( a ) );
		if ( !RS_AdmMapExists( a ) ) {
			RS_Tell( by, "nomap", a, NULL, NULL );
			return;
		}
		k = b[0] ? RS_AdmGametype( b ) : level.gametype;
		if ( k < 0 ) {
			RS_Tell( by, "nomode", b, NULL, NULL );
			return;
		}
		RS_AdmLog( "%s: map %s %s", RS_AdmName( by ), a, b );
		RS_AdmAll( "map", a, RS_AdmName( by ), NULL, NULL );
		RS_AdmGoMap( a, k );
		return;
	case A_MODE:
		k = RS_AdmGametype( a );
		if ( k < 0 ) {
			RS_Tell( by, "nomode", a, NULL, NULL );
			return;
		}
		trap->Cvar_VariableStringBuffer( "mapname", b, sizeof( b ) );
		RS_AdmLog( "%s: mode %s", RS_AdmName( by ), a );
		RS_AdmAll( "map", va( "%s, %s", b, a ), RS_AdmName( by ), NULL, NULL );
		RS_AdmGoMap( b, k );
		return;
	case A_RESTART:
		RS_AdmLog( "%s: restart", RS_AdmName( by ) );
		RS_AdmAll( "restart", RS_AdmName( by ), NULL, NULL, NULL );
		trap->SendConsoleCommand( EXEC_APPEND, "map_restart 0\n" );
		return;
	case A_NEXT: {
		char map[MAX_QPATH];

		if ( !RS_AdmNextMap( map, sizeof( map ), &k ) ) {
			RS_Tell( by, "norot", NULL, NULL, NULL );
			return;
		}
		RS_AdmLog( "%s: next %s", RS_AdmName( by ), map );
		RS_AdmAll( "map", map, RS_AdmName( by ), NULL, NULL );
		RS_AdmGoMap( map, k );
		return;
	}
	case A_ADDBOT:
		n = a[0] ? Com_Clampi( 1, 16, atoi( a ) ) : 1;
		k = b[0] ? Com_Clampi( 1, 5, atoi( b ) ) : 0;
		RS_AdmLog( "%s: addbot %d", RS_AdmName( by ), n );
		G_RsAddBots( n, k );
		return;
	case A_KICKBOTS:
		RS_AdmLog( "%s: kickbots", RS_AdmName( by ) );
		trap->Cvar_Set( "bot_minplayers", "0" );
		for ( n = 0; n < level.maxclients; n++ )
			if ( level.clients[n].pers.connected != CON_DISCONNECTED && g_entities[n].inuse && RS_AdmIsBot( &g_entities[n] ) )
				trap->SendConsoleCommand( EXEC_APPEND, va( "clientkick %d\n", n ) );
		return;
	case A_VOTES:
		if ( !Q_stricmpn( a, "cancel", 6 ) ) {
			if ( !level.voteTime ) {
				RS_Tell( by, "novote", NULL, NULL, NULL );
				return;
			}
			level.voteTime = 0;
			trap->SetConfigstring( CS_VOTE_TIME, "" );
			RS_AdmLog( "%s: votacao cancelada: %s", RS_AdmName( by ), level.voteStringClean );
			RS_AdmAll( "vetoed", RS_AdmName( by ), NULL, NULL, NULL );
			return;
		}
		k = ( !Q_stricmp( a, "on" ) || !strcmp( a, "1" ) ) ? 1 : 0;
		if ( k && !g_allowVote.integer )
			trap->Cvar_Set( "g_allowVote", va( "%d", RS_VoteAll() ) );
		else if ( !k )
			trap->Cvar_Set( "g_allowVote", "0" );
		RS_AdmLog( "%s: votes %d", RS_AdmName( by ), k );
		RS_AdmAll( k ? "voteson" : "votesoff", NULL, NULL, NULL, NULL );
		return;
	case A_INFO:
		k = ( !Q_stricmp( a, "on" ) || !strcmp( a, "1" ) ) ? 1 : 0;
		trap->Cvar_Set( "rs_infoPublic", k ? "1" : "0" );
		RS_AdmLog( "%s: info %d", RS_AdmName( by ), k );
		RS_AdmAll( k ? "infoon" : "infooff", NULL, NULL, NULL, NULL );
		return;
	case A_SET:
		RS_AdmSetRule( by, a, rest2 );
		return;
	case A_PRESET: {
		static const struct { const char *en, *file; } sets[] = { { "standard", "padrao" }, { "training", "treino" }, { "hardcore", "hardcore" } };

		for ( k = 0; k < 3; k++ )
			if ( !Q_stricmp( a, sets[k].en ) || !Q_stricmp( a, sets[k].file ) )
				break;
		if ( k == 3 ) {
			RS_Tell( by, "usage", rsActs[i].use, NULL, NULL );
			return;
		}
		RS_AdmLog( "%s: preset %s", RS_AdmName( by ), sets[k].file );
		trap->SendConsoleCommand( EXEC_APPEND, va( "exec resolve_%s.cfg\n", sets[k].file ) );
		RS_AdmAll( "preset", sets[k].en, RS_AdmName( by ), NULL, NULL );
		return;
	}
	case A_INVITE:
	case A_CODE: {
		char code[16];

		k = RS_AdmLevelByName( rsActs[i].act == A_CODE ? a : b );
		if ( !k ) {
			RS_Tell( by, "usage", rsActs[i].use, NULL, NULL );
			return;
		}
		n = -1;
		if ( rsActs[i].act == A_CODE && by < 0 && k == RS_LV_OWNER && dedicated.integer && !RS_AdmOwners() ) {	// ainda sem dono: troca o da abertura
			RS_AdmOwnerCode( qtrue );
			RS_AdmLog( "%s: codigo de dono novo", RS_AdmName( by ) );
			return;
		}
		if ( rsActs[i].act == A_INVITE ) {
			n = RS_AdmPick( by, a );
			if ( n < 0 )
				return;
			if ( rsMem[n].account[0] ) {	// já tem conta: é só mudar o nível
				Q_strncpyz( a, rsMem[n].account, sizeof( a ) );
				goto change;
			}
			if ( !RS_AdmHasMod( n ) || RS_AdmIsBot( &g_entities[n] ) || RS_AdmIsHost( n ) ) {
				RS_Tell( by, "notplaying", RS_AdmName( n ), NULL, NULL );
				return;
			}
		}
		RS_AdmMakeCode( k, "", by >= 0 && rsMem[by].account[0] ? rsMem[by].account : "servidor", code );
		RS_AdmLog( "%s: convite de %s%s%s", RS_AdmName( by ), RS_AdmLevel( k, qtrue ), n >= 0 ? " para " : "", n >= 0 ? RS_AdmName( n ) : "" );
		if ( n >= 0 ) {
			trap->SendServerCommand( n, va( "rsa invite %s %d", code, k ) );
			RS_Banner( n, "invited", va( "%d", k ), RS_AdmName( by ), NULL );
			RS_Tell( by, "invsent", va( "%d", k ), RS_AdmName( n ), NULL );
		}
		else {
			if ( by >= 0 )
				trap->SendServerCommand( by, va( "rsa code %s %d", code, k ) );
			RS_Tell( by, "code", va( "%d", k ), code, va( "%d", rsParams.rs_codeDays * 86400 ) );
		}
		return;
	}
	case A_ACCOUNTS:
		for ( k = 0; k < rsAccN; k++ )
			RS_AdmLine( by, "  %-20s  %s", rsAcc[k].name, RS_AdmLevel( rsAcc[k].level, RS_AdmPt( by ) ) );
		if ( !rsAccN )
			RS_AdmLine( by, RS_AdmPt( by ) ? "Nenhuma conta." : "No accounts." );
		return;
	case A_LEVEL:
		k = RS_AdmLevelByName( b );
	change: {
		rsAccount_t *acc = RS_AdmFind( a );

		if ( !acc || !k ) {
			RS_Tell( by, acc ? "usage" : "noacc", acc ? rsActs[i].use : a, NULL, NULL );
			return;
		}
		if ( acc->level == RS_LV_OWNER && k != RS_LV_OWNER && RS_AdmOwners() < 2 ) {
			RS_Tell( by, "lastowner", NULL, NULL, NULL );
			return;
		}
		acc->level = k;
		RS_AdmSaveAccounts();
		RS_AdmRefreshAccount( acc->name );
		RS_AdmLog( "%s: %s agora e %s", RS_AdmName( by ), acc->name, RS_AdmLevel( k, qtrue ) );
		RS_Tell( by, "acclevel", acc->name, va( "%d", k ), NULL );
		RS_AdmListsChanged( RS_LIST_ACCOUNTS | RS_LIST_PLAYERS );
		return;
	}
	case A_REVOKE:
		n = rsCodeN;
		rsCodeN = 0;
		RS_AdmSaveAccounts();
		RS_AdmLog( "%s: %d convite(s) cancelado(s)", RS_AdmName( by ), n );
		RS_Tell( by, "revoked", va( "%d", n ), NULL, NULL );
		RS_AdmListsChanged( RS_LIST_ACCOUNTS );
		return;
	case A_REMOVE: {
		rsAccount_t	*acc = RS_AdmFind( a );
		char		name[RS_ACC_NAME];

		if ( !acc ) {
			RS_Tell( by, "noacc", a, NULL, NULL );
			return;
		}
		if ( acc->level == RS_LV_OWNER && RS_AdmOwners() < 2 && by >= 0 ) {	// na janela do servidor pode: ele gera outro código
			RS_Tell( by, "lastowner", NULL, NULL, NULL );
			return;
		}
		Q_strncpyz( name, acc->name, sizeof( name ) );
		memmove( acc, acc + 1, sizeof( *acc ) * ( rsAccN - ( acc - rsAcc ) - 1 ) );
		rsAccN--;
		RS_AdmSaveAccounts();
		RS_AdmRefreshAccount( name );
		RS_AdmLog( "%s: conta removida: %s", RS_AdmName( by ), name );
		RS_Tell( by, "accgone", name, NULL, NULL );
		RS_AdmOwnerCode( qfalse );
		RS_AdmListsChanged( RS_LIST_ACCOUNTS | RS_LIST_PLAYERS );
		return;
	}
	case A_RESET: {
		const rsAccount_t	*acc = RS_AdmFind( a );
		char				code[16];

		if ( !acc ) {
			RS_Tell( by, "noacc", a, NULL, NULL );
			return;
		}
		RS_AdmMakeCode( acc->level, acc->name, by >= 0 && rsMem[by].account[0] ? rsMem[by].account : "servidor", code );
		RS_AdmLog( "%s: codigo de senha nova para %s", RS_AdmName( by ), acc->name );
		if ( by >= 0 )
			trap->SendServerCommand( by, va( "rsa code %s 0 \"%s\"", code, acc->name ) );
		RS_Tell( by, "resetcode", acc->name, code, va( "%d", rsParams.rs_codeDays * 86400 ) );
		return;
	}
	}
}

void Cmd_RsAdmin_f( gentity_t *ent ) {
	if ( !RS_AdmIsBot( ent ) )
		RS_AdmDo( ent - g_entities );
}

void Svcmd_RsAdmin_f( void ) {
	// na própria partida o motor entrega aqui o que o jogador digita: é ele que pede, e é a ele que se responde
	RS_AdmDo( RS_AdmIsHost( 0 ) && RS_AdmHere( 0 ) ? 0 : -1 );
}

/*
===========================================================================
De qualquer jogador: denunciar e bloquear só para si
===========================================================================
*/

void Cmd_RsReport_f( gentity_t *ent ) {
	const int	me = ent - g_entities;
	char		who[MAX_TOKEN_CHARS], why[128];
	rsReport_t	r;
	FILE		*f;
	int			n, left;

	if ( !rsParams.rs_reports ) {
		RS_Tell( me, "repoff", NULL, NULL, NULL );
		return;
	}
	if ( AdmArgc() < 3 ) {
		RS_Tell( me, "repuse", NULL, NULL, NULL );
		return;
	}
	left = rsMem[me].lastReport + 60 - RS_Now();
	if ( left > 0 ) {
		RS_Tell( me, "repwait", va( "%d", left ), NULL, NULL );
		return;
	}
	AdmArgv( 1, who, sizeof( who ) );
	n = RS_AdmPick( me, who );
	if ( n < 0 || n == me )
		return;
	Q_strncpyz( why, AdmConcat( 2 ), sizeof( why ) );
	RS_AdmClean( why );
	rsMem[me].lastReport = RS_Now();
	memset( &r, 0, sizeof( r ) );
	r.when = RS_Now();
	Q_strncpyz( r.from, RS_AdmName( me ), sizeof( r.from ) );
	Q_strncpyz( r.about, RS_AdmName( n ), sizeof( r.about ) );
	Q_strncpyz( r.text, why, sizeof( r.text ) );
	RS_AdmClean( r.from );
	RS_AdmClean( r.about );
	if ( rsRepN == RS_MAX_REPORTS )
		memmove( rsRep, rsRep + 1, sizeof( rsRep[0] ) * --rsRepN );
	rsRep[rsRepN++] = r;
	f = fopen( RS_AdmPath( "rs_reports.txt" ), "ab" );
	if ( f ) {
		fprintf( f, "%d|%s|%s|%s\n", r.when, r.from, r.about, r.text );
		fclose( f );
	}
	RS_AdmLog( "denuncia: %s [%s] contra %s [%s]: %s", r.from, ent->client->sess.IP, r.about, level.clients[n].sess.IP, r.text );
	RS_AdmStaff( 'b', RS_LV_MOD, "report", r.from, r.about, r.text );
	RS_Tell( me, "reported", NULL, NULL, NULL );
	RS_AdmListsChanged( RS_LIST_REPORTS );
}

void Cmd_RsIgnore_f( gentity_t *ent ) {
	const int	me = ent - g_entities;
	char		who[MAX_TOKEN_CHARS];
	int			n;

	AdmArgv( 1, who, sizeof( who ) );
	n = RS_AdmPick( me, who );
	if ( n < 0 )
		return;
	if ( n == me ) {
		RS_Tell( me, "ignself", NULL, NULL, NULL );
		return;
	}
	rsMem[me].ignores ^= 1u << n;
	RS_AdmSessionSave( me );
	RS_Tell( me, ( rsMem[me].ignores >> n ) & 1 ? "ignore" : "unignore", RS_AdmName( n ), NULL, NULL );
	RS_AdmSendLists( me );
}

/*
===========================================================================
Ganchos no jogo
===========================================================================
*/

// rsq <número> <comando> ...: confirma, e roda uma vez só. Por que existe: cg_resolve_admin.c, "Fila de comandos"
void Cmd_RsQueue_f( gentity_t *ent ) {
	static const struct { const char *name; void (*func)( gentity_t *ent ); } cmd[] = {
		{ "rs_admin", Cmd_RsAdmin_f }, { "rs_auth", Cmd_RsAuth_f }, { "rs_report", Cmd_RsReport_f }, { "rs_ignore", Cmd_RsIgnore_f } };
	const int	n = ent - g_entities;
	char		what[32];
	int			i, seq;

	trap->Argv( 1, what, sizeof( what ) );
	seq = atoi( what );
	if ( RS_AdmIsBot( ent ) || seq <= 0 )
		return;
	trap->SendServerCommand( n, va( "rsa ok %d", seq ) );
	if ( rsMem[n].lastSeq == seq )
		return;		// a confirmação demorou e ele mandou de novo
	rsMem[n].lastSeq = seq;
	trap->Argv( 2, what, sizeof( what ) );
	for ( i = 0; i < (int)ARRAY_LEN( cmd ); i++ )
		if ( !strcmp( what, cmd[i].name ) ) {
			rsArg0 = 2;
			cmd[i].func( ent );
			rsArg0 = 0;
			return;
		}
}

// "to" ouve o que "from" diz? (chat e desafio de duelo)
qboolean RS_AdminHears( const gentity_t *to, const gentity_t *from ) {
	const int a = to->s.number, b = from->s.number;

	if ( a < 0 || a >= MAX_CLIENTS || b < 0 || b >= MAX_CLIENTS )
		return qtrue;
	return ( ( rsMem[a].ignores >> b ) & 1 && rsMem[b].level < RS_LV_MOD ) ? qfalse : qtrue;	// quem administra sempre é ouvido
}

/*
Pode falar agora? Silenciado, ou rápido demais. A espera do antispam começa em 10 s e
dobra a cada vez, até 2 min; volta ao começo depois de 3 min sem exagerar.
*/
qboolean RS_AdminMaySay( gentity_t *ent, const char *text ) {
	const int	n = ent - g_entities;
	rsMember_t	*m = &rsMem[n];
	const int	now = level.time;
	int			i, count = 0;

	if ( n < 0 || n >= MAX_CLIENTS || RS_AdmIsBot( ent ) )
		return qtrue;
	if ( RS_PunIs( ent, RS_PUN_MUTE ) ) {
		RS_Tell( n, "youmute", RS_PunLeft( n, RS_PUN_MUTE ), m->reason[RS_PUN_MUTE], NULL );
		return qfalse;
	}
	if ( rsParams.rs_chatSpam <= 0 || m->level >= RS_LV_MOD )
		return qtrue;
	if ( m->spamUntil > now ) {
		if ( m->spamNotice <= now ) {
			m->spamNotice = now + 2000;
			RS_Tell( n, "spam", va( "%d", ( m->spamUntil - now + 999 ) / 1000 ), NULL, NULL );
		}
		return qfalse;
	}
	if ( text && text[0] ) {	// a mesma frase de novo pesa mais
		m->same = !Q_stricmp( text, m->lastSaid ) ? m->same + 1 : 0;
		Q_strncpyz( m->lastSaid, text, sizeof( m->lastSaid ) );
	}
	m->saidAt = ( m->saidAt + 1 ) & 15;
	m->said[m->saidAt] = now ? now : 1;
	for ( i = 0; i < 16; i++ )
		count += m->said[i] && now - m->said[i] < 8000 && now >= m->said[i];
	if ( count <= Q_min( rsParams.rs_chatSpam, 15 ) && m->same < 3 )
		return qtrue;
	if ( m->spamUntil && now - m->spamUntil > 180000 )
		m->spamStep = 0;
	m->spamUntil = now + 1000 * Q_min( 120, 10 << Q_min( 4, m->spamStep ) );
	m->spamStep++;
	m->spamNotice = now + 2000;
	m->same = 0;
	memset( m->said, 0, sizeof( m->said ) );
	RS_Tell( n, "spam", va( "%d", ( m->spamUntil - now ) / 1000 ), NULL, NULL );
	return qfalse;
}

// desafiar ou aceitar um duelo
qboolean RS_AdminMayDuel( gentity_t *ent, gentity_t *other ) {
	const int me = ent - g_entities, him = other - g_entities;

	if ( RS_AdminVanished( me ) ) {
		RS_Tell( me, "vanishduel", NULL, NULL, NULL );
		return qfalse;
	}
	if ( RS_PunIs( ent, RS_PUN_DUEL ) ) {
		RS_Tell( me, "youduelban", RS_PunLeft( me, RS_PUN_DUEL ), rsMem[me].reason[RS_PUN_DUEL], NULL );
		return qfalse;
	}
	if ( RS_PunIs( other, RS_PUN_DUEL ) || RS_AdminFrozen( other ) || !RS_AdminHears( other, ent ) ) {	// bloqueado: a mesma resposta, sem contar o motivo
		if ( !RS_AdmIsBot( ent ) )
			RS_Tell( me, "heduelban", RS_AdmName( him ), NULL, NULL );
		return qfalse;
	}
	return qtrue;
}

// pode entrar no jogo? (SetTeam)
qboolean RS_AdminMayPlay( gentity_t *ent ) {
	const int n = ent - g_entities;

	if ( n >= MAX_CLIENTS || RS_AdmIsBot( ent ) || rsParams.rs_needMod <= 0 || !rsParams.rs_enable || RS_AdmHasMod( n ) || RS_AdmIsHost( n ) )
		return qtrue;
	if ( level.time - rsMem[n].joinedAt < RS_MOD_GRACE && RS_AdmAnyMod( n ) )
		return qtrue;	// ainda pode ser que o cliente diga a versão
	RS_Tell( n, rsParams.rs_needMod >= 3 || ( rsParams.rs_needMod == 2 && !RS_AdmAnyMod( n ) ) ? "needmod" : "nomod", RS_VERSION, NULL, NULL );
	return qfalse;
}

// entrou, ou trocou de mapa. Devolve o motivo da recusa, ou NULL
const char *RS_AdminConnect( int n, qboolean firstTime, qboolean isBot, const char *guid, const char *ip ) {
	static char	why[256];
	char		bare[48];
	int			i;

	if ( n < 0 || n >= MAX_CLIENTS )
		return NULL;
	memset( &rsMem[n], 0, sizeof( rsMem[n] ) );
	if ( isBot )
		return NULL;
	if ( firstTime ) {
		trap->Cvar_Set( va( "rs_sess%d", n ), "" );
		for ( i = 0; i < level.maxclients; i++ )	// quem bloqueava o dono antigo deste lugar não bloqueia o novo
			if ( ( rsMem[i].ignores >> n ) & 1 ) {
				rsMem[i].ignores &= ~( 1u << n );
				RS_AdmSessionSave( i );
			}
	}
	if ( RS_AdmIsHost( n ) )
		return NULL;
	RS_AdmBareIP( ip, bare, sizeof( bare ) );
	for ( i = 0; i < rsPunN; i++ ) {
		if ( rsPun[i].type != RS_PUN_BAN || !RS_PunMatches( &rsPun[i], guid, bare ) )
			continue;
		Com_sprintf( why, sizeof( why ), "Banned / Banido: %s%s%s", RS_AdmDuration( rsPun[i].until ? rsPun[i].until - RS_Now() : 0, qfalse ),
			rsPun[i].reason[0] ? ". " : "", rsPun[i].reason );
		if ( firstTime )
			RS_AdmLog( "entrada recusada, banido #%d: %s [%s]", rsPun[i].id, rsPun[i].name, bare );
		return why;
	}
	return NULL;
}

void RS_AdminBegin( gentity_t *ent ) {
	const int	n = ent - g_entities;
	rsMember_t	*m = &rsMem[n];

	if ( n >= MAX_CLIENTS || m->joinedAt )
		return;		// ClientBegin roda também na troca de equipe
	m->joinedAt = level.time ? level.time : 1;
	m->activeAt = level.time;
	if ( RS_AdmIsBot( ent ) )
		return;
	RS_AdmSessionLoad( n );
	if ( RS_AdmIsHost( n ) )
		m->level = RS_LV_HOST;
	if ( m->level < RS_LV_ADMIN )
		m->god = m->vanish = qfalse;
	RS_AdmTriesLoad( n );
	RS_PunApply( n );
	RS_AdmTellMe( n );
	RS_AdmTellState();
	if ( !m->welcomed && rs_welcome.string[0] ) {
		char text[200];

		Q_strncpyz( text, rs_welcome.string, sizeof( text ) );
		RS_AdmClean( text );
		if ( RS_AdmHasMod( n ) )
			trap->SendServerCommand( n, va( "rsa hello \"%s\"", text ) );
		else
			trap->SendServerCommand( n, va( "cp \"%s\"", text ) );
	}
	m->welcomed = qtrue;
	for ( ; m->until[RS_PUN_FREEZE] || m->until[RS_PUN_MUTE] || m->until[RS_PUN_DUEL]; ) {	// voltou com uma punição valendo
		if ( RS_PunIs( ent, RS_PUN_FREEZE ) )
			RS_Banner( n, "youfreeze", RS_PunLeft( n, RS_PUN_FREEZE ), m->reason[RS_PUN_FREEZE], NULL );
		else if ( RS_PunIs( ent, RS_PUN_MUTE ) )
			RS_Banner( n, "youmute", RS_PunLeft( n, RS_PUN_MUTE ), m->reason[RS_PUN_MUTE], NULL );
		else if ( RS_PunIs( ent, RS_PUN_DUEL ) )
			RS_Banner( n, "youduelban", RS_PunLeft( n, RS_PUN_DUEL ), m->reason[RS_PUN_DUEL], NULL );
		break;
	}
	RS_AdmListsChanged( RS_LIST_PLAYERS | RS_LIST_ACCOUNTS );
}

void RS_AdminDisconnect( gentity_t *ent ) {
	const int n = ent - g_entities;

	if ( n < 0 || n >= MAX_CLIENTS )
		return;
	if ( !RS_AdmIsBot( ent ) && RS_AdminFrozen( ent ) && !rsMem[n].dropped )	// saiu para escapar
		RS_AdmStaff( 'm', RS_LV_MOD, "gone", RS_AdmName( n ), NULL, NULL );
	trap->Cvar_Set( va( "rs_sess%d", n ), "" );
	memset( &rsMem[n], 0, sizeof( rsMem[n] ) );
	RS_AdmListsChanged( RS_LIST_PLAYERS | RS_LIST_ACCOUNTS );
}

// antes do pmove: congelado não faz nada; e a última vez que mexeu em algo
void RS_AdminThink( gentity_t *ent, usercmd_t *ucmd ) {
	const int	n = ent->s.number;
	rsMember_t	*m;

	if ( n >= MAX_CLIENTS )
		return;
	m = &rsMem[n];
	if ( ucmd->buttons != m->lastCmd.buttons || ucmd->forwardmove || ucmd->rightmove || ucmd->upmove
		|| ucmd->angles[YAW] != m->lastCmd.angles[YAW] || ucmd->angles[PITCH] != m->lastCmd.angles[PITCH] )
		m->activeAt = level.time;
	m->lastCmd = *ucmd;
	if ( !RS_AdminFrozen( ent ) )
		return;
	ucmd->buttons &= BUTTON_TALK;
	ucmd->forwardmove = ucmd->rightmove = ucmd->upmove = 0;
	ucmd->generic_cmd = 0;
	VectorClear( ent->client->ps.velocity );
}

// a cada quadro do servidor; o trabalho é uma vez por segundo
void RS_AdminFrame( void ) {
	static int	next;
	int			i, people = 0;

	if ( next > level.time + 2000 )
		next = 0;	// mapa novo
	if ( level.time < next )
		return;
	next = level.time + 1000;
	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t	*ent = &g_entities[i];
		rsMember_t	*m = &rsMem[i];
		int			t;

		if ( !RS_AdmHere( i ) )
			continue;
		for ( t = 0; t < RS_PUN_NUM; t++ ) {	// venceu
			if ( m->until[t] > 0 && m->until[t] <= RS_Now() ) {
				m->until[t] = 0;
				if ( t != RS_PUN_BAN )
					RS_AdmSend( i, 'm', rsPunLift[t], RS_AdmName( i ), RS_AdmName( -1 ), NULL, NULL );
				RS_AdmListsChanged( RS_LIST_PLAYERS | RS_LIST_PENALTIES );
			}
		}
		if ( RS_AdmIsBot( ent ) )
			continue;
		people++;
		RS_AdmSendRules( i );
		// sem o mod
		if ( rsParams.rs_enable && rsParams.rs_needMod && !RS_AdmIsHost( i ) && level.time - m->joinedAt > RS_MOD_GRACE && !RS_AdmHasMod( i ) ) {
			if ( rsParams.rs_needMod >= 3 || ( rsParams.rs_needMod == 2 && !RS_AdmAnyMod( i ) ) ) {
				RS_AdmLog( "nao entrou, %s: %s [%s]", RS_AdmAnyMod( i ) ? "Resolve de outra versao" : "sem o Resolve", RS_AdmName( i ), level.clients[i].sess.IP );
				trap->DropClient( i, "This server needs Resolve " RS_VERSION " / Este servidor precisa do Resolve " RS_VERSION ": github.com/brunomaciel-arch/Resolve" );
				continue;
			}
			if ( level.clients[i].sess.sessionTeam != TEAM_SPECTATOR ) {
				SetTeam( ent, "spectator" );
				m->modNotice = 0;
			}
			if ( level.time >= m->modNotice ) {
				m->modNotice = level.time + 60000;
				RS_Tell( i, "nomod", RS_VERSION, NULL, NULL );
			}
		}
		// ausente
		if ( rsParams.rs_idleSpec > 0 && !RS_AdmIsHost( i ) && level.clients[i].sess.sessionTeam != TEAM_SPECTATOR && !level.intermissiontime
			&& level.time - m->activeAt > rsParams.rs_idleSpec * 60000 ) {
			char name[MAX_NETNAME];

			Q_strncpyz( name, RS_AdmName( i ), sizeof( name ) );
			RS_AdmEndDuel( i );
			SetTeam( ent, "spectator" );
			m->activeAt = level.time;
			RS_AdmAll( "idle", name, va( "%d", rsParams.rs_idleSpec * 60 ), NULL, NULL );
		}
	}
	// reinício diário: só vazio, e só de quem está aberto há mais de uma hora (senão fecharia de novo ao voltar)
	if ( dedicated.integer && !people && rsParams.rs_restartHour >= 0 && trap->Milliseconds() > 3600 * 1000 ) {
		qtime_t	now;

		for ( i = 0; i < level.maxclients; i++ )
			if ( level.clients[i].pers.connected == CON_CONNECTING && !RS_AdmIsBot( &g_entities[i] ) )
				return;
		trap->RealTime( &now );
		if ( now.tm_hour == rsParams.rs_restartHour ) {
			RS_AdmLog( "reinicio diario" );
			rsParams.rs_restartHour = -1;
			trap->SendConsoleCommand( EXEC_APPEND, "quit\n" );
		}
	}
}

void RS_AdminInit( void ) {
	memset( rsMem, 0, sizeof( rsMem ) );
	RS_AdmLoadAccounts();
	RS_AdmLoadPenalties();
	RS_AdmLoadReports();
	RS_AdmOwnerCode( qfalse );
}
