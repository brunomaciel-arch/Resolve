#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
RESOLVE: sons próprios do mod, sintetizados (nenhuma gravação de terceiros).

  sound/rs/unstable.wav   zumbido instável da Postura crítica (laço de 2 s, sem emenda)
  sound/rs/pulse.wav      batida grave dupla
  sound/rs/perfect1-5.wav tom do perfeito, subindo a cada um seguido

O jogo não deixa escolher o volume, então ele já vem no arquivo: discreto.
Uso: python3 resolve-assets/gen_sounds.py
"""
import os
import wave

import numpy as np

RATE = 22050
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "pk3", "sound", "rs")


def save(name, x, peak):
	x = x / np.max(np.abs(x)) * peak
	os.makedirs(OUT, exist_ok=True)
	with wave.open(os.path.join(OUT, name), "wb") as w:
		w.setnchannels(1)
		w.setsampwidth(2)
		w.setframerate(RATE)
		w.writeframes((np.round(x * 32767)).astype("<i2").tobytes())


def loop_noise(n, lo, hi, seed):
	"""ruído periódico: só harmônicos inteiros do laço, então emenda sem estalo"""
	rng = np.random.default_rng(seed)
	spec = np.zeros(n // 2 + 1, complex)
	f = np.arange(n // 2 + 1) * RATE / n
	band = (f >= lo) & (f <= hi)
	spec[band] = np.exp(2j * np.pi * rng.random(band.sum()))
	x = np.fft.irfft(spec, n)
	return x / np.max(np.abs(x))


def unstable():
	n = RATE * 2
	t = np.arange(n) / RATE
	# frequências múltiplas de 0,5 Hz fecham o laço de 2 s
	wob = 0.9 * np.sin(2 * np.pi * 3.5 * t) + 0.5 * np.sin(2 * np.pi * 8 * t + 1)
	x = sum(a * np.sin(2 * np.pi * f * t + k * wob) for f, a, k in ((92, 1.0, 1.0), (95.5, 0.7, 1.3), (184, 0.45, 2.0), (277, 0.25, 2.6), (371, 0.12, 3.0)))
	flutter = 0.72 + 0.28 * loop_noise(n, 5, 17, 3)
	crackle = loop_noise(n, 1200, 4200, 5) * np.clip(loop_noise(n, 3, 11, 7) - 0.25, 0, 1) ** 1.5
	return x / 2.0 * flutter + 0.55 * crackle


def pulse():
	n = int(RATE * 0.42)
	t = np.arange(n) / RATE

	def beat(at, amp):
		u = np.clip(t - at, 0, None)
		phase = 2 * np.pi * (44 * u + 26 * (1 - np.exp(-u * 26)) / 26)
		return amp * np.sin(phase) * np.exp(-u * 17) * np.clip(u * 260, 0, 1) * (t >= at)

	x = beat(0.0, 1.0) + beat(0.16, 0.62)
	return x * np.clip((n - np.arange(n)) / 400.0, 0, 1)


def tone(freq):
	n = int(RATE * 0.55)
	t = np.arange(n) / RATE
	x = np.zeros(n)
	for mult, amp, dec in ((1.0, 1.0, 7.5), (2.0, 0.35, 10), (2.76, 0.28, 15), (5.4, 0.12, 24)):
		x += amp * np.sin(2 * np.pi * freq * mult * t) * np.exp(-t * dec)
	x *= np.clip(t * 700, 0, 1)
	return x * np.clip((n - np.arange(n)) / 800.0, 0, 1)


def main():
	save("unstable.wav", unstable(), 0.20)
	save("pulse.wav", pulse(), 0.62)
	for i, f in enumerate((587.33, 698.46, 783.99, 880.0, 1174.66)):	# ré, fá, sol, lá, ré
		save("perfect%d.wav" % (i + 1), tone(f), 0.26)
	print("sons gerados em %s" % OUT)


if __name__ == "__main__":
	main()
