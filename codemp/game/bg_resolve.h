/*
===========================================================================
RESOLVE — ganchos do mod no movimento do jogador (bg_pmove.c, bg_saber.c)
===========================================================================
*/

// RESOLVE: cabeçalho das funções de pmove do mod
#pragma once

void		RS_PmoveFrame( void );
void		RS_FilterCmd( void );
void		RS_OnSaberMove( int oldMove, int newMove );
short		RS_RemapSaberMove( short newMove );
int			RS_RelaxedLocomotion( int anim );
qboolean	RS_UseRelaxedStance( void );
