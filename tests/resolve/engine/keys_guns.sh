s() { import -window root /tmp/hk/$1.png; }
rm -rf /tmp/hk; mkdir -p /tmp/hk
sleep 17; xdotool key p; xdotool key g; sleep 0.6; xdotool key 3; sleep 0.35; s 00_troca; sleep 2.2; s 01_baixa
xdotool mousedown 1; sleep 0.25; s 02_soco; xdotool mouseup 1; sleep 0.9
xdotool mousedown 2; sleep 0.1; xdotool mouseup 2; sleep 0.28; s 03_chute; sleep 1.3
xdotool mousedown 3; sleep 0.5; s 04_mira
xdotool mousedown 1; sleep 0.35; s 05_tiro; xdotool mouseup 1; sleep 0.5
xdotool mousedown 2; sleep 0.35; s 06_especial; xdotool mouseup 2; sleep 0.8
xdotool keydown a; sleep 0.5; s 07_mira_correndo; xdotool keyup a; sleep 0.4
xdotool keydown d; sleep 0.5; xdotool keyup d; sleep 0.2
xdotool mouseup 3; sleep 0.6; s 08_abaixou
sleep 6; s 09_coldre_costas
xdotool mousedown 1; sleep 0.25; s 10_soco_livre; xdotool mouseup 1; sleep 1
xdotool mousedown 3; sleep 0.12; s 11_volta; sleep 0.4; xdotool mouseup 3; sleep 0.3
xdotool key 2; sleep 1.2; xdotool mousedown 3; sleep 0.4; xdotool mousedown 2; sleep 0.6; s 12_carga; sleep 0.7; s 13_carga_cheia; xdotool mouseup 2; sleep 0.8; xdotool mouseup 3
sleep 6.5; s 14_coldre_pistola
xdotool key p; xdotool key slash
