/*
===========================================================================
RESOLVE — funções do cliente usadas pelos arquivos do jogo base
===========================================================================
*/

// RESOLVE: cabeçalho do cliente (só cgame)
#pragma once

void CG_RsBlockDown_f( void );
void CG_RsGrappleDown_f( void );	// 1.3.0: gancho (cg_resolve_grapple.c)
void CG_RsGrappleUp_f( void );
void CG_RsKickDown_f( void );	// 1.3.2: chute (cg_resolve_hud.c)
void CG_RsKickUp_f( void );
qboolean CG_RsGrapple( centity_t *cent );
void CG_RsBlockUp_f( void );
void CG_RsInfo_f( void );
// 1.3.4: administração do servidor (cg_resolve_admin.c)
void CG_RsLogin_f( void );
void CG_RsLogout_f( void );
void CG_RsCode_f( void );
void CG_RsPasswd_f( void );
void CG_RsAccountUI_f( void );
void CG_RsAdminCommand( void );
void CG_RsAdminReset( void );
void CG_RsAdminFrame( void );
void CG_RsForward_f( void );
qboolean CG_RsVanished( int num );
void CG_RsDrawState( void );
void CG_RsDrawNotice( void );
void CG_RsParseParams( void );
void CG_RsAway( void );
qboolean CG_RsTryFeint( void );

// HUD (cg_resolve_hud.c)
void CG_RsRegisterMedia( void );
void CG_RsCombatEvent( centity_t *cent );
void CG_RsDrawHUD( void );
void CG_RsDrawFlash( void );
// 1.1.1: mira (cg_resolve_crosshair.c)
qhandle_t CG_RsCrosshairImage( void );
void CG_RsCrosshairColor( const vec4_t target );
qboolean CG_RsCrosshairHidden( void );
float CG_RsCrosshairAspect( void );
void CG_RsCrosshairDrawn( float cx, float cy, float size );
void CG_RsCrosshairFlash( float frac, const vec4_t color );
void CG_RsResetHUD( void );
qboolean CG_RsDrawFullHUD( centity_t *cent );
// 1.3.3: contato das lâminas (cg_resolve_contact.c)
void CG_RsContactRegister( void );
void CG_RsContactReset( void );
qboolean CG_RsContactEvent( int kind, int subject, int other, int flags );
void CG_RsCombatStrike( int kind, int subject, int other, int flags, const vec3_t at );
qboolean CG_RsContactFreeze( centity_t *cent, lerpFrame_t *lf, int newAnimation, qboolean torsoOnly );
void CG_RsContactArm( centity_t *cent, clientInfo_t *ci );
qboolean CG_RsContactSpark( int attacker, const vec3_t org, const vec3_t dir, int fx, qboolean flare );
sfxHandle_t CG_RsBladeSound( int kind, int attacker, int flags );
void CG_RsContactSounded( int def, int atk );
void CG_RsContactFrame( void );
void CG_RsContactView( void );
qboolean CG_RsContactLive( int entNum );
void CG_RsContactBegin( void );
int CG_RsContactHold( int kind );
int CG_RsContactCount( void );
float CG_RsBladeGap( const vec3_t aBase, const vec3_t aDir, float aLen, const vec3_t bBase, const vec3_t bDir, float bLen, vec3_t mid );
float CG_RsBladeReach( const vec3_t pivot, const vec3_t base, const vec3_t dir, float len, const vec3_t at, float *t, vec3_t from, vec3_t to );
float CG_RsBreakAnimSpeed( centity_t *cent, int anim, animation_t *animData );
void CG_RsOpenAnimFrame( centity_t *cent, lerpFrame_t *lf, int anim, qboolean torsoOnly );

// RESOLVE 1.3.1: peso da guarda, Postura crítica e perfeito (cg_resolve_feel.c)
void CG_RsFeelRegister( void );
void CG_RsFeelEvent( int kind, int subject, int other, int flags );
void CG_RsFeelFrame( void );
void CG_RsFeelView( void );
float CG_RsGuardShake( float posture );
int CG_RsCriticalPoint( void );
float CG_RsCritical( void );
float CG_RsBladeWhite( int entNum );
float CG_RsCounterLeft( void );

// RESOLVE 1.3.1: números do perfil (cg_resolve_profile.c)
void CG_RsProfileInit( void );
void CG_RsProfileCombat( int kind, int subject, int other, int flags );
void CG_RsProfileObituary( int target, int attacker, int mod );
void CG_RsProfileDuel( const char *what, int opponent );
void CG_RsProfileFrame( void );
void CG_RsProfileShutdown( void );

// RESOLVE 1.3.3: peças da HUD usadas por mais de um arquivo (cg_resolve_hud.c)
void CG_RsIcon( int icon, float cx, float cy, float size, const vec4_t color, float alpha );
void CG_RsBar( float x, float y, float w, float h, float frac, float ghost, const vec4_t color, const vec4_t ghostColor, int ticks, float alpha, qboolean mirror );
void CG_RsSegments( float x, float y, float w, float h, float slant, float gap, int n, float frac, const vec4_t color, float partAlpha );
const char *CG_RsWeaponName( int weapon );
const char *CG_RsForceName( int power );
void CG_RsCrosshairAt( float *x, float *y );
void CG_RsDrawCross( float cx, float cy, float size );
float CG_RsVersus( const char *left, const char *right, const char *scoreL, const char *scoreR, const char *caption );
void CG_RsWings( float cx, float y, float frac, const vec4_t color );
const char *CG_RsItemName( int holdable );

// RESOLVE 1.3.3: o resto da tela de jogo (cg_resolve_screen.c)
qboolean CG_RsPT( void );
const char *CG_RsKeyName( int key );
qboolean CG_RsUnseen( int num );
float CG_RsTop( float height );
void CG_RsEmblem( float cx, float cy, float r, float alpha );	// cg_resolve_load.c
float CG_RsKeyCap( float x, float y, float h, int key, float alpha );
void CG_RsTint( const vec4_t color );
void CG_RsZoomMask( void );
void CG_RsUpperRight( void );
void CG_RsTopScores( void );
qboolean CG_RsFollow( void );
const char *CG_RsGametypeName( int gametype );
void CG_RsWarmup( void );
void CG_RsSpectator( void );
void CG_RsSiegeTimer( int seconds, qboolean mine );
void CG_RsSiegeDeathTimer( int seconds );
void CG_RsSiegeItemFrame( float *x, float *y, float *w, float *h );
void CG_RsVotes( void );
void CG_RsHolocrons( void );
void CG_RsActivePowers( void );
void CG_RsMeters( void );
void CG_RsPickup( void );
void CG_RsCrossBar( float x, float y, int n, float frac, const vec4_t color, int icon );
const vec_t *CG_RsOwnerColor( int teamowner );
void CG_RsPushable( float x, float y );
void CG_RsAimedName( const char *name, int client, int relation, qboolean pilot, float alpha );
void CG_RsLock( const vec3_t org, int steps, float radius );
void CG_RsLagSample( int back, int *frame, int *snap, int *flags );	// cg_draw.c
void CG_RsLagometer( void );
void CG_RsCenterString( void );
void CG_RsChat( void );

// RESOLVE 1.3.3: veículos (cg_resolve_vehicle.c)
qboolean CG_RsVehicleHUD( qboolean *mine );
qboolean CG_RsVehicleReticle( float x, float y, const vec4_t color );
void CG_RsBrackets( void );
float CG_RsRadar( float y );
void CG_RsMissileAlarm( void );
void CG_RsVehicleReset( void );

// RESOLVE 1.0.4: câmera e Photo mode (cg_resolve_photo.c)
float CG_RsCamRange( float want );
float CG_RsCamSide( float want );
qboolean CG_RsCamFrozen( void );
void CG_RsCam_f( void );
void CG_RsPhoto_f( void );
void CG_RsPhotoExit( void );
qboolean CG_RsPhotoActive( void );
void CG_RsPhotoFrame( void );
void CG_RsPhotoView( void );
void CG_RsPhotoAddLights( void );
qboolean CG_RsPhotoHidePlayer( centity_t *cent );
qboolean CG_RsPhotoDraw2D( void );
qboolean CG_RsPhotoKey( int key, qboolean down );
qboolean CG_RsPhotoMouse( int dx, int dy );
void CG_RsPhotoInit( void );
void CG_RsPhotoShutdown( void );

// RESOLVE 1.2.0: relógio do Photo mode (cg_resolve_clock.c)
typedef enum { RS_CLOCK_OFF, RS_CLOCK_DEMO, RS_CLOCK_LOCAL, RS_CLOCK_CATCHUP, RS_CLOCK_LEAVING } rsClock_t;
void CG_RsClockInit( void );
void CG_RsClockBegin( rsClock_t mode );
void CG_RsClockEnd( void );
void CG_RsClockFrame( void );
void CG_RsClockPlay( qboolean on );
qboolean CG_RsClockPlaying( void );
void CG_RsClockRate( float rate );
void CG_RsClockStep( int ms );
qboolean CG_RsClockBusy( void );
int CG_RsClockBack( void );
qboolean CG_RsClockNeedSplit( void );
void CG_RsClockRecord( float fps, qboolean live );

// RESOLVE 1.2.0: voltar no tempo na demo (cg_resolve_rewind.c)
qboolean CG_RsGetSnapshot( int num, snapshot_t *dest );
int CG_RsSceneTime( int serverTime );
int CG_RsRewindFirst( void );
void CG_RsRewindReset( void );
qboolean CG_RsSimulating( void );
void CG_RsTrailForget( void );

// RESOLVE 1.2.0: junta os trechos do vídeo (cg_resolve_avi.c)
const char *CG_RsAviPartName( int part, qboolean second );
const char *CG_RsAviFrameName( int frame );
void CG_RsAviEmpty( const char *name );
int CG_RsAviStart( const char *out, int fps, int w, int h, qboolean jpg, int count );
int CG_RsAviStep( int budgetMs );
void CG_RsAviStop( void );

// RESOLVE 1.0.4: lâmina e rastro do sabre (cg_resolve_trail.c)
void CG_RsTrailRegister( void );
void CG_RsSaberColor( int color, vec3_t rgb );
qboolean CG_RsParseRGB( const char *s, vec3_t rgb );
void CG_RsTrailNote( centity_t *cent, int saberNum, int bladeNum, const vec3_t org, const vec3_t dir, float len, qboolean thrown, qboolean attacking );
qboolean CG_RsBladeMotion( int entNum, vec3_t tip, vec3_t vel );
int CG_RsTrailPolys( void );
float CG_RsSaberLight( const vec3_t mid );
void CG_RsBlade( centity_t *cent, int saberNum, int bladeNum, const vec3_t org, const vec3_t dir, float len, float lenMax, float radius, const vec3_t rgb, int rfx, qboolean trail, qboolean doLight );
void CG_RsClassicShaders( qhandle_t *glow, qhandle_t *core );

// RESOLVE 1.0.4: ragdoll e corte quente (cg_resolve_death.c)
void CG_RsDeathRegister( void );
void CG_RsDeathTrack( centity_t *cent );
void CG_RsDecisiveHit( int entNum );
qboolean CG_RsRagAllowed( void );
qboolean CG_RsRagNow( centity_t *cent );
void CG_RsRagBegin( centity_t *cent );
qboolean CG_RsRagSkip( centity_t *cent );
void CG_RsRagKick( centity_t *cent );
void CG_RsLimbMade( centity_t *limb, centity_t *owner, int stubBolt );
void CG_RsLimbFrame( centity_t *limb );
void CG_RsCutColor( float f, vec3_t rgb );

// RESOLVE 1.1.0: OpenJK e EternalJK (cg_resolve_engine.c)
int CG_RsProbeShift( cgameImport_t *import );
cgameImport_t *CG_RsEngineTable( cgameImport_t *import );
int CG_RsCmdBackup( int current );
cgameExport_t *CG_RsEngineExport( const cgameExport_t *exports );

// RESOLVE 1.1.0: coldre (cg_resolve_holster.c)
void CG_RsHolster( centity_t *cent, clientInfo_t *ci, const refEntity_t *body );
void CG_RsHolsterBody( centity_t *body, int clientNum );
void CG_RsHolsterShutdown( void );
// 1.2.0: armas de fogo (cg_resolve_guns.c)
qboolean CG_RsGunStowed( int entityNum );
void CG_RsGunFrame( void );
float CG_RsGunAimFrac( void );
float CG_RsGunOpenFrac( void );
float CG_RsGunFov( float fov );
float CG_RsGunSensitivity( void );
float CG_RsAimRange( float range );
float CG_RsAimSide( float side );
float CG_RsAimShoulder( void );
float CG_RsAimHeight( float height );
qboolean CG_RsGunPath( vec3_t start, vec3_t dir );
void CG_RsAimView( const vec3_t org, vec3_t angles );
void CG_RsGunCrossSettle( float *x, float *y );
qboolean CG_RsGunViewmodel( const playerState_t *ps, vec3_t origin, vec3_t angles );
qboolean CG_RsDrawWeaponSelect( void );
qboolean CG_RsDrawForceSelect( void );
qboolean CG_RsDrawInvenSelect( void );
void CG_RsDrawReticle( float cx, float cy );
// 1.3.0: dimensões e duelos isolados (cg_resolve_duel.c)
void CG_RsDimFilter( snapshot_t *s );
qboolean CG_RsDuelistLook( const centity_t *cent, refEntity_t *body );
void CG_RsDuelCommand( void );
void CG_RsMsg_f( void );
void CG_RsDuelFrame( void );
void CG_RsDrawDuel( void );
qboolean CG_RsDuelLabel( void );
void CG_RsDuelReset( void );
// 1.2.2: sabre e pistola (cg_resolve_pistol.c)
void CG_RsPistolState( const centity_t *cent, qboolean *form, qboolean *aiming, qboolean *pose2 );
qboolean CG_RsPistolInHand( int entityNum );
void CG_RsPistolFreeze( const centity_t *cent, int newAnimation, const animation_t *anim, int *firstFrame, int *lastFrame, int *flags, float *speed );
void CG_RsPistolArm( centity_t *cent, clientInfo_t *ci );
void CG_RsPistolDraw( centity_t *cent, clientInfo_t *ci, const refEntity_t *body );
void CG_RsPistolFire( centity_t *cent );
void CG_RsPistolReset( void );
void CG_RsPistolPoint( vec3_t point );
void CG_RsDrawPistolAt( const vec3_t at, const vec3_t barrel, const vec3_t top, float scale, const refEntity_t *parent );
qboolean CG_RsPistolView( void );
qboolean CG_RsHolsterHand( centity_t *cent, clientInfo_t *ci );
int CG_RsHolsterTorso( const centity_t *cent );
qboolean CG_RsBladeWasOff( const centity_t *cent );
void CG_RsSaberKey( void );
qboolean CG_RsSaberKeyHeld( void );
void CG_RsSaberKeyFrame( void );
void CG_RsStow_f( void );
void CG_RsStowDraw( void );
void CG_RsHolsterBodyDraw( centity_t *body, const refEntity_t *ent );
