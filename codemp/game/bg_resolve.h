/*
===========================================================================
RESOLVE — ganchos do mod no movimento do jogador (bg_pmove.c, bg_saber.c)
===========================================================================
*/

// RESOLVE: cabeçalho das funções de pmove do mod
#pragma once

void		RS_PmoveFrame( void );
void		RS_FilterCmd( void );
qboolean	RS_FistsKick( void );	// 1.1.1: mãos livres, o ataque alternativo chuta
void		RS_OnSaberMove( int oldMove, int newMove );
short		RS_RemapSaberMove( short newMove );
int			RS_RelaxedLocomotion( int anim );
int			RS_ComboMax( int style );					// 1.1.0: golpes seguidos por estilo (0 = sem limite do mod)
qboolean	RS_ComboDone( const playerState_t *ps );
qboolean	RS_UseRelaxedStance( void );
