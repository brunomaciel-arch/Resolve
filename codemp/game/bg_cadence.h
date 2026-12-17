/*
===========================================================================
CADENCE — ganchos do mod no movimento do jogador (bg_pmove.c, bg_saber.c)
===========================================================================
*/

// CADENCE: cabeçalho das funções de pmove do mod
#pragma once

void		CAD_PmoveFrame( void );
void		CAD_OnSaberMove( int oldMove, int newMove );
int			CAD_RelaxedLocomotion( int anim );
qboolean	CAD_UseRelaxedStance( void );
