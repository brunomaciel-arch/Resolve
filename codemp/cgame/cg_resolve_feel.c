/*
===========================================================================
RESOLVE 1.3.1 — o peso da guarda e o aviso de Postura crítica

  - tremor da câmera ao defender (rs_shake): cresce com a Postura, muda de
    patamar quando ela fica crítica, e é maior no perfeito e na quebra. É um
    balanço curto que some sozinho, do lado de onde veio o golpe. Só mexe na
    câmera: a mira do servidor e o tiro continuam onde estavam;
  - Postura crítica (a partir de rs_forceKnockPosture, 80): zumbido instável
    do sabre com uma batida grave que acelera (rs_critSound), e a barra treme
    (rs_critBar, desenhada em cg_resolve_hud.c);
  - perfeito: a lâmina fica branca por um instante (rs_perfectBlade), um tom
    que sobe a cada perfeito seguido (rs_perfectTone) e o anel da janela do
    contra-ataque (rs_perfectRing, também no cg_resolve_hud.c).

Os sons são sintetizados por resolve-assets/gen_sounds.py.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"

#define RS_TONES		5
#define RS_STREAK_MS	12000	// perfeitos mais separados que isto não são seguidos
#define RS_WHITE_MS		220

static struct {
	// tremor
	int			shakeStart, shakeDur;
	float		shakeAmp, shakeSide;
	// Postura crítica
	qboolean	critical;
	int			nextPulse;
	// perfeito
	int			streak, lastPerfect, counterStart;
	int			lastHealth;
	int			white[MAX_GENTITIES];
	sfxHandle_t	hum, pulse, tone[RS_TONES];
} rf;

void CG_RsFeelRegister( void ) {
	int i;

	memset( &rf, 0, sizeof( rf ) );
	rf.hum = trap->S_RegisterSound( "sound/rs/unstable.wav" );
	rf.pulse = trap->S_RegisterSound( "sound/rs/pulse.wav" );
	for ( i = 0; i < RS_TONES; i++ )
		rf.tone[i] = trap->S_RegisterSound( va( "sound/rs/perfect%d.wav", i + 1 ) );
}

/*
===========================================================================
Tremor
===========================================================================
*/

static float RfEnvelope( int now ) {
	const float t = ( now - rf.shakeStart ) / (float)( rf.shakeDur > 0 ? rf.shakeDur : 1 );

	return ( t < 0.0f || t >= 1.0f ) ? 0.0f : ( 1.0f - t ) * ( 1.0f - t );
}

static void RfShake( float amp, int dur, float side ) {
	const float left = rf.shakeAmp * RfEnvelope( cg.time );

	amp *= Com_Clamp( 0.0f, 2.0f, rs_shake.value );
	if ( amp <= 0.0f || amp < left )
		return;		// um tremor fraco não corta um forte
	rf.shakeAmp = amp;
	rf.shakeDur = dur;
	rf.shakeStart = cg.time;
	rf.shakeSide = side;
}

// Quanto uma defesa treme, em graus, com a Postura entre 0 e 1. Acima do ponto crítico, outro patamar.
float CG_RsGuardShake( float posture ) {
	const float crit = CG_RsCriticalPoint() / (float)RS_PostureMax();

	if ( posture < crit || crit >= 1.0f )
		return 0.35f + 0.65f * posture;
	return 1.25f + 0.75f * ( posture - crit ) / ( 1.0f - crit );
}

// de que lado da tela está o outro (-1 esquerda, 1 direita): o balanço começa para o lado contrário
static float RfSideOf( int other ) {
	vec3_t	to, right;
	float	d;

	if ( other < 0 || other >= ENTITYNUM_WORLD || !cg_entities[other].currentValid )
		return ( cg.time & 64 ) ? 1.0f : -1.0f;
	VectorSubtract( cg_entities[other].lerpOrigin, cg.predictedPlayerState.origin, to );
	AngleVectors( cg.predictedPlayerState.viewangles, NULL, right, NULL );
	d = DotProduct( to, right );
	return ( fabsf( d ) < 4.0f ) ? ( ( cg.time & 64 ) ? 1.0f : -1.0f ) : d > 0.0f ? 1.0f : -1.0f;
}

// depois de CG_CalcViewValues: balança só o que se vê
void CG_RsFeelView( void ) {
	float	env, t, a;

	if ( !rf.shakeStart || !rsParams.rs_enable || CG_RsPhotoActive() )
		return;
	env = RfEnvelope( cg.time );
	if ( env <= 0.0f )
		return;
	t = ( cg.time - rf.shakeStart ) * 0.001f;
	a = rf.shakeAmp * env * ( cg.refdef.fov_x > 1.0f ? Com_Clamp( 0.3f, 1.2f, cg.refdef.fov_x / 90.0f ) : 1.0f );
	cg.refdef.viewangles[PITCH] += a * 0.75f * sinf( t * 66.0f );
	cg.refdef.viewangles[YAW] += a * 0.55f * rf.shakeSide * sinf( t * 58.0f );
	cg.refdef.viewangles[ROLL] += a * 0.80f * rf.shakeSide * sinf( t * 49.0f );
	AnglesToAxis( cg.refdef.viewangles, cg.refdef.viewaxis );
}

/*
===========================================================================
Postura crítica
===========================================================================
*/

// a partir de quanto a Postura é crítica: onde o Empurrão derruba e o perfeito desarma
int CG_RsCriticalPoint( void ) {
	const int max = RS_PostureMax();
	const int p = rsParams.rs_forceKnockPosture;

	return ( p > 0 && p < max ) ? p : max * 80 / 100;
}

// 0 = fora de perigo; senão, de 0.25 (acabou de entrar) a 1 (prestes a quebrar)
float CG_RsCritical( void ) {
	const playerState_t	*ps = &cg.predictedPlayerState;
	const int			point = CG_RsCriticalPoint(), max = RS_PostureMax();

	if ( !rsParams.rs_enable || !rf.critical )
		return 0.0f;
	return Com_Clamp( 0.25f, 1.0f, 0.25f + 0.75f * ( ps->stats[STAT_RS_POSTURE] - point ) / (float)( max - point > 0 ? max - point : 1 ) );
}

static void RfCriticalFrame( void ) {
	const playerState_t	*ps = &cg.predictedPlayerState;
	const int			posture = ps->stats[STAT_RS_POSTURE], point = CG_RsCriticalPoint();
	float				crit;

	if ( !rsParams.rs_enable || ps->stats[STAT_HEALTH] <= 0 || ps->persistant[PERS_TEAM] == TEAM_SPECTATOR || RS_PostureBroken( ps ) )
		rf.critical = qfalse;
	else if ( posture >= point )
		rf.critical = qtrue;
	else if ( posture < point - 4 )		// folga, para não ligar e desligar na beirada
		rf.critical = qfalse;
	if ( !rf.critical ) {
		rf.nextPulse = 0;
		return;
	}
	if ( !rs_critSound.integer || CG_RsPhotoActive() || CG_RsCamFrozen() )
		return;

	crit = CG_RsCritical();
	if ( ps->weapon == WP_SABER && !ps->saberHolstered && !ps->saberInFlight )
		trap->S_AddLoopingSound( ps->clientNum, cg.refdef.vieworg, vec3_origin, rf.hum );
	if ( cg.time >= rf.nextPulse || rf.nextPulse > cg.time + 2000 ) {
		trap->S_StartLocalSound( rf.pulse, CHAN_AUTO );
		rf.nextPulse = cg.time + (int)( 1000.0f - 480.0f * crit );
	}
}

/*
===========================================================================
Perfeito
===========================================================================
*/

// quanto a lâmina desta pessoa está branca agora (0 a 1)
float CG_RsBladeWhite( int entNum ) {
	int age;

	if ( entNum < 0 || entNum >= MAX_GENTITIES || !rf.white[entNum] || !rs_perfectBlade.integer )
		return 0.0f;
	age = cg.time - rf.white[entNum];
	return ( age < 0 || age >= RS_WHITE_MS ) ? 0.0f : 1.0f - age / (float)RS_WHITE_MS;
}

// quanto falta da janela do contra-ataque: 1 = acabou de abrir, 0 = fechada
float CG_RsCounterLeft( void ) {
	const int age = cg.time - rf.counterStart;

	if ( !rf.counterStart || !rs_perfectRing.integer || rsParams.rs_counterWindow <= 0 || age < 0 || age >= rsParams.rs_counterWindow )
		return 0.0f;
	return 1.0f - age / (float)rsParams.rs_counterWindow;
}

/*
===========================================================================
Entradas
===========================================================================
*/

void CG_RsFeelEvent( int kind, int subject, int other, int flags ) {
	const int		me = cg.snap ? cg.snap->ps.clientNum : -1;
	const qboolean	shot = ( flags & RS_EVF_SHOT ) ? qtrue : qfalse;
	float			posture, amp;

	if ( kind == RS_EV_PERFECT && subject >= 0 && subject < MAX_GENTITIES )
		rf.white[subject] = cg.time;
	if ( !cg.snap || ( subject != me && other != me ) )
		return;

	switch ( kind ) {
	case RS_EV_PERFECT:
		if ( subject != me ) {	// o meu golpe foi rebatido: o braço voa para trás
			if ( !shot )
				RfShake( 1.6f, 340, RfSideOf( subject ) );
			break;
		}
		RfShake( shot ? 0.8f : 1.7f, shot ? 240 : 360, RfSideOf( other ) );
		if ( rf.lastPerfect && cg.time - rf.lastPerfect < RS_STREAK_MS )
			rf.streak++;
		else
			rf.streak = 1;
		rf.lastPerfect = cg.time;
		if ( !shot )
			rf.counterStart = cg.time;
		if ( rs_perfectTone.integer )
			trap->S_StartLocalSound( rf.tone[( rf.streak > RS_TONES ? RS_TONES : rf.streak ) - 1], CHAN_AUTO );
		break;

	case RS_EV_NORMAL:
	case RS_EV_POOR:
		if ( subject != me )
			break;
		posture = cg.snap->ps.stats[STAT_RS_POSTURE] / (float)RS_PostureMax();
		amp = CG_RsGuardShake( Com_Clamp( 0.0f, 1.0f, posture ) );
		if ( kind == RS_EV_POOR )
			amp *= 1.3f;
		if ( shot )
			amp *= 0.45f;		// uma rajada não vira terremoto
		RfShake( amp, 220 + (int)( 60.0f * amp ), RfSideOf( other ) );
		if ( !shot || kind == RS_EV_POOR )
			rf.streak = 0;
		break;

	case RS_EV_KICK:	// 1.3.2
		if ( subject == me )
			RfShake( ( flags & RS_EVF_FELL ) ? 1.5f : 0.6f, 260, RfSideOf( other ) );
		break;

	case RS_EV_BREAK:
		if ( subject != me )
			break;
		RfShake( 3.2f, 600, RfSideOf( other ) );
		rf.streak = 0;
		rf.counterStart = 0;
		break;

	default:
		break;
	}
}

void CG_RsFeelFrame( void ) {
	if ( !cg.snap )
		return;
	if ( cg.snap->ps.stats[STAT_HEALTH] < rf.lastHealth - 1 )	// 1: a vida acima do máximo cai sozinha
		rf.streak = 0;		// apanhou: a sequência acaba
	rf.lastHealth = cg.snap->ps.stats[STAT_HEALTH];
	if ( rf.shakeStart > cg.time )	// o tempo voltou (demo)
		rf.shakeStart = rf.counterStart = rf.lastPerfect = rf.nextPulse = 0;
	RfCriticalFrame();
}
