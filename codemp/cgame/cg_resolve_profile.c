/*
===========================================================================
RESOLVE 1.3.1 — números do perfil

Conta, só para o próprio jogador, kills, mortes, duelos, perfeitos, golpes
decisivos e tiros devolvidos que acertaram, separando pessoas de bots e NPCs.
Tudo fica numa cvar guardada no computador dele (rs_profile): é um registro
pessoal, não um ranking. O menu (ui_resolve.c, aba Perfil) lê a mesma cvar.

Formato: "1" e 30 números separados por espaço:
  9 de pessoas, 9 de bots: kills mortes perfeitos bloqueios decisivos tiros
                           duelosVencidos duelos duelosSemPerderVida
  4 grupos de 3 (tudo, pessoas, bots): sequência de kills agora, a melhor,
                           sequência de duelos agora, a melhor

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"

typedef enum { PF_KILLS, PF_DEATHS, PF_PERFECT, PF_BLOCKS, PF_DECISIVE, PF_SHOTS, PF_DUELS_WON, PF_DUELS, PF_DUELS_CLEAN, PF_NUM } pfField_t;
typedef enum { PF_RUN, PF_RUN_BEST, PF_DUEL_RUN, PF_DUEL_RUN_BEST, PF_RUNS } pfRun_t;

#define PF_MAX			9999999
#define PF_SAVE_MS		10000	// gravar a cvar faz o jogo escrever o config: não a cada bloqueio

static struct {
	int			n[2][PF_NUM];		// 0 pessoas, 1 bots e NPCs
	int			run[PF_RUNS][3];	// 0 tudo, 1 pessoas, 2 bots
	qboolean	loaded, dirty;
	int			saveAt;
	int			lastFoe, lastFoeTime;
	// duelo em andamento
	qboolean	dueling, clean;
	int			health, damageEvent;
	// a cvar
	char		written[MAX_CVAR_VALUE_STRING];
	int			seen;
} pf;

static void PfLoad( void ) {
	char	buf[MAX_CVAR_VALUE_STRING], *p = buf;
	int		*out[PF_NUM * 2 + PF_RUNS * 3], i, k, n = 0;

	for ( k = 0; k < 2; k++ )
		for ( i = 0; i < PF_NUM; i++ )
			out[n++] = &pf.n[k][i];
	for ( k = 0; k < PF_RUNS; k++ )
		for ( i = 0; i < 3; i++ )
			out[n++] = &pf.run[k][i];
	memset( pf.n, 0, sizeof( pf.n ) );
	memset( pf.run, 0, sizeof( pf.run ) );
	pf.loaded = qtrue;
	pf.dirty = qfalse;

	trap->Cvar_VariableStringBuffer( "rs_profile", buf, sizeof( buf ) );
	Q_strncpyz( pf.written, buf, sizeof( pf.written ) );
	if ( strtol( p, &p, 10 ) != 1 )
		return;		// vazio, ou de um formato que não conheço
	for ( i = 0; i < n; i++ ) {
		char *end;
		const long v = strtol( p, &end, 10 );
		if ( end == p )
			break;
		*out[i] = v < 0 ? 0 : v > PF_MAX ? PF_MAX : (int)v;
		p = end;
	}
}

static void PfSave( void ) {
	char	buf[MAX_CVAR_VALUE_STRING] = "1";
	int		i, k;

	if ( !pf.loaded || !pf.dirty )
		return;
	for ( k = 0; k < 2; k++ )
		for ( i = 0; i < PF_NUM; i++ )
			Q_strcat( buf, sizeof( buf ), va( " %d", pf.n[k][i] ) );
	for ( k = 0; k < PF_RUNS; k++ )
		for ( i = 0; i < 3; i++ )
			Q_strcat( buf, sizeof( buf ), va( " %d", pf.run[k][i] ) );
	trap->Cvar_Set( "rs_profile", buf );
	Q_strncpyz( pf.written, buf, sizeof( pf.written ) );
	pf.dirty = qfalse;
	pf.saveAt = 0;
}

static void PfAdd( int who, pfField_t field ) {
	if ( pf.n[who][field] < PF_MAX )
		pf.n[who][field]++;
	pf.dirty = qtrue;
}

// mais um na sequência (de kills ou de duelos), e a melhor de todas
static void PfRunUp( pfRun_t run, int who ) {
	int i, k[2];

	k[0] = 0;
	k[1] = who + 1;
	for ( i = 0; i < 2; i++ ) {
		if ( pf.run[run][k[i]] < PF_MAX )
			pf.run[run][k[i]]++;
		if ( pf.run[run][k[i]] > pf.run[run + 1][k[i]] )
			pf.run[run + 1][k[i]] = pf.run[run][k[i]];
	}
	pf.dirty = qtrue;
}

// só conta o que é meu, ao vivo: nem demo, nem assistindo, nem o passado refeito pelo Photo mode
static qboolean PfCounting( void ) {
	return ( pf.loaded && rsParams.rs_enable && cg.snap && !cg.demoPlayback && !CG_RsSimulating()
		&& !( cg.snap->ps.pm_flags & PMF_FOLLOW ) && cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR ) ? qtrue : qfalse;
}

// 0 = pessoa, 1 = bot ou NPC
static int PfWho( int entNum ) {
	if ( entNum < 0 || entNum >= MAX_CLIENTS )
		return 1;
	return ( cgs.clientinfo[entNum].botSkill != -1 ) ? 1 : 0;
}

// morreu sozinho (queda, comando): conta com quem estava lutando ou, sem ninguém, com quem está no servidor
static int PfWhoWorld( void ) {
	int i;

	if ( pf.lastFoeTime && cg.time - pf.lastFoeTime < 10000 && cg.time >= pf.lastFoeTime )
		return PfWho( pf.lastFoe );
	for ( i = 0; i < cgs.maxclients && i < MAX_CLIENTS; i++ )
		if ( i != cg.snap->ps.clientNum && cgs.clientinfo[i].infoValid && !PfWho( i ) )
			return 0;
	return 1;
}

static void PfSoon( void ) {
	if ( !pf.saveAt )
		pf.saveAt = trap->Milliseconds() + PF_SAVE_MS;
}

static void PfDuelEnd( qboolean won, qboolean clean, int opponent ) {
	const int who = PfWho( opponent );

	PfAdd( who, PF_DUELS );
	if ( won ) {
		PfAdd( who, PF_DUELS_WON );
		if ( clean )
			PfAdd( who, PF_DUELS_CLEAN );
		PfRunUp( PF_DUEL_RUN, who );
	}
	else
		pf.run[PF_DUEL_RUN][0] = pf.run[PF_DUEL_RUN][who + 1] = 0;
	PfSave();
}

void CG_RsProfileInit( void ) {
	memset( &pf, 0, sizeof( pf ) );
	PfLoad();
}

void CG_RsProfileCombat( int kind, int subject, int other, int flags ) {
	const int		me = cg.snap ? cg.snap->ps.clientNum : -1;
	const qboolean	shot = ( flags & RS_EVF_SHOT ) ? qtrue : qfalse;

	if ( ( subject != me && other != me ) || !PfCounting() )
		return;
	if ( other >= 0 && other < ENTITYNUM_WORLD && subject != other ) {
		pf.lastFoe = ( subject == me ) ? other : subject;
		pf.lastFoeTime = cg.time;
	}
	switch ( kind ) {
	case RS_EV_PERFECT:		// só golpes de sabre: uma rajada encheria a conta
	case RS_EV_NORMAL:
	case RS_EV_POOR:
		if ( subject != me || shot )
			return;
		PfAdd( PfWho( other ), PF_BLOCKS );
		if ( kind == RS_EV_PERFECT )
			PfAdd( PfWho( other ), PF_PERFECT );
		break;
	case RS_EV_DECISIVE:
		if ( other != me )
			return;
		PfAdd( PfWho( subject ), PF_DECISIVE );
		break;
	case RS_EV_SHOTHIT:
		if ( other != me )
			return;
		PfAdd( PfWho( subject ), PF_SHOTS );
		break;
	default:
		return;
	}
	PfSoon();
}

void CG_RsProfileObituary( int target, int attacker, int mod ) {
	const int me = cg.snap ? cg.snap->ps.clientNum : -1;
	int who;

	if ( ( target != me && attacker != me ) || mod == MOD_TEAM_CHANGE || !PfCounting() )
		return;
	if ( target != me ) {
		who = PfWho( target );
		PfAdd( who, PF_KILLS );
		PfRunUp( PF_RUN, who );
		if ( cgs.gametype == GT_DUEL )	// no modo Duelo, cada morte é um duelo
			PfDuelEnd( qtrue, qfalse, target );
	}
	else {
		who = ( attacker == me || attacker < 0 || attacker >= MAX_GENTITIES || attacker == ENTITYNUM_WORLD || attacker == ENTITYNUM_NONE ) ? PfWhoWorld() : PfWho( attacker );
		PfAdd( who, PF_DEATHS );
		memset( pf.run[PF_RUN], 0, sizeof( pf.run[PF_RUN] ) );
		if ( cgs.gametype == GT_DUEL && attacker != me && attacker >= 0 && attacker < MAX_CLIENTS )
			PfDuelEnd( qfalse, qfalse, attacker );
	}
	PfSave();
}

// duelo privado: avisos do servidor (cg_resolve_duel.c)
void CG_RsProfileDuel( const char *what, int opponent ) {
	if ( !PfCounting() )
		return;
	if ( !strcmp( what, "start" ) ) {
		pf.dueling = pf.clean = qtrue;
		pf.health = cg.snap->ps.stats[STAT_HEALTH];
		pf.damageEvent = cg.snap->ps.damageEvent;
	}
	else if ( !strcmp( what, "win" ) || !strcmp( what, "lose" ) || !strcmp( what, "draw" ) ) {
		PfDuelEnd( !strcmp( what, "win" ) ? qtrue : qfalse, ( pf.dueling && pf.clean ) ? qtrue : qfalse, opponent );
		pf.dueling = qfalse;
	}
	else if ( !strcmp( what, "cancel" ) )
		pf.dueling = qfalse;		// não conta
}

void CG_RsProfileFrame( void ) {
	if ( pf.dueling && cg.snap ) {
		const playerState_t *ps = &cg.snap->ps;
		if ( ps->damageEvent != pf.damageEvent && ps->stats[STAT_HEALTH] < pf.health )
			pf.clean = qfalse;
		pf.damageEvent = ps->damageEvent;
		pf.health = ps->stats[STAT_HEALTH];
	}
	if ( pf.saveAt && ( trap->Milliseconds() >= pf.saveAt || ( trap->Key_GetCatcher() & KEYCATCH_UI ) ) )	// com o menu aberto, o Perfil mostra o de agora
		PfSave();
	if ( rs_profile.modificationCount != pf.seen ) {
		pf.seen = rs_profile.modificationCount;
		if ( strcmp( rs_profile.string, pf.written ) )
			PfLoad();		// mudou por fora: o jogador zerou pelo menu, no meio da partida
	}
}

void CG_RsProfileShutdown( void ) {
	PfSave();
}
