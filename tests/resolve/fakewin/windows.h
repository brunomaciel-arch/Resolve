// RESOLVE: Windows de mentira, só com o que o Resolve.exe usa, para testar o lançador no Linux.
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <wchar.h>
#include <wctype.h>
typedef unsigned int DWORD; typedef unsigned short WORD; typedef int BOOL; typedef void *HANDLE; typedef void *HINSTANCE; typedef wchar_t *PWSTR; typedef void *HWND;
#define WINAPI
#define MAX_PATH 260
#define TRUE 1
#define FALSE 0
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFFu
#define FILE_ATTRIBUTE_DIRECTORY 16
#define FILE_ATTRIBUTE_NORMAL 128
#define ERROR_INSUFFICIENT_BUFFER 122
#define LANG_PORTUGUESE 0x16
#define PRIMARYLANGID( x ) ( ( x ) & 0x3ff )
#define MB_OK 0
#define MB_ICONERROR 16
#define MB_ICONQUESTION 32
#define MB_YESNOCANCEL 3
#define IDCANCEL 2
#define IDYES 6
#define IDNO 7
#define VK_SHIFT 16
#define GENERIC_READ 1
#define GENERIC_WRITE 2
#define FILE_SHARE_READ 1
#define OPEN_EXISTING 3
#define CREATE_ALWAYS 2
#define INVALID_HANDLE_VALUE ( (HANDLE)-1 )
#define ZeroMemory( p, n ) memset( p, 0, n )
typedef struct { DWORD cb; } STARTUPINFOW;
typedef struct { HANDLE hProcess, hThread; DWORD dwProcessId; } PROCESS_INFORMATION;

extern wchar_t fwCmdLine[], fwRan[], fwRanCmd[], fwFiles[8][64];
extern char fwSaved[]; extern int fwNumFiles, fwShift, fwAnswer, fwAsked, fwErrors, fwHasSaved;
DWORD GetFileAttributesW( const wchar_t *p );
static inline int GetUserDefaultUILanguage( void ) { return LANG_PORTUGUESE; }
int MessageBoxW( HWND h, const wchar_t *t, const wchar_t *c, int f );
static inline wchar_t *GetCommandLineW( void ) { return fwCmdLine; }
static inline DWORD GetLastError( void ) { return 0; }
static inline DWORD GetModuleFileNameW( HINSTANCE h, wchar_t *b, DWORD n ) { (void)h; (void)n; wcscpy( b, L"C:\\J A\\GameData\\Resolve.exe" ); return 1; }
static inline short GetAsyncKeyState( int k ) { (void)k; return fwShift ? (short)0x8000 : 0; }
HANDLE CreateFileW( const wchar_t *p, DWORD a, DWORD s, void *q, DWORD m, DWORD f, void *t );
BOOL ReadFile( HANDLE h, void *b, DWORD n, DWORD *r, void *o );
BOOL WriteFile( HANDLE h, const void *b, DWORD n, DWORD *w, void *o );
static inline BOOL CloseHandle( HANDLE h ) { (void)h; return 1; }
static inline BOOL AllowSetForegroundWindow( DWORD p ) { (void)p; return 1; }
BOOL CreateProcessW( const wchar_t *app, wchar_t *cmd, void *a, void *b, BOOL i, DWORD f, void *e, const wchar_t *dir, STARTUPINFOW *s, PROCESS_INFORMATION *p );
#define _snwprintf swprintf
#define _wcsnicmp wcsncasecmp
#define _strnicmp strncasecmp
