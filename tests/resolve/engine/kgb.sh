T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }
at -12; xdotool key j; sleep 3; import -window root /tmp/dg/b0.png; at 1; xdotool key 1; at 2.2; xdotool keydown w; at 3.2; xdotool keyup w
for i in 0 1 2 3 4 5 6 7; do
 b=$(python3 -c "print(4+$i*3)")
 at $(python3 -c "print($b+0.3)"); xdotool mousedown 1; sleep .12; xdotool mouseup 1
 at $(python3 -c "print($b+0.75)"); for k in 1 2 3 4; do xdotool mousedown 3; sleep .12; xdotool mouseup 3; sleep .05; done; xdotool mousedown 3; sleep .5; xdotool mouseup 3
done
at 14; import -window root /tmp/dg/b1.png; at 30; xdotool key slash
