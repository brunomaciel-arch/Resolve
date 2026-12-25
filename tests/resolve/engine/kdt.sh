T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }
at -12; xdotool key j; at 1; xdotool key 1
i=0; while [ $i -lt 14 ]; do at $(python3 -c "print(4.5+$i*3)"); xdotool keydown t; sleep .3; [ $i = 3 ] && import -window root /tmp/thr1.png; xdotool keyup t; i=$((i+1)); done
at 50; xdotool key slash
