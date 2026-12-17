#!/bin/sh
# CADENCE — compila e roda os testes fora do jogo.
# Uso (na raiz do OpenJK, depois de configurar build-linux com cmake):
#   sh tests/cadence/run_tests.sh
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUT="${TMPDIR:-/tmp}/cadence-tests"
mkdir -p "$OUT"

INC="-I$ROOT/codemp -I$ROOT/shared -I$ROOT/build-linux/shared"
FLAGS="-std=gnu99 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -DARCH_STRING=\"x86_64\" -D_GAME"
QSHARED="$ROOT/shared/qcommon/q_string.c $ROOT/codemp/qcommon/q_shared.c $ROOT/shared/qcommon/q_math.c $ROOT/shared/qcommon/q_color.c"
FAIL=0

run() {
	echo "== $1"
	"$OUT/$1" || FAIL=1
}

# Fase 1: listas de cvars, limites de rede, acentos
gcc $FLAGS $INC -o "$OUT/cad_phase1_test" \
	"$ROOT/tests/cadence/cad_phase1_test.c" "$ROOT/codemp/game/cad_shared.c" $QSHARED -lm \
	-Wl,--unresolved-symbols=ignore-all 2>/dev/null
run cad_phase1_test

# Fase 2: regra de bloqueio (funções puras) e estados do jogador
gcc $FLAGS $INC -o "$OUT/cad_block_test" \
	"$ROOT/tests/cadence/cad_block_test.c" "$ROOT/codemp/game/cad_block.c" "$ROOT/codemp/game/cad_shared.c" $QSHARED -lm
run cad_block_test

# Fase 2: pmove do mod, quadro a quadro
gcc $FLAGS $INC -o "$OUT/cad_pmove_test" \
	"$ROOT/tests/cadence/cad_pmove_test.c" "$ROOT/codemp/game/bg_cadence.c" "$ROOT/codemp/game/cad_block.c" \
	"$ROOT/codemp/game/cad_shared.c" $QSHARED -lm
run cad_pmove_test

# /cad_info com o código real do servidor e um motor falso.
# Os callbacks do jogo base que não interessam ao teste ficam sem ligação.
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_GAME $INC -I"$ROOT/codemp/game" -o "$OUT/cad_info_test" \
	"$ROOT/tests/cadence/cad_info_test.c" "$ROOT/codemp/game/cad_main.c" "$ROOT/codemp/game/g_cvar.c" \
	"$ROOT/codemp/game/cad_block.c" "$ROOT/codemp/game/cad_shared.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>/dev/null
run cad_info_test

# Fase 2: CAD_SaberHit (efeitos no defensor e no atacante) com o código real do servidor
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_GAME $INC -I"$ROOT/codemp/game" -o "$OUT/cad_hit_test" \
	"$ROOT/tests/cadence/cad_hit_test.c" "$ROOT/codemp/game/cad_main.c" "$ROOT/codemp/game/g_cvar.c" \
	"$ROOT/codemp/game/cad_block.c" "$ROOT/codemp/game/cad_shared.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>/dev/null
run cad_hit_test

[ "$FAIL" = 0 ] && echo "TUDO OK" || { echo "HOUVE FALHAS"; exit 1; }
