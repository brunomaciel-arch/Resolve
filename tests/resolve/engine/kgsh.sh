T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }
at -12; xdotool key j; at 1; xdotool key 1; at 2; [ -n "$GUN" ] && { xdotool key g; sleep 1; xdotool key $GUN; }
at 4.5; xdotool mousedown ${AIM:-3}; sleep .6; xdotool mousedown 1; sleep 3; import -window root /tmp/sh_$OUT.png; at 16; xdotool mouseup 1; xdotool mouseup ${AIM:-3}
at 18; xdotool key slash
