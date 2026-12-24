"""
RESOLVE — clipes, animações e capturas de divulgação a partir de vídeos do Photo mode.

Diferente do make_trailer.py (feito para uma gravação de tela com a HUD): aqui os
vídeos vêm do gravador do Photo mode, 1920x1080 a 60 quadros, com a câmera livre.
O corte acompanha o duelo por pontos marcados à mão (TRACKS: quadro, centro x,
centro y, largura do corte). A câmera lenta repete quadros inteiros (1/2 ou 1/3 da
velocidade): misturar quadros duplica as lâminas. O som vai na mesma velocidade.

Uso, na raiz do repositório:
    python3 resolve-assets/github/make_clips.py <pasta dos vídeos e fotos> <pasta de saída> [stills|video]
Os tempos valem para os vídeos resolve_duel4_2026-12-23_23-19-12, _23-21-04 e _23-23-10.
Precisa de ffmpeg, numpy, scipy e opencv-python.
"""
import os
import subprocess
import sys

import cv2
import numpy as np
from scipy.interpolate import PchipInterpolator

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
SRC, OUT = sys.argv[1], sys.argv[2]
LOGO = os.path.join(ROOT, "resolve-assets", "art", "out", "splash_logo_preview.png")
CLIPS = {1: "resolve_duel4_2026-12-23_23-19-12.avi", 2: "resolve_duel4_2026-12-23_23-21-04.avi", 3: "resolve_duel4_2026-12-23_23-23-10.avi"}
FULLW, FULLH, FPS = 1920, 1080, 60
W, H = 1920, 800		# 2,4:1
RATE = 44100

# quadro do vídeo: centro x, centro y, largura do corte (altura = largura / 2,4)
TRACKS = {
	1: [(60, 1060, 560, 1250), (75, 1060, 560, 1200), (90, 1080, 560, 1350), (105, 1140, 570, 1450), (120, 1230, 560, 1450), (135, 1080, 640, 1300),
		(150, 1130, 640, 1250), (165, 1095, 590, 1250), (180, 960, 640, 1200), (195, 865, 660, 1300), (210, 760, 690, 1800), (225, 730, 600, 1560),
		(240, 870, 540, 1420), (255, 950, 560, 1200), (270, 950, 540, 1250), (285, 760, 600, 1500), (300, 660, 560, 1350)],
	2: [(0, 960, 540, 1920), (30, 1020, 590, 1920), (45, 1130, 660, 1880), (60, 1200, 800, 1300), (75, 1380, 830, 1200), (90, 1400, 840, 1250), (105, 1370, 820, 1300)],
	3: [(0, 870, 450, 1400), (15, 820, 460, 1400), (30, 800, 440, 1500), (45, 790, 460, 1700), (60, 790, 540, 1500), (75, 790, 540, 1500), (90, 800, 650, 1500),
		(180, 765, 680, 1500), (195, 870, 660, 1400), (210, 900, 760, 1500), (225, 810, 765, 1500), (240, 800, 765, 1450), (255, 690, 750, 1560),
		(285, 700, 620, 1700), (300, 675, 610, 1350), (315, 700, 600, 1200), (330, 720, 650, 1250), (338, 720, 670, 1300), (347, 720, 630, 1220), (360, 730, 640, 1250)],
}

# (vídeo, quadro inicial, quadro final, velocidade); sequências separadas por None
SHOTS = [
	(2, 28, 54, 1), (2, 54, 76, 1 / 3), (2, 76, 92, 1 / 2), None,
	(3, 8, 28, 1), (3, 28, 52, 1 / 3), (3, 52, 74, 1 / 2), None,
	(1, 172, 188, 1 / 2), (1, 188, 204, 1 / 3), (1, 204, 248, 1), (1, 248, 274, 1 / 3), None,
	(3, 186, 206, 1), (3, 206, 232, 1 / 3), (3, 232, 258, 1 / 2), None,
	(3, 296, 324, 1 / 2), (3, 324, 360, 1 / 3),
]
END_CARD = 2.6


def ff(*args):
	subprocess.run(["ffmpeg", "-v", "error", "-y"] + list(args), check=True)


def path_of(clip):
	return os.path.join(SRC, CLIPS[clip])


def curve_lut():
	x = (np.arange(256, dtype=np.float32) / 255.0) ** 0.79
	s = np.clip(x + 0.13 * np.sin((x - 0.5) * np.pi) * (1 - np.abs(2 * x - 1)) * 1.6, 0, 1)
	r = np.clip(s * 1.02 + 0.006 * s ** 0.6, 0, 1)
	b = np.clip(s * 0.985 + 0.03 * (1 - s) ** 2.2, 0, 1)
	return (np.stack([b, s, r], -1)[:, None, :] * 255).astype(np.uint8)


LUT = curve_lut()


def vignette(w, h):
	yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
	r = np.sqrt(((xx - w / 2) / (w * 0.62)) ** 2 + ((yy - h / 2) / (h * 0.75)) ** 2)
	v = np.clip(1.0 - 0.32 * np.clip(r - 0.45, 0, 1) ** 1.4, 0, 1)
	return cv2.merge([(v * 255).astype(np.uint8)] * 3)


VIGN = {}


def grade(img):
	h, w = img.shape[:2]
	img = cv2.LUT(img, LUT)
	small = cv2.resize(img, (w // 4, h // 4), interpolation=cv2.INTER_AREA)
	bright = cv2.inRange(small, (0, 0, 175), (255, 255, 255))
	glow = cv2.GaussianBlur(cv2.bitwise_and(small, small, mask=bright), (0, 0), 7 * w / 1920)
	img = cv2.addWeighted(img, 1.0, cv2.resize(glow, (w, h), interpolation=cv2.INTER_LINEAR), 0.30, 0)
	if (w, h) not in VIGN:
		VIGN[(w, h)] = vignette(w, h)
	return cv2.multiply(img, VIGN[(w, h)], scale=1 / 255.0)


def unmark(fr):
	"""Tira a marca RESOLVE do canto: no corte em movimento ela deslizaria pela tela. A marca volta no cartão final."""
	x0, y0, x1, y1 = 1740, 1010, 1900, 1062
	roi = fr[y0:y1, x0:x1]
	base = cv2.medianBlur(roi, 31)
	mask = (cv2.absdiff(roi, base).max(axis=2) > 10).astype(np.uint8)
	mask = cv2.dilate(mask, np.ones((5, 5), np.uint8))
	fr[y0:y1, x0:x1] = cv2.inpaint(roi, mask, 4, cv2.INPAINT_TELEA)
	return fr


def read_range(clip, a, b):
	raw = subprocess.run(["ffmpeg", "-v", "error", "-i", path_of(clip), "-vf", "select='between(n\\,%d\\,%d)'" % (a, b), "-vsync", "0",
						  "-f", "rawvideo", "-pix_fmt", "bgr24", "-"], capture_output=True, check=True).stdout
	return np.frombuffer(raw, np.uint8).reshape(-1, FULLH, FULLW, 3).copy()


def tracker(clip):
	t = np.array(TRACKS[clip], np.float64)
	return [PchipInterpolator(t[:, 0], t[:, k]) for k in (1, 2, 3)]


def view(fr, cx, cy, cw, w=W, h=H):
	cw = min(cw, FULLW)
	ch = cw * h / w
	x0, y0 = np.clip(cx - cw / 2, 0, FULLW - cw), np.clip(cy - ch / 2, 0, FULLH - ch)
	z = w / cw
	out = cv2.warpAffine(fr, np.float32([[z, 0, -x0 * z], [0, z, -y0 * z]]), (w, h), flags=cv2.INTER_CUBIC, borderMode=cv2.BORDER_REPLICATE)
	if z > 1.05:	# devolve a nitidez perdida no aumento
		out = cv2.addWeighted(out, 1.45, cv2.GaussianBlur(out, (0, 0), 1.4), -0.45, 0)
	return out


def audio(clip, a, b, n):
	"""O som do trecho, esticado para durar n quadros (mais grave na câmera lenta)."""
	raw = subprocess.run(["ffmpeg", "-v", "error", "-i", path_of(clip), "-vn", "-ac", "2", "-ar", str(RATE), "-f", "s16le", "-"], capture_output=True, check=True).stdout
	s = np.frombuffer(raw, np.int16).reshape(-1, 2).astype(np.float32)
	i0, i1 = int(a / 60 * RATE), min(int(b / 60 * RATE), len(s) - 1)
	pos = np.linspace(i0, i1, int(n / FPS * RATE), endpoint=False)
	return np.stack([np.interp(pos, np.arange(len(s)), s[:, c]) for c in (0, 1)], 1)


def sequences():
	seq, cur = [], []
	for s in SHOTS + [None]:
		if s is None:
			seq.append(cur)
			cur = []
		else:
			cur.append(s)
	return seq


def render_seq(shots):
	frames, snd = [], []
	for clip, a, b, sp in shots:
		src = [unmark(f) for f in read_range(clip, a, b + 1)]
		cx, cy, cw = tracker(clip)
		n = int(round((b - a) / 60 / sp * FPS))
		for i in range(n):
			p = i * sp * 60 / FPS
			frames.append(grade(view(src[min(int(p + 1e-6), len(src) - 1)], cx(a + p), cy(a + p), cw(a + p))))
		snd.append(audio(clip, a, b, n))
	return frames, np.concatenate(snd)


def fade(frames, snd, nin=8, nout=10):
	for k in range(nin):
		frames[k] = cv2.convertScaleAbs(frames[k], alpha=(k + 1) / (nin + 1))
	for k in range(nout):
		frames[-1 - k] = cv2.convertScaleAbs(frames[-1 - k], alpha=(k + 1) / (nout + 1))
	m = int(0.12 * RATE)
	snd[:m] *= np.linspace(0, 1, m)[:, None]
	snd[-m:] *= np.linspace(1, 0, m)[:, None]


def end_card():
	logo = cv2.imread(LOGO)
	out = []
	n = int(END_CARD * FPS)
	for i in range(n):
		t = i / (n - 1)
		cw = 1920 / (1.06 - 0.06 * (1 - (1 - t) ** 2))
		out.append(cv2.convertScaleAbs(view(logo, 960, 560, cw), alpha=min(1.0, t / 0.3)))
	return out


def write(name, frames, snd):
	wav, mp4 = os.path.join(OUT, name + ".s16"), os.path.join(OUT, name + ".mp4")
	np.clip(snd, -32768, 32767).astype(np.int16).tofile(wav)
	p = subprocess.Popen(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "%dx%d" % (W, H), "-r", str(FPS), "-i", "-",
						  "-f", "s16le", "-ar", str(RATE), "-ac", "2", "-i", wav, "-c:v", "libx264", "-preset", "medium", "-crf", "18", "-pix_fmt", "yuv420p",
						  "-c:a", "aac", "-b:a", "192k", "-shortest", "-movflags", "+faststart", mp4], stdin=subprocess.PIPE)
	for f in frames:
		p.stdin.write(cv2.cvtColor(f, cv2.COLOR_BGR2RGB).tobytes())
	p.stdin.close()
	assert p.wait() == 0
	os.remove(wav)
	print(name, len(frames), "quadros, %.1f s" % (len(frames) / FPS), flush=True)
	return mp4


def gif(mp4, out, width=640, fps=20):
	ff("-i", mp4, "-vf", "fps=%d,scale=%d:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=224:stats_mode=full[p];"
	   "[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle" % (fps, width), "-loop", "0", out)


# fotos do Photo mode (nome de saída: arquivo) e quadros dos vídeos (vídeo, quadro, centro x, centro y) em tamanho real
PHOTOS = {"photo_guard": "e80d13f0-image.jpg", "photo_block": "3b5f33d2-image.jpg", "photo_parry": "55818a57-image.jpg", "photo_window": "d62ed8b0-image.jpg"}
GRABS = {"duel_cross": (1, 196, 860, 640), "duel_sparks": (3, 346, 740, 620), "duel_counter": (3, 227, 800, 720), "duel_window": (1, 262, 960, 520)}


def stills():
	images = os.path.join(ROOT, "docs", "images")
	for name, f in PHOTOS.items():
		im = grade(cv2.imread(os.path.join(SRC, f)))
		cv2.imwrite(os.path.join(OUT, "resolve_" + name + ".jpg"), im, [cv2.IMWRITE_JPEG_QUALITY, 94])
		cv2.imwrite(os.path.join(images, name + ".jpg"), cv2.resize(im, (1280, 720), interpolation=cv2.INTER_AREA), [cv2.IMWRITE_JPEG_QUALITY, 88])
	for name, (clip, n, cx, cy) in GRABS.items():
		im = grade(view(unmark(read_range(clip, n, n)[0]), cx, cy, 1280, 1280, 720))
		cv2.imwrite(os.path.join(OUT, "resolve_" + name + ".jpg"), im, [cv2.IMWRITE_JPEG_QUALITY, 94])
	print("capturas prontas")


def loops():
	"""O duelo inteiro em WebP animado para o README (cor completa e bem menor que GIF) e um GIF por sequência para fóruns."""
	clips = [os.path.join(OUT, "clip_%d.mp4" % k) for k in range(1, 6)]
	ff(*sum([["-i", c] for c in clips], []), "-filter_complex", "concat=n=%d:v=1,fps=24,scale=960:-2:flags=lanczos" % len(clips),
	   "-c:v", "libwebp_anim", "-lossless", "0", "-q:v", "86", "-compression_level", "6", "-loop", "0", os.path.join(ROOT, "docs", "images", "duel.webp"))
	for k, c in enumerate(clips):
		gif(c, os.path.join(OUT, "resolve_duel_%d.gif" % (k + 1)))


def video():
	allf, alls = [], []
	for k, shots in enumerate(sequences()):
		f, s = render_seq(shots)
		fade(f, s)
		write("clip_%d" % (k + 1), f, s)
		allf += f
		alls.append(s)
	allf += end_card()
	alls.append(np.zeros((int(END_CARD * RATE), 2), np.float32))
	mp4 = write("resolve_1.2.0_trailer", allf, np.concatenate(alls))
	ff("-i", mp4, "-vf", "pad=1920:1080:0:140:black", "-c:v", "libx264", "-preset", "medium", "-crf", "18", "-pix_fmt", "yuv420p", "-c:a", "copy",
	   "-movflags", "+faststart", os.path.join(OUT, "resolve_1.2.0_trailer_1080p.mp4"))


if __name__ == "__main__":
	os.makedirs(OUT, exist_ok=True)
	what = sys.argv[3] if len(sys.argv) > 3 else ""
	if what != "stills":
		video()
		loops()
	if what != "video":
		stills()
