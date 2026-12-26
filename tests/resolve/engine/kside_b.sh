T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }
at -12; xdotool key j; at 1; xdotool key 1;  at 2.2; xdotool keydown w; at 4.4; xdotool keyup w
i=0; while [ $i -lt 5 ]; do at $(python3 -c "print(5+$i*1.6)"); xdotool keydown $SIDE; xdotool mousedown 1; sleep .05;  xdotool keyup $SIDE; sleep .1; xdotool mouseup 1; [ $SIDE = a ] && O=d || O=a; at $(python3 -c "print(6+$i*1.6)"); xdotool keydown $O; sleep .05; xdotool keyup $O; xdotool keydown w; sleep .3; xdotool keyup w; i=$((i+1)); done; at 26; xdotool key slash
