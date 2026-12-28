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

// resolve.cfg (1.3.3): aqui nenhum arquivo existe; as regras estão em rs_cfg_test.c e a troca de
// arquivos de verdade em launcher_wine.sh
#define FILE_SHARE_WRITE 2
#define INFINITE 0xFFFFFFFFu
#define MOVEFILE_REPLACE_EXISTING 1
#define MOVEFILE_WRITE_THROUGH 8
#define CSIDL_PERSONAL 5
#define S_OK 0
typedef struct { DWORD dwLowDateTime, dwHighDateTime; } FILETIME;
typedef union { struct { DWORD LowPart, HighPart; }; unsigned long long QuadPart; } ULARGE_INTEGER;
typedef struct { DWORD dwFileAttributes; FILETIME ftLastWriteTime; } WIN32_FILE_ATTRIBUTE_DATA;
enum { GetFileExInfoStandard };
extern int fwWaited;
static inline DWORD GetFileSize( HANDLE h, DWORD *hi ) { (void)h; (void)hi; return 0; }
static inline BOOL GetFileTime( HANDLE h, FILETIME *a, FILETIME *b, FILETIME *c ) { (void)h; (void)a; (void)b; (void)c; return 0; }
static inline BOOL SetFileTime( HANDLE h, const FILETIME *a, const FILETIME *b, const FILETIME *c ) { (void)h; (void)a; (void)b; (void)c; return 0; }
static inline BOOL FlushFileBuffers( HANDLE h ) { (void)h; return 0; }
static inline BOOL MoveFileExW( const wchar_t *a, const wchar_t *b, DWORD f ) { (void)a; (void)b; (void)f; return 0; }
static inline BOOL DeleteFileW( const wchar_t *a ) { (void)a; return 0; }
static inline BOOL CopyFileW( const wchar_t *a, const wchar_t *b, BOOL f ) { (void)a; (void)b; (void)f; return 0; }
static inline BOOL CreateDirectoryW( const wchar_t *a, void *s ) { (void)a; (void)s; return 0; }
static inline BOOL GetFileAttributesExW( const wchar_t *a, int l, void *d ) { (void)a; (void)l; (void)d; return 0; }
static inline int SHGetFolderPathW( HWND h, int c, HANDLE t, DWORD f, wchar_t *p ) { (void)h; (void)c; (void)t; (void)f; wcscpy( p, L"C:\\Docs" ); return S_OK; }
static inline DWORD WaitForSingleObject( HANDLE h, DWORD ms ) { (void)h; (void)ms; fwWaited++; return 0; }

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
