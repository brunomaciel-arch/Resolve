#!/bin/sh
# RESOLVE — monta o pacote pronto para copiar para GameData.
# Uso (na raiz do OpenJK, depois de compilar build-linux e build-win):
#   sh resolve-assets/package.sh <versao>
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
VER="${1:?informe a versao, ex.: 0.1.0-fase1}"
OUT="$ROOT/dist"
PKG="$OUT/RESOLVE-$VER"
MOD="$PKG/resolve"

rm -rf "$PKG" "$OUT/RESOLVE-$VER.zip"
mkdir -p "$MOD" "$PKG/fonte"

# módulos
cp "$ROOT/build-win/jampgamex86_64.dll" "$ROOT/build-win/cgamex86_64.dll" "$ROOT/build-win/uix86_64.dll" "$MOD/"
cp "$ROOT/build-linux/codemp/game/jampgamex86_64.so" "$ROOT/build-linux/codemp/cgame/cgamex86_64.so" "$ROOT/build-linux/codemp/ui/uix86_64.so" "$MOD/"
x86_64-w64-mingw32-strip "$MOD"/*.dll
strip "$MOD"/*.so
# os módulos do Linux têm de abrir em sistemas de 2020 para cá (codemp/game/rs_glibc.h)
for f in "$MOD"/*.so; do
	NEED=$(objdump -T "$f" | grep -o 'GLIBC_[0-9.]*' | sed 's/GLIBC_//' | sort -V | tail -1)
	if [ "$(printf '%s\n2.31\n' "$NEED" | sort -V | tail -1)" != 2.31 ]; then
		echo "$(basename "$f") exige glibc $NEED (o limite é 2.31)" >&2
		exit 1
	fi
	# 1.3.5: e com a libstdc++ dessa época (GLIBCXX_3.4.28 = GCC 9 e 10; codemp/game/rs_libstdcxx.cpp)
	NEED=$(objdump -T "$f" | grep -o 'GLIBCXX_[0-9.]*' | sed 's/GLIBCXX_//' | sort -V | tail -1)
	if [ -n "$NEED" ] && [ "$(printf '%s\n3.4.28\n' "$NEED" | sort -V | tail -1)" != 3.4.28 ]; then
		echo "$(basename "$f") exige libstdc++ $NEED (o limite é 3.4.28)" >&2
		exit 1
	fi
done

# pk3 (zip renomeado; zz_ faz carregar por último)
( cd "$ROOT/resolve-assets/pk3" && zip -q -X -r "$MOD/zz_resolve.pk3" . )
if [ -f "$ROOT/build-linux/rs_build.txt" ]; then
	tr -d '\n' < "$ROOT/build-linux/rs_build.txt" > "$OUT/rs_build.txt"
	( cd "$OUT" && zip -q -X "$MOD/zz_resolve.pk3" rs_build.txt && rm rs_build.txt )
fi

# documentos (CRLF para abrir bem no Bloco de Notas)
for f in LEIAME.txt README.txt CHANGELOG.md description.txt; do
	sed 's/$/\r/' "$ROOT/resolve-assets/docs/$f" > "$MOD/$f"
done
cp "$MOD/LEIAME.txt" "$PKG/LEIAME.txt"
cp "$MOD/README.txt" "$PKG/README.txt"

# lançador do Windows (vai para GameData, ao lado do openjk.x86_64.exe)
sh "$ROOT/resolve-assets/launcher/build.sh" > /dev/null
cp "$ROOT/build-win/Resolve.exe" "$PKG/Resolve.exe"

# kit do servidor dedicado: o que o Windows lê vai com CRLF; os scripts do Linux, com LF
for f in LEIAME_SERVIDOR.txt README_SERVER.txt; do
	grep -q "v$VER/RESOLVE-$VER.zip" "$ROOT/resolve-assets/server/$f" || { echo "$f: o endereco do zip nao e o da versao $VER" >&2; exit 1; }
done
mkdir -p "$PKG/server/data/resolve"
cp "$ROOT"/resolve-assets/server/*.sh "$PKG/server/"
chmod 755 "$PKG"/server/*.sh
( cd "$ROOT/resolve-assets/server" && for f in *.bat *.txt data/server.conf data/resolve/*; do
	sed 's/$/\r/' "$f" > "$PKG/server/$f"
done )

# código-fonte das mudanças (GPLv2): patch sobre o OpenJK original.
# A base é o commit do OpenJK de onde o Resolve partiu (resolve-assets/OPENJK_BASE);
# num clone do repositório do Resolve, origin/HEAD já é o próprio Resolve.
BASE=$(cat "$ROOT/resolve-assets/OPENJK_BASE" 2>/dev/null || true)
( cd "$ROOT" && git cat-file -e "$BASE^{commit}" 2>/dev/null ) || \
	BASE=$(cd "$ROOT" && { git merge-base HEAD origin/HEAD 2>/dev/null || git rev-list --max-parents=0 HEAD | tail -1; })
# as imagens do README e as fotos do carregamento ficam de fora: não são código e pesariam no pacote
# (as fotos prontas já vão no zz_resolve.pk3; as originais, no repositório)
( cd "$ROOT" && git format-patch -q --stdout "$BASE"..HEAD -- . ':(exclude)docs/images' \
	':(exclude)resolve-assets/art/load' ':(exclude)resolve-assets/pk3/gfx/rs/load' > "$PKG/fonte/resolve.patch" )
( cd "$ROOT" && git log -1 --format='Base OpenJK: %H' "$BASE" > "$PKG/fonte/BASE.txt" )

( cd "$OUT" && zip -q -X -r "RESOLVE-$VER.zip" "RESOLVE-$VER" )
echo "Pacote: $OUT/RESOLVE-$VER.zip"
( cd "$OUT" && unzip -l "RESOLVE-$VER.zip" )
