/*
===========================================================================
RESOLVE — ganchos do mod no movimento do jogador (bg_pmove.c, bg_saber.c)
===========================================================================
*/

// RESOLVE: cabeçalho das funções de pmove do mod
#pragma once

void		RS_PmoveFrame( void );
void		RS_FilterCmd( void );
qboolean	RS_GrappleMove( void );		// 1.3.0: gancho: puxado neste quadro (no lugar de andar e cair)
void		RS_GrappleFly( void );		// 1.3.1: pose de voo de quem saiu do chão pelo gancho
qboolean	RS_GrappleWeapon( void );	// 1.3.0: gancho: mãos na corda, nada de arma neste quadro
qboolean	RS_PistolWeapon( void );	// 1.2.2: quadro da pistola na mão esquerda (qtrue = o sabre não faz nada)
qboolean	RS_FistsKick( void );	// 1.1.1: mãos livres, o ataque alternativo chuta
void		RS_KickStepCmd( void );	// 1.3.2: o passo do chute, no lugar do movimento do jogador
qboolean	RS_KickWanted( void );	// 1.3.2: a tecla de chute está apertada e o chute pode sair
qboolean	RS_StaffThrows( const playerState_t *ps );	// 1.3.2: o alternativo do bastão arremessa
void		RS_OnSaberMove( int oldMove, int newMove );
short		RS_RemapSaberMove( short newMove );
int			RS_RelaxedLocomotion( int anim );
int			RS_ComboMax( int style );					// 1.1.0: golpes seguidos por estilo (0 = sem limite do mod)
qboolean	RS_ComboDone( const playerState_t *ps );
qboolean	RS_UseRelaxedStance( void );
