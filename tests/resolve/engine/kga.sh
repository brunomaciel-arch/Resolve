T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }; ss(){ import -window root /tmp/dg/$1.png; }; mkdir -p /tmp/dg
at -22; xdotool key j; at 0; xdotool key 1; at 1.8; xdotool keydown w; at 3.2; xdotool keyup w; ss a0
for i in 0 1 2 3 4 5 6 7; do
 b=$(python3 -c "print(4+$i*3)")
 at $b; xdotool mousedown 3
 [ $i = 2 ] && for k in 1 2 3 4 5 6; do sleep .08; ss f$k; done
 at $(python3 -c "print($b+0.85)"); xdotool mouseup 3; xdotool mousedown 1; [ $i = 1 ] && { sleep .15; ss a_hit; }
 at $(python3 -c "print($b+1.3)"); xdotool mouseup 1
 at $(python3 -c "print($b+2.4)"); xdotool keydown w; sleep .25; xdotool keyup w
done
at 25; xdotool key 8; at 30; xdotool key slash
