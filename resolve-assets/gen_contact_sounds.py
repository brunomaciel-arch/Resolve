#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE: sons do contato das lâminas (1.3.3), sintetizados do zero (nenhuma gravação de terceiros).

  sound/rs/blade_perfect1-3.wav, blade_normal1-3.wav, blade_poor1-3.wav, blade_clash1-3.wav

Duas fontes de energia se chocando: descarga que se sustenta (arco elétrico), o zumbido das
duas lâminas engrossando no contato e a volta ondulante ao zumbido. Sem estalo seco e sem
batida grave que cai de tom: era o que soava como martelo. É a mistura "B1, equilibrado",
escolhida pelo Bruno em 28/12/2026 entre três.

O jogo toca em 22050 Hz e reduz sem filtrar, o que dobraria o agudo para dentro do som; por
isso os arquivos já saem nessa taxa, filtrados.
Uso: python3 resolve-assets/gen_contact_sounds.py
"""
import os
import wave

import numpy as np
from scipy.signal import butter, resample_poly, sosfilt

R = 44100
KINDS = ("perfeito", "normal", "ruim", "choque")
NAMES = ("perfect", "normal", "poor", "clash")
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "pk3", "sound", "rs")

def filt(x, lo, hi, order=2):
	if lo <= 0:
		return sosfilt(butter(order, hi, "low", fs=R, output="sos"), x)
	if hi >= R / 2 - 100:
		return sosfilt(butter(order, lo, "high", fs=R, output="sos"), x)
	return sosfilt(butter(order, (lo, hi), "band", fs=R, output="sos"), x)

def norm(x):
	return x / (np.max(np.abs(x)) + 1e-9)

def rms(x):
	return x / (np.sqrt(np.mean(x[np.abs(x) > 1e-5] ** 2)) + 1e-9)

def smooth(u):
	u = np.clip(u, 0, 1)
	return u * u * (3 - 2 * u)

def swell(t, rise, hold, fall, start=0.0):	# cresce, sustenta e se desfaz
	u = t - start
	return smooth(u / rise) * np.exp(-np.clip(u - rise - hold, 0, None) / (fall * 0.42)) * (u > 0)

def wander(n, rng, rate):			# ruído lento e suave, em torno de 0
	k = int(n / R * rate) + 4
	return np.interp(np.arange(n) / R * rate, np.arange(k), rng.standard_normal(k))

def blade(t, rng, f0, bend=0.0, bend_ms=80):	# uma lâmina: motor (harmônicos suaves) e TV (zumbido áspero)
	n = len(t)
	f = f0 * (1 + bend * np.exp(-t * 1000 / bend_ms)) * (1 + 0.006 * wander(n, rng, 9))
	p = np.cumsum(f) / R + rng.uniform()
	x = np.zeros(n)
	for k, a in ((1, 1.0), (2, .85), (3, .55), (4, .50), (5, .30), (6, .26), (8, .15)):
		x += a * np.sin(2 * np.pi * k * p + rng.uniform(0, 6))
	tv = 2 * (p % 1) - 1
	tv = filt(tv, 240, 3800) * (1 + 0.25 * wander(n, rng, 40))
	return x / 2.2 + 0.8 * tv

def pair(t, rng, f0, bend=0.0, drive=2.0, bend_ms=80):	# as duas, um pouco desafinadas: elas batem entre si
	x = blade(t, rng, f0, bend, bend_ms) + 0.9 * blade(t, rng, f0 * rng.uniform(1.135, 1.165), bend * .7, bend_ms)
	return rms(np.tanh(drive * rms(x) * 0.6))

def arc(t, rng, f0, lo, hi, tilt):		# o arco elétrico: ruído denso, picotado pela rede e tremendo
	n = len(t)
	x = np.zeros(n)
	edges = np.geomspace(lo, hi, 7)
	for i in range(6):				# cada faixa treme sozinha: é isso que faz chiar em vez de soprar
		b = filt(rng.standard_normal(n), edges[i], edges[i + 1])
		x += rms(b) * (tilt ** abs(i - 2.6)) * np.clip(1 + 0.5 * wander(n, rng, 55), .15, 2.2)
	p = np.cumsum(f0 * 2 * (1 + 0.02 * wander(n, rng, 30))) / R
	buzz = np.exp(-3.2 * (p % 1))		# a cada meio ciclo o arco reacende
	x *= 0.45 + 0.95 * buzz
	x *= np.clip(1 + 0.35 * wander(n, rng, 24), .3, 1.8)
	return rms(np.tanh(0.9 * rms(x)))

def spit(t, rng, rate, lo, hi):			# fagulhas soltas dentro do arco, macias
	n = len(t)
	x = np.zeros(n)
	for _ in range(rng.poisson(rate * n / R)):
		i = rng.integers(0, n - 900)
		m = rng.integers(180, 800)
		w = np.hanning(m) ** 1.4
		x[i:i + m] += rng.standard_normal(m) * w * rng.uniform(.3, 1)
	return norm(filt(x, lo, hi))

def slide(t, rng, at, dur, hi, lo):		# o assobio que desce, de duas lâminas em atrito
	n = len(t)
	u = np.clip((t - at) / dur, 0, 1)
	f = hi * (lo / hi) ** u
	p = 2 * np.pi * np.cumsum(f) / R
	x = sum(a * np.sin(k * p + rng.uniform(0, 6)) for k, a in ((1, 1), (1.5, .55), (2, .5), (3, .28)))
	return x * np.sin(np.pi * u) ** 1.2 * (1 + .5 * np.sin(2 * np.pi * 118 * t))

def flange(x, d0, d1, mix):			# as lâminas se movem: um pente que desliza dá o "vuom"
	n = len(x)
	d = np.linspace(d0, d1, n) * R / 1000
	i = np.arange(n) - d
	return x + mix * np.interp(i, np.arange(n), x, left=0)

def air(x, rng, size, amount):			# espaço: cauda difusa, sem ecos separados
	n = int(size * R)
	h = rng.standard_normal(n) * np.exp(-np.arange(n) / (n * .28)) * smooth(np.arange(n) / (.012 * R))
	h = filt(h, 180, 5200)
	y = np.convolve(x, h / np.sqrt(np.sum(h * h)))[:len(x)]
	return x + amount * y

STYLES = {	#	  arco   zumbido corpo  fagulha  agudo
	"b1": dict(arc=.95, hum=.66, body=.50, spit=.30, top=9000),	# equilibrado
}

def make(style, kind, seed):
	s = STYLES[style]
	rng = np.random.default_rng(7000 + 100 * KINDS.index(kind) + seed)	# sempre o mesmo resultado
	dur = {"perfeito": .90, "normal": .75, "ruim": 1.0, "choque": 1.25}[kind]
	t = np.arange(int(dur * R)) / R
	f0 = 92 * rng.uniform(.96, 1.04)
	A, H, B, S, top = s["arc"], s["hum"], s["body"], s["spit"], s["top"]
	if kind == "perfeito":		# a lâmina é rebatida: clarão mais brilhante, e o zumbido abre e sobe
		e = swell(t, .016, .10, .26)
		x = 1.05 * A * arc(t, rng, f0 * 1.3, 1500, top * 1.15, .80) * e
		x += H * flange(pair(t, rng, f0 * 1.30, -.22, 2.2, 90), 2.6, .5, .7) * swell(t, .022, .13, .42)
		x += .55 * B * filt(pair(t, rng, f0 * 2, -.18, 3, 90), 260, 900) * swell(t, .03, .12, .36, .01)
		x += S * spit(t, rng, 210, 2200, 12000) * swell(t, .012, .16, .40)
	elif kind == "normal":		# cheio e firme
		e = swell(t, .020, .09, .20)
		x = .95 * A * arc(t, rng, f0, 1100, top, .76) * e
		x += 1.05 * H * flange(pair(t, rng, f0, .10, 2.6), .8, 1.9, .6) * swell(t, .024, .10, .30)
		x += .75 * B * filt(pair(t, rng, f0 * 1.5, .06, 3), 200, 700) * swell(t, .035, .08, .26, .012)
		x += .8 * S * spit(t, rng, 150, 1800, 9000) * swell(t, .015, .10, .26)
	elif kind == "ruim":		# escuro, arrastado: as lâminas ficam em atrito
		e = swell(t, .030, .24, .30) * (1 + .22 * wander(len(t), rng, 15))
		x = .85 * A * flange(arc(t, rng, f0 * .9, 800, top * .72, .74), .3, 1.6, .8) * e
		x += 1.05 * H * pair(t, rng, f0 * .88, .16, 3.2, 200) * swell(t, .028, .20, .42)
		x += .7 * B * filt(pair(t, rng, f0 * 1.32, .1, 3.4), 170, 620) * swell(t, .04, .20, .32, .01)
		for at in (.05, .17, .30):
			x += .20 * slide(t, rng, at * rng.uniform(.9, 1.1), .12, 1750 * rng.uniform(.9, 1.1), 620)
		x += .9 * S * spit(t, rng, 170, 1500, 8000) * swell(t, .03, .28, .34)
	else:				# dois golpes: a energia dobra e se segura
		e = swell(t, .020, .22, .40) + .55 * swell(t, .03, .06, .25, .13)
		x = 1.0 * A * arc(t, rng, f0 * 1.05, 950, top * 1.05, .80) * e
		x += 1.2 * H * flange(pair(t, rng, f0 * 1.04, .14, 3.2, 160), .5, 2.8, .75) * (swell(t, .024, .24, .60) + .35 * swell(t, .03, .08, .3, .13))
		x += .95 * B * filt(pair(t, rng, f0 * 1.5, .08, 3.4), 180, 760) * swell(t, .035, .24, .46, .01)
		for at in (.09, .24):
			x += .17 * slide(t, rng, at, .13, 2000 * rng.uniform(.9, 1.1), 680)
		x += S * spit(t, rng, 230, 1700, 11000) * swell(t, .02, .30, .5)
	# a volta: o zumbido ondula, como duas lâminas que acabaram de se soltar
	tail = pair(t, rng, f0, 0, 1.6) * (1 + .55 * np.sin(2 * np.pi * 17 * t + rng.uniform(0, 6)))
	x += .20 * H * tail * smooth((t - .06) / .12) * smooth((dur - .03 - t) / (dur * .55))
	x = air(filt(x, 38, 15500), rng, .30, .16)
	x = np.tanh(.27 * rms(x))		# segura só os picos
	x *= smooth(t / .003) * smooth((dur - t) / .10)
	return norm(x) * .80 * {"perfeito": 1.0, "normal": .84, "ruim": .80, "choque": 1.0}[kind]

def save(path, x):
	x = resample_poly(x, 1, 2)
	with wave.open(path, "wb") as w:
		w.setnchannels(1)
		w.setsampwidth(2)
		w.setframerate(R // 2)
		w.writeframes(np.round(np.clip(x, -1, 1) * 32767).astype("<i2").tobytes())


if __name__ == "__main__":
	os.makedirs(OUT, exist_ok=True)
	for k, name in zip(KINDS, NAMES):
		for i in range(3):
			save(os.path.join(OUT, "blade_%s%d.wav" % (name, i + 1)), make("b1", k, i))
