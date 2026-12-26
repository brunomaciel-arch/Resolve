T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }
at -22; xdotool key j; at 0; xdotool key 1; at 3.4; xdotool key g; at 3.6; xdotool mousedown 3
for i in $(seq 1 44); do at $((i+4)); xdotool key g; [ $i = 9 ] && import -window root /tmp/ad_a1.png; [ $i = 10 ] && xdotool key p;  [ $i = 12 ] && import -window root /tmp/ad_a2.png; [ $i = 28 ] && import -window root /tmp/ad_a3.png; [ $i = 36 ] && xdotool key p; [ $i = 39 ] && import -window root /tmp/ad_a4.png; done
xdotool mouseup 3; at 50; xdotool key slash
