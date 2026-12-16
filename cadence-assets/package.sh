#!/bin/sh
# CADENCE — monta o pacote pronto para copiar para GameData.
# Uso (na raiz do OpenJK, depois de compilar build-linux e build-win):
#   sh cadence-assets/package.sh <versao>
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
VER="${1:?informe a versao, ex.: 0.1.0-fase1}"
OUT="$ROOT/dist"
PKG="$OUT/CADENCE-$VER"
MOD="$PKG/cadence"

rm -rf "$PKG" "$OUT/CADENCE-$VER.zip"
mkdir -p "$MOD" "$PKG/fonte"

# módulos
cp "$ROOT/build-win/jampgamex86_64.dll" "$ROOT/build-win/cgamex86_64.dll" "$ROOT/build-win/uix86_64.dll" "$MOD/"
cp "$ROOT/build-linux/codemp/game/jampgamex86_64.so" "$ROOT/build-linux/codemp/cgame/cgamex86_64.so" "$ROOT/build-linux/codemp/ui/uix86_64.so" "$MOD/"
x86_64-w64-mingw32-strip "$MOD"/*.dll
strip "$MOD"/*.so

# pk3 (zip renomeado; zz_ faz carregar por último)
( cd "$ROOT/cadence-assets/pk3" && zip -q -X -r "$MOD/zz_cadence.pk3" . )

# documentos (CRLF para abrir bem no Bloco de Notas)
for f in LEIAME.txt CHANGELOG.md description.txt; do
	sed 's/$/\r/' "$ROOT/cadence-assets/docs/$f" > "$MOD/$f"
done
cp "$MOD/LEIAME.txt" "$PKG/LEIAME.txt"

# código-fonte das mudanças (GPLv2): patch sobre o OpenJK original
( cd "$ROOT" && git format-patch -q --stdout "$(git merge-base HEAD origin/HEAD 2>/dev/null || git rev-list --max-parents=0 HEAD | tail -1)"..HEAD > "$PKG/fonte/cadence.patch" )
( cd "$ROOT" && git log -1 --format='Base OpenJK: %H' "$(git merge-base HEAD origin/HEAD 2>/dev/null || echo HEAD~0)" > "$PKG/fonte/BASE.txt" )

( cd "$OUT" && zip -q -X -r "CADENCE-$VER.zip" "CADENCE-$VER" )
echo "Pacote: $OUT/CADENCE-$VER.zip"
( cd "$OUT" && unzip -l "CADENCE-$VER.zip" )
