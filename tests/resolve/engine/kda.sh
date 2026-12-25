T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }
at -22; xdotool key j; at 0; xdotool key 1; at 1.8; xdotool keydown w; at 3.2; xdotool keyup w; at 3.4; xdotool key g; at 3.6; [ -z "$NOGUARD" ] && xdotool mousedown 3
[ -n "$CLASH" ] && { i=0; while [ $i -lt 26 ]; do at $(python3 -c "print(4.5+$i*1.6)"); xdotool mousedown 1; sleep .15; xdotool mouseup 1; i=$((i+1)); done; }
[ -n "$CLASH" ] || for i in $(seq 1 44); do at $((i+4)); [ -n "$NOHEAL" ] || xdotool key g; done
at 48.5; xdotool mouseup 3; at 50; xdotool key slash
