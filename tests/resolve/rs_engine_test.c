/* RESOLVE 1.1.0: tabelas do OpenJK e do EternalJK (oficial e JoF), menu (-DRS_TEST_UI) e cgame.
   Cada posição da tabela falsa é uma função que diz o próprio nome: assim dá para ver se o mod
   chamaria a certa. */
#include <stdio.h>
#ifdef RS_TEST_UI
#include "ui/ui_local.h"
#include "ui/ui_rs.h"
#define IMPORT uiImport_t
#define GAP	RS_JOF_ASYNC_TEST
#define RS_JOF_ASYNC_TEST 4
#else
#include "cgame/cg_local.h"
#include "cgame/cg_resolve.h"
#define IMPORT cgameImport_t
#endif
#define N ( sizeof( IMPORT ) / sizeof( void * ) )
#define SLOT( m ) ( offsetof( IMPORT, m ) / sizeof( void * ) )

static int checks, fails;
#define CHECK( c, ... ) do { checks++; if ( !( c ) ) { fails++; printf( "FALHOU: " __VA_ARGS__ ); printf( "\n" ); } } while ( 0 )

static char cvEngine[16], cvSize[16];
static void F_VarBuf( const char *n, char *b, int s ) { Q_strncpyz( b, !strcmp( n, RS_ENGINE_CVAR ) ? cvEngine : !strcmp( n, "cl_commandsize" ) ? cvSize : "", s ); }
static void F_Set( const char *n, const char *v ) { if ( !strcmp( n, RS_ENGINE_CVAR ) ) Q_strncpyz( cvEngine, v, sizeof( cvEngine ) ); }
static void F_Create( const char *n, const char *v, uint32_t f ) { (void)n; (void)v; (void)f; }
static int F_Catcher( void ) { return 7; }
static void F_Binding( int k, char *b, int l ) { (void)k; (void)l; *b = 0; }
static void F_Radial( qboolean *a, float *x, float *y ) { *a = qfalse; *x = *y = 0; }
static int F_StrLen( const char *t, const int f, const float s ) { (void)f; return (int)( strlen( t ) * 7 * s + 0.999f ); }
static float F_StrLenF( const char *t, const int f, const float s ) { (void)f; return strlen( t ) * 7 * s; }
static int curCmd, stockSize;
static qboolean F_UserCmd( int n, usercmd_t *c ) { (void)c; return n > curCmd - stockSize; }
void (*Com_Printf)( const char *msg, ... );
NORETURN_PTR void (*Com_Error)( int level, const char *error, ... );
#ifdef RS_TEST_UI
uiImport_t *trap;
#else
cgameImport_t *trap;
#endif

int main( void ) {
	void *mark[N], *eng[N + 40];
	IMPORT *t;
	size_t i;
	for ( i = 0; i < N; i++ ) mark[i] = (void *)( 0x1000 + i * 16 );	// marcas: nunca chamadas
	mark[SLOT( Cvar_VariableStringBuffer )] = (void *)F_VarBuf;
	mark[SLOT( Cvar_Set )] = (void *)F_Set;
	mark[SLOT( Key_GetCatcher )] = (void *)F_Catcher;
	mark[SLOT( R_Font_StrLenPixels )] = (void *)F_StrLen;
	mark[SLOT( ext.R_Font_StrLenPixels )] = (void *)F_StrLenF;
#ifdef RS_TEST_UI
	mark[SLOT( Cvar_Create )] = (void *)F_Create;
	mark[SLOT( Key_GetBindingBuf )] = (void *)F_Binding;
	// OpenJK
	memset( eng, 0, sizeof( eng ) ); memcpy( eng, mark, sizeof( mark ) );
	t = RS_UI_EngineTable( (uiImport_t *)eng );
	CHECK( !memcmp( t, mark, sizeof( mark ) ), "ui: tabela do OpenJK mudou" );
	CHECK( !strcmp( cvEngine, "0" ), "ui: motor %s, devia ser 0", cvEngine );
	// EternalJK oficial: mesma tabela, com cl_commandsize
	strcpy( cvSize, "64" ); t = RS_UI_EngineTable( (uiImport_t *)eng );
	CHECK( !memcmp( t, mark, sizeof( mark ) ), "ui: tabela do EternalJK mudou" );
	CHECK( !strcmp( cvEngine, "1" ), "ui: motor %s, devia ser 1", cvEngine );
	// JoF: 4 funções novas depois de FS_Write
	{
		size_t f = SLOT( FS_Write ) + 1;
		memset( eng, 0, sizeof( eng ) ); memcpy( eng, mark, f * sizeof( void * ) );
		for ( i = 0; i < 4; i++ ) eng[f + i] = (void *)( 0x9000 + i );
		memcpy( eng + f + 4, mark + f, ( N - f ) * sizeof( void * ) );
		t = RS_UI_EngineTable( (uiImport_t *)eng );
		for ( i = 0; i < N; i++ ) CHECK( ( (void **)t )[i] == mark[i], "ui JoF: posição %d errada", (int)i );
		CHECK( !strcmp( cvEngine, "2" ), "ui: motor %s, devia ser 2", cvEngine );
	}
	{	// ajuda das cvars: posição logo depois de MenuReset
		uiExport_t e, *r; char b[256]; void (*help)( const char *, qboolean, char *, size_t );
		memset( &e, 0, sizeof( e ) ); e.Refresh = (void *)0x77; r = RS_UI_EngineExport( &e );
		CHECK( r->Refresh == (void *)0x77, "ui: exportação" );
		memcpy( &help, (char *)r + sizeof( uiExport_t ), sizeof( help ) );
		help( "RS_pbWindow", qtrue, b, sizeof( b ) ); CHECK( strstr( b, "bloqueio perfeito" ) && !strchr( b, (char)0xC3 ), "ui: ajuda [%s]", b );
		help( "rs_hudScale", qtrue, b, sizeof( b ) ); CHECK( strlen( b ) > 10, "ui: ajuda do cgame" );
		help( "sv_fps", qtrue, b, sizeof( b ) ); CHECK( !b[0], "ui: ajuda de cvar de outro" );
		help( "rs_pbWindow", qtrue, b, 5 ); CHECK( strlen( b ) == 4, "ui: limite do buffer" );
	}
#else
	mark[SLOT( GetUserCmd )] = (void *)F_UserCmd;
	(void)F_Create; (void)F_Binding;
	memset( eng, 0, sizeof( eng ) ); memcpy( eng, mark, sizeof( mark ) );
	strcpy( cvEngine, "0" ); t = CG_RsEngineTable( (cgameImport_t *)eng );
	CHECK( (void *)t == (void *)eng, "cgame: OpenJK devia usar a tabela do motor" );
	strcpy( cvEngine, "1" ); CHECK( (void *)CG_RsEngineTable( (cgameImport_t *)eng ) == (void *)eng, "cgame: EternalJK oficial" );
	{	// JoF atual: GetRadialMenuState no lugar de ext
		size_t x = SLOT( ext );
		eng[x] = (void *)F_Radial; eng[x + 1] = (void *)F_StrLenF; strcpy( cvEngine, "2" );
		t = CG_RsEngineTable( (cgameImport_t *)eng );
		for ( i = 0; i < x; i++ ) CHECK( ( (void **)t )[i] == mark[i], "cgame JoF: posição %d", (int)i );
		CHECK( fabsf( t->ext.R_Font_StrLenPixels( "abc", 1, 0.37f ) - 3 * 7 * 0.37f ) < 0.02f, "cgame JoF: largura" );
	}
	{	// JoF de 23/03 a 04/04/2026: função no meio, antes de Key_GetCatcher
		size_t k = SLOT( Key_GetCatcher );
		memset( eng, 0, sizeof( eng ) ); memcpy( eng, mark, k * sizeof( void * ) ); eng[k] = (void *)F_Radial;
		memcpy( eng + k + 1, mark + k, ( N - k ) * sizeof( void * ) );
		t = CG_RsEngineTable( (cgameImport_t *)eng );
		for ( i = 0; i < SLOT( ext ); i++ ) CHECK( ( (void **)t )[i] == mark[i], "cgame JoF antigo: posição %d", (int)i );
		CHECK( t->ext.R_Font_StrLenPixels != NULL, "cgame JoF antigo: largura" );
	}
	{	// comandos guardados pelo motor
		static const struct { const char *cv; int stock, want; } c[] = { { "", 64, 64 }, { "64", 64, 64 }, { "512", 64, 64 }, { "512", 512, 512 }, { "256", 256, 256 }, { "32", 32, 32 }, { "9999", 64, 64 } };
		trap = (cgameImport_t *)mark; curCmd = 5000;
		for ( i = 0; i < ARRAY_LEN( c ); i++ ) { strcpy( cvSize, c[i].cv ); stockSize = c[i].stock; CHECK( CG_RsCmdBackup( curCmd ) == c[i].want, "cgame: cl_commandsize %s", c[i].cv ); }
	}
	{
		cgameExport_t e, *r; int (*last)( void );
		memset( &e, 0, sizeof( e ) ); e.LastAttacker = (void *)0x55; r = CG_RsEngineExport( &e );
		memcpy( &last, (char *)r + sizeof( cgameExport_t ), sizeof( last ) );
		CHECK( r->LastAttacker == (void *)0x55 && last() == -1, "cgame: exportação" );
	}
#endif
	printf( "motores: %d verificações, %d falhas\n", checks, fails );
	return fails != 0;
}
