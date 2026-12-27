#!/bin/sh
# RESOLVE — configura, compila (Linux e Windows 64 bits), testa e empacota.
# Uso (na raiz do repositório): sh resolve-assets/build.sh [versão]
# Precisa de: cmake, gcc/g++, mingw-w64 (x86_64), zip, git e python3 com pillow e pycairo.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"
OPTS="-DCMAKE_BUILD_TYPE=Release \
 -DBuildMPEngine=OFF -DBuildMPDed=OFF -DBuildMPRdVanilla=OFF -DBuildMPRend2=OFF \
 -DBuildSPEngine=OFF -DBuildSPGame=OFF -DBuildSPRdVanilla=OFF \
 -DBuildJK2SPEngine=OFF -DBuildJK2SPGame=OFF -DBuildJK2SPRdVanilla=OFF \
 -DBuildMPGame=ON -DBuildMPCGame=ON -DBuildMPUI=ON \
 -DUseInternalJPEG=ON -DUseInternalZlib=ON -DUseInternalPNG=ON"
JOBS=$(nproc 2>/dev/null || echo 2)

[ -f build-linux/CMakeCache.txt ] || cmake -S . -B build-linux $OPTS
[ -f build-win/CMakeCache.txt ] || cmake -S . -B build-win $OPTS \
	-DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/Toolchains/x86_64-w64-mingw32.cmake" -DCMAKE_SIZEOF_VOID_P=8

# de qual pacote são os arquivos: aparece no menu ao lado da versão, e os módulos avisam se o
# pk3 for de outro (codemp/game/rs_saved.h). O "+" diz que havia mudanças fora do git.
BUILD=$(git rev-parse --short=7 HEAD)
[ -z "$(git status --porcelain --untracked-files=no)" ] || BUILD="$BUILD+"
if [ "$(cat build-linux/rs_build.txt 2>/dev/null)" != "$BUILD" ] || [ ! -f codemp/game/rs_build.h ]; then
	echo "$BUILD" > build-linux/rs_build.txt
	printf '// gerado por resolve-assets/build.sh\n#define RS_BUILD "%s"\n' "$BUILD" > codemp/game/rs_build.h
	touch codemp/game/rs_main.c codemp/cgame/cg_resolve.c codemp/ui/ui_rs.c
fi

cmake --build build-linux -j "$JOBS"
cmake --build build-win -j "$JOBS"

sh tests/resolve/run_tests.sh
python3 resolve-assets/github/gen_cvar_docs.py --check

VER="${1:-$(sed -n 's/.*#define RS_VERSION[^"]*"\([^"]*\)".*/\1/p' codemp/game/rs_public.h)}"
sh resolve-assets/package.sh "$VER" > /dev/null
echo "dist/RESOLVE-$VER.zip"
