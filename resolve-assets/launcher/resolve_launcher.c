/*
RESOLVE: Resolve.exe — abre o OpenJK ou o EternalJK já no mod.

Fica em GameData, ao lado de openjk.x86_64.exe ou eternaljk.x86_64.exe. Não é atalho: é um
programa próprio, com ícone e nome do Resolve, que inicia o motor com "+set fs_game resolve" e
repassa tudo o que receber na linha de comando (ex.: Resolve.exe +connect 1.2.3.4).
O motor não é alterado.

Com os dois motores na pasta, pergunta uma vez qual usar e guarda em resolve\resolve_motor.txt.
Para trocar: segure Shift ao abrir, ou use Resolve.exe -openjk / Resolve.exe -eternaljk.
O EternalJK ignora a pasta do mod por padrão (fs_globalcfg 1); aqui ele abre com fs_globalcfg 0.
cl_ratioFix 0: as letras do Resolve já vêm na proporção da tela, e ele as apertaria de novo.

1.3.3: teclas, vídeo, som e opções do mod ficam em resolve\resolve.cfg, igual nos dois motores
(resolve_cfg.h). O Resolve.exe espera o jogo fechar para guardar o que mudou; se não der para gravar
na pasta, tudo segue como antes, no arquivo de cada motor.

Compilar (Linux, MinGW): sh resolve-assets/launcher/build.sh
*/
#define WIN32_LEAN_AND_MEAN
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <shlobj.h>
#include <wchar.h>
#include "resolve_cfg.h"

#define RS_MOD		L"resolve"
#define RS_CMDMAX	8192

enum { RS_OPENJK, RS_ETERNALJK, RS_NUMENGINES };
static const wchar_t *rsEngines[RS_NUMENGINES][3] = {
	{ L"openjk.x86_64.exe", L"openjk.exe", NULL },
	{ L"eternaljk.x86_64.exe", L"eternaljk.exe", NULL },
};
static const wchar_t *rsNames[RS_NUMENGINES] = { L"openjk", L"eternaljk" };
static const wchar_t *rsOnly32[] = { L"openjk.x86.exe", L"eternaljk.x86.exe", NULL };

static int RS_Exists( const wchar_t *path, int wantDir ) {
	DWORD a = GetFileAttributesW( path );
	if ( a == INVALID_FILE_ATTRIBUTES )
		return 0;
	return wantDir ? ( a & FILE_ATTRIBUTE_DIRECTORY ) != 0 : ( a & FILE_ATTRIBUTE_DIRECTORY ) == 0;
}

static int RS_Portuguese( void ) {
	return PRIMARYLANGID( GetUserDefaultUILanguage() ) == LANG_PORTUGUESE;
}

static void RS_Error( const wchar_t *pt, const wchar_t *en ) {
	MessageBoxW( NULL, RS_Portuguese() ? pt : en, L"Resolve", MB_OK | MB_ICONERROR );
}

/* o que vem depois do nome do próprio programa na linha de comando */
static const wchar_t *RS_Args( void ) {
	const wchar_t *p = GetCommandLineW();
	if ( *p == L'"' ) {
		p++;
		while ( *p && *p != L'"' )
			p++;
		if ( *p )
			p++;
	} else {
		while ( *p && *p != L' ' && *p != L'\t' )
			p++;
	}
	while ( *p == L' ' || *p == L'\t' )
		p++;
	return p;
}

/* tira uma palavra do começo da linha de comando, se for ela */
static int RS_TakeArg( const wchar_t **args, const wchar_t *word ) {
	size_t n = wcslen( word );
	const wchar_t *p = *args;
	if ( _wcsnicmp( p, word, n ) || ( p[n] && p[n] != L' ' && p[n] != L'\t' ) )
		return 0;
	p += n;
	while ( *p == L' ' || *p == L'\t' )
		p++;
	*args = p;
	return 1;
}

static int RS_ReadChoice( const wchar_t *file ) {
	char buf[32];
	DWORD n = 0;
	int i;
	HANDLE h = CreateFileW( file, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
	if ( h == INVALID_HANDLE_VALUE )
		return -1;
	if ( !ReadFile( h, buf, sizeof( buf ) - 1, &n, NULL ) )
		n = 0;
	CloseHandle( h );
	buf[n] = 0;
	for ( i = 0; i < RS_NUMENGINES; i++ ) {
		char name[16];
		size_t k, len = wcslen( rsNames[i] );
		for ( k = 0; k <= len; k++ )
			name[k] = (char)rsNames[i][k];
		if ( !_strnicmp( buf, name, len ) )
			return i;
	}
	return -1;
}

static void RS_SaveChoice( const wchar_t *file, int which ) {
	char buf[32];
	DWORD n = 0;
	const wchar_t *p;
	HANDLE h = CreateFileW( file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
	if ( h == INVALID_HANDLE_VALUE )
		return;	/* pasta sem permissão: pergunta de novo na próxima vez */
	for ( p = rsNames[which]; *p; p++ )
		buf[n++] = (char)*p;
	buf[n++] = '\r';
	buf[n++] = '\n';
	WriteFile( h, buf, n, &n, NULL );
	CloseHandle( h );
}

/*
===========================================================================
resolve.cfg (1.3.3)
===========================================================================
*/
#define RS_CFGMAX	( 4 * 1024 * 1024 )

static const wchar_t *rsHome[RS_NUMENGINES] = { L"OpenJK", L"EternalJK" };

/* o arquivo inteiro, como texto (free), e a data dele; NULL = não existe ou não dá para ler */
static char *RS_ReadText( const wchar_t *file, FILETIME *when ) {
	HANDLE h = CreateFileW( file, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL );
	DWORD size, n = 0;
	char *text;

	if ( h == INVALID_HANDLE_VALUE )
		return NULL;
	size = GetFileSize( h, NULL );
	text = size < RS_CFGMAX ? (char *)malloc( size + 1 ) : NULL;
	if ( text && ( !ReadFile( h, text, size, &n, NULL ) || n != size || !GetFileTime( h, NULL, NULL, when ) ) ) {
		free( text );
		text = NULL;
	}
	CloseHandle( h );
	if ( text )
		text[n] = 0;
	return text;
}

/* grava num arquivo ao lado e troca de uma vez, para nunca ficar pela metade; when NULL = agora */
static int RS_WriteText( const wchar_t *file, const char *text, const FILETIME *when ) {
	wchar_t tmp[MAX_PATH + 8];
	DWORD n = 0, len = (DWORD)strlen( text );
	HANDLE h;
	int ok;

	_snwprintf( tmp, MAX_PATH + 8, L"%s.tmp", file );
	tmp[MAX_PATH + 7] = 0;
	h = CreateFileW( tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
	if ( h == INVALID_HANDLE_VALUE )
		return 0;
	ok = WriteFile( h, text, len, &n, NULL ) && n == len && FlushFileBuffers( h );
	if ( ok && when )
		ok = SetFileTime( h, NULL, NULL, when );
	CloseHandle( h );
	if ( ok )
		ok = MoveFileExW( tmp, file, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH );
	if ( !ok )
		DeleteFileW( tmp );
	return ok;
}

/* a - b em segundos */
static double RS_Newer( const FILETIME *a, const FILETIME *b ) {
	ULARGE_INTEGER x, y;
	x.LowPart = a->dwLowDateTime; x.HighPart = a->dwHighDateTime;
	y.LowPart = b->dwLowDateTime; y.HighPart = b->dwHighDateTime;
	return ( (double)x.QuadPart - (double)y.QuadPart ) / 1e7;
}

/*
Onde o motor guarda o arquivo dele: o OpenJK em Documentos\My Games\OpenJK\resolve, o EternalJK na
própria pasta do jogo. Os dois podem ser compilados do outro jeito, então vale o mais novo que existir.
*/
static int RS_EngineCfg( int engine, const wchar_t *dir, wchar_t *file ) {
	wchar_t docs[MAX_PATH], path[2][MAX_PATH];
	WIN32_FILE_ATTRIBUTE_DATA a[2];
	int i, have[2], usual = engine == RS_OPENJK ? 0 : 1;

	path[0][0] = 0;
	if ( SHGetFolderPathW( NULL, CSIDL_PERSONAL, NULL, 0, docs ) == S_OK ) {
		_snwprintf( path[0], MAX_PATH, L"%s\\My Games\\%s\\" RS_MOD L"\\%s.cfg", docs, rsHome[engine], rsNames[engine] );
		path[0][MAX_PATH - 1] = 0;
	}
	_snwprintf( path[1], MAX_PATH, L"%s\\" RS_MOD L"\\%s.cfg", dir, rsNames[engine] );
	path[1][MAX_PATH - 1] = 0;
	for ( i = 0; i < 2; i++ )
		have[i] = path[i][0] && GetFileAttributesExW( path[i], GetFileExInfoStandard, &a[i] );
	if ( have[0] && have[1] )
		usual = RS_Newer( &a[1].ftLastWriteTime, &a[0].ftLastWriteTime ) > 0;
	else if ( have[0] || have[1] )
		usual = have[1];
	else if ( !path[usual][0] )
		return 0;
	wcscpy( file, path[usual] );
	return 1;
}

/* cria as pastas até o arquivo */
static void RS_MakeDirs( const wchar_t *file ) {
	wchar_t path[MAX_PATH], *p;
	wcscpy( path, file );
	for ( p = wcschr( path, L'\\' ); p; p = wcschr( p + 1, L'\\' ) ) {
		*p = 0;
		if ( p[-1] != L':' )
			CreateDirectoryW( path, NULL );
		*p = L'\\';
	}
}

/* junta os dois arquivos: o que mudou por último vale. opening = antes de abrir o jogo */
static void RS_SyncCfg( int engine, const wchar_t *dir, int opening ) {
	wchar_t mine[MAX_PATH], his[MAX_PATH], old[MAX_PATH + 32];
	char *r, *e, *out = NULL;
	FILETIME rt, et;

	_snwprintf( mine, MAX_PATH, L"%s\\" RS_MOD L"\\resolve.cfg", dir );
	mine[MAX_PATH - 1] = 0;
	if ( !RS_EngineCfg( engine, dir, his ) )
		return;
	r = RS_ReadText( mine, &rt );
	e = RS_ReadText( his, &et );
	if ( r && !RS_ResolveCfgOk( r ) ) {
		free( r );
		r = NULL;
	}
	if ( e && !RS_EngineCfgOk( e ) && r ) {		/* cortado no meio: fica o resolve.cfg */
		free( e );
		e = NULL;
	}
	if ( !r ) {
		if ( e && RS_EngineCfgOk( e ) && ( out = RS_CfgFromEngine( e ) ) != NULL )
			RS_WriteText( mine, out, opening ? NULL : &et );	/* o primeiro é o motor aberto agora, não o mais antigo */
	} else if ( e && RS_Newer( &et, &rt ) > 2 ) {
		if ( ( out = RS_CfgFromEngine( e ) ) != NULL )
			RS_WriteText( mine, out, &et );
	} else if ( opening && ( !e || RS_Newer( &rt, &et ) > 2 ) ) {
		if ( ( out = RS_CfgToEngine( r, e ) ) != NULL ) {
			if ( e ) {	/* o arquivo de antes do resolve.cfg fica guardado, uma vez */
				_snwprintf( old, MAX_PATH + 32, L"%.*s_antes.cfg", (int)( wcslen( his ) - 4 ), his );
				old[MAX_PATH + 31] = 0;
				CopyFileW( his, old, TRUE );
			} else
				RS_MakeDirs( his );
			RS_WriteText( his, out, &rt );
		}
	}
	free( out );
	free( r );
	free( e );
}

/* com a pasta ou o mod trocados na linha de comando, os arquivos não são estes */
static int RS_OwnFolders( const wchar_t *args ) {
	static const wchar_t *words[] = { L"fs_homepath", L"com_homepath", L"fs_basepath", L"fs_portable", L"fs_game", L"fs_globalcfg", NULL };
	size_t n;
	int i;
	for ( ; *args; args++ )
		for ( i = 0; words[i]; i++ ) {
			n = wcslen( words[i] );
			if ( !_wcsnicmp( args, words[i], n ) )
				return 0;
		}
	return 1;
}

int WINAPI wWinMain( HINSTANCE inst, HINSTANCE prev, PWSTR cmdLine, int show ) {
	wchar_t dir[MAX_PATH], path[MAX_PATH], engine[RS_NUMENGINES][MAX_PATH], choice[MAX_PATH], cmd[RS_CMDMAX];
	wchar_t *slash;
	const wchar_t *args;
	STARTUPINFOW si;
	PROCESS_INFORMATION pi;
	int i, k, sync, use = -1, shift = GetAsyncKeyState( VK_SHIFT ) & 0x8000;

	(void)inst; (void)prev; (void)cmdLine; (void)show;

	if ( !GetModuleFileNameW( NULL, dir, MAX_PATH ) || GetLastError() == ERROR_INSUFFICIENT_BUFFER ) {
		RS_Error( L"Não foi possível descobrir a pasta do Resolve.exe.", L"Could not find the folder of Resolve.exe." );
		return 1;
	}
	slash = wcsrchr( dir, L'\\' );
	if ( slash )
		*slash = 0;

	for ( k = 0; k < RS_NUMENGINES; k++ ) {
		engine[k][0] = 0;
		for ( i = 0; rsEngines[k][i]; i++ ) {
			_snwprintf( path, MAX_PATH, L"%s\\%s", dir, rsEngines[k][i] );
			path[MAX_PATH - 1] = 0;
			if ( RS_Exists( path, 0 ) ) {
				wcscpy( engine[k], path );
				break;
			}
		}
	}
	if ( !engine[RS_OPENJK][0] && !engine[RS_ETERNALJK][0] ) {
		for ( i = 0; rsOnly32[i]; i++ ) {
			_snwprintf( path, MAX_PATH, L"%s\\%s", dir, rsOnly32[i] );
			path[MAX_PATH - 1] = 0;
			if ( RS_Exists( path, 0 ) ) {
				RS_Error( L"Só encontrei a versão de 32 bits do OpenJK ou do EternalJK.\n\nO Resolve precisa da versão de 64 bits (x86_64).",
					L"Only the 32-bit version of OpenJK or EternalJK was found.\n\nResolve needs the 64-bit version (x86_64)." );
				return 1;
			}
		}
		RS_Error( L"Não encontrei o OpenJK (openjk.x86_64.exe) nem o EternalJK (eternaljk.x86_64.exe).\n\nColoque o Resolve.exe na pasta GameData do Jedi Academy, junto de um deles.",
			L"Neither OpenJK (openjk.x86_64.exe) nor EternalJK (eternaljk.x86_64.exe) was found.\n\nPut Resolve.exe in the Jedi Academy GameData folder, next to one of them." );
		return 1;
	}

	_snwprintf( path, MAX_PATH, L"%s\\" RS_MOD, dir );
	path[MAX_PATH - 1] = 0;
	if ( !RS_Exists( path, 1 ) ) {
		RS_Error( L"A pasta \"resolve\" não foi encontrada em GameData.\n\nCopie a pasta do mod para lá.",
			L"The \"resolve\" folder was not found in GameData.\n\nCopy the mod folder there." );
		return 1;
	}

	args = RS_Args();
	_snwprintf( choice, MAX_PATH, L"%s\\" RS_MOD L"\\resolve_motor.txt", dir );
	choice[MAX_PATH - 1] = 0;
	if ( RS_TakeArg( &args, L"-openjk" ) )
		use = RS_OPENJK;
	else if ( RS_TakeArg( &args, L"-eternaljk" ) )
		use = RS_ETERNALJK;
	if ( use >= 0 && !engine[use][0] )
		use = -1;	/* pediu um que não está na pasta: abre o outro */
	if ( use < 0 && ( !engine[RS_OPENJK][0] || !engine[RS_ETERNALJK][0] ) )
		use = engine[RS_OPENJK][0] ? RS_OPENJK : RS_ETERNALJK;
	if ( use < 0 && !shift )
		use = RS_ReadChoice( choice );
	if ( use < 0 ) {
		int r = MessageBoxW( NULL, RS_Portuguese() ?
			L"Encontrei o OpenJK e o EternalJK.\n\nAbrir o Resolve no OpenJK?\n\nSim: OpenJK\nNão: EternalJK\n\nA escolha fica salva. Para trocar, segure Shift ao abrir o Resolve." :
			L"Both OpenJK and EternalJK were found.\n\nOpen Resolve with OpenJK?\n\nYes: OpenJK\nNo: EternalJK\n\nThe choice is saved. To change it, hold Shift while opening Resolve.",
			L"Resolve", MB_YESNOCANCEL | MB_ICONQUESTION );
		if ( r != IDYES && r != IDNO )
			return 0;
		use = r == IDYES ? RS_OPENJK : RS_ETERNALJK;
		RS_SaveChoice( choice, use );
	}

	if ( _snwprintf( cmd, RS_CMDMAX, L"\"%s\" +set fs_game " RS_MOD L"%s%s%s", engine[use],
			use == RS_ETERNALJK ? L" +set fs_globalcfg 0 +set cl_ratioFix 0" : L"", *args ? L" " : L"", args ) < 0 ) {
		RS_Error( L"Linha de comando longa demais.", L"Command line too long." );
		return 1;
	}
	cmd[RS_CMDMAX - 1] = 0;

	sync = RS_OwnFolders( args );
	if ( sync )
		RS_SyncCfg( use, dir, 1 );

	ZeroMemory( &si, sizeof( si ) );
	si.cb = sizeof( si );
	ZeroMemory( &pi, sizeof( pi ) );
	if ( !CreateProcessW( engine[use], cmd, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi ) ) {
		RS_Error( L"Não foi possível iniciar o jogo.", L"Could not start the game." );
		return 1;
	}
	/* o motor assume o primeiro plano no lugar do lançador */
	AllowSetForegroundWindow( pi.dwProcessId );
	CloseHandle( pi.hThread );
	if ( sync ) {	/* o motor grava as mudanças enquanto roda; aqui elas vão para o resolve.cfg */
		WaitForSingleObject( pi.hProcess, INFINITE );
		RS_SyncCfg( use, dir, 0 );
	}
	CloseHandle( pi.hProcess );
	return 0;
}
