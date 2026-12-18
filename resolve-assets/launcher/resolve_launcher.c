/*
RESOLVE: Resolve.exe — abre o OpenJK já no mod.

Fica em GameData, ao lado de openjk.x86_64.exe. Não é atalho: é um programa próprio, com
ícone e nome do Resolve, que inicia o motor do OpenJK com "+set fs_game resolve" e repassa
tudo o que receber na linha de comando (ex.: Resolve.exe +connect 1.2.3.4).
O motor não é alterado.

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
#include <wchar.h>

#define RS_MOD		L"resolve"
#define RS_CMDMAX	8192

static const wchar_t *rsEngines[] = { L"openjk.x86_64.exe", L"openjk.exe", NULL };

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

int WINAPI wWinMain( HINSTANCE inst, HINSTANCE prev, PWSTR cmdLine, int show ) {
	wchar_t dir[MAX_PATH], path[MAX_PATH], engine[MAX_PATH], cmd[RS_CMDMAX];
	wchar_t *slash;
	const wchar_t *args;
	STARTUPINFOW si;
	PROCESS_INFORMATION pi;
	int i;

	(void)inst; (void)prev; (void)cmdLine; (void)show;

	if ( !GetModuleFileNameW( NULL, dir, MAX_PATH ) || GetLastError() == ERROR_INSUFFICIENT_BUFFER ) {
		RS_Error( L"Não foi possível descobrir a pasta do Resolve.exe.", L"Could not find the folder of Resolve.exe." );
		return 1;
	}
	slash = wcsrchr( dir, L'\\' );
	if ( slash )
		*slash = 0;

	engine[0] = 0;
	for ( i = 0; rsEngines[i]; i++ ) {
		_snwprintf( path, MAX_PATH, L"%s\\%s", dir, rsEngines[i] );
		path[MAX_PATH - 1] = 0;
		if ( RS_Exists( path, 0 ) ) {
			wcscpy( engine, path );
			break;
		}
	}
	if ( !engine[0] ) {
		RS_Error( L"openjk.x86_64.exe não foi encontrado.\n\nColoque o Resolve.exe na pasta GameData do Jedi Academy, junto do OpenJK.",
			L"openjk.x86_64.exe was not found.\n\nPut Resolve.exe in the Jedi Academy GameData folder, next to OpenJK." );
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
	if ( _snwprintf( cmd, RS_CMDMAX, L"\"%s\" +set fs_game " RS_MOD L"%s%s", engine, *args ? L" " : L"", args ) < 0 ) {
		RS_Error( L"Linha de comando longa demais.", L"Command line too long." );
		return 1;
	}
	cmd[RS_CMDMAX - 1] = 0;

	ZeroMemory( &si, sizeof( si ) );
	si.cb = sizeof( si );
	ZeroMemory( &pi, sizeof( pi ) );
	if ( !CreateProcessW( engine, cmd, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi ) ) {
		RS_Error( L"Não foi possível iniciar o OpenJK.", L"Could not start OpenJK." );
		return 1;
	}
	/* o motor assume o primeiro plano no lugar do lançador */
	AllowSetForegroundWindow( pi.dwProcessId );
	CloseHandle( pi.hThread );
	CloseHandle( pi.hProcess );
	return 0;
}
