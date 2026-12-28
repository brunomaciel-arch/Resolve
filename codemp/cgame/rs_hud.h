/*
===========================================================================
RESOLVE — medidas da HUD, numa tela de 1920x1080 (multiplicadas por rs_hudScale)

As cores estão em ui/rs_draw.h, junto com o desenho.
===========================================================================
*/

// RESOLVE: medidas fixas da HUD
#pragma once

#define RS_RING_RADIUS		46.0f	// anel de guarda em volta da mira
#define RS_WING_HALF		236.0f	// barra do centro: do cristal até a ponta
#define RS_WING_H			12.0f
#define RS_FORCE_SEGMENTS	5		// gomos da Força
#define RS_HISTORY_SIZE		10		// últimos bloqueios no modo treino
#define RS_MAX_FLOATERS		8		// números flutuando sobre os personagens
