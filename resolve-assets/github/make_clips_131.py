"""
RESOLVE 1.3.1 — clipes e fotos do duelo isolado, do Saber & Blaster Pistol, do gancho e do Perfil.

Usa as funções do make_clips.py (mesmo corte 2,4:1, mesma cor, câmera lenta sem misturar
quadros) com os vídeos e fotos que o Bruno gravou no Photo mode em 25 e 26/12/2026.

    python3 resolve-assets/github/make_clips_131.py <pasta dos vídeos e fotos> <pasta de saída> [stills|video]
"""
import os
import sys

import cv2
import numpy as np

import make_clips as mc

mc.CLIPS = {1: "resolve_ffa4_2026-12-25_21-20-19.avi", 2: "resolve_ffa4_2026-12-25_21-21-00.avi", 3: "resolve_ffa4_2026-12-26_16-35-18.avi"}


def grade(img):
	"""O brilho dos duelistas já estoura no vídeo: só contraste e vinheta, sem o reforço de brilho do make_clips."""
	h, w = img.shape[:2]
	if (w, h) not in mc.VIGN:
		mc.VIGN[(w, h)] = mc.vignette(w, h)
	return cv2.multiply(cv2.convertScaleAbs(img, alpha=0.96, beta=-3), mc.VIGN[(w, h)], scale=1 / 255.0)


mc.TRACKS = {
	1: [(36, 1010, 620, 1250), (48, 990, 600, 1250), (60, 937, 680, 1250), (72, 896, 710, 1200), (84, 911, 690, 1200), (96, 1057, 780, 1250), (108, 1172, 780, 1350), (120, 1172, 780, 1350)],
	2: [(0, 780, 660, 1750), (12, 950, 650, 1550), (24, 1100, 680, 1350), (36, 1200, 680, 1250), (48, 1170, 690, 1200), (60, 1040, 670, 1250), (72, 910, 665, 1300), (84, 805, 620, 1250),
		(96, 765, 520, 1200), (240, 1047, 615, 1250), (252, 1245, 667, 1350), (264, 1385, 771, 1400), (276, 1286, 823, 1300), (288, 1042, 833, 1250), (300, 1020, 755, 1200),
		(312, 953, 703, 1150), (324, 984, 600, 1100), (336, 1005, 560, 1050), (348, 1040, 540, 1050)],
	3: [(0, 925, 540, 1500), (24, 930, 600, 1700), (48, 880, 600, 1900), (66, 860, 600, 1920), (300, 820, 600, 1900), (324, 880, 640, 1850), (348, 980, 600, 1700), (360, 1042, 530, 1550),
		(396, 990, 460, 1500), (432, 976, 510, 1550), (460, 976, 520, 1550)],
}
SETS = {
	"duel_dimension": [(2, 8, 56, 1), (2, 56, 82, 1 / 3), (2, 82, 94, 1 / 2), None, (1, 50, 62, 1), (1, 62, 90, 1 / 3), (1, 90, 112, 1)],
	"pistol": [(3, 2, 64, 1), None, (3, 302, 344, 1), (3, 344, 372, 1 / 2), (3, 372, 444, 1)],
}
# foto: (arquivo, corte x, y, largura, altura ou None)
PHOTOS = {
	"photo_pistol": ("623d7536-image.jpg", None), "photo_pistol_far": ("26d8354d-image.jpg", None), "photo_holdout": ("921e1589-image.jpg", None),
	"photo_duel_white": ("63338120-image.jpg", None), "photo_duel_close": ("2e7a0fc3-image.jpg", None),
	"photo_grapple": ("98bc09ec-image.jpg", (280, 225, 1360, 765)), "menu_profile": ("4cc487f8-image.jpg", None), "menu_ingame": ("5a590ac7-image.jpg", None),
}
IMAGES = os.path.join(mc.ROOT, "docs", "images")


def stills():
	for name, (f, crop) in PHOTOS.items():
		im = cv2.imread(os.path.join(mc.SRC, f))
		if crop:
			x, y, w, h = crop
			im = im[y:y + h, x:x + w]
		if name.startswith("photo"):
			im = grade(im) if "duel" in name else mc.grade(im)
		cv2.imwrite(os.path.join(mc.OUT, "resolve_" + name + ".jpg"), im, [cv2.IMWRITE_JPEG_QUALITY, 94])
		cv2.imwrite(os.path.join(IMAGES, name + ".jpg"), cv2.resize(im, (1280, 720), interpolation=cv2.INTER_AREA), [cv2.IMWRITE_JPEG_QUALITY, 88])


def video():
	for name, shots in SETS.items():
		mc.SHOTS = shots
		graded, mc.grade = mc.grade, grade if name.startswith("duel") else mc.grade
		allf, alls = [], []
		for seq in mc.sequences():
			f, s = mc.render_seq(seq)
			mc.fade(f, s, 5, 5)
			allf += f
			alls.append(s)
		mc.grade = graded
		mp4 = mc.write("resolve_" + name, allf, np.concatenate(alls))
		mc.ff("-i", mp4, "-vf", "fps=24,scale=880:-2:flags=lanczos", "-c:v", "libwebp_anim", "-lossless", "0", "-q:v", "78", "-compression_level", "6", "-loop", "0",
			  os.path.join(IMAGES, name + ".webp"))
		mc.gif(mp4, os.path.join(IMAGES, name + ".gif"), 540, 12)


if __name__ == "__main__":
	os.makedirs(mc.OUT, exist_ok=True)
	what = sys.argv[3] if len(sys.argv) > 3 else ""
	if what != "video":
		stills()
	if what != "stills":
		video()
