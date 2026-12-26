T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }
at -22; xdotool key j; at 0; xdotool key 1; at 1.8; xdotool keydown w; at 3.2; xdotool keyup w; at 3.6; xdotool mousedown 3
( at 5.7; xdotool keydown s; at 10; xdotool keyup s ) &
at 5; i=0; while [ $i -lt 60 ]; do xdotool key v; sleep .1; i=$((i+1)); done; at 26; xdotool key slash
