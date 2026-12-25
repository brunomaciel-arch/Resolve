T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }; ss(){ import -window root /tmp/dg/$1.png; }
at -12; xdotool key j; at 1; xdotool key 1; at 2.2; xdotool keydown w; at 3.2; xdotool keyup w
at 4; xdotool key e; at 6; ss q1; at 7.5; ss q2; at 11; xdotool key k; at 14; xdotool click 1; at 16; xdotool click 1; at 18; xdotool key 2; at 20; ss h0; at 21; xdotool keydown x; at 21.3; ss h1; at 21.55; ss h2; at 21.9; ss h3; at 23; ss h4; xdotool keyup x
at 30; xdotool key slash
