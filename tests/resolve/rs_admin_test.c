/* RESOLVE 1.3.4: administração do servidor (codemp/game/rs_admin.c), com um motor de mentira. O arquivo entra
   inteiro aqui para as contas de dentro dele serem testadas também. Uso: rs_admin_test <pasta temporária> */
#define RS_ADMIN_TEST
#include "game/rs_admin.c"

level_locals_t	level;
gentity_t		g_entities[MAX_GENTITIES];
vmCvar_t		dedicated, rs_lang, rs_welcome, g_allowVote;
static int stopped;
void StopFollowing( gentity_t *e ) { e->client->sess.spectatorState = SPECTATOR_FREE; stopped++; }
void RS_GrappleDrop( gentity_t *e ) { (void)e; }
qboolean RS_DuelCancelled( gentity_t *a, gentity_t *b ) { (void)a; (void)b; return qfalse; }
qboolean RS_AdminDim( gentity_t *e, int d ) { (void)e; (void)d; return qtrue; }
void G_AddEvent( gentity_t *e, int a, int b ) { (void)e; (void)a; (void)b; }
void G_RsAddBots( int n, int s ) { (void)n; (void)s; }
static void QDECL F_ComPrint( const char *f, ... ) { (void)f; }
static NORETURN void QDECL F_ComError( int c, const char *f, ... ) { (void)c; printf( "FALHOU: Com_Error %s\n", f ); exit( 1 ); }
void (*Com_Printf)( const char *msg, ... ) = F_ComPrint;
NORETURN_PTR void (*Com_Error)( int level, const char *error, ... ) = F_ComError;
static gameImport_t	imp; gameImport_t *trap = &imp;
static gclient_t	clients[MAX_CLIENTS];

static int checks, fails;
#define CHECK( c, ... ) do { checks++; if ( !( c ) ) { fails++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

static char	dir[512], info[MAX_CLIENTS][512], out[MAX_CLIENTS + 1][40000], cmds[4000], argvs[8][300];
static int	argn, maps;
static struct { char n[40], v[300]; } cvs[400];
static char *cvOf( const char *n ) { int i; for ( i = 0; i < 399 && cvs[i].n[0]; i++ ) if ( !Q_stricmp( n, cvs[i].n ) ) return cvs[i].v; Q_strncpyz( cvs[i].n, n, 40 ); return cvs[i].v; }
static void F_Get( const char *n, char *b, int l ) { Q_strncpyz( b, cvOf( n ), l ); }
qboolean RS_RuleAt( int i, const char **name, const char **def, const char **value, int *flags ) {
	static const struct { const char *n, *d; int f; } r[] = {
		#define RS_CVAR( name, defVal, flags, desc ) { #name, defVal, RS_FLAGS( flags ) },
			#include "game/rs_cvars.h"
		#undef RS_CVAR
	};
	if ( i < 0 || i >= (int)ARRAY_LEN( r ) ) return qfalse;
	*name = r[i].n; *def = r[i].d; *value = cvOf( r[i].n ); if ( !( *value )[0] ) *value = r[i].d; if ( flags ) *flags = r[i].f;
	return qtrue;
}
static void F_Set( const char *n, const char *v ) { Q_strncpyz( cvOf( n ), v, 300 ); }
static void F_Reg( vmCvar_t *c, const char *n, const char *d, uint32_t f ) { char *v = cvOf( n ); (void)f; if ( !v[0] ) Q_strncpyz( v, d, 300 ); if ( c ) { Q_strncpyz( c->string, v, sizeof( c->string ) ); c->integer = atoi( v ); } }
static int F_Argc( void ) { return argn; }
static void F_Argv( int i, char *b, int l ) { Q_strncpyz( b, i < argn ? argvs[i] : "", l ); }
static void F_User( int n, char *b, int l ) { Q_strncpyz( b, info[n], l ); }
static void QDECL F_Print( const char *f, ... ) { char t[4096]; va_list a; va_start( a, f ); Q_vsnprintf( t, sizeof( t ), f, a ); va_end( a ); Q_strcat( out[MAX_CLIENTS], sizeof( out[0] ), t ); }
static void F_Send( int n, const char *t ) { CHECK( strlen( t ) < 1022, "comando longo demais" ); if ( n >= 0 ) { Q_strcat( out[n], sizeof( out[0] ), t ); Q_strcat( out[n], sizeof( out[0] ), "\n" ); } }
static void F_Cmd( int w, const char *t ) { (void)w; Q_strcat( cmds, sizeof( cmds ), t ); }
static void F_Drop( int n, const char *why ) { (void)why; clients[n].pers.connected = CON_DISCONNECTED; }
static int F_Open( const char *p, fileHandle_t *f, fsMode_t m ) { (void)m; if ( f ) *f = 0; maps++; return !strcmp( p, "maps/nao.bsp" ) ? -1 : 100; }
static void F_Close( fileHandle_t f ) { (void)f; }
static int F_Ms( void ) { return 5000; }
static void F_T0( void **t ) { *t = NULL; }
static int F_T1( void *t ) { (void)t; return 7; }
void SetTeam( gentity_t *e, char *s ) { e->client->sess.sessionTeam = !strcmp( s, "spectator" ) ? TEAM_SPECTATOR : TEAM_FREE; }
char *ConcatArgs( int s ) { static char b[1024]; b[0] = 0; for ( ; s < argn; s++ ) { Q_strcat( b, sizeof( b ), argvs[s] ); if ( s + 1 < argn ) Q_strcat( b, sizeof( b ), " " ); } return b; }

static void args( const char *line ) { char t[1000], *p; argn = 0; Q_strncpyz( t, line, sizeof( t ) ); for ( p = strtok( t, " " ); p && argn < 8; p = strtok( NULL, " " ) ) Q_strncpyz( argvs[argn++], p, 300 ); }
static void quiet( void ) { memset( out, 0, sizeof( out ) ); cmds[0] = 0; }
static void person( int n, const char *name, const char *guid, const char *ip ) {
	const char *why;
	gentity_t *e = &g_entities[n];
	memset( &clients[n], 0, sizeof( clients[n] ) );
	e->inuse = qtrue; e->client = &clients[n]; e->s.number = n; e->health = 100;
	Com_sprintf( info[n], sizeof( info[n] ), "\\name\\%s\\rs_client\\%s\\ip\\%s", name, RS_NET_VERSION, ip );
	Q_strncpyz( clients[n].pers.guid, guid, sizeof( clients[n].pers.guid ) );
	why = RS_AdminConnect( n, qtrue, qfalse, guid, ip );
	clients[n].pers.connected = why ? CON_DISCONNECTED : CON_CONNECTED;
	Q_strncpyz( clients[n].pers.netname, name, sizeof( clients[n].pers.netname ) );
	Q_strncpyz( clients[n].sess.IP, ip, sizeof( clients[n].sess.IP ) );
	if ( !why ) RS_AdminBegin( e );
}
/* rs_admin <linha>, por n (-1 = janela do servidor) */
static void adm( int n, const char *line ) { quiet(); args( va( "rs_admin %s", line ) ); if ( n < 0 ) Svcmd_RsAdmin_f(); else Cmd_RsAdmin_f( &g_entities[n] ); }
static void auth( int n, const char *line ) { quiet(); args( va( "rs_auth %s", line ) ); Cmd_RsAuth_f( &g_entities[n] ); }
/* o que o cliente faz (cg_resolve_admin.c) */
static void login( int n, const char *acc, const char *pass ) {
	char salt[64] = "", nonce[64] = "", key[RS_SHA_HEX], stored[RS_SHA_HEX], proof[RS_SHA_HEX];
	auth( n, va( "hello %s", acc ) );
	sscanf( strstr( out[n], "rsa salt" ) ? strstr( out[n], "rsa salt" ) : "", "rsa salt %63s %63s", salt, nonce );
	RS_PassKey( salt, pass, key ); RS_KeyStored( key, stored ); RS_KeyMask( key, stored, nonce, proof );
	CHECK( !strstr( proof, key ), "a chave não viaja" );
	auth( n, va( "proof %s", proof ) );
}
static void useCode( int n, const char *code, const char *acc, const char *pass ) {
	char salt[64] = "", key[RS_SHA_HEX], stored[RS_SHA_HEX];
	auth( n, va( "code %s %s", code, acc ) );
	if ( !strstr( out[n], "rsa newsalt" ) ) return;
	sscanf( strstr( out[n], "rsa newsalt" ), "rsa newsalt %63s", salt );
	RS_PassKey( salt, pass, key ); RS_KeyStored( key, stored );
	auth( n, va( "set %s", stored ) );
}
static void codeFrom( const char *text, char *code ) {	/* AAAA-AAAA no meio do que chegou */
	const char *p; code[0] = 0;
	for ( p = text; *p; p++ ) if ( p > text + 3 && *p == '-' && p[1] ) {
		int i, ok = 1; for ( i = -4; i <= 4; i++ ) if ( i && !isupper( (unsigned char)p[i] ) && !isdigit( (unsigned char)p[i] ) ) ok = 0;
		if ( ok ) { Q_strncpyz( code, p - 4, 10 ); return; }
	}
}
static void rotation( const char *t ) { FILE *f = RS_AdmWrite( "rs_rotation.txt" ); fputs( t, f ); RS_AdmCommit( f, "rs_rotation.txt" ); }

#define G1 "11111111111111111111111111111111"
#define G2 "22222222222222222222222222222222"
#define G3 "33333333333333333333333333333333"
#define G4 "44444444444444444444444444444444"

int main( int argc, char **argv ) {
	char hex[RS_SHA_HEX], code[16], codeB[16], first[16];
	int i, k;

	Q_strncpyz( dir, argc > 1 ? argv[1] : "/tmp", sizeof( dir ) );
	imp.Cvar_VariableStringBuffer = F_Get; imp.Cvar_Set = F_Set; imp.Cvar_Register = F_Reg; imp.Argc = F_Argc; imp.Argv = F_Argv; imp.GetUserinfo = F_User;
	imp.Print = F_Print; imp.SendServerCommand = F_Send; imp.SendConsoleCommand = F_Cmd; imp.DropClient = F_Drop; imp.FS_Open = F_Open; imp.FS_Close = F_Close; imp.Milliseconds = F_Ms; imp.PrecisionTimerStart = F_T0; imp.PrecisionTimerEnd = F_T1;
	F_Set( "fs_homepath", dir ); F_Set( "fs_game", "resolve" ); F_Set( "mapname", "mp/ffa3" );
	RS_ParamsDefault( &rsParams );
	level.clients = clients; level.maxclients = 16; level.time = 100000; dedicated.integer = 2; Q_strncpyz( rs_lang.string, "pt", 4 );

	/* SHA-256: o exemplo do padrão (FIPS 180-2) */
	{ rsSha_t s; byte d[RS_SHA_BYTES]; RS_ShaInit( &s ); RS_ShaAdd( &s, "abc", 3 ); RS_ShaDone( &s, d ); RS_ShaHex( d, RS_SHA_BYTES, hex ); }
	CHECK( !strcmp( hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" ), "SHA-256 de abc: %s", hex );

	/* tempo */
	{ static const struct { const char *s; int v; } t[] = { { "30s", 30 }, { "10", 600 }, { "10m", 600 }, { "2h", 7200 }, { "7d", 604800 }, { "0", 0 }, { "perm", 0 }, { "", -1 }, { "xingou", -1 }, { "-5m", -1 }, { "5x", -1 }, { "99999d", 315360000 } };
	  for ( i = 0; i < (int)ARRAY_LEN( t ); i++ ) CHECK( RS_AdmParseTime( t[i].s ) == t[i].v, "tempo %s: %d", t[i].s, RS_AdmParseTime( t[i].s ) ); }

	/* primeiro dono: o código da janela vale uma vez só */
	RS_AdminInit();
	codeFrom( out[MAX_CLIENTS], first ); CHECK( first[0], "servidor sem dono mostra um código: %s", out[MAX_CLIENTS] );
	person( 0, "Bruno", G1, "1.2.3.4:29070" ); person( 1, "Ana", G2, "1.2.3.5:29070" ); person( 2, "Chato", G3, "1.2.3.6:29070" ); person( 3, "Chatinho", G4, "1.2.3.7:29070" );
	useCode( 1, "AAAA-BBBB", "Ana", "x" ); CHECK( !rsAccN && RS_AdmLevelOf( 1 ) == RS_LV_NONE, "código errado não cria conta" );
	useCode( 0, first, "Bruno", "senha forte" ); CHECK( rsAccN == 1 && RS_AdmLevelOf( 0 ) == RS_LV_OWNER, "o código do dono cria a conta de dono" );
	CHECK( !strstr( rsAcc[0].key, "senha" ) && strlen( rsAcc[0].key ) == 64, "a senha não fica guardada" );
	useCode( 1, first, "Ana", "x" ); CHECK( rsAccN == 1 && RS_AdmLevelOf( 1 ) == RS_LV_NONE, "o código do dono não serve de novo" );

	/* convites, níveis e quem pode o quê */
	adm( 0, "code admin" ); codeFrom( out[0], code ); CHECK( code[0], "código de admin: %s", out[0] );
	useCode( 1, code, "Bruno", "x" ); CHECK( rsAccN == 1, "nome de conta que já existe" );
	useCode( 1, code, "Ana", "segredo" ); CHECK( rsAccN == 2 && RS_AdmLevelOf( 1 ) == RS_LV_ADMIN, "convite de admin" );
	useCode( 2, code, "Chato", "x" ); CHECK( rsAccN == 2 && RS_AdmLevelOf( 2 ) == RS_LV_NONE, "convite vale uma vez" );
	for ( k = 0; k < 3; k++ ) {	/* cada ação, pedida por quem está um nível abaixo do que ela exige */
		for ( i = 0; i < (int)ARRAY_LEN( rsActs ); i++ ) {
			if ( rsActs[i].level <= k || rsActs[i].level == RS_LV_NONE ) continue;
			rsMem[2].level = k; adm( 2, va( "%s 3 1d x y", rsActs[i].name ) );
			CHECK( strstr( out[2], rsActs[i].level == RS_LV_OWNER ? "onlyowner" : "nolevel" ) && !cmds[0], "%s com nível %d: %s %s", rsActs[i].name, k, out[2], cmds );
		}
	}
	rsMem[2].level = 0;
	CHECK( !rsPunN && rsAccN == 2, "nada mudou" );
	adm( 1, "kick Bruno" ); CHECK( strstr( out[1], "higher" ) && clients[0].pers.connected == CON_CONNECTED, "admin não mexe com dono" );
	adm( 0, "kick cha" ); CHECK( strstr( out[0], "many" ), "dois com esse pedaço de nome" );
	adm( 0, "level Ana mod" ); CHECK( RS_AdmLevelOf( 1 ) == RS_LV_MOD && RS_AdmFind( "ana" )->level == RS_LV_MOD, "o dono muda o nível, e vale na hora" );
	adm( 0, "level Bruno mod" ); CHECK( RS_AdmLevelOf( 0 ) == RS_LV_OWNER, "o último dono não se rebaixa" );
	adm( 0, "remove Bruno" ); CHECK( RS_AdmFind( "Bruno" ) != NULL, "nem se remove" );
	CHECK( RS_AdminRulesAccess( 0 ) == 2 && RS_AdminRulesAccess( 2 ) == 0 && RS_AdminRulesAccess( -1 ) == 2, "regras: o dono edita, o jogador não vê" );
	CHECK( RS_AdminRulesAccess( 1 ) <= 1, "quem não é dono não edita" );
	rsParams.rs_infoPublic = 1; CHECK( RS_AdminRulesAccess( 2 ) == 1, "à mostra: o jogador vê, sem editar" ); rsParams.rs_infoPublic = 0;

	/* entrar, sair, errar */
	auth( 1, "out" ); CHECK( RS_AdmLevelOf( 1 ) == RS_LV_NONE, "saiu da conta" );
	login( 1, "ana", "errada" ); CHECK( RS_AdmLevelOf( 1 ) == RS_LV_NONE && strstr( out[1], "rsa bad" ), "senha errada" );
	login( 1, "ana", "segredo" ); CHECK( RS_AdmLevelOf( 1 ) == RS_LV_MOD, "senha certa" );
	auth( 1, va( "proof %s", hex ) ); CHECK( !strstr( out[1], "\"in\"" ), "a prova não vale duas vezes" );
	auth( 2, "hello ninguem" ); CHECK( strstr( out[2], "rsa salt" ) != NULL, "conta que não existe responde igual" );
	for ( i = 0; i < 6; i++ ) login( 3, "Bruno", "chute" );
	login( 3, "Bruno", "senha forte" ); CHECK( RS_AdmLevelOf( 3 ) == RS_LV_NONE, "muitos erros: espera, mesmo com a senha certa" );

	/* tudo volta do arquivo */
	memset( rsAcc, 0, sizeof( rsAcc ) ); rsAccN = 0; RS_AdmLoadAccounts();
	CHECK( rsAccN == 2 && RS_AdmFind( "Bruno" ) && RS_AdmFind( "Bruno" )->level == RS_LV_OWNER && RS_AdmFind( "Ana" )->level == RS_LV_MOD, "contas do arquivo" );
	login( 0, "Bruno", "senha forte" ); CHECK( RS_AdmLevelOf( 0 ) == RS_LV_OWNER, "entra depois de reabrir" );
	adm( 0, "reset Ana" ); codeFrom( out[0], codeB ); useCode( 1, codeB, "", "nova" ); login( 1, "Ana", "segredo" ); CHECK( strstr( out[1], "rsa bad" ) != NULL, "senha trocada: a antiga não entra" );
	login( 1, "Ana", "nova" ); CHECK( RS_AdmLevelOf( 1 ) == RS_LV_MOD, "a nova entra" );

	/* punições */
	adm( 1, "noduel 2 1d lamer" ); CHECK( !RS_AdminMayDuel( &g_entities[2], &g_entities[3] ) && !RS_AdminMayDuel( &g_entities[3], &g_entities[2] ), "sem duelos: nem desafia nem é desafiado" );
	CHECK( RS_AdminMayDuel( &g_entities[0], &g_entities[3] ), "os outros duelam" );
	adm( 1, "duelok 2" ); CHECK( RS_AdminMayDuel( &g_entities[2], &g_entities[3] ), "pode de novo" );
	adm( 1, "mute 2 10m" ); CHECK( !RS_AdminMaySay( &g_entities[2], "oi" ) && RS_AdminMaySay( &g_entities[3], "oi" ), "silenciado" );
	person( 2, "OutroNome", G3, "9.9.9.9:1" ); CHECK( !RS_AdminMaySay( &g_entities[2], "oi" ), "sair, trocar de nome e voltar não tira o silêncio" );
	adm( 1, "unmute 2" ); CHECK( RS_AdminMaySay( &g_entities[2], "oi" ), "fala de novo" );
	adm( 1, "freeze 2 1m" ); CHECK( RS_AdminFrozen( &g_entities[2] ), "congelado" ); adm( 1, "unfreeze 2" ); CHECK( !RS_AdminFrozen( &g_entities[2] ), "solto" );
	adm( 0, "ban 2 1h trapaca" ); CHECK( clients[2].pers.connected == CON_DISCONNECTED, "banido sai" );
	CHECK( RS_AdminConnect( 2, qtrue, qfalse, G3, "8.8.8.8:1" ) != NULL, "volta com outro IP: recusado" );
	CHECK( RS_AdminConnect( 2, qtrue, qfalse, "55555555555555555555555555555555", "9.9.9.9:77" ) != NULL, "volta com outra instalação, mesmo IP: recusado" );
	CHECK( RS_AdminConnect( 2, qtrue, qfalse, "55555555555555555555555555555555", "7.7.7.7:77" ) == NULL, "outra pessoa entra" );
	rsPun[0].ipUntil = RS_Now() - 1; CHECK( RS_AdminConnect( 2, qtrue, qfalse, "55555555555555555555555555555555", "9.9.9.9:77" ) == NULL, "passadas as horas do IP, só o identificador conta" );
	rsPunN = 0; RS_AdmLoadPenalties(); CHECK( rsPunN == 1 && RS_AdminConnect( 2, qtrue, qfalse, G3, "8.8.8.8:1" ) != NULL, "o banimento volta do arquivo" );
	rsPun[0].until = RS_Now() - 1; CHECK( RS_AdminConnect( 2, qtrue, qfalse, G3, "8.8.8.8:1" ) == NULL, "venceu: entra" );
	rsPunN = 0;

	/* antispam: 5 em 8 s; quem administra não tem limite */
	level.time += 60000;
	for ( i = 0; i < 5; i++ ) CHECK( RS_AdminMaySay( &g_entities[3], va( "frase %d", i ) ), "frase %d passa", i );
	CHECK( !RS_AdminMaySay( &g_entities[3], "frase 6" ), "a sexta não" ); level.time += 5000; CHECK( !RS_AdminMaySay( &g_entities[3], "a" ), "ainda na espera" );
	level.time += 6000; CHECK( RS_AdminMaySay( &g_entities[3], "b" ), "passou a espera" );
	for ( i = 0; i < 12; i++ ) CHECK( RS_AdminMaySay( &g_entities[0], "aviso" ), "dono fala à vontade" );

	/* fila do cgame: confirma sempre, roda uma vez só */
	quiet(); args( "rsq 77 rs_admin mute 3 10m x" ); Cmd_RsQueue_f( &g_entities[1] );
	CHECK( strstr( out[1], "rsa ok 77" ) && !RS_AdminMaySay( &g_entities[3], "oi" ) && !strcmp( rsMem[3].reason[RS_PUN_MUTE], "x" ), "pela fila: %s", out[1] );
	adm( 1, "unmute 3" ); quiet(); args( "rsq 77 rs_admin mute 3 10m x" ); Cmd_RsQueue_f( &g_entities[1] );
	CHECK( strstr( out[1], "rsa ok 77" ) && !rsMem[3].until[RS_PUN_MUTE], "repetido: confirma e não roda" );
	quiet(); args( "rsq 78 say oi" ); Cmd_RsQueue_f( &g_entities[1] ); CHECK( !strstr( out[0], "oi" ) && !rsArg0, "a fila é só para os comandos de administração" );
	quiet(); args( "rsq 79 rs_admin kick Bruno" ); Cmd_RsQueue_f( &g_entities[3] ); CHECK( strstr( out[3], "nolevel" ) != NULL, "pela fila, os mesmos níveis" );

	/* bloquear alguém só para si */
	quiet(); args( "rs_ignore 3" ); Cmd_RsIgnore_f( &g_entities[0] );
	CHECK( !RS_AdminHears( &g_entities[0], &g_entities[3] ) && RS_AdminHears( &g_entities[1], &g_entities[3] ), "bloqueado só para um" );

	/* invencível e invisível: só de admin para cima; quem administra vê, os outros nem recebem */
	level.maxclients = 4; rsMem[1].level = RS_LV_MOD; rsMem[2].level = 0; rsMem[3].level = 0; clients[2].pers.connected = CON_CONNECTED;
	adm( 1, "vanish" ); CHECK( strstr( out[1], "nolevel" ) && !RS_AdminVanished( 1 ), "moderador não fica invisível" );
	adm( 0, "god" ); CHECK( RS_AdminGod( &g_entities[0] ) && strstr( out[0], "rsa state 16 0" ), "invencível: %s", out[0] );
	clients[0].ps.duelInProgress = qtrue; CHECK( !RS_AdminGod( &g_entities[0] ), "no duelo, não" );
	adm( 0, "vanish" ); CHECK( !RS_AdminVanished( 0 ) && strstr( out[0], "novanish" ), "nem fica invisível no meio de um duelo" ); clients[0].ps.duelInProgress = qfalse;
	clients[3].sess.spectatorState = SPECTATOR_FOLLOW; clients[3].sess.spectatorClient = 0;
	adm( 0, "vanish" ); CHECK( RS_AdminVanished( 0 ) && stopped == 1 && strstr( out[0], "rsa state 48 1" ) && strstr( out[1], "rsa state 0 1" ) && strstr( out[2], "rsa state 0 0" ), "invisível: %s|%s|%s", out[0], out[1], out[2] );
	CHECK( RS_AdminHides( 0, &g_entities[2] ) && !RS_AdminHides( 0, &g_entities[1] ) && !RS_AdminHides( 0, &g_entities[0] ), "some para o jogador, não para o moderador" );
	g_entities[0].r.broadcastClients[0] = 0xf; RS_AdminVeil( &g_entities[0], 0 );
	CHECK( ( g_entities[0].r.svFlags & SVF_BROADCASTCLIENTS ) && g_entities[0].r.broadcastClients[0] == 0x3, "o motor só manda para ele e para o moderador (%x)", g_entities[0].r.broadcastClients[0] );
	CHECK( !RS_AdminMayDuel( &g_entities[0], &g_entities[2] ) && strstr( out[0], "vanishduel" ), "invisível não duela" );
	person( 3, "Novo", G4, "1.2.3.7:29070" ); CHECK( strstr( out[3], "rsa state 0 0" ) != NULL, "quem entra não fica sabendo" );
	RS_AdminInit(); memset( &rsMem[0], 0, sizeof( rsMem[0] ) ); RS_AdminBegin( &g_entities[0] ); CHECK( RS_AdminVanished( 0 ) && rsMem[0].god, "continua no mapa seguinte" );
	adm( 0, "god off" ); CHECK( !RS_AdminGod( &g_entities[0] ), "desliga" );
	auth( 0, "out" ); CHECK( !RS_AdminVanished( 0 ), "saiu da conta: volta a aparecer" ); RS_AdminVeil( &g_entities[0], 0 ); CHECK( !( g_entities[0].r.svFlags & SVF_BROADCASTCLIENTS ), "o motor manda a todos de novo" );
	login( 0, "Bruno", "senha forte" ); level.maxclients = 16;

	/* sem esta versão do Resolve: a antiga assiste, quem não tem sai */
	level.time += 60000; rsParams.rs_needMod = 2; RS_AdminFrame();
	person( 4, "Antigo", "66666666666666666666666666666666", "1.2.3.8:1" ); person( 5, "Puro", "77777777777777777777777777777777", "1.2.3.9:1" );
	Q_strncpyz( info[4], "\\name\\Antigo\\rs_styleMain\\0", sizeof( info[4] ) ); Q_strncpyz( info[5], "\\name\\Puro", sizeof( info[5] ) );
	CHECK( RS_AdminMayPlay( &g_entities[4] ) && !RS_AdminMayPlay( &g_entities[5] ), "nos primeiros segundos: quem não tem o mod não joga" );
	level.time += 12000; RS_AdminFrame();
	CHECK( clients[4].pers.connected == CON_CONNECTED && clients[4].sess.sessionTeam == TEAM_SPECTATOR && !RS_AdminMayPlay( &g_entities[4] ), "outra versão: assiste" );
	CHECK( clients[5].pers.connected == CON_DISCONNECTED, "sem o Resolve: não entra" );
	CHECK( clients[0].pers.connected == CON_CONNECTED && RS_AdminMayPlay( &g_entities[0] ), "a versão certa joga" );
	rsParams.rs_needMod = 3; level.time += 2000; RS_AdminFrame(); CHECK( clients[4].pers.connected == CON_DISCONNECTED, "3: nem a outra versão entra" ); rsParams.rs_needMod = 2;

	/* códigos: prazo dos ajustes, e outro quando quiser */
	rsParams.rs_codeDays = 0; adm( 0, "code mod" ); codeFrom( out[0], code ); CHECK( rsCodes[rsCodeN - 1].until == 0, "sem prazo" );
	person( 6, "Amigo", "88888888888888888888888888888888", "1.2.3.10:1" ); useCode( 6, code, "Amigo", "segredo" ); CHECK( RS_AdmLevelOf( 6 ) == RS_LV_MOD, "código sem prazo funciona" ); rsParams.rs_codeDays = 7;
	adm( 0, "code mod" ); codeFrom( out[0], code ); rsCodes[rsCodeN - 1].until = RS_Now() - 1; person( 7, "Tarde", "99999999999999999999999999999999", "1.2.3.11:1" ); useCode( 7, code, "Tarde", "segredo" ); CHECK( RS_AdmLevelOf( 7 ) == 0 && strstr( out[7], "badcode" ), "vencido" );
	adm( -1, "remove Bruno" ); quiet(); RS_AdmOwnerCode( qfalse ); codeFrom( out[MAX_CLIENTS], first ); CHECK( first[0], "sem dono: outro código na janela" );
	rsOwnerCode[0] = 0; F_Set( "rs_ownerCode", "" ); quiet(); RS_AdmOwnerCode( qfalse ); CHECK( strstr( out[MAX_CLIENTS], first ) != NULL, "reabrir o servidor não troca o código: %s", out[MAX_CLIENTS] );
	adm( -1, "code owner" ); codeFrom( out[MAX_CLIENTS], codeB ); CHECK( codeB[0] && strcmp( codeB, first ), "rs_admin code owner na janela gera outro (%s, %s)", first, codeB );
	useCode( 0, first, "Bruno", "senha forte" ); CHECK( !RS_AdmFind( "Bruno" ), "o antigo deixa de valer" ); useCode( 0, codeB, "Bruno", "senha forte" ); CHECK( RS_AdmLevelOf( 0 ) == RS_LV_OWNER, "o novo vale" );
	for ( i = 4; i < 8; i++ ) clients[i].pers.connected = CON_DISCONNECTED;

	/* rotação */
	rotation( "// comentario\nmp/ffa3 0-2\nnao\nmp/ffa5 3+   // grande\nmp/ctf1 ctf\nmp/duel1\n" );
	{ char map[64]; int gt = -9; level.gametype = GT_FFA; F_Set( "rs_rotationAt", "" ); F_Set( "rs_rotationMode", "" );
	  person( 2, "Chato", G3, "1.2.3.6:29070" );
	  CHECK( RS_AdmNextMap( map, sizeof( map ), &gt ) && !strcmp( map, "mp/ffa5" ) && gt == -1, "4 pessoas, depois de ffa3: %s %d", map, gt );
	  CHECK( RS_AdmNextMap( map, sizeof( map ), &gt ) && !strcmp( map, "mp/ctf1" ) && gt == GT_CTF, "ctf: %s %d", map, gt );
	  level.gametype = GT_CTF; CHECK( RS_AdmNextMap( map, sizeof( map ), &gt ) && !strcmp( map, "mp/duel1" ) && gt == GT_FFA, "linha sem modo volta ao do servidor: %s %d", map, gt );
	  level.gametype = GT_FFA; CHECK( RS_AdmNextMap( map, sizeof( map ), &gt ) && !strcmp( map, "mp/ffa5" ) && gt == -1, "dá a volta: %s %d", map, gt ); }
	rotation( "" ); { char map[64]; int gt; CHECK( !RS_AdmNextMap( map, sizeof( map ), &gt ), "lista vazia: fica com a do JKA" ); }

	/* nada do que o jogador escreve vira comando do servidor */
	adm( 0, "map mp/ffa3;quit" ); CHECK( !strstr( cmds, ";" ) || strstr( cmds, "\"mp/ffa3;quit\"" ), "mapa com ponto e vírgula: %s", cmds );
	adm( 0, "map a\"b" ); CHECK( !strstr( cmds, "a\"b" ), "mapa com aspas: %s", cmds );
	adm( 0, "set rs_welcome a\";quit" ); CHECK( !strstr( cmds, "quit" ), "boas-vindas: %s", cmds );
	CHECK( !strpbrk( cvOf( "rs_welcome" ), "\";" ), "boas-vindas limpas: %s", cvOf( "rs_welcome" ) );
	adm( 0, "set pbWindow 95" ); CHECK( !strcmp( cvOf( "rs_pbWindow" ), "95" ), "regra mudada pelo dono" );
	adm( 0, "set rs_pbWindow muito" ); CHECK( !strcmp( cvOf( "rs_pbWindow" ), "95" ), "valor que não é número" );
	adm( 0, "set rs_restartHour 3" ); CHECK( strcmp( cvOf( "rs_restartHour" ), "3" ), "o reinício diário é do script, não do jogo" );
	adm( 0, "set sv_cheats 1" ); CHECK( strcmp( cvOf( "sv_cheats" ), "1" ), "só regras do Resolve" );

	printf( "%d verificações, %d falhas\n", checks, fails );
	return fails ? 1 : 0;
}
