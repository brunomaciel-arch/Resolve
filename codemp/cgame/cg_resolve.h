/*
===========================================================================
RESOLVE — funções do cliente usadas pelos arquivos do jogo base
===========================================================================
*/

// RESOLVE: cabeçalho do cliente (só cgame)
#pragma once

void CG_RsBlockDown_f( void );
void CG_RsBlockUp_f( void );
void CG_RsInfo_f( void );
void CG_RsParseParams( void );
qboolean CG_RsTryFeint( void );

// HUD (cg_resolve_hud.c)
void CG_RsRegisterMedia( void );
void CG_RsCombatEvent( centity_t *cent );
void CG_RsDrawHUD( void );
void CG_RsDrawFlash( void );
void CG_RsResetHUD( void );
qboolean CG_RsDrawFullHUD( centity_t *cent );
float CG_RsBreakAnimSpeed( centity_t *cent, int anim, animation_t *animData );
