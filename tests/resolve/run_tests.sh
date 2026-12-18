#!/bin/sh
# RESOLVE — compila e roda os testes fora do jogo.
# Uso (na raiz do OpenJK, depois de configurar build-linux com cmake):
#   sh tests/resolve/run_tests.sh
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUT="${TMPDIR:-/tmp}/resolve-tests"
rm -rf "$OUT"; mkdir -p "$OUT"

INC="-I$ROOT/codemp -I$ROOT/shared -I$ROOT/build-linux/shared"
FLAGS="-std=gnu99 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -DARCH_STRING=\"x86_64\" -D_GAME"
QSHARED="$ROOT/shared/qcommon/q_string.c $ROOT/codemp/qcommon/q_shared.c $ROOT/shared/qcommon/q_math.c $ROOT/shared/qcommon/q_color.c"
FAIL=0

run() {
	echo "== $1"
	[ -x "$OUT/$1" ] || { echo "FALHOU: $1 não compilou"; FAIL=1; return; }
	"$OUT/$1" || FAIL=1
}

# Fase 1: listas de cvars, limites de rede, acentos
gcc $FLAGS $INC -o "$OUT/rs_phase1_test" \
	"$ROOT/tests/resolve/rs_phase1_test.c" "$ROOT/codemp/game/rs_shared.c" $QSHARED -lm \
	-Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_phase1_test

# Fase 2: regra de bloqueio (funções puras) e estados do jogador
gcc $FLAGS $INC -o "$OUT/rs_block_test" \
	"$ROOT/tests/resolve/rs_block_test.c" "$ROOT/codemp/game/rs_block.c" "$ROOT/codemp/game/rs_shared.c" $QSHARED -lm
run rs_block_test

# Fase 2: pmove do mod, quadro a quadro
gcc $FLAGS $INC -o "$OUT/rs_pmove_test" \
	"$ROOT/tests/resolve/rs_pmove_test.c" "$ROOT/codemp/game/bg_resolve.c" "$ROOT/codemp/game/rs_block.c" \
	"$ROOT/codemp/game/rs_shared.c" $QSHARED -lm
run rs_pmove_test

# /rs_info com o código real do servidor e um motor falso.
# Os callbacks do jogo base que não interessam ao teste ficam sem ligação.
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_GAME $INC -I"$ROOT/codemp/game" -o "$OUT/rs_info_test" \
	"$ROOT/tests/resolve/rs_info_test.c" "$ROOT/codemp/game/rs_main.c" "$ROOT/codemp/game/rs_bot.c" "$ROOT/codemp/game/g_cvar.c" \
	"$ROOT/codemp/game/rs_block.c" "$ROOT/codemp/game/rs_shared.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_info_test

# Fases 2 a 4: RS_SaberHit (efeitos no defensor e no atacante) e a IA dos bots, com o código real do servidor
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_GAME $INC -I"$ROOT/codemp/game" -o "$OUT/rs_hit_test" \
	"$ROOT/tests/resolve/rs_hit_test.c" "$ROOT/codemp/game/rs_main.c" "$ROOT/codemp/game/rs_bot.c" "$ROOT/codemp/game/g_cvar.c" \
	"$ROOT/codemp/game/rs_block.c" "$ROOT/codemp/game/rs_shared.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_hit_test

# Fase 3: HUD do cliente (eventos, etiquetas, flash, cvars) com um motor falso
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_CGAME $INC -I"$ROOT/codemp/cgame" -o "$OUT/rs_hud_test" \
	"$ROOT/tests/resolve/rs_hud_test.c" "$ROOT/codemp/cgame/cg_resolve_hud.c" "$ROOT/codemp/game/rs_shared.c" "$ROOT/codemp/game/bg_weapons.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_hud_test

# Fase 5: menu de opções e presets, conferidos contra o parser de menus do jogo
echo "== menu_check"
python3 "$ROOT/tests/resolve/menu_check.py" "$ROOT" || FAIL=1

# 0.5.1: aba RESOLVE no menu de teclas
echo "== controls_check"
python3 "$ROOT/tests/resolve/controls_check.py" "$ROOT" || FAIL=1

[ "$FAIL" = 0 ] && echo "TUDO OK" || { echo "HOUVE FALHAS"; exit 1; }
