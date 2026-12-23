s() { import -window root /tmp/hk/$1.png; }
rm -rf /tmp/hk; mkdir -p /tmp/hk
kick() { [ -n "$1" ] && xdotool keydown $1; [ -n "$1" ] && sleep 0.12; xdotool mousedown 2; sleep 0.1; xdotool mouseup 2; sleep 0.28; s $2; [ -n "$1" ] && xdotool keyup $1; sleep 1.3; }
sleep 17; xdotool key p; xdotool keydown 1; sleep 1.2; xdotool keyup 1; sleep 0.5; s 00_maos
kick "" 01_parado; kick w 02_frente; kick s 03_tras; kick a 04_esq; kick d 05_dir
xdotool mousedown 1; sleep 0.25; s 06_soco; xdotool mouseup 1; sleep 1
kick c 07_agachado
xdotool keydown space; sleep 0.45; xdotool keyup space; xdotool mousedown 2; sleep 0.1; xdotool mouseup 2; sleep 0.25; s 08_ar; sleep 1.5
xdotool mousedown 2; sleep 1.9; s 09_segurando; xdotool mouseup 2; sleep 1.2; s 10_depois
xdotool key 1; sleep 1.3; kick "" 11_com_sabre
xdotool key p; xdotool key slash
