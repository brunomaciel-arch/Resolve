T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }; ss(){ import -window root /tmp/d3/$1.png; }; mkdir -p /tmp/d3
at -22; xdotool key j
at 0; xdotool key 1; at 2; ss c0
at 8; xdotool key v; at 11.5; ss c_start; at 12; xdotool key 5; at 13; ss c_trans; xdotool key 6; at 14; ss c_hide; xdotool key 7
at 15; xdotool key 2; at 16; ss c_inside; xdotool click 1; at 18; ss c_inside2; xdotool key v
at 24; ss c_watch; at 31; ss c_after; at 32.5; xdotool key v; ss c_after2; xdotool keydown w; at 34; xdotool keyup w; xdotool key v; ss c_after3
at 38; xdotool key slash
