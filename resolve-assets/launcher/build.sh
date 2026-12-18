#!/bin/sh
# RESOLVE: compila o Resolve.exe (lançador do mod) com MinGW.
# Uso (na raiz do OpenJK): sh resolve-assets/launcher/build.sh
# Saída: build-win/Resolve.exe
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
HERE="$ROOT/resolve-assets/launcher"
OUT="$ROOT/build-win"
mkdir -p "$OUT"

VER=$(sed -n 's/.*#define RS_VERSION[^"]*"\([^"]*\)".*/\1/p' "$ROOT/codemp/game/rs_public.h")
NUM=$(echo "$VER" | sed 's/[^0-9.].*//')
A=$(echo "$NUM" | cut -d. -f1); B=$(echo "$NUM" | cut -d. -f2); C=$(echo "$NUM" | cut -d. -f3)
[ -f "$HERE/resolve.ico" ] || python3 "$HERE/gen_icon.py"

cat > "$OUT/resolve_launcher.rc" <<EOF
#include <winver.h>
1 ICON "$HERE/resolve.ico"
1 VERSIONINFO
FILEVERSION $A,$B,${C:-0},0
PRODUCTVERSION $A,$B,${C:-0},0
FILEOS VOS_NT_WINDOWS32
FILETYPE VFT_APP
BEGIN
  BLOCK "StringFileInfo"
  BEGIN
    BLOCK "040904B0"
    BEGIN
      VALUE "CompanyName", "SDG"
      VALUE "FileDescription", "Resolve"
      VALUE "FileVersion", "$VER"
      VALUE "InternalName", "Resolve"
      VALUE "LegalCopyright", "GPLv2 - Resolve (SDG), OpenJK, Raven Software"
      VALUE "OriginalFilename", "Resolve.exe"
      VALUE "ProductName", "Resolve - Jedi Academy"
      VALUE "ProductVersion", "$VER"
    END
  END
  BLOCK "VarFileInfo"
  BEGIN
    VALUE "Translation", 0x409, 1200
  END
END
1 24 "$HERE/resolve.manifest"
EOF

x86_64-w64-mingw32-windres "$OUT/resolve_launcher.rc" -O coff -o "$OUT/resolve_launcher.res"
x86_64-w64-mingw32-gcc -std=gnu99 -O2 -Wall -Wextra -municode -mwindows -static \
	-o "$OUT/Resolve.exe" "$HERE/resolve_launcher.c" "$OUT/resolve_launcher.res"
x86_64-w64-mingw32-strip "$OUT/Resolve.exe"
echo "ok: $OUT/Resolve.exe ($VER)"
