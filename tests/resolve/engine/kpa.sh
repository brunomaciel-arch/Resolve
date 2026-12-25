T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }; ss(){ import -window root /tmp/dg/$1.png; }; mkdir -p /tmp/dg; rm -f /tmp/dg/*
at -22; xdotool key j; at 0; xdotool key 1; at 1.8; xdotool keydown w; at 3.2; xdotool keyup w
at 5; xdotool mousedown 1; at 5.3; xdotool key e; at 5.6; ss p1; at 6.3; ss p2; at 7; xdotool mouseup 1; at 8.2; ss p3
at 9; xdotool keydown x; at 9.6; ss p4; xdotool keyup x
at 15; xdotool key 1; at 21.2; ss g1; at 21.5; ss g2; at 22.5; ss g3; at 26; xdotool key 8
at 30; xdotool key slash
