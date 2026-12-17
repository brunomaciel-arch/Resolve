/*
===========================================================================
CADENCE — funções do servidor usadas pelos arquivos do jogo base
===========================================================================
*/

// CADENCE: cabeçalho do servidor (só game)
#pragma once

void	CAD_Init( void );
void	CAD_ClientSpawn( gentity_t *ent );
int		CAD_StaminaMax( void );
void	CAD_UpdateParams( void );

// combate (cad_main.c)
int			CAD_SaberHit( gentity_t *attacker, gentity_t *defender, vec3_t point, int *dmg, qboolean unblockable );
qboolean	CAD_SaberCollidable( gentity_t *owner );
qboolean	CAD_SaberClash( gentity_t *a, gentity_t *b );
float		CAD_BlockArcDot( void );
void		CAD_ClientThink( gentity_t *ent );

void	Cmd_CadInfo_f( gentity_t *ent );
void	Svcmd_CadInfo_f( void );
