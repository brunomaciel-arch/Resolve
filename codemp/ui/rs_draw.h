/*
===========================================================================
RESOLVE 1.3.3 — desenho da HUD e da interface refinadas

Usado pelo cgame e pelo ui. Tudo em medidas de uma tela de 1920x1080, as mesmas da
prévia aprovada, com x preso à esquerda, ao centro ou à direita e y preso em cima,
no meio ou embaixo: em outra proporção as peças andam, mas nunca esticam.

  - Lâminas, losangos, discos: imagens em branco (gen_hud_art.py), pintadas pelo código.
  - Traços e arcos: pedaços girados de uma imagem com a borda já suavizada, do tamanho
    exato do traço na tela.
  - Letras: as fontes do Resolve desenhadas letra a letra, com o avanço exato e em
    qualquer posição. O motor só aceita posições inteiras numa tela de 640x480 (3 em 3
    pixels em 1080p), e por isso os textos antigos ficavam desalinhados.

Não usa polígonos de cena: o motor só aceita 600 por quadro, e os rastros dos sabres
já gastam parte deles.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: desenho comum ao cgame e ao ui
#pragma once

#include "qcommon/q_shared.h"

typedef enum { RSD_LEFT, RSD_MID, RSD_RIGHT } rsdAlign_t;		// âncora e alinhamento do texto
typedef enum { RSF_CAPS, RSF_BOLD, RSF_TEXT, RSF_TEXTB, RSF_MONO, RSF_NUM } rsdFont_t;	// Rajdhani 600 e 700, Inter 400 e 600, JetBrains Mono

#define RSD_SHADOW		1	// contorno escuro e suave, para ler sobre o jogo
#define RSD_COLORS		2	// aceita ^1, ^2... (nomes de jogadores)
#define RSD_STRIP		4	// tira ^1, ^2... sem mudar de cor
#define RSD_UPPER		8	// maiúsculas, com acentos

extern const vec4_t rsdInk, rsdCyan, rsdWhite, rsdAmber, rsdRed, rsdViolet, rsdOrange, rsdBlue, rsdBlack;

void RSD_Screen( int width, int height, qboolean reload );	// a cada quadro; reload = vídeo reiniciado
void RSD_View( rsdAlign_t ax, rsdAlign_t ay, float scale, float dx, float dy );	// onde as medidas ficam presas
void RSD_Page( void );									// tela inteira: 1920x1080 cabendo todo, no centro
float RSD_PageScale( void );								// a escala dele, para usar no RSD_View
void RSD_Zoom( float cx, float cy, float zoom );			// aumenta em torno de um ponto (depois do RSD_View; 1 = desliga)
float RSD_K( void );										// pixels da tela por unidade, no RSD_View atual
void RSD_ToScreen( float *x, float *y );					// medida -> pixel
void RSD_FromVirtual( float *x, float *y );					// tela virtual 640x480 -> medida
void RSD_ToVirtual( float *x, float *y );					// medida -> tela virtual 640x480
float RSD_Left( void );										// borda esquerda da tela em medidas, no RSD_View atual
float RSD_RightEdge( void );
float RSD_Top( void );
float RSD_Bottom( void );

void RSD_Rect( float x, float y, float w, float h, const vec4_t color, float alpha );
void RSD_Frame( float x, float y, float w, float h, float t, const vec4_t color, float alpha );
void RSD_Full( qhandle_t image, const vec4_t color, float alpha );	// tela inteira
void RSD_Pic( float x, float y, float w, float h, qhandle_t image, const vec4_t color, float alpha );
void RSD_PicST( float x, float y, float w, float h, float s1, float t1, float s2, float t2, qhandle_t image, const vec4_t color, float alpha );
// lâmina: caixa x..x+w; slant > 0 inclina como "/", < 0 como "\"
void RSD_Para( float x, float y, float w, float h, float slant, const vec4_t color, float alpha );
void RSD_ParaLine( float x, float y, float w, float h, float slant, float t, const vec4_t color, float alpha );
void RSD_Line( float x1, float y1, float x2, float y2, float t, const vec4_t color, float alpha );
void RSD_Dash( float x1, float y1, float x2, float y2, float t, float on, float off, const vec4_t color, float alpha );
void RSD_Dia( float cx, float cy, float rx, float ry, const vec4_t color, float alpha );
void RSD_DiaLine( float cx, float cy, float rx, float ry, float t, const vec4_t color, float alpha );
void RSD_Disc( float cx, float cy, float r, const vec4_t color, float alpha );
void RSD_Arc( float cx, float cy, float r, float a0, float a1, float t, const vec4_t color, float alpha );	// radianos, 0 = em cima, sentido do relógio
void RSD_Circle( float cx, float cy, float r, float t, const vec4_t color, float alpha );
void RSD_Tri( float cx, float cy, float w, float h, float angle, const vec4_t color, float alpha );	// seta; 0 = para cima
void RSD_Sprite( float cx, float cy, float w, float h, float angle, qhandle_t image, const vec4_t color, float alpha );
void RSD_Veil( float cx, float cy, float rx, float ry, float alpha );	// sombra suave para ler sobre clarões
void RSD_Plate( float cx, float cy, float rx, float ry, float alpha );

// y = linha de base; track = espaço entre letras em frações do tamanho
void RSD_Text( rsdFont_t font, float size, float x, float y, rsdAlign_t align, float track, const vec4_t color, float alpha, int flags, const char *text );
float RSD_TextWidth( rsdFont_t font, float size, float track, int flags, const char *text );
float RSD_CapHeight( rsdFont_t font, float size );
// quebra em linhas; devolve quantas
int RSD_Wrap( rsdFont_t font, float size, const char *text, float width, int maxLines, char out[][512] );
// corta com reticências para caber em width; devolve um buffer rotativo
const char *RSD_Fit( rsdFont_t font, float size, float track, int flags, const char *text, float width );

typedef struct {
	qhandle_t white, dia, cap, cap2, disc, tri, triR, ship, veil, plate, edge, tint, gradH, gradV, beam, line, lineV;
} rsdImages_t;
extern rsdImages_t rsdImg;
