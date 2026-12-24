T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }; ss(){ import -window root /tmp/d3/$1.png; }; mkdir -p /tmp/d3
at -22; xdotool key j
at -3; ss a_ini
at 0; xdotool key 1; at 1.5; xdotool keydown w; at 3; xdotool keyup w; ss a0
at 3.2; xdotool key e; sleep .7; ss a_calm
at 8; xdotool key v; at 9.3; xdotool key e; at 10.6; ss a_start
at 13; ss a_mid; at 17; ss a_c_inside; at 19; xdotool key v
at 22; xdotool mousedown 1; at 26; xdotool mouseup 1; ss a_fight
at 31; ss a_win; at 32.5; ss a_win2; at 36; xdotool key v; ss a_end
at 47; xdotool key slash
