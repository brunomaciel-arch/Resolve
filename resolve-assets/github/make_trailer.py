"""
RESOLVE — trailer curto e imagens do README a partir de uma gravação do jogo.

Cortes (SHOTS, em segundos do vídeo), câmera lenta com mistura de quadros,
aproximação lenta, tremor nos clarões, cor de cinema (sombras frias, luzes
quentes), brilho nos sabres, profundidade de campo radial (foco no duelo) e
vinheta. Fecha com a marca da abertura.

Uso (na raiz do repositório, com resolve-assets/art/out/splash_logo_preview.png gerado):
    python3 resolve-assets/github/make_trailer.py <gravação.mp4>
Gera: dist/trailer.mp4 (2,4:1), dist/trailer_1080p.mp4 (16:9 com faixas),
docs/images/trailer.gif, hero_perfect.jpg, hero_clash.jpg e social-preview.png.
Os tempos de SHOTS e HEROES valem para a gravação de 20/12/2026 (OpenJK__MP__2026-12-20_22-45-45.mp4).
Precisa de ffmpeg, numpy, opencv-python e pycairo (com a fonte Rajdhani instalada).
"""
import os
import subprocess
import sys

import cv2
import numpy as np

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
SRC = sys.argv[1] if len(sys.argv) > 1 else ""
OUT = os.path.join(ROOT, "dist", "trailer")
IMAGES = os.path.join(ROOT, "docs", "images")
LOGO = os.path.join(ROOT, "resolve-assets", "art", "out", "splash_logo_preview.png")
# quadros parados: (nome, início da leitura, quadro a 48 fps, foco x, deslocamento extra)
HEROES = [("hero_perfect", 97.96, 3, 960), ("hero_clash", 185.46, 3, 900)]
FPS_IN = 48000 / 1001
FPS = 24
W, H = 1536, 640			# 2,4:1
FULLW, FULLH = 1920, 1080

# (início, fim, velocidade, foco x, foco y) em segundos do vídeo e pixels do quadro inteiro
SHOTS = [
	(96.95, 97.72, 1.00, 960, 600),
	(97.72, 98.42, 0.33, 960, 590),		# perfeito: clarão e lâminas cruzadas
	(98.42, 99.45, 1.00, 960, 610),		# contra-ataque
	(46.70, 46.98, 1.00, 960, 600),
	(46.98, 47.45, 0.40, 930, 600),		# perfeito de novo
	(47.72, 48.30, 0.45, 960, 610),		# o bot devolve: PARRIED
	(172.45, 173.10, 0.45, 900, 620),	# choque
	(185.38, 186.05, 0.45, 900, 600),	# lâminas cruzadas com faíscas
]
END_CARD = 2.6

# ---------------------------------------------------------------------------
# cor
def curve_lut():
	x = (np.arange(256, dtype=np.float32) / 255.0) ** 0.82	# levanta os meios-tons
	s = x + 0.18 * np.sin((x - 0.5) * np.pi) * (1 - np.abs(2 * x - 1)) * 1.6	# contraste em S
	s = np.clip(s, 0, 1)
	r = np.clip(s * 1.04 + 0.012 * (s ** 0.6), 0, 1)
	g = np.clip(s * 1.00, 0, 1)
	b = np.clip(s * 0.92 + 0.07 * (1 - s) ** 2.2, 0, 1)		# sombras frias, luzes quentes
	lut = np.stack([b, g, r], -1)[:, None, :]	# BGR
	return (lut * 255).astype(np.uint8)


LUT = curve_lut()

yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)


def radial(cx, cy, rx, ry):
	return np.sqrt(((xx - cx) / rx) ** 2 + ((yy - cy) / ry) ** 2)


VIGN = np.clip(1.0 - 0.45 * np.clip(radial(W / 2, H / 2, W * 0.62, H * 0.75) - 0.35, 0, 1) ** 1.4, 0, 1)
VIGN = cv2.merge([VIGN, VIGN, VIGN])
DOF = np.clip((radial(W / 2, H * 0.52, W * 0.34, H * 0.46) - 0.6) / 0.9, 0, 1) ** 1.3	# 0 no foco, 1 nas bordas
DOF3 = cv2.merge([DOF, DOF, DOF])


def grade(img):
	img = cv2.LUT(img, LUT)
	small = cv2.resize(img, (W // 4, H // 4), interpolation=cv2.INTER_AREA)
	# profundidade de campo: fundo e bordas desfocados
	bg = cv2.GaussianBlur(small, (0, 0), 3.2)
	bg = cv2.resize(bg, (W, H), interpolation=cv2.INTER_LINEAR)
	f = img.astype(np.float32) * (1 - DOF3) + bg.astype(np.float32) * DOF3
	# brilho dos sabres e dos clarões
	hsv = cv2.cvtColor(small, cv2.COLOR_BGR2HSV)
	bright = cv2.inRange(hsv, (0, 0, 200), (180, 255, 255))
	glow = cv2.bitwise_and(small, small, mask=bright)
	glow = cv2.GaussianBlur(glow, (0, 0), 6)
	glow = cv2.resize(glow, (W, H), interpolation=cv2.INTER_LINEAR).astype(np.float32)
	f = f + glow * 0.38
	f = f * VIGN
	return np.clip(f, 0, 255).astype(np.uint8)


# ---------------------------------------------------------------------------
def read_range(t0, t1):
	n = int((t1 - t0) * FPS_IN) + 3
	cmd = ["ffmpeg", "-v", "error", "-ss", "%.3f" % t0, "-i", SRC, "-frames:v", str(n),
		   "-f", "rawvideo", "-pix_fmt", "bgr24", "-"]
	raw = subprocess.run(cmd, capture_output=True, check=True).stdout
	fr = np.frombuffer(raw, np.uint8).reshape(-1, FULLH, FULLW, 3)
	return fr


def view(frame, cx, cy, zoom, dx, dy):
	cw, ch = W / zoom, H / zoom
	x0 = np.clip(cx - cw / 2 + dx, 0, FULLW - cw)
	y0 = np.clip(cy - ch / 2 + dy, 0, FULLH - ch)
	M = np.float32([[zoom, 0, -x0 * zoom], [0, zoom, -y0 * zoom]])
	return cv2.warpAffine(frame, M, (W, H), flags=cv2.INTER_LINEAR)


def shot_frames(t0, t1, speed, cx, cy, idx):
	src = read_range(t0, t1)
	n = max(1, int(round((t1 - t0) / speed * FPS)))
	out = []
	rng = np.random.default_rng(idx)
	shake = 0.0
	prev_lum = None
	for i in range(n):
		p = i * speed / FPS * FPS_IN
		a = int(np.floor(p))
		b = min(a + 1, len(src) - 1)
		a = min(a, len(src) - 1)
		w = p - np.floor(p)
		fr = src[a] if w < 0.02 or a == b else cv2.addWeighted(src[a], 1 - w, src[b], w, 0)
		lum = float(cv2.resize(fr, (64, 36)).mean())
		if prev_lum is not None and lum - prev_lum > 9:
			shake = 10.0	# clarão: tremor
		prev_lum = lum
		shake *= 0.78
		dx, dy = rng.normal(0, 1, 2) * shake
		zoom = 1.25 * (1.0 + 0.06 * i / max(1, n - 1))	# aproximação lenta
		out.append(grade(view(fr, cx, cy, zoom, dx, dy)))
	return out


def fade(frames, nin=4, nout=4):
	for k in range(min(nin, len(frames))):
		frames[k] = cv2.convertScaleAbs(frames[k], alpha=(k + 1) / (nin + 1))
	for k in range(min(nout, len(frames))):
		frames[-1 - k] = cv2.convertScaleAbs(frames[-1 - k], alpha=(k + 1) / (nout + 1))
	return frames


def end_card(path_logo):
	logo = cv2.imread(path_logo)	# 1920x1080 da abertura
	n = int(END_CARD * FPS)
	out = []
	for i in range(n):
		t = i / (n - 1)
		z = 1.06 - 0.06 * (1 - (1 - t) ** 2)	# afasta devagar
		cw, ch = 1920 / z, 1920 / z * H / W
		x0, y0 = (1920 - cw) / 2, 560 - ch / 2
		M = np.float32([[W / cw, 0, -x0 * W / cw], [0, W / cw, -y0 * W / cw]])
		f = cv2.warpAffine(logo, M, (W, H), flags=cv2.INTER_LINEAR)
		a = min(1.0, t / 0.35)
		out.append(cv2.convertScaleAbs(f, alpha=a))
	return out


def ff(*args):
	subprocess.run(["ffmpeg", "-v", "error", "-y"] + list(args), check=True)


def main():
	os.makedirs(OUT, exist_ok=True)
	frames = []
	for k, (t0, t1, sp, cx, cy) in enumerate(SHOTS):
		fr = shot_frames(t0, t1, sp, cx, cy, k)
		# corte seco dentro da mesma sequência, fade entre sequências
		first_of_seq = k in (0, 3, 6, 7)
		last_of_seq = k in (2, 5, 6, 7)
		fade(fr, 4 if first_of_seq else 0, 4 if last_of_seq else 0)
		frames += fr
		print("plano", k, len(fr), "quadros", flush=True)
	seq_end = sum(int(round((t1 - t0) / sp * FPS)) for t0, t1, sp, _, _ in SHOTS[:6])	# fim da 2a sequência
	frames += end_card(LOGO)
	raw = os.path.join(OUT, "frames.raw")
	with open(raw, "wb") as f:
		for fr in frames:
			f.write(fr.tobytes())
	mp4 = os.path.join(ROOT, "dist", "trailer.mp4")
	ff("-f", "rawvideo", "-pix_fmt", "bgr24", "-s", "%dx%d" % (W, H), "-r", str(FPS), "-i", raw,
	   "-c:v", "libx264", "-preset", "slow", "-crf", "17", "-pix_fmt", "yuv420p", "-movflags", "+faststart", mp4)
	ff("-i", mp4, "-vf", "scale=1920:800:flags=lanczos,pad=1920:1080:0:140:black", "-c:v", "libx264", "-preset", "slow",
	   "-crf", "18", "-pix_fmt", "yuv420p", "-movflags", "+faststart", os.path.join(ROOT, "dist", "trailer_1080p.mp4"))
	# GIF do README: só as duas primeiras sequências (até ~9 MB)
	ff("-i", mp4, "-vf", "trim=end_frame=%d,fps=12,scale=720:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=160:stats_mode=diff[p];"
	   "[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle" % seq_end, "-loop", "0", os.path.join(IMAGES, "trailer.gif"))
	os.remove(raw)
	# quadros parados
	for name, t0, k, cx in HEROES:
		fr = read_range(t0, t0 + 0.1)[k]
		cv2.imwrite(os.path.join(IMAGES, name + ".jpg"), grade(view(fr, cx, 600, 1.25, 0, 0)), [cv2.IMWRITE_JPEG_QUALITY, 92])
	# imagem de compartilhamento: o choque com o duelo à direita
	name, t0, k, cx = HEROES[1]
	fr = read_range(t0, t0 + 0.1)[k]
	side = os.path.join(OUT, "social_scene.jpg")
	cv2.imwrite(side, grade(view(fr, cx - 200, 600, 1.25, 0, 0))[:, 256:256 + 1280], [cv2.IMWRITE_JPEG_QUALITY, 93])
	subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "make_social.py"), side,
					os.path.join(IMAGES, "social-preview.png")], check=True)
	print("total", len(frames), "quadros,", len(frames) / FPS, "s")


if __name__ == "__main__":
	main()
