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
void	RS_UpdatePublic( void );

// combate (rs_main.c)
#define RS_HIT_REPEAT		100		// o mesmo golpe, já defendido: não faz mais nada
#define RS_HIT_REPEAT_POOR	101		// o mesmo golpe, em bloqueio ruim: *dmg traz a parte que passa
int			RS_SaberHit( gentity_t *attacker, gentity_t *defender, vec3_t point, int *dmg, qboolean unblockable );
void		RS_GuardSweep( gentity_t *ent );
int			RS_ThrownHit( gentity_t *attacker, gentity_t *defender, gentity_t *saber, vec3_t point, int *dmg, qboolean unblockable );
qboolean	RS_SaberCollidable( gentity_t *owner );
qboolean	RS_SaberClash( gentity_t *a, gentity_t *b );
float		RS_BlockArcDot( void );
int			RS_ForceCanKnockdown( gentity_t *target );
qboolean	RS_GuardStopsTouch( gentity_t *attacker, gentity_t *defender, qboolean unblockable );
void		RS_ClientThink( gentity_t *ent );

// RESOLVE 1.0.4: morte por sabre (rs_main.c)
qboolean	RS_BladeVelocity( const gentity_t *ent, vec3_t vel );	// meio da lâmina, em unidades por segundo
int			RS_DismemberChance( const gentity_t *ent );			// 0 a 100
qboolean	RS_DismemberAllowed( int limbType );					// rs_dismember 1 = só membros
void		RS_DeathPush( gentity_t *self, gentity_t *attacker, int mod );

qboolean	RS_InBlockArc( gentity_t *defender, gentity_t *attacker );
qboolean	RS_KickHit( gentity_t *attacker, gentity_t *target, const vec3_t dir, qboolean getup );	// 1.3.2: efeito de um chute que acertou
qboolean	RS_KickRollReady( gentity_t *ent );		// 1.3.2: caído por um chute, já pode sair rolando
qboolean	RS_KickCanKnockdown( gentity_t *target );
const char	*RS_Name( gentity_t *ent );
void QDECL	RS_DebugPrint( gentity_t *a, gentity_t *b, const char *fmt, ... );

// bots e NPCs (rs_bot.c)
void		RS_AIUserCmd( gentity_t *ent, usercmd_t *ucmd );
qboolean	RS_GuardStopsMelee( gentity_t *attacker, gentity_t *target );
qboolean	RS_CanBlockLightning( gentity_t *attacker, gentity_t *target );
qboolean	RS_GuardStopsLightning( gentity_t *attacker, gentity_t *target, int msec, qboolean absorbed );
void		RS_AILearnImpact( gentity_t *defender, gentity_t *attacker );
void		RS_AIReset( int entityNum );
// 1.2.0: armas de fogo
void		RS_GunSpread( gentity_t *ent, vec3_t forward, vec3_t right, vec3_t up );
void		RS_ShotBlocked( gentity_t *defender, gentity_t *shooter, int damage, qboolean returned );
qboolean	RS_ShotReturned( gentity_t *defender, gentity_t *missile, int defLevel );
void		Cmd_RsDim_f( gentity_t *ent );	// 1.3.1: /rs_dim
qboolean	RS_ShotWillReturn( const gentity_t *defender, int defLevel );

int			RS_BotSkillLevel( int entityNum );

// RESOLVE 1.3.0: dimensões e duelos isolados (rs_dim.c)
gameImport_t	*RS_DimTable( gameImport_t *import );
int			RS_DimTag( const gentity_t *ent );
qboolean	RS_SameDim( const gentity_t *a, const gentity_t *b );
void		RS_DimActor( const gentity_t *ent );
void		RS_DimStamp( gentity_t *e, int event );
void		RS_DimStampFor( gentity_t *e, const gentity_t *from );
void		RS_DimFrame( void );
void		RS_DimEndFrame( void );
void		RS_DuelMarkFight( gentity_t *a, gentity_t *b );
void		RS_Shutdown( void );
void		RS_NoteAttacked( gentity_t *ent );	// 1.3.2: atacado depois de uma quebra: a Postura para de cair
qboolean	RS_DuelMayEngage( gentity_t *ent, gentity_t *challenged );
void		RS_DuelChallenged( gentity_t *ent, gentity_t *challenged );
gentity_t	*RS_BotEnemyOf( int clientNum );
void		RS_BotSetEnemy( int clientNum, gentity_t *enemy );
qboolean	RS_DuelAskWindow( gentity_t *to, const char *what, gentity_t *who );	// 1.3.3: janela do desafio
void		RS_DuelBotWaits( gentity_t *ent, usercmd_t *ucmd );	// 1.3.3: desafiado, o bot para de golpear
void		RS_DuelStart( gentity_t *a, gentity_t *b );
qboolean	RS_DuelWon( gentity_t *ent, gentity_t *opp );
qboolean	RS_DuelCancelled( gentity_t *ent, gentity_t *opp );
qboolean	RS_DuelTooFar( float dist );
void		RS_DuelPrepare( gentity_t *a, gentity_t *b );	// aceito: os dois largam o que estavam fazendo
void		RS_GrappleClientThink( gentity_t *ent );		// gancho (rs_grapple.c)
void		RS_GrappleDrop( gentity_t *ent );
void		RS_ClientFirstConnect( int clientNum );
void		RS_ClientBegin( gentity_t *ent );

// RESOLVE 1.1.0: estilos de luta (rs_styles.c)
int			RS_StyleKit( const gentity_t *ent );
int			RS_StyleFor( const gentity_t *ent, int style );
int			RS_StyleNext( const gentity_t *ent, int style );
void		RS_SetStyle( gentity_t *ent, int style );
void		RS_StyleUserinfo( gentity_t *ent, const char *userinfo );
void		RS_PistolUserinfo( gentity_t *ent, const char *userinfo );	// 1.2.2: sabre e pistola
void		RS_PistolThink( gentity_t *ent );
qboolean	RS_BotStyle( gentity_t *ent, int want );
void		Cmd_RsStyle_f( gentity_t *ent );

// RESOLVE 1.3.4: administração (rs_admin.c)
void		RS_AdminInit( void );
void		RS_AdminFrame( void );
const char	*RS_AdminConnect( int n, qboolean firstTime, qboolean isBot, const char *guid, const char *ip );
void		RS_AdminBegin( gentity_t *ent );
void		RS_AdminDisconnect( gentity_t *ent );
void		RS_AdminThink( gentity_t *ent, usercmd_t *ucmd );
qboolean	RS_AdminFrozen( const gentity_t *ent );
qboolean	RS_AdminHears( const gentity_t *to, const gentity_t *from );
qboolean	RS_AdminMaySay( gentity_t *ent, const char *text );
qboolean	RS_AdminMayDuel( gentity_t *ent, gentity_t *other );
qboolean	RS_AdminMayPlay( gentity_t *ent );
qboolean	RS_AdminExitLevel( void );
void		Cmd_RsQueue_f( gentity_t *ent );
int			RS_AdminRulesAccess( int n );		// 0 = não vê as regras; 1 = vê; 2 = edita
void		RS_AdminRulesHidden( int n );
qboolean	RS_AdminGod( const gentity_t *ent );		// não leva dano (fora de duelo)
qboolean	RS_AdminVanished( int n );
qboolean	RS_AdminHides( int n, const gentity_t *from );	// invisível para esta pessoa
void		RS_AdminVeil( gentity_t *e, int owner );	// no fim do quadro: a quem o motor manda a entidade
qboolean	RS_AdminDim( gentity_t *ent, int dim );	// rs_dim.c; qfalse: não há Arena agora
qboolean	RS_RuleAt( int i, const char **name, const char **def, const char **value, int *flags );	// rs_main.c
int			RS_VoteAll( void );					// g_cmds.c: todas as votações que este modo aceita
void		G_RsAddBots( int n, int skill );	// g_bot.c
void		Cmd_RsAdmin_f( gentity_t *ent );
void		Cmd_RsAuth_f( gentity_t *ent );
void		Cmd_RsReport_f( gentity_t *ent );
void		Cmd_RsIgnore_f( gentity_t *ent );
void		Svcmd_RsAdmin_f( void );

void	Cmd_RsInfo_f( gentity_t *ent );
void	Svcmd_RsInfo_f( void );
