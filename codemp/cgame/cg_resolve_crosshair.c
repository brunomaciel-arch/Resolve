/*
===========================================================================
RESOLVE 1.1.1 — mira: imagem, cor, opacidade e o clarão do bloqueio perfeito
(1.3.3: a mira própria e o clarão são desenhados por ui/rs_draw.c)

O desenho continua no CG_DrawCrosshair do jogo (posição, mira dinâmica, vida
do alvo); aqui ficam só as escolhas do jogador. A lista de imagens é montada
no menu, em ui_rs_crosshair.c.
===========================================================================
*/

#include "cg_local.h"
#include "cg_resolve.h"
#include "game/bg_local.h"
#include "ui/rs_draw.h"

qboolean PM_SaberInTransition( int move );	// bg_saber.c

// Onde a mira foi desenhada por último, para o clarão acompanhar
static float	rsCrossX, rsCrossY, rsCrossSize;
static int		rsCrossTime = -1;
static vec4_t	rsCrossColor;

// Imagem escolhida em rs_crosshair; 0 = a do Resolve (cg_drawCrosshair 1), ou uma das nove do jogo (2 a 9)
qhandle_t CG_RsCrosshairImage( void ) {
	static char			last[MAX_QPATH];
	static qhandle_t	image;
	static int			lastTime = -1;
	const char			*path = rs_crosshair.string;

	if ( !path[0] )
		return 0;
	// registra de novo a cada mapa: os números das imagens mudam com o vídeo
	if ( Q_stricmp( path, last ) || cg.time < lastTime || lastTime < 0 ) {
		Q_strncpyz( last, path, sizeof( last ) );
		image = trap->R_RegisterShaderNoMip( strchr( path, '/' ) ? path : va( "gfx/crosshairs/%s", path ) );
	}
	lastTime = cg.time;
	return image;	// 0 se o pacote saiu: cai na do jogo
}

/*
Cor da mira (rs_crosshairColor):
  0  pelo alvo, como no JKA: branca, vermelha no inimigo, verde no aliado
  1  a do jogador, sempre
  2  a do jogador, e pelo alvo quando há alguém na mira
target[3] = 0 quando não há alvo.
*/
void CG_RsCrosshairColor( const vec4_t target ) {
	const float	alpha = Com_Clamp( 0.05f, 1.0f, rs_crosshairAlpha.value );
	const int	mode = rs_crosshairColor.integer;
	vec4_t		c;

	if ( mode == 1 || ( mode == 2 && target[3] <= 0.0f ) )
		VectorSet( c, Com_Clamp( 0, 255, rs_crosshairR.value ) / 255.0f, Com_Clamp( 0, 255, rs_crosshairG.value ) / 255.0f, Com_Clamp( 0, 255, rs_crosshairB.value ) / 255.0f );
	else if ( cg_crosshairHealth.integer )
		CG_ColorForHealth( c );
	else if ( target[3] > 0.0f )
		VectorCopy( target, c );
	else
		VectorSet( c, 1.0f, 1.0f, 1.0f );
	c[3] = alpha;
	if ( RS_GunRule( &cg.predictedPlayerState ) ) {	// 1.2.0: arma baixa, ponto apagado
		const float dim = Com_Clamp( 0.0f, 1.0f, rs_aimDim.value );
		c[3] *= dim + ( 1.0f - dim ) * CG_RsGunAimFrac();
	}
	trap->R_SetColor( c );
	VectorCopy4( c, rsCrossColor );
}

// rs_crosshairAttack 0: some durante o golpe (como o cg_noCrosshairWhenAttacking do MB2)
qboolean CG_RsCrosshairHidden( void ) {
	const playerState_t *ps = &cg.predictedPlayerState;

	return ( !rs_crosshairAttack.integer && ps->weapon == WP_SABER
		&& ( BG_SaberInAttack( ps->saberMove ) || PM_SaberInStart( ps->saberMove ) || PM_SaberInTransition( ps->saberMove ) ) ) ? qtrue : qfalse;
}

// Largura de 1 unidade para o desenho ficar redondo em qualquer proporção de tela
float CG_RsCrosshairAspect( void ) {
	if ( cgs.glconfig.vidWidth <= 0 || cgs.glconfig.vidHeight <= 0 )
		return 1.0f;
	return ( 640.0f / 480.0f ) * cgs.glconfig.vidHeight / cgs.glconfig.vidWidth;
}

void CG_RsCrosshairDrawn( float cx, float cy, float size ) {
	rsCrossX = cx;
	rsCrossY = cy;
	rsCrossSize = size;
	rsCrossTime = cg.time;
}

// Onde a mira está, na tela virtual. Sem mira na tela, no centro.
void CG_RsCrosshairAt( float *x, float *y ) {
	const qboolean fresh = ( rsCrossTime >= 0 && cg.time - rsCrossTime >= 0 && cg.time - rsCrossTime < 150 ) ? qtrue : qfalse;

	*x = fresh ? rsCrossX : 320.0f;
	*y = fresh ? rsCrossY : 240.0f;
}

/*
1.3.3: a mira do Resolve, quando nenhuma imagem foi escolhida: um ponto e quatro
traços, desenhados no tamanho exato da tela. size 1 = cg_crosshairSize 24.
*/
void CG_RsDrawCross( float cx, float cy, float size ) {
	static const float	dir[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };
	const float			alpha = rsCrossColor[3];
	vec4_t				c;
	int					i;

	RSD_Screen( cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, qfalse );
	RSD_FromVirtual( &cx, &cy );
	{	// no meio de um pixel: o ponto e os traços saem iguais dos quatro lados
		float px = cx, py = cy;
		RSD_ToScreen( &px, &py );
		cx += ( floorf( px ) + 0.5f - px ) / RSD_K();
		cy += ( floorf( py ) + 0.5f - py ) / RSD_K();
	}
	VectorCopy( rsCrossColor, c );
	c[3] = 1.0f;
	for ( i = 0; i < 4; i++ ) {
		const float dx = dir[i][0], dy = dir[i][1];

		RSD_Line( cx + dx * 8.0f * size, cy + dy * 8.0f * size, cx + dx * 18.0f * size, cy + dy * 18.0f * size, 4.0f * size, rsdBlack, 0.45f * alpha );
		RSD_Line( cx + dx * 9.0f * size, cy + dy * 9.0f * size, cx + dx * 17.0f * size, cy + dy * 17.0f * size, 2.0f * size, c, 0.85f * alpha );
	}
	RSD_Disc( cx, cy, 4.4f * size, rsdBlack, 0.55f * alpha );
	RSD_Disc( cx, cy, 3.2f * size, c, alpha );
}

/*
Clarão na mira (rs_hudFlash 2): um anel que abre a partir da mira, onde ela
estiver, e some. frac vai de 0 (começo) a 1 (fim).
*/
void CG_RsCrosshairFlash( float frac, const vec4_t color ) {
	const float	open = 1.0f - ( 1.0f - frac ) * ( 1.0f - frac );	// abre depressa e assenta
	const float	r = 18.0f + 46.0f * open, alpha = ( 1.0f - frac ) * ( 1.0f - frac * 0.3f );
	float		cx, cy;
	int			i;

	CG_RsCrosshairAt( &cx, &cy );
	RSD_Screen( cgs.glconfig.vidWidth, cgs.glconfig.vidHeight, qfalse );
	RSD_FromVirtual( &cx, &cy );
	RSD_Circle( cx, cy, r, 9.0f, rsdBlack, 0.3f * alpha );
	RSD_Circle( cx, cy, r, 5.0f - 3.0f * open, color, alpha );
	for ( i = 0; i < 4; i++ ) {
		const float a = i * ( (float)M_PI * 0.5f ) + (float)M_PI * 0.25f;
		RSD_Dia( cx + sinf( a ) * r, cy - cosf( a ) * r, 6.0f, 6.0f, color, alpha );
	}
}
