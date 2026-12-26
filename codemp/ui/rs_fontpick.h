// RESOLVE 1.3.1: escolhe o tamanho certo da letra para a altura da tela
#pragma once

/*
As fontes do Resolve vêm em vários tamanhos (rs_text, rs_text_sharp1, _sharp2...).
Quem deveria escolher é o motor, e nenhum serve:
  - o OpenJK divide a altura por 480 em inteiros: 900/480 vira 1. Abaixo de 960 linhas
    (900, 768, 720) ele usa a letra de 480 linhas e a estica;
  - o EternalJK não tem essa escolha: estica a menor em qualquer tela.
Aqui o mod registra cada tamanho como uma fonte e escolhe com a conta certa. Um tamanho,
pedido direto, não tem variantes, então o motor desenha como veio.
*/

#include "rs_fonts.h"

#define RS_FONT_SIZES	9

typedef struct rsFontSet_s {
	qhandle_t	h[RS_FONT_SIZES];	// 0 = base; as outras na ordem de rsFontInfo_t.vpoint
} rsFontSet_t;

static QINLINE void RS_FontLoad( rsFontSet_t *set, const rsFontInfo_t *fi, int bucket ) {
	int i;

	memset( set, 0, sizeof( *set ) );
	set->h[0] = trap->R_RegisterFont( va( "%s_a%d", fi->name, bucket ) );
	for ( i = 1; set->h[0] && i < fi->nv && i < RS_FONT_SIZES; i++ )
		set->h[i] = trap->R_RegisterFont( va( "%s_a%d_sharp%d", fi->name, bucket, i ) );
}

// o menor tamanho igual ou maior que o pedido; corrige *scale para ele e devolve qual é
// sy = altura da tela / 480; sharp = r_fontSharpness (1 = normal)
static QINLINE int RS_FontPick( const rsFontSet_t *set, const rsFontInfo_t *fi, float *scale, float sy, float sharp ) {
	const float	want = fi->vpoint[0] * *scale * sy * ( sharp > 0.0f ? sharp : 1.0f ) - 0.05f;
	int			i, best = 0;

	for ( i = 1; i < fi->nv && i < RS_FONT_SIZES && fi->vpoint[best] < want; i++ ) {
		if ( set->h[i] )
			best = i;
	}
	*scale *= (float)fi->vpoint[0] / (float)fi->vpoint[best];
	return best;
}
