/*
===========================================================================
RESOLVE — paleta e medidas da HUD (linha tática e escura: alto contraste,
linhas finas, números em fonte monoespaçada, nada de brilho ou gradiente)
===========================================================================
*/

// RESOLVE: paleta fixa da HUD
#pragma once

// cores em 0..1 (R, G, B, A)
#define RS_COL_BG			0.043f, 0.059f, 0.078f, 0.60f	// #0B0F14 a 60%
#define RS_COL_CYAN			0.247f, 0.878f, 1.000f, 1.00f	// #3FE0FF
#define RS_COL_WHITE		0.949f, 0.965f, 0.980f, 1.00f	// #F2F6FA
#define RS_COL_AMBER		1.000f, 0.690f, 0.125f, 1.00f	// #FFB020
#define RS_COL_RED			1.000f, 0.231f, 0.306f, 1.00f	// #FF3B4E
#define RS_COL_DIM			0.949f, 0.965f, 0.980f, 0.25f	// branco apagado (fundo do anel, moldura)

// medidas na tela virtual 640x480 (multiplicadas por rs_hudScale)
#define RS_RING_RADIUS		20.0f	// raio do anel de guarda em volta da mira
#define RS_RING_SEGMENTS	72		// pontos do anel
#define RS_RING_DOT			2.0f	// espessura do anel
#define RS_POSTURE_HALF		100.0f	// barra central (rs_hudStyle 0): meia largura
#define RS_POSTURE_H		5.0f	// altura das lâminas
#define RS_BAR_Y			446.0f	// altura da barra central
#define RS_CLUSTER_Y		440.0f	// HUD completa: linha de base dos cantos de baixo
#define RS_CLUSTER_W		165.0f	// HUD completa: largura das barras da esquerda
#define RS_FORCE_SEGMENTS	5		// gomos da Força
#define RS_HISTORY_Y		306.0f	// modo treino: últimos 10 bloqueios, abaixo da etiqueta
#define RS_LABEL_Y_OFFSET	34.0f	// etiqueta abaixo da mira
#define RS_FONT_SCALE		0.55f	// etiqueta
#define RS_FONT_SCALE_SMALL	0.40f	// números pequenos
#define RS_FONT_SCALE_TINY	0.32f	// legendas
#define RS_FONT_SCALE_BIG	0.80f	// munição
#define RS_HISTORY_SIZE		10		// últimos bloqueios no modo treino
#define RS_MAX_FLOATERS		8		// números flutuando sobre os personagens
