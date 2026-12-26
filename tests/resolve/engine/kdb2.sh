T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }
at -12; xdotool key j; at 1; xdotool keydown w; at 1; xdotool key 1; 
i=0; while [ $i -lt 26 ]; do at $(python3 -c "print(4.5+$i*1.6)"); xdotool mousedown 1; sleep .15; xdotool mouseup 1; [ $i = 6 ] && import -window root /tmp/ad_b2.png; [ $i = 5 ] && { xdotool keyup w; }; [ $i = 13 ] && { xdotool key p; xdotool key 1; xdotool keydown w; }; [ $i = 15 ] && import -window root /tmp/ad_b3.png; [ $i = 22 ] && import -window root /tmp/ad_b4.png;  i=$((i+1)); done
at 50; xdotool key slash
