/*
===========================================================================
RESOLVE 1.1.1 — mira: imagem, cor, opacidade e o clarão do bloqueio perfeito

O desenho continua no CG_DrawCrosshair do jogo (posição, mira dinâmica, vida
do alvo); aqui ficam só as escolhas do jogador. A lista de imagens é montada
no menu, em ui_rs_crosshair.c.
===========================================================================
*/

#include "cg_local.h"
#include "cg_resolve.h"
#include "game/bg_local.h"

qboolean PM_SaberInTransition( int move );	// bg_saber.c

// Onde a mira foi desenhada por último, para o clarão acompanhar
static float	rsCrossX, rsCrossY, rsCrossSize;
static int		rsCrossTime = -1;

// Imagem escolhida em rs_crosshair; 0 = a do jogo (cg_drawCrosshair 1 a 9)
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

/*
Clarão na mira (rs_hudFlash 2): um anel que abre a partir da mira, onde ela
estiver, e some. frac vai de 0 (começo) a 1 (fim). Sem mira na tela, no centro.
*/
void CG_RsCrosshairFlash( float frac, const vec4_t color ) {
	const qboolean	fresh = ( rsCrossTime >= 0 && cg.time - rsCrossTime >= 0 && cg.time - rsCrossTime < 150 ) ? qtrue : qfalse;
	const float		cx = fresh ? rsCrossX : 320.0f, cy = fresh ? rsCrossY : 240.0f;
	const float		base = fresh && rsCrossSize > 16.0f ? rsCrossSize : 24.0f, aspect = CG_RsCrosshairAspect();
	const float		size = base * ( 1.0f + 1.6f * ( 1.0f - ( 1.0f - frac ) * ( 1.0f - frac ) ) );	// abre depressa e assenta
	qhandle_t		ring = trap->R_RegisterShaderNoMip( "gfx/rs/crosshair_flash" );
	vec4_t			c;

	VectorCopy( color, c );
	c[3] = ( 1.0f - frac ) * ( 1.0f - frac * 0.3f );
	trap->R_SetColor( c );
	CG_DrawPic( cx - size * aspect * 0.5f, cy - size * 0.5f, size * aspect, size, ring );
	trap->R_SetColor( NULL );
}
