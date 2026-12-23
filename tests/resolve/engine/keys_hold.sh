s() { sleep 0.05; import -window root /tmp/hk/$1.png; }
rm -rf /tmp/hk; mkdir -p /tmp/hk
sleep 17; s 00_aceso
xdotool key 1; sleep 0.6; s 01_toque_apagou
sleep 3.6; s 02_sozinho_cinto
xdotool click 1; sleep 0.25; s 03_ataque_acende
sleep 1.5; xdotool keydown 1; sleep 1.0; s 04_segurando; sleep 0.8; s 05_segurando_mais; xdotool keyup 1
sleep 0.4; xdotool mousedown 1; sleep 0.25; s 06_soco; xdotool mouseup 1
sleep 1.2; xdotool key 1; sleep 0.9; s 07_toque_saca
sleep 0.5; xdotool mousedown 1; sleep 0.12; xdotool keydown 1; xdotool mouseup 1; sleep 0.15; s 08_finta; sleep 1.2; s 09_finta_tecla_presa; xdotool keyup 1
sleep 0.5; xdotool keydown 1; sleep 1; xdotool keyup 1; sleep 0.4; xdotool keydown v; sleep 1.0; s 10_bloqueio_saca; xdotool keyup v
sleep 0.5; xdotool key slash
