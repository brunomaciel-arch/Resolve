T=$(cat /tmp/T0); at() { python3 -c "import time,sys;time.sleep(max(0,$T+$1-time.time()))"; }
at -22; xdotool key j; at 0; xdotool key 1; at 4; xdotool mousedown 3; at 17; xdotool mouseup 3; at 19; xdotool key slash
