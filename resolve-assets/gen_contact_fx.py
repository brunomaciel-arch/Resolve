#!/usr/bin/env python3
"""RESOLVE — efeitos do contato das lâminas (effects/rs/contact_*.efx).

Um jato de fagulhas na direção do golpe, algumas soltas que caem, e um brilho
curto no cruzamento. Só usa imagens do próprio Resolve (gfx/rs).
Uso: python3 resolve-assets/gen_contact_fx.py
"""
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "pk3", "effects", "rs")

#            jato        velocidade  abertura  soltas     brilho  vida
KINDS = {
    "block":   ((9, 13),  (150, 270), 0.55, (4, 7),    (9, 13),  (110, 230)),
    "perfect": ((20, 28), (190, 380), 0.75, (10, 16),  (18, 24), (150, 330)),
    "poor":    ((5, 8),   (90, 190),  0.45, (2, 4),    (6, 9),   (90, 170)),
    "clash":   ((15, 21), (160, 320), 0.95, (8, 12),   (14, 19), (130, 280)),
}


def tail(count, speed, spread, life, size, length, gravity, back):
    lo, hi = speed
    s = int(hi * spread)
    return f"""Tail
{{
	spawnFlags			rgbComponentInterpolation
	count				{count[0]} {count[1]}
	life				{life[0]} {life[1]}
	velocity			{int(lo * back)} {-s} {-s} {hi} {s} {s}
	gravity				{gravity[0]} {gravity[1]}
	rgb
	{{
		start			1 1 0.92 1 0.9 0.65
		end				1 0.42 0.08
		flags			linear
	}}
	alpha
	{{
		start			1
		end				0
		flags			nonlinear
		parm			55
	}}
	size
	{{
		start			{size[0]} {size[1]}
		end				0.1
		flags			linear
	}}
	length
	{{
		start			{length[0]} {length[1]}
		end				1 2
		flags			linear
	}}
	shaders
	[
		gfx/rs/spark
	]
}}
"""


def glow(size):
    return f"""Particle
{{
	life				70 90
	rgb
	{{
		start			1 0.95 0.85
		end				0.8 0.4 0.15
		flags			linear
	}}
	size
	{{
		start			{size[0]} {size[1]}
		end				{size[0] // 3}
		flags			linear
	}}
	shaders
	[
		gfx/rs/saber_glow
	]
}}
"""


def main():
    os.makedirs(OUT, exist_ok=True)
    for name, (jet, speed, spread, loose, size, life) in KINDS.items():
        text = "repeatDelay				1\n\n"
        text += tail(jet, speed, spread, life, (0.7, 1.2), (6, 13), (-120, -260), 1.0) + "\n"
        text += tail(loose, (speed[0] // 3, speed[1] // 3), 1.1, (life[0] * 2, life[1] * 2), (0.6, 0.9), (2.5, 5), (-420, -620), -0.6) + "\n"
        text += glow(size)
        with open(os.path.join(OUT, f"contact_{name}.efx"), "w", newline="\r\n") as f:
            f.write(text)


if __name__ == "__main__":
    main()
