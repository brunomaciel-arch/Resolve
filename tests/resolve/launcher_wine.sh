#!/bin/sh
# RESOLVE 1.3.3: o Resolve.exe de verdade trocando arquivos de verdade, no Wine, com motores de mentira.
# Fora do run_tests (precisa de wine64 e do MinGW). Uso: sh tests/resolve/launcher_wine.sh
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
W=$(mktemp -d); G="$W/Game Data"; mkdir -p "$G/resolve" "$W/px"
WINE=$(command -v wine64 || echo /usr/lib/wine/wine64)
cat > "$W/e.c" <<'C'
/* motor de mentira: guarda o que leu em visto.cfg e grava a mudança pedida em RSFAKE */
#include <windows.h>
#include <shlobj.h>
#include <stdio.h>
#include <string.h>
int main( void ) {
	char p[600], d[300], *c = getenv( "RSFAKE" ); static char t[200000]; FILE *f; size_t n = 0; int i;
#ifdef EJK
	strcpy( p, "resolve\\eternaljk.cfg" ); (void)d;
#else
	SHGetFolderPathA( NULL, CSIDL_PERSONAL, NULL, 0, d );
	sprintf( p, "%s\\My Games", d ); CreateDirectoryA( p, NULL ); strcat( p, "\\OpenJK" ); CreateDirectoryA( p, NULL );
	strcat( p, "\\resolve" ); CreateDirectoryA( p, NULL );
	sprintf( p, "%s\\My Games\\OpenJK\\resolve\\openjk.cfg", d );
#endif
	if ( ( f = fopen( p, "rb" ) ) != NULL ) { n = fread( t, 1, sizeof( t ) - 1, f ); fclose( f ); }
	f = fopen( "visto.cfg", "wb" ); fwrite( t, 1, n, f ); fclose( f );
	Sleep( 2500 );
	if ( c && *c && ( f = fopen( p, "wb" ) ) != NULL ) {
		if ( !n ) { fputs( "unbindall\nbind \"w\" \"+forward\"\n", f ); for ( i = 0; i < 50; i++ ) fprintf( f, "seta cg_t%d \"1\"\n", i ); }
		fwrite( t, 1, n, f ); fprintf( f, "%s\n", c ); fclose( f );
	}
	return 0;
}
C
CC="x86_64-w64-mingw32-gcc -O1 -mwindows"
$CC -o "$G/openjk.x86_64.exe" "$W/e.c"; $CC -DEJK -o "$G/eternaljk.x86_64.exe" "$W/e.c"
cp "$ROOT/build-win/Resolve.exe" "$G/"
go() { ( cd "$G"; env -i HOME="$W/px" PATH=/usr/bin:/bin:/usr/lib/wine WINEPREFIX="$W/px/w" WINEDEBUG=-all WINEDLLOVERRIDES=mscoree,mshtml= RSFAKE="$2" "$WINE" Resolve.exe $1 > /dev/null 2>&1 ); }
R="$G/resolve/resolve.cfg"; E="$G/resolve/eternaljk.cfg"; N=0; F=0
ok() { N=$((N+1)); d=$1; shift; "$@" > /dev/null 2>&1 || { F=$((F+1)); echo "FALHOU: $d"; }; }
no() { ! "$@"; }
last() { grep -a "seta $2 " "$1" | tail -1 | tr -d '\r' | grep -q "\"$3\""; }

go -openjk 'seta rs_shake "0"'
ok "primeira vez: cria o resolve.cfg ao fechar" last "$R" rs_shake 0
O=$(find "$W/px" -name openjk.cfg | head -1)
go -eternaljk ''
ok "EternalJK abre com as opções do OpenJK" last "$G/visto.cfg" rs_shake 0
ok "e com as teclas" grep -q '+forward' "$G/visto.cfg"
go -eternaljk 'seta s_volume "0.2"'
ok "mudança no EternalJK vai para o resolve.cfg" last "$R" s_volume 0.2
go -openjk ''
ok "e chega ao OpenJK" last "$G/visto.cfg" s_volume 0.2
ok "o de antes ficou guardado" test -f "$(dirname "$O")/openjk_antes.cfg"
sleep 3; sed -i 's/^seta s_volume.*/seta s_volume "0.9"\r/' "$R"; go -openjk ''
ok "editado à mão vale" last "$G/visto.cfg" s_volume 0.9
sleep 3; sed -i '/^seta rs_/d' "$R"; go -eternaljk ''
ok "parte RESOLVE apagada volta ao padrão" no grep -q rs_shake "$G/visto.cfg"
ok "e o som fica" last "$G/visto.cfg" s_volume 0.9
sleep 3; echo 'seta s_volume "0.5"' >> "$O"; go -openjk ''
ok "motor aberto direto, sem o Resolve.exe: a mudança mais nova vale" last "$R" s_volume 0.5
sleep 3; head -c 300 "$O" > "$W/c"; cat "$W/c" > "$O"; go -openjk ''
ok "arquivo do motor cortado: volta do resolve.cfg" last "$G/visto.cfg" s_volume 0.5
rm "$R"; go -openjk ''
ok "resolve.cfg apagado: refeito do motor" last "$R" s_volume 0.5
sleep 3; : > "$R"; go -openjk ''
ok "resolve.cfg vazio: refeito do motor" last "$R" s_volume 0.5
ok "não sobra arquivo temporário" test -z "$(find "$W" -name '*.tmp' -path '*resolve*')"
rm -f "$R"; mkdir "$R"; go -openjk 'seta s_volume "0.6"'
ok "sem poder gravar o resolve.cfg, o jogo abre e salva como antes" last "$O" s_volume 0.6
rmdir "$R"
echo "Resolve.exe no Wine: $N verificações, $F falhas"
env -i HOME="$W/px" WINEPREFIX="$W/px/w" /usr/lib/wine/wineserver64 -k 2>/dev/null
rm -rf "$W"
[ "$F" = 0 ]
