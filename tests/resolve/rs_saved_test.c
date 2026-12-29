/* RESOLVE 1.3.2: o que fica salvo na configuração (codemp/game/rs_saved.h), com um motor de mentira que
   salva como o de verdade: ARCHIVE vai para o arquivo, menos o NODEFAULT que é igual ao padrão. */
#include "qcommon/q_shared.h"
#include "game/g_public.h"
#include <stdio.h>

static gameImport_t imp; gameImport_t *trap = &imp;
#define RS_BUILD "abc1234"
#define RS_VERSION "x"
#define RS_NET_VERSION "x"
#define RS_WIRE 0
#include "game/rs_saved.h"

static int checks, fails;
#define CHECK( c, ... ) do { checks++; if ( !( c ) ) { fails++; printf( "FALHOU (linha %d): ", __LINE__ ); printf( __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

typedef struct { char name[32], v[1000], def[64]; uint32_t flags; qboolean used, reg; } cv_t;
static cv_t cv[300];
static cv_t *find( const char *n, qboolean make ) {
	int i;
	for ( i = 0; i < 300 && cv[i].used; i++ ) if ( !strcmp( cv[i].name, n ) ) return &cv[i];
	if ( !make ) return NULL;
	memset( &cv[i], 0, sizeof( cv[i] ) ); cv[i].used = qtrue; Q_strncpyz( cv[i].name, n, 32 ); return &cv[i];
}
static const char *val( const char *n ) { cv_t *c = find( n, qfalse ); return c ? c->v : ""; }
static void F_Set( const char *n, const char *v ) { Q_strncpyz( find( n, qtrue )->v, v, 1000 ); }
static void F_Get( const char *n, char *b, int l ) { Q_strncpyz( b, val( n ), l ); }
static void F_Reg( vmCvar_t *vm, const char *n, const char *d, uint32_t f ) {
	cv_t *c = find( n, qfalse );
	if ( !c ) { c = find( n, qtrue ); Q_strncpyz( c->v, d, 1000 ); }
	Q_strncpyz( c->def, d, 64 ); c->flags |= f; c->reg = qtrue;
	Q_strncpyz( vm->string, c->v, sizeof( vm->string ) ); vm->integer = atoi( c->v );
}
static char cfg[60000], out[2000], file[64];
static void F_Print( const char *f, ... ) { va_list a; va_start( a, f ); vsnprintf( out, sizeof( out ), f, a ); va_end( a ); }
static int F_Open( const char *p, fileHandle_t *f, fsMode_t m ) { (void)p; (void)m; *f = file[0] ? 1 : 0; return file[0] ? (int)strlen( file ) : -1; }
static int F_Read( void *b, int l, fileHandle_t f ) { (void)f; memcpy( b, file, l ); return l; }
static void F_Close( fileHandle_t f ) { (void)f; }

/* fecha o jogo: escreve a configuração; abre: "seta" de cada linha */
static int quit( void ) {
	int i, n = 0; cfg[0] = 0;
	for ( i = 0; i < 300 && cv[i].used; i++ ) {
		if ( !( cv[i].flags & CVAR_ARCHIVE ) || ( ( cv[i].flags & CVAR_NODEFAULT ) && !strcmp( cv[i].v, cv[i].def ) ) ) continue;
		CHECK( strlen( cv[i].name ) + strlen( cv[i].v ) + 10 <= 1024, "o motor não salvaria %s", cv[i].name );
		Q_strcat( cfg, sizeof( cfg ), va( "%s=%s\n", cv[i].name, cv[i].v ) ); n++;
	}
	return n;
}
static void start( void ) {
	char *s = cfg; memset( cv, 0, sizeof( cv ) );
	while ( *s ) { char *e = strchr( s, '\n' ), *q = strchr( s, '=' ); *e = 0; *q = 0; F_Set( s, q + 1 ); find( s, qfalse )->flags = CVAR_ARCHIVE; s = e + 1; }
}

static const rsSavedCvar_t rules[] = {
	#define RS_CVAR( name, defVal, flags, desc ) { #name, defVal, flags },
		#include "game/rs_cvars.h"
	#undef RS_CVAR
	{ NULL, NULL, 0 }
};
static const rsSavedCvar_t options[] = {
	#define RS_CVAR( name, defVal, flags, desc ) { #name, defVal, flags },
		#include "cgame/rs_cg_cvars.h"
	#undef RS_CVAR
	{ NULL, NULL, 0 }
};
static const rsOldDefault_t oldRules[] = {
	#define RS_OLD_RULE( name, defVal ) { name, defVal },
		#include "game/rs_old_defaults.h"
	#undef RS_OLD_RULE
	{ NULL, NULL }
};
static const rsOldDefault_t oldOptions[] = {
	#define RS_OLD_OPTION( name, defVal ) { name, defVal },
		#include "game/rs_old_defaults.h"
	#undef RS_OLD_OPTION
	{ NULL, NULL }
};
static rsSavedCvar_t next[300];	/* as regras de uma versão futura */

static void menu( const rsSavedCvar_t *list ) { vmCvar_t c; for ( ; list->name; list++ ) if ( list->flags & CVAR_ARCHIVE ) F_Reg( &c, list->name, list->def, list->flags ); RS_RegisterMine(); }

int main( void ) {
	int i, n, archived = 0;
	imp.Cvar_Set = F_Set; imp.Cvar_VariableStringBuffer = F_Get; imp.Cvar_Register = F_Reg; imp.Print = F_Print;
	imp.FS_Open = F_Open; imp.FS_Read = F_Read; imp.FS_Close = F_Close;

	/* a foto dos padrões de quando se parou de salvar tudo: toda regra e opção salva daquela época está lá */
	CHECK( ARRAY_LEN( oldRules ) >= 129 && ARRAY_LEN( oldOptions ) >= 75, "foto dos padrões incompleta (%d, %d)", (int)ARRAY_LEN( oldRules ), (int)ARRAY_LEN( oldOptions ) );
	for ( i = 0; rules[i].name; i++ ) {
		next[i] = rules[i];
		if ( !( rules[i].flags & CVAR_ARCHIVE ) ) continue;
		archived++;
		CHECK( rules[i].flags & CVAR_NODEFAULT, "%s seria salva mesmo igual ao padrão", rules[i].name );
	}
	for ( i = 0; next[i].name; i++ ) if ( !strcmp( next[i].name, "rs_breakDecay" ) ) next[i].def = "20"; else if ( !strcmp( next[i].name, "rs_breakTime" ) ) next[i].def = "1800";

	/* 1. instalação nova: nada salvo; muda uma regra: só ela é salva */
	start(); menu( rules ); CHECK( quit() == 0, "instalação nova salva: %s", cfg );
	start(); menu( rules ); F_Set( "rs_breakTime", "2000" ); RS_RememberRules( rules ); quit();
	CHECK( !strcmp( cfg, "rs_breakTime=2000\nrs_mine1=rs_breakTime 2000;\n" ), "só a escolha é salva: %s", cfg );

	/* 2. versão futura com padrões novos: o que ela não escolheu acompanha, a escolha fica, sem nenhuma tabela */
	start(); menu( next ); CHECK( !strcmp( val( "rs_breakDecay" ), "20" ) && !strcmp( val( "rs_breakTime" ), "2000" ), "padrão novo %s, escolha %s", val( "rs_breakDecay" ), val( "rs_breakTime" ) );

	/* 3. configuração de antes, com tudo salvo, aberta direto numa versão futura */
	cfg[0] = 0; for ( i = 0; oldRules[i].name; i++ ) Q_strcat( cfg, sizeof( cfg ), va( "%s=%s\n", oldRules[i].name, !strcmp( oldRules[i].name, "rs_pbWindow" ) ? "200" : oldRules[i].def ) );
	start(); menu( next ); n = RS_DropOldDefaults( next, oldRules );
	CHECK( n == 5 /* e, na 1.3.3, rs_blockPoorDamage de 50 para 25, rs_heavyPoorDamage de 25 para 12.5 e rs_postureDecay de 3 para 5 */ && !strcmp( val( "rs_heavyPoorDamage" ), "12.5" ) && !strcmp( val( "rs_blockPoorDamage" ), "25" ) && !strcmp( val( "rs_breakDecay" ), "20" ) && !strcmp( val( "rs_breakTime" ), "1800" ) && !strcmp( val( "rs_pbWindow" ), "200" ), "antiga para futura: %d, %s, %s, %s", n, val( "rs_breakDecay" ), val( "rs_breakTime" ), val( "rs_pbWindow" ) );
	RS_RememberRules( next ); quit(); CHECK( !strcmp( cfg, "rs_pbWindow=200\nrs_mine1=rs_pbWindow 200;\n" ), "e fica salvo só o escolhido: %s", cfg );

	/* 4. o mesmo número escrito de outro jeito não é escolha */
	start(); menu( rules ); F_Set( "rs_breakTime", "1500.000000" ); F_Set( "rs_postureDecay", "3.5" ); RS_DropOldDefaults( rules, NULL );
	CHECK( !strcmp( val( "rs_breakTime" ), "1500" ) && !strcmp( val( "rs_postureDecay" ), "3.5" ), "%s e %s", val( "rs_breakTime" ), val( "rs_postureDecay" ) );

	/* 5. servidor de outra pessoa: o motor grava as regras dela, salva, o jogo cai; ao voltar, as nossas */
	cfg[0] = 0; start(); menu( rules ); F_Set( "rs_breakTime", "2000" ); F_Set( "rs_feintLimit", "90" ); RS_RememberRules( rules );
	F_Set( "rs_mineAway", "1" ); for ( i = 0; rules[i].name; i++ ) if ( rules[i].flags & CVAR_ARCHIVE ) F_Set( rules[i].name, "777" );
	quit(); start(); menu( rules ); CHECK( RS_MineAway(), "a ida fica marcada" ); RS_RestoreRules( rules );
	for ( i = 0; rules[i].name; i++ ) if ( rules[i].flags & CVAR_ARCHIVE ) {
		const char *want = !strcmp( rules[i].name, "rs_breakTime" ) ? "2000" : !strcmp( rules[i].name, "rs_feintLimit" ) ? "90" : rules[i].def;
		CHECK( !strcmp( val( rules[i].name ), want ), "%s voltou como %s", rules[i].name, val( rules[i].name ) );
	}
	CHECK( !RS_MineAway(), "de volta" );

	/* 6. muita coisa mudada cabe nos três pedaços */
	for ( i = n = 0; rules[i].name && n < 90; i++ ) if ( rules[i].flags & CVAR_ARCHIVE ) { F_Set( rules[i].name, va( "%d", 1000 + i ) ); n++; }
	RS_RememberRules( rules ); quit(); for ( i = 0; rules[i].name; i++ ) if ( rules[i].flags & CVAR_ARCHIVE ) F_Set( rules[i].name, "5" );
	RS_RestoreRules( rules ); for ( i = n = 0; rules[i].name && n < 90; i++ ) if ( rules[i].flags & CVAR_ARCHIVE ) { n++; CHECK( atoi( val( rules[i].name ) ) == 1000 + i, "%s perdida: %s", rules[i].name, val( rules[i].name ) ); }

	/* 7. arquivos de pacotes diferentes */
	F_Set( "ui_rsMixed", "0" ); strcpy( file, "abc1234" ); CHECK( !RS_MixedFiles( "ui" ) && !strcmp( val( "ui_rsMixed" ), "0" ), "mesmo pacote" );
	strcpy( file, "abc1235" ); CHECK( RS_MixedFiles( "ui" ) && !strcmp( val( "ui_rsMixed" ), "1" ) && strstr( out, "abc1235" ), "pk3 de outro: %s", out );
	file[0] = 0; CHECK( RS_MixedFiles( "ui" ) && strstr( out, "antigo" ), "pk3 antigo: %s", out );

	(void)options;
	printf( "%d verificações, %d falhas (%d regras)\n", checks, fails, archived );
	return fails ? 1 : 0;
}
