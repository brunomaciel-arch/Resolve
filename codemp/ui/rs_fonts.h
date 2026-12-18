// RESOLVE: gerado por resolve-assets/gen_fonts.py — não editar à mão.
#pragma once

// proporções de tela com fontes próprias (100 = 4:3 ... 42 = 32:9)
static const int rsFontBuckets[] = { 100, 83, 75, 56, 42 };
#define RS_FONT_BUCKETS 5

// por fonte, na base: altura nominal (pointSize), ascendente, descendente, altura da maiúscula
// ascr: distância do topo do texto até a linha de base, em frações do em (como o motor calcula)
// vpoint/voff: por tamanho (base e variantes _sharpN), altura nominal e topo-até-base em pixels
typedef struct { const char *name; int em, point, asc, desc, cap; float ascr; int nv; int vpoint[9]; int voff[9]; } rsFontInfo_t;
static const rsFontInfo_t rsFontInfo[] = {
	{ "rs_disp", 10, 14, 10, 4, 6, 0.9405f, 9, { 14, 21, 25, 30, 37, 44, 55, 73, 109 }, { 10, 15, 19, 22, 27, 32, 41, 53, 79 } },
	{ "rs_dispb", 10, 14, 10, 4, 6, 0.9405f, 9, { 14, 21, 25, 30, 37, 44, 55, 73, 109 }, { 10, 15, 19, 22, 27, 32, 41, 53, 79 } },
	{ "rs_text", 7, 9, 7, 2, 5, 1.0000f, 9, { 9, 15, 18, 20, 23, 27, 32, 38, 44 }, { 7, 13, 14, 16, 18, 21, 25, 30, 36 } },
	{ "rs_textb", 7, 9, 7, 2, 5, 1.0000f, 9, { 9, 15, 18, 20, 23, 27, 32, 38, 44 }, { 7, 13, 14, 16, 18, 21, 25, 30, 36 } },
	{ "rs_mono", 7, 11, 8, 3, 5, 1.0294f, 8, { 11, 17, 20, 22, 26, 31, 38, 46 }, { 9, 13, 16, 18, 20, 25, 30, 35 } },
	{ "rs_caps", 10, 14, 10, 4, 6, 0.9405f, 9, { 14, 21, 25, 30, 37, 44, 55, 73, 109 }, { 10, 15, 19, 22, 27, 32, 41, 53, 79 } },
};
