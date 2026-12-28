#!/bin/sh
# RESOLVE — compila e roda os testes fora do jogo.
# Uso (na raiz do OpenJK, depois de configurar build-linux com cmake):
#   sh tests/resolve/run_tests.sh
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUT="${TMPDIR:-/tmp}/resolve-tests"
rm -rf "$OUT"; mkdir -p "$OUT"

INC="-I$ROOT/codemp -I$ROOT/shared -I$ROOT/build-linux/shared"
FLAGS="-std=gnu99 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -DARCH_STRING=\"x86_64\" -D_GAME"
QSHARED="$ROOT/codemp/game/rs_text.c $ROOT/shared/qcommon/q_string.c $ROOT/codemp/qcommon/q_shared.c $ROOT/shared/qcommon/q_math.c $ROOT/shared/qcommon/q_color.c"
FAIL=0
export RS_PK3="$ROOT/resolve-assets/pk3"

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
	"$ROOT/tests/resolve/rs_pmove_test.c" "$ROOT/codemp/game/bg_resolve.c" "$ROOT/codemp/game/bg_grapple.c" "$ROOT/codemp/game/rs_block.c" \
	"$ROOT/codemp/game/rs_shared.c" $QSHARED -lm
run rs_pmove_test

# /rs_info com o código real do servidor e um motor falso.
# Os callbacks do jogo base que não interessam ao teste ficam sem ligação.
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_GAME $INC -I"$ROOT/codemp/game" -o "$OUT/rs_info_test" \
	"$ROOT/tests/resolve/rs_info_test.c" "$ROOT/codemp/game/rs_main.c" "$ROOT/codemp/game/rs_dim.c" "$ROOT/codemp/game/rs_grapple.c" "$ROOT/codemp/game/rs_bot.c" "$ROOT/codemp/game/g_cvar.c" \
	"$ROOT/codemp/game/rs_block.c" "$ROOT/codemp/game/rs_shared.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_info_test

# 1.3.2: o que fica salvo na configuração (só o que a pessoa mudou; regras de outro servidor; pacotes misturados)
gcc $FLAGS $INC -o "$OUT/rs_saved_test" "$ROOT/tests/resolve/rs_saved_test.c" $QSHARED -lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error|warning" ; true
run rs_saved_test

# Fases 2 a 4: RS_SaberHit (efeitos no defensor e no atacante) e a IA dos bots, com o código real do servidor
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_GAME $INC -I"$ROOT/codemp/game" -o "$OUT/rs_hit_test" \
	"$ROOT/tests/resolve/rs_hit_test.c" "$ROOT/codemp/game/rs_main.c" "$ROOT/codemp/game/rs_dim.c" "$ROOT/codemp/game/rs_grapple.c" "$ROOT/codemp/game/rs_bot.c" "$ROOT/codemp/game/g_cvar.c" \
	"$ROOT/codemp/game/rs_block.c" "$ROOT/codemp/game/rs_shared.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_hit_test

# Fase 3: HUD do cliente (eventos, etiquetas, flash, cvars) com um motor falso
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_CGAME -DRSD_TEST $INC -I"$ROOT" -I"$ROOT/codemp/cgame" -o "$OUT/rs_hud_test" \
	"$ROOT/tests/resolve/rs_hud_test.c" "$ROOT/codemp/ui/rs_draw.c" "$ROOT/codemp/cgame/cg_resolve_hud.c" "$ROOT/codemp/cgame/cg_resolve_feel.c" "$ROOT/codemp/cgame/cg_resolve_profile.c" "$ROOT/codemp/cgame/cg_resolve_crosshair.c" "$ROOT/codemp/game/rs_shared.c" "$ROOT/codemp/game/bg_weapons.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_hud_test

# 1.0.4: Photo mode e câmera (entrar e sair, congelar, mover, foto, vídeo, limites) com um motor falso
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_CGAME -DRS_PHOTO_TEST $INC -I"$ROOT/codemp/cgame" -o "$OUT/rs_photo_test" \
	"$ROOT/tests/resolve/rs_photo_test.c" "$ROOT/codemp/cgame/cg_resolve_photo.c" "$ROOT/codemp/cgame/cg_resolve_clock.c" "$ROOT/codemp/cgame/cg_resolve_avi.c" "$ROOT/codemp/cgame/cg_resolve_hud.c" "$ROOT/codemp/cgame/cg_resolve_feel.c" "$ROOT/codemp/cgame/cg_resolve_profile.c" \
	"$ROOT/codemp/game/rs_shared.c" "$ROOT/codemp/game/bg_weapons.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
echo "== rs_photo_test"
[ -x "$OUT/rs_photo_test" ] && "$OUT/rs_photo_test" "$ROOT/resolve-assets/pk3" || { echo "FALHOU: rs_photo_test"; FAIL=1; }

# 1.0.4: lâmina e rastro (igual em qualquer taxa de quadros, limite de polígonos, RGB) e morte (ragdoll, corte)
gcc $FLAGS -O2 -U_GAME -D_CGAME $INC -I"$ROOT/codemp/cgame" -o "$OUT/rs_trail_test" \
	"$ROOT/tests/resolve/rs_trail_test.c" "$ROOT/codemp/cgame/cg_resolve_trail.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_trail_test
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_CGAME $INC -I"$ROOT/codemp/cgame" -o "$OUT/rs_death_test" \
	"$ROOT/tests/resolve/rs_death_test.c" "$ROOT/codemp/cgame/cg_resolve_death.c" "$ROOT/codemp/cgame/cg_resolve_trail.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_death_test

# 1.1.0: coldre (guardar sozinho, segurar a tecla do sabre)
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_CGAME $INC -I"$ROOT/codemp/cgame" -o "$OUT/rs_holster_test" \
	"$ROOT/tests/resolve/rs_holster_test.c" "$ROOT/codemp/game/rs_shared.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_holster_test

# 1.1.0: conjuntos de estilo (Desann e Tavion) e limite de combo
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_GAME $INC -I"$ROOT/codemp/game" -o "$OUT/rs_style_test" \
	"$ROOT/tests/resolve/rs_style_test.c" "$ROOT/codemp/game/rs_styles.c" "$ROOT/codemp/game/bg_resolve.c" "$ROOT/codemp/game/rs_shared.c" "$ROOT/codemp/game/rs_block.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_style_test

# 1.3.0: dimensões e duelos isolados, no servidor e no cliente
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_GAME $INC -I"$ROOT/codemp/game" -o "$OUT/rs_dim_test" \
	"$ROOT/tests/resolve/rs_dim_test.c" "$ROOT/codemp/game/rs_dim.c" "$ROOT/codemp/game/rs_grapple.c" "$ROOT/codemp/game/rs_shared.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_dim_test
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_CGAME $INC -I"$ROOT/codemp/cgame" -o "$OUT/rs_dim_cg_test" \
	"$ROOT/tests/resolve/rs_dim_cg_test.c" "$ROOT/codemp/cgame/cg_resolve_duel.c" "$ROOT/codemp/game/rs_shared.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_dim_cg_test

# 1.3.0: gancho no servidor (lançar, prender, soltar, quando pode)
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_GAME $INC -I"$ROOT/codemp/game" -o "$OUT/rs_grapple_test" \
	"$ROOT/tests/resolve/rs_grapple_test.c" "$ROOT/codemp/game/rs_grapple.c" "$ROOT/codemp/game/rs_shared.c" $QSHARED \
	-lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_grapple_test

# 1.1.1: lista de personagens
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -DUI_BUILD $INC -I"$ROOT/codemp/ui" -o "$OUT/rs_models_test" \
	"$ROOT/tests/resolve/rs_models_test.c" "$ROOT/codemp/ui/ui_rs_models.c" $QSHARED -lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_models_test

# 1.1.1: miras (lista do menu)
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -DUI_BUILD $INC -I"$ROOT/codemp/ui" -o "$OUT/rs_crosshair_test" \
	"$ROOT/tests/resolve/rs_crosshair_test.c" "$ROOT/codemp/ui/ui_rs_crosshair.c" $QSHARED -lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_crosshair_test

# 1.1.0: o mesmo mod no OpenJK e no EternalJK (tabelas dos motores) e o lançador do Windows
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -DUI_BUILD -DRS_TEST_UI $INC -I"$ROOT/codemp/ui" -o "$OUT/rs_engine_ui_test" \
	"$ROOT/tests/resolve/rs_engine_test.c" "$ROOT/codemp/ui/ui_rs_engine.c" $QSHARED -lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_engine_ui_test
gcc -std=gnu99 -w -DARCH_STRING=\"x86_64\" -D_CGAME $INC -I"$ROOT/codemp/cgame" -o "$OUT/rs_engine_cg_test" \
	"$ROOT/tests/resolve/rs_engine_test.c" "$ROOT/codemp/cgame/cg_resolve_engine.c" $QSHARED -lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
run rs_engine_cg_test
gcc -std=gnu99 -Wall -Wextra -I"$ROOT/tests/resolve/fakewin" -o "$OUT/rs_launcher_test" "$ROOT/tests/resolve/rs_launcher_test.c"
run rs_launcher_test
gcc -std=gnu99 -Wall -Wextra -g -fsanitize=address,undefined -o "$OUT/rs_cfg_test" "$ROOT/tests/resolve/rs_cfg_test.c"
run rs_cfg_test

# módulos compilados sem função faltando (o motor recusaria carregar)
echo "== símbolos dos módulos"
for m in game/jampgame cgame/cgame ui/ui; do
	f="$ROOT/build-linux/codemp/${m}x86_64.so"
	[ -f "$f" ] || continue
	if ldd -r "$f" 2>/dev/null | grep "undefined symbol"; then echo "FALHOU: $m"; FAIL=1; fi
done

# Fase 5: menu de opções e presets, conferidos contra o parser de menus do jogo
echo "== menu_check"
python3 "$ROOT/tests/resolve/menu_check.py" "$ROOT" || FAIL=1

# 0.5.1: aba RESOLVE no menu de teclas
echo "== controls_check"
python3 "$ROOT/tests/resolve/controls_check.py" "$ROOT" || FAIL=1

# 0.6.0: interface nova — textos, scripts, grupos, listas; e cada menu carregado pelo
# leitor de menus do jogo (ui_shared.c) e desenhado pelo ui_rs.c, sem erro de leitura
echo "== ui_check"
python3 "$ROOT/tests/resolve/ui_check.py" "$ROOT" || FAIL=1
echo "== ui_load (leitor de menus do jogo + desenho)"
INCUI="$INC -I$ROOT/codemp/ui"
gcc -std=gnu99 -w -O1 -DARCH_STRING=\"x86_64\" -DUI_BUILD $INCUI -o "$OUT/rs_ui_preview" "$ROOT/tests/resolve/rs_ui_preview.c" \
	"$ROOT/codemp/ui/ui_shared.c" "$ROOT/codemp/ui/ui_rs.c" $QSHARED -lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
UIOK=0
for spec in main.menu:main servers.menu:joinserver create.menu:createserver character.menu:playerMenu character.menu:playerMenu2 \
	character.menu:saberMenu demos.menu:demo ingame_team.menu:ingame_join ingame_team.menu:ingame_vote ingame_team.menu:ingame_callvote \
	settings.menu:setup_menu settings.menu:controlsMenu ingame.menu:ingame ingame.menu:ingame_camera \
	ingame_settings.menu:ingame_setup ingame_settings.menu:ingame_controls resolve.menu:resolve quit.menu:quitMenu leave.menu:ingame_leave \
	ingame_char.menu:ingame_player ingame_char.menu:ingame_player2 ingame_char.menu:ingame_saber \
	ingame_char.menu:ingame_playerforce ingame_team.menu:ingame_addbot create.menu:advancedcreateserver create.menu:quickgame \
	popups.menu:password_popmenu popups.menu:password_request popups.menu:createfavorite_popmenu popups.menu:serverinfo_popmenu \
	popups.menu:findplayer_popmenu popups.menu:error_popmenu; do
	f=${spec%%:*}; m=${spec##*:}
	for lang in en pt; do
		log=$("$OUT/rs_ui_preview" "$ROOT/resolve-assets/pk3" "$OUT/ui.dump" 1920 1080 $lang "$ROOT/resolve-assets/pk3/ui/rs/$f" $m - 2>&1)
		if [ $? -ne 0 ] || echo "$log" | grep -q "ERROR"; then echo "FALHOU: $m ($lang): $log" | head -3; UIOK=1; fi
		[ -s "$OUT/ui.dump" ] || { echo "FALHOU: $m ($lang) não desenhou nada"; UIOK=1; }
	done
	for res in "1600 900" "1366 768" "1280 720" "2560 1440"; do	# 1.3.1: nenhuma letra esticada (o OpenJK errava abaixo de 960 linhas)
		"$OUT/rs_ui_preview" "$ROOT/resolve-assets/pk3" /dev/null $res en "$ROOT/resolve-assets/pk3/ui/rs/$f" $m - >/dev/null 2>&1 || { echo "FALHOU: $m em $res"; UIOK=1; }
	done
done
"$OUT/rs_ui_preview" "$ROOT/resolve-assets/pk3" "$OUT/ui.dump" 1920 1080 en "$ROOT/resolve-assets/pk3/ui/rs/main.menu" @rgb || UIOK=1	# 1.0.4: cor livre
for lang in en pt; do	# 0.6.1: tela de conexão
	"$OUT/rs_ui_preview" "$ROOT/resolve-assets/pk3" "$OUT/ui.dump" 1920 1080 $lang "$ROOT/resolve-assets/pk3/ui/rs/main.menu" @connect >/dev/null 2>&1 \
		&& grep -q "gfx/rs/load/duel" "$OUT/ui.dump" || { echo "FALHOU: tela de conexão ($lang)"; UIOK=1; }
done
for spec in resolve.menu:resolve character.menu:playerMenu character.menu:playerMenu2 ingame_char.menu:ingame_player ingame_char.menu:ingame_player2; do	# 1.2.1: grade de imagens com o mouse
	for res in "1920 1080" "1600 900" "1366 768" "1280 720" "3840 2160" "1024 768" "2560 1080" "1280 800" "3440 1440"; do
		RS_GRID=1 "$OUT/rs_ui_preview" "$ROOT/resolve-assets/pk3" /dev/null $res en "$ROOT/resolve-assets/pk3/ui/rs/${spec%%:*}" ${spec##*:} - 2>/dev/null || { echo "FALHOU: grade de ${spec##*:} em $res"; UIOK=1; }
	done
done
[ "$UIOK" = 0 ] && echo "32 menus x 2 idiomas e a tela de conexão carregados e desenhados sem erro" || FAIL=1

# 0.6.2: marca de abertura gravada com o nome que o shader do jogo usa
echo "== png_pot (o leitor de PNG do motor recusa lados que não são potência de dois)"
python3 - "$ROOT/resolve-assets/pk3" <<'PYEOF' || FAIL=1
import glob, struct, sys
bad = 0
for f in sorted(glob.glob(sys.argv[1] + "/**/*.png", recursive=True)):
	w, h = struct.unpack(">II", open(f, "rb").read()[16:24])
	if w & (w - 1) or h & (h - 1):
		print("FALHOU: %s tem %dx%d" % (f, w, h)); bad = 1
import os
if not os.path.isfile(sys.argv[1] + "/menu/splash.jpg"):	# abertura do jogo (R_Splash): a marca do Resolve
	print("FALHOU: falta menu/splash.jpg no pk3"); bad = 1
print("png: %s" % ("ok" if not bad else "falhas"))
sys.exit(bad)
PYEOF


# 0.6.1: tela de carregamento do mapa (cgame) com o código de verdade
echo "== load_screen"
gcc -std=gnu99 -w -O1 -DARCH_STRING=\"x86_64\" -D_CGAME $INC -I"$ROOT/codemp/cgame" -o "$OUT/rs_load_preview" "$ROOT/tests/resolve/rs_load_preview.c" \
	"$ROOT/codemp/cgame/cg_resolve_load.c" $QSHARED -lm -Wl,--unresolved-symbols=ignore-all 2>&1 | grep -E "error" ; true
LOK=0
for lang in en pt; do
	"$OUT/rs_load_preview" "$ROOT/resolve-assets/pk3" /dev/null 1600 900 $lang 4 >/dev/null 2>&1 || { echo "FALHOU: carregamento $lang em 1600x900"; LOK=1; }
	for stage in 0 4 8; do
		"$OUT/rs_load_preview" "$ROOT/resolve-assets/pk3" "$OUT/load.dump" 1920 1080 $lang $stage >/dev/null 2>&1 || { echo "FALHOU: carregamento $lang etapa $stage"; LOK=1; }
		grep -q "levelshots/mp/duel1" "$OUT/load.dump" && grep -q "fonts/rs_dispb" "$OUT/load.dump" || { echo "FALHOU: carregamento sem foto ou fonte ($lang $stage)"; LOK=1; }
	done
	# textos vindos do strings.txt no idioma certo
	if [ $lang = pt ]; then "$OUT/rs_load_preview" "$ROOT/resolve-assets/pk3" "$OUT/load.dump" 1920 1080 pt 3 >/dev/null 2>&1; fi
done
for mode in ffa team; do	# 1.0: placar (TAB) no desenho do Resolve
	for lang in en pt; do
		RS_SCORE=$mode "$OUT/rs_load_preview" "$ROOT/resolve-assets/pk3" "$OUT/score.dump" 1920 1080 $lang >/dev/null 2>&1 \
			&& grep -q "fonts/rs_text" "$OUT/score.dump" || { echo "FALHOU: placar $mode $lang"; LOK=1; }
	done
done
[ "$LOK" = 0 ] && echo "tela de carregamento: 2 idiomas x 3 etapas; placar: 2 modos x 2 idiomas" || FAIL=1

[ "$FAIL" = 0 ] && echo "TUDO OK" || { echo "HOUVE FALHAS"; exit 1; }
