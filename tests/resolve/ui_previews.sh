#!/bin/sh
# RESOLVE — prévias dos menus novos, desenhadas pelo código de verdade (ui_shared.c + ui_rs.c)
# Uso (na raiz do OpenJK): sh tests/resolve/ui_previews.sh <pasta de saída> [largura altura]
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUTDIR="${1:-/tmp/rs-previews}"; W="${2:-1920}"; H="${3:-1080}"
BIN="${TMPDIR:-/tmp}/rs_ui_preview"
mkdir -p "$OUTDIR"
INC="-I$ROOT/codemp -I$ROOT/shared -I$ROOT/build-linux/shared -I$ROOT/codemp/ui"
gcc -std=gnu99 -w -g -O1 -DARCH_STRING=\"x86_64\" -DUI_BUILD $INC -o "$BIN" "$ROOT/tests/resolve/rs_ui_preview.c" \
	"$ROOT/codemp/ui/ui_shared.c" "$ROOT/codemp/ui/ui_rs.c" "$ROOT/shared/qcommon/q_string.c" "$ROOT/codemp/qcommon/q_shared.c" \
	"$ROOT/shared/qcommon/q_math.c" "$ROOT/shared/qcommon/q_color.c" -lm -Wl,--unresolved-symbols=ignore-all || exit 1
P="$ROOT/resolve-assets/pk3"; M="$P/ui/rs"
shot() { # nome idioma arquivo menu foco grupos...
	n=$1; shift; l=$1; shift; f=$1; shift; m=$1; shift
	"$BIN" "$P" "$OUTDIR/$n.dump" "$W" "$H" "$l" "$M/$f" "$m" "$@" || { echo "FALHOU: $n"; return 1; }
	python3 "$ROOT/tests/resolve/ui_preview.py" "$P" "$OUTDIR/$n.dump" "$OUTDIR/$n.png" "$W" "$H" > /dev/null
}
shot 01_principal_pt pt main.menu main nav_servers
shot 02_principal_en en main.menu main nav_resolve
shot 03_teclas_resolve_pt pt settings.menu controlsMenu rs_defaultkeys -keys_move keys_resolve
shot 04_tela_pt pt settings.menu setup_menu -
shot 05_jogo_dentro_pt pt ingame.menu ingame resolve
RS_OVERLAY="$ROOT/resolve-assets/orig/ui/jamp/ingame_player2.menu:ingame_player2" shot 25_tela_antiga_por_cima_pt pt ingame.menu ingame -
shot 06_resolve_pt pt resolve.menu resolve card_hardcore
shot 38_camera_jogo_pt pt ingame.menu ingame_camera cam_0
shot 39_camera_resolve_en en resolve.menu resolve campre_ombro -rs_rules rs_camera
shot 07_resolve_hud_en en resolve.menu resolve - -rs_rules rs_hud
shot 08_sair_pt pt quit.menu quitMenu btn_0
shot 09_teclas_en en settings.menu controlsMenu tab_keys_action -keys_move keys_action
shot 10_som_en en settings.menu setup_menu - -set_video -set_apply set_sound
shot 11_servidores_pt pt servers.menu joinserver serverlist
shot 12_servers_en en servers.menu joinserver col_4
shot 17_criar_partida_pt pt create.menu createserver maplist
shot 18_personagem_pt pt character.menu playerMenu headlist
shot 19_personalizar_pt pt character.menu playerMenu2 - -torso -lower
shot 20_sabre_en en character.menu saberMenu - -saber -saber2
RS_CVARS="ui_saber_type=dual;ui_saber_color=rgb;ui_saber2_color=rgb;ui_rsRgbShow=d12" shot 40_sabre_rgb_dois_pt pt character.menu saberMenu greenicon -saber -saber2
RS_CVARS="ui_saber_color=rgb;ui_rsRgbShow=s1;ui_rsR1=255;ui_rsG1=110;ui_rsB1=180" shot 41_sabre_rgb_um_pt pt character.menu saberMenu rgb_g -saber -saber2
RS_CVARS="rs_trail=3;rs_trailTimeSharp=10;ui_saber_color=purple" shot 44_sabre_preciso_pt pt character.menu saberMenu trail -saber -saber2
RS_CVARS="rs_styleMain=0;rs_stylePair=2;ui_rsStyleShow=1" shot 45_estilos_classico_en en character.menu saberMenu style_0 -saber -saber2
RS_CVARS="rs_styleMain=4;rs_stylePair=1;ui_rsStyleShow=2" shot 46_estilos_desann_pt pt character.menu saberMenu style_4 -saber -saber2
RS_CVARS="rs_styleMain=6;rs_pistolStyle=5;ui_rsStyleShow=3" shot 51_estilos_pistola_pt pt character.menu saberMenu style_6 -saber -saber2
shot 42_efeitos_pt pt resolve.menu resolve fx_7 -rs_rules rs_fx
shot 43_effects_en en resolve.menu resolve fx_1 -rs_rules rs_fx
shot 44_crosshair_en en resolve.menu resolve cross_5 -rs_rules rs_crosshair
shot 45_mira_pt pt resolve.menu resolve crosslist -rs_rules rs_crosshair
shot 47_armas_pt pt resolve.menu resolve guns_1 -rs_rules rs_guns
shot 48_firearms_en en resolve.menu resolve guns_6 -rs_rules rs_guns
RS_CVARS="rs_styleMain=6;rs_pistolStyle=5;rs_pistolPose=1;rs_pistolCam=0" shot 49_sabre_pistola_pt pt resolve.menu resolve pistol_4 -rs_rules rs_pistol
RS_CVARS="rs_styleMain=6;rs_pistolStyle=4;rs_pistolPose=2;rs_pistolCam=1" shot 50_saber_pistol_en en resolve.menu resolve pistol_5 -rs_rules rs_pistol
RS_CVARS="rs_duelView=1;rs_msgDuelWin=Boa luta, {nome}!" shot 52_duelos_pt pt resolve.menu resolve duel_1 -rs_rules rs_duel
RS_CVARS="rs_duelView=0;rs_msgDuelWin=Good fight, {name}!" shot 53_duels_en en resolve.menu resolve duel_6 -rs_rules rs_duel
shot 26_personagem_jogo_pt pt ingame_char.menu ingame_player headlist -applyjoin
shot 27_sabre_jogo_pt pt ingame_char.menu ingame_saber redicon -saber -saber2
shot 28_forca_pt pt ingame_char.menu ingame_playerforce setfp_push -darkpowers -darkpowers_team -lightpowers_team
shot 29_adicionar_bot_pt pt ingame_team.menu ingame_addbot botname
shot 30_avancado_pt pt create.menu advancedcreateserver -
shot 31_jogo_rapido_pt pt create.menu quickgame maplist
shot 32_info_servidor_pt pt popups.menu serverinfo_popmenu -
shot 33_achar_jogador_en en popups.menu findplayer_popmenu -
shot 34_senha_pt pt popups.menu password_request doneText
shot 35_erro_pt pt popups.menu error_popmenu -
shot 21_demos_pt pt demos.menu demo demolist
shot 22_equipe_pt pt ingame_team.menu ingame_join team_7
shot 23_votar_pt pt ingame_team.menu ingame_vote yes
shot 24_pedir_votacao_pt pt ingame_team.menu ingame_callvote tab_cv_map -cv_misc cv_map
shot 13_conexao_pt pt main.menu @connect
shot 14_connect_en en main.menu @connect
# tela de carregamento do mapa (cgame)
LBIN="${TMPDIR:-/tmp}/rs_load_preview"
gcc -std=gnu99 -w -g -O1 -DARCH_STRING=\"x86_64\" -D_CGAME -I$ROOT/codemp -I$ROOT/shared -I$ROOT/build-linux/shared -I$ROOT/codemp/cgame \
	-o "$LBIN" "$ROOT/tests/resolve/rs_load_preview.c" "$ROOT/codemp/cgame/cg_resolve_load.c" "$ROOT/shared/qcommon/q_string.c" \
	"$ROOT/codemp/qcommon/q_shared.c" "$ROOT/shared/qcommon/q_math.c" "$ROOT/shared/qcommon/q_color.c" -lm -Wl,--unresolved-symbols=ignore-all || exit 1
for spec in 15_carregando_pt:pt:5 16_loading_en:en:7; do
	n=${spec%%:*}; r=${spec#*:}; l=${r%%:*}; st=${r##*:}
	"$LBIN" "$P" "$OUTDIR/$n.dump" "$W" "$H" "$l" "$st" && python3 "$ROOT/tests/resolve/ui_preview.py" "$P" "$OUTDIR/$n.dump" "$OUTDIR/$n.png" "$W" "$H" > /dev/null
done
for spec in 36_placar_pt:pt:ffa 37_scoreboard_team_en:en:team; do	# placar (TAB)
	n=${spec%%:*}; r=${spec#*:}; l=${r%%:*}; mode=${r##*:}
	RS_SCORE=$mode "$LBIN" "$P" "$OUTDIR/$n.dump" "$W" "$H" "$l" && python3 "$ROOT/tests/resolve/ui_preview.py" "$P" "$OUTDIR/$n.dump" "$OUTDIR/$n.png" "$W" "$H" > /dev/null
done
echo "prévias em $OUTDIR"
PF="ui_rsPfWho=0;ui_rsPfMainKills=128;ui_rsPfMainDuels=14/21;ui_rsPfKills=128;ui_rsPfDuels=14/21;ui_rsPfDuelsPct=67% dos duelos;ui_rsPfPerfect=342;ui_rsPfPerfectPct=23% dos bloqueios;ui_rsPfStreak=9;ui_rsPfDeaths=74;ui_rsPfKD=1.73;ui_rsPfDecisive=31;ui_rsPfShots=26;ui_rsPfWon=14;ui_rsPfTotal=21;ui_rsPfDuelStreak=5;ui_rsPfClean=2;name=Peregrino;model=serath/default"
RS_CVARS="$PF" shot 50_perfil_pt pt character.menu playerProfile who_0
RS_CVARS="$PF" shot 51_perfil_jogo_en en ingame_char.menu ingame_profile reset_yes -pf_reset pf_confirm
RS_CVARS="$PF" shot 52_principal_perfil_pt pt main.menu main player
shot 53_resolve_guarda_pt pt resolve.menu resolve feel_1 -rs_rules rs_feel
shot 54_resolve_arena_pt pt resolve.menu resolve arena_go -rs_rules rs_arena
shot 55_resolve_duelos_pt pt resolve.menu resolve - -rs_rules rs_duel
shot 56_resolve_teclas_pt pt resolve.menu resolve - -rs_rules rs_keys
