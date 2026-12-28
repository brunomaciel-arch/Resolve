/* RESOLVE 1.1.0: o Resolve.exe escolhe o motor certo e monta a linha de comando (Windows simulado) */
#define _GNU_SOURCE
#include "fakewin/windows.h"
#define swprintf rsSwprintf
/* o _snwprintf do Windows usa %s para texto largo; o swprintf do Linux quer %ls */
#include <stdarg.h>
static int rsSwprintf( wchar_t *b, size_t n, const wchar_t *f, ... ) {
	wchar_t g[1024]; size_t i, j = 0; va_list ap; int r;
	for ( i = 0; f[i]; i++ ) { g[j++] = f[i]; if ( f[i] == L'%' && f[i + 1] == L's' ) g[j++] = L'l'; }
	g[j] = 0;
	va_start( ap, f ); r = vswprintf( b, n, g, ap ); va_end( ap );
	return r;
}
#include "../../resolve-assets/launcher/resolve_launcher.c"

wchar_t fwCmdLine[9000], fwRan[300], fwRanCmd[9000], fwFiles[8][64];
char fwSaved[64]; int fwNumFiles, fwShift, fwAnswer, fwAsked, fwErrors, fwHasSaved, fwWaited;
static int checks, fails;

DWORD GetFileAttributesW( const wchar_t *p ) {
	const wchar_t *n = wcsrchr( p, L'\\' ) + 1; int i;
	if ( !wcscmp( n, L"resolve" ) ) return FILE_ATTRIBUTE_DIRECTORY;
	for ( i = 0; i < fwNumFiles; i++ ) if ( !wcscmp( n, fwFiles[i] ) ) return FILE_ATTRIBUTE_NORMAL;
	return INVALID_FILE_ATTRIBUTES;
}
int MessageBoxW( HWND h, const wchar_t *t, const wchar_t *c, int f ) { (void)h; (void)t; (void)c; if ( f & MB_ICONQUESTION && !( f & MB_ICONERROR ) ) { fwAsked++; return fwAnswer; } fwErrors++; return 0; }
HANDLE CreateFileW( const wchar_t *p, DWORD a, DWORD s, void *q, DWORD m, DWORD f, void *t ) {
	(void)s; (void)q; (void)m; (void)f; (void)t;
	if ( wcsstr( p, L"\\resolve\\resolve.cfg" ) || wcsstr( p, L"jk.cfg" ) ) return INVALID_HANDLE_VALUE;
	if ( !wcsstr( p, L"\\resolve\\resolve_motor.txt" ) ) abort();
	if ( a == GENERIC_WRITE ) { fwHasSaved = 1; return (HANDLE)1; }
	return fwHasSaved ? (HANDLE)1 : INVALID_HANDLE_VALUE;
}
BOOL ReadFile( HANDLE h, void *b, DWORD n, DWORD *r, void *o ) { (void)h; (void)o; *r = (DWORD)strlen( fwSaved ); if ( *r > n ) *r = n; memcpy( b, fwSaved, *r ); return 1; }
BOOL WriteFile( HANDLE h, const void *b, DWORD n, DWORD *w, void *o ) { (void)h; (void)o; memcpy( fwSaved, b, n ); fwSaved[n] = 0; *w = n; return 1; }
BOOL CreateProcessW( const wchar_t *app, wchar_t *cmd, void *a, void *b, BOOL i, DWORD f, void *e, const wchar_t *dir, STARTUPINFOW *s, PROCESS_INFORMATION *p ) {
	(void)a; (void)b; (void)i; (void)f; (void)e; (void)dir; (void)s; (void)p; wcscpy( fwRan, wcsrchr( app, L'\\' ) + 1 ); wcscpy( fwRanCmd, wcschr( cmd + 1, L'"' ) + 2 ); return 1;
}
static void run( const wchar_t *args, const wchar_t *f1, const wchar_t *f2 ) {
	fwNumFiles = 0; fwRan[0] = fwRanCmd[0] = 0; fwAsked = fwErrors = 0;
	if ( f1 ) wcscpy( fwFiles[fwNumFiles++], f1 );
	if ( f2 ) wcscpy( fwFiles[fwNumFiles++], f2 );
	wcscpy( fwCmdLine, L"\"C:\\J A\\GameData\\Resolve.exe\"" );
	if ( *args ) { wcscat( fwCmdLine, L" " ); wcscat( fwCmdLine, args ); }
	wWinMain( NULL, NULL, NULL, 0 );
}
static void want( const char *what, const wchar_t *exe, const wchar_t *cmd, int asked, int errors ) {
	checks++;
	if ( wcscmp( fwRan, exe ) || wcscmp( fwRanCmd, cmd ) || fwAsked != asked || fwErrors != errors ) {
		fails++; printf( "FALHOU: %s: [%ls] [%ls] perguntas %d erros %d\n", what, fwRan, fwRanCmd, fwAsked, fwErrors );
	}
}
#define OJK L"openjk.x86_64.exe"
#define EJK L"eternaljk.x86_64.exe"
#define G L"+set fs_game resolve"
#define GE L"+set fs_game resolve +set fs_globalcfg 0 +set cl_ratioFix 0"
int main( void ) {
	run( L"+connect 1.2.3.4", OJK, NULL );	want( "só OpenJK", OJK, G L" +connect 1.2.3.4", 0, 0 );
	run( L"", EJK, NULL );					want( "só EternalJK", EJK, GE, 0, 0 );
	run( L"-openjk +map x", EJK, NULL );		want( "pediu o que não tem", EJK, GE L" +map x", 0, 0 );
	fwAnswer = IDNO; run( L"", OJK, EJK );	want( "pergunta, EternalJK", EJK, GE, 1, 0 );
	run( L"+a", OJK, EJK );					want( "lembra a escolha", EJK, GE L" +a", 0, 0 );
	run( L"-openjk", OJK, EJK );				want( "parâmetro vence", OJK, G, 0, 0 );
	fwShift = 1; fwAnswer = IDYES; run( L"", OJK, EJK ); want( "Shift pergunta de novo", OJK, G, 1, 0 );
	fwShift = 0; run( L"", OJK, EJK );		want( "guardou a nova", OJK, G, 0, 0 );
	run( L"", EJK, NULL );					want( "escolha antiga, motor sumiu", EJK, GE, 0, 0 );
	strcpy( fwSaved, "lixo" ); fwAnswer = IDCANCEL; run( L"", OJK, EJK ); want( "cancelar não abre", L"", L"", 1, 0 );
	run( L"", NULL, NULL );					want( "nenhum motor", L"", L"", 0, 1 );
	run( L"", L"eternaljk.x86.exe", NULL );	want( "só 32 bits", L"", L"", 0, 1 );
	run( L"-openjkx", OJK, NULL );			want( "parâmetro parecido", OJK, G L" -openjkx", 0, 0 );
	fwWaited = 0; run( L"", OJK, NULL );		want( "espera o jogo fechar", OJK, G, 0, 0 );
	checks++; if ( fwWaited != 1 ) { fails++; printf( "FALHOU: não esperou o jogo\n" ); }
	run( L"+set fs_homepath D:\\x", OJK, NULL ); want( "outra pasta", OJK, G L" +set fs_homepath D:\\x", 0, 0 );
	checks++; if ( fwWaited != 1 ) { fails++; printf( "FALHOU: outra pasta não devia mexer no resolve.cfg\n" ); }
	printf( "lançador: %d verificações, %d falhas\n", checks, fails );
	return fails != 0;
}
