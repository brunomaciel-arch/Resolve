sleep 17; xdotool key grave; sleep .4; xdotool type "rs_menu crosshair"; xdotool key Return; sleep .4; xdotool key grave; sleep 1.2
import -window root /tmp/hx0.png
xdotool mousemove 0 0; sleep .3; xdotool key Escape; sleep 1
xdotool key grave; sleep .3; for c in "rs_crosshair minha" "rs_crosshairColor 1" "rs_crosshairR 255" "rs_crosshairG 80"; do xdotool type "$c"; xdotool key Return; sleep .2; done; xdotool key grave; sleep 1; import -window root /tmp/hx1.png
xdotool key grave; sleep .3; for c in "rs_crosshair gfx/rs/crosshair/08_circle_dot" "rs_crosshairColor 0"; do xdotool type "$c"; xdotool key Return; sleep .2; done; xdotool key grave; sleep 1; import -window root /tmp/hx2.png
xdotool key slash
