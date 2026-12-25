T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }
at -12; xdotool key j; at 1; xdotool key 1; [ -n "$FAR" ] || { at 2.2; xdotool keydown w; }; at 3.4; for s in $STYLE; do xdotool key l; sleep .6; done
[ -n "$FAR" ] || xdotool keydown w
i=0; while [ $i -lt 26 ]; do at $(python3 -c "print(4.5+$i*1.6)"); xdotool mousedown ${BTN:-1}; sleep ${HOLD:-.15}; xdotool mouseup ${BTN:-1}; i=$((i+1)); done
xdotool keyup w; at 50; xdotool key slash
