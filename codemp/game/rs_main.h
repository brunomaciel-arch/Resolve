/*
===========================================================================
RESOLVE — funções do servidor usadas pelos arquivos do jogo base
===========================================================================
*/

// RESOLVE: cabeçalho do servidor (só game)
#pragma once

void	RS_Init( void );
void	RS_ClientSpawn( gentity_t *ent );
void	RS_UpdateParams( void );

// combate (rs_main.c)
int			RS_SaberHit( gentity_t *attacker, gentity_t *defender, vec3_t point, int *dmg, qboolean unblockable );
qboolean	RS_SaberCollidable( gentity_t *owner );
qboolean	RS_SaberClash( gentity_t *a, gentity_t *b );
float		RS_BlockArcDot( void );
int			RS_ForceCanKnockdown( gentity_t *target );
qboolean	RS_GuardStopsTouch( gentity_t *attacker, gentity_t *defender, qboolean unblockable );
void		RS_ClientThink( gentity_t *ent );
qboolean	RS_InBlockArc( gentity_t *defender, gentity_t *attacker );
qboolean	RS_KickCanKnockdown( gentity_t *target );
const char	*RS_Name( gentity_t *ent );
void QDECL	RS_DebugPrint( gentity_t *a, gentity_t *b, const char *fmt, ... );

// bots e NPCs (rs_bot.c)
void		RS_AIUserCmd( gentity_t *ent, usercmd_t *ucmd );
qboolean	RS_GuardStopsMelee( gentity_t *attacker, gentity_t *target );
void		RS_AILearnImpact( gentity_t *defender, gentity_t *attacker );
void		RS_AIReset( int entityNum );

void	Cmd_RsInfo_f( gentity_t *ent );
void	Svcmd_RsInfo_f( void );
