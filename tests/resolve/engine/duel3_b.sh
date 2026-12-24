T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }; ss(){ import -window root /tmp/d3/$1.png; }; mkdir -p /tmp/d3
at -22; xdotool key j
at 0; xdotool key 1; at 1.5; xdotool keydown w; at 3; xdotool keyup w; at 3.8; ss b0
at 8; xdotool key v; at 10.3; xdotool key e; at 11; ss b_start; at 14; ss b_mid
at 31; ss b_lose; at 42; xdotool key slash
