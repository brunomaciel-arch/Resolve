ss(){ import -window root /tmp/ar7_$1.png; }; rm -f /tmp/ar7_*
d(){ for i in $(seq 1 $1); do xdotool key Down; sleep .15; done; }
sleep 22; xdotool key j; sleep 2; xdotool key 0; xdotool key 1; for i in 1 2 3 4; do xdotool key g; sleep 1.2; done; xdotool key 0; sleep 4
xdotool key F7; sleep 1.2; d 9; xdotool key Return; sleep .6; d 5; sleep .3; ss 1; xdotool key Return; sleep 1.5; ss 2; sleep 6; ss 3
xdotool key F7; sleep 1.2; d 9; xdotool key Return; sleep .6; d 7; sleep .3; ss 4; xdotool key Return; sleep 1.5; ss 5; xdotool key 0; sleep 4
xdotool key F7; sleep 1.2; d 9; xdotool key Return; sleep .6; d 9; sleep .3; ss 6; xdotool key Return; sleep 1.5; ss 7; sleep 5; xdotool key 0; xdotool key b; sleep 1.5; ss 8; sleep 4; ss 9
xdotool key slash
