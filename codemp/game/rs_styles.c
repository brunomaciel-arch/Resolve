/*
===========================================================================
RESOLVE 1.1.0 — estilos de luta no multiplayer, com Desann e Tavion

O jogo base já tem os dois estilos (animações próprias, usadas pelos
personagens e em algumas classes do Siege), mas o ciclo da tecla só vai do
Rápido ao Forte. Aqui cada jogador escolhe um conjunto no menu de sabres:

  clássico: Rápido, Médio e Forte
  Desann e mais um dos três
  Tavion e mais um dos três
  Saber & Blaster Pistol (1.2.2): só Desann ou só Tavion, com a pistola na mão esquerda

A tecla de estilo passa só pelos estilos do conjunto. A escolha viaja no
userinfo (rs_styleMain, rs_stylePair e rs_pistolStyle). Vale para um sabre; com dois sabres
e no bastão, a tecla continua apagando a segunda lâmina, como no JKA.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "g_local.h"
#include "bg_saga.h"
#include "rs_main.h"

qboolean WP_UseFirstValidSaberStyle( saberInfo_t *saber1, saberInfo_t *saber2, int saberHolstered, int *saberAnimLevel );

typedef struct rsKit_s {
	int main;	// 0 = clássico, SS_DESANN ou SS_TAVION
	int pair;	// SS_FAST, SS_MEDIUM ou SS_STRONG
	int pistol;	// Saber & Blaster Pistol: main sozinho, com a pistola
} rsKit_t;

static rsKit_t rsKits[MAX_CLIENTS];

#define RS_BIT( style )	( 1 << ( style ) )
#define RS_CLASSIC		( RS_BIT( SS_FAST ) | RS_BIT( SS_MEDIUM ) | RS_BIT( SS_STRONG ) )

static qboolean RS_StylesActive( const gentity_t *ent ) {
	if ( !rsParams.rs_enable || !rsParams.rs_allStyles || level.gametype == GT_SIEGE )
		return qfalse;
	if ( !ent || !ent->client || ent->s.number >= MAX_CLIENTS )
		return qfalse;
	// um sabre só; dois sabres e bastão têm estilo próprio
	return ( !ent->client->saber[1].model[0] && !( ent->client->saber[0].saberFlags & SFL_TWO_HANDED ) ) ? qtrue : qfalse;
}

// Bots de nível Mestre e Grão-Mestre também usam os estilos novos; o conjunto muda por vaga.
static rsKit_t RS_KitOf( const gentity_t *ent ) {
	rsKit_t kit = { 0, SS_MEDIUM, 0 };

	if ( ent->r.svFlags & SVF_BOT ) {
		if ( RS_BotSkillLevel( ent->s.number ) >= 3 ) {
			switch ( ent->s.number % 3 ) {
			case 1:		kit.main = SS_DESANN; kit.pair = SS_FAST; break;
			case 2:		kit.main = SS_TAVION; kit.pair = SS_STRONG; break;
			default:	break;
			}
		}
		return kit;
	}
	kit = rsKits[ent->s.number];
	if ( !rsParams.rs_pistolRule || level.gametype == GT_JEDIMASTER )
		kit.pistol = 0;	// sem a pistola aqui: vale como Desann ou Tavion e mais um
	return kit;
}

// Estilos que o jogador pode usar agora, um bit por estilo (0 = regra do JKA)
int RS_StyleKit( const gentity_t *ent ) {
	rsKit_t	kit;
	int		mask;

	if ( !RS_StylesActive( ent ) )
		return 0;
	kit = RS_KitOf( ent );
	mask = !kit.main ? RS_CLASSIC : kit.pistol ? RS_BIT( kit.main ) : ( RS_BIT( kit.main ) | RS_BIT( kit.pair ) );
	if ( mask & ~ent->client->saber[0].stylesForbidden )
		mask &= ~ent->client->saber[0].stylesForbidden;	// cabos que proíbem estilos
	return mask;
}

// O estilo pedido, se puder; senão o principal do conjunto (ou o limite do JKA)
int RS_StyleFor( const gentity_t *ent, int style ) {
	int mask = RS_StyleKit( ent ), i;

	if ( !mask ) {	// como no JKA: até o nível de Ataque de sabre
		style = Com_Clampi( SS_FAST, SS_STRONG, style );
		if ( level.gametype != GT_SIEGE && style > ent->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE] )
			style = ent->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE];
		return style;
	}
	if ( style > SS_NONE && style < SS_NUM_SABER_STYLES && ( mask & RS_BIT( style ) ) )
		return style;
	i = RS_KitOf( ent ).main;
	if ( i && ( mask & RS_BIT( i ) ) )
		return i;
	for ( i = SS_FAST; i < SS_NUM_SABER_STYLES; i++ ) {
		if ( mask & RS_BIT( i ) )
			return i;
	}
	return SS_FAST;
}

// Próximo do conjunto, para a tecla de estilo
int RS_StyleNext( const gentity_t *ent, int style ) {
	int mask = RS_StyleKit( ent ), n;

	for ( n = 0; mask && n < SS_NUM_SABER_STYLES; n++ ) {
		if ( ++style >= SS_NUM_SABER_STYLES )
			style = SS_FAST;
		if ( style > SS_NONE && ( mask & RS_BIT( style ) ) )
			return style;
	}
	return RS_StyleFor( ent, style );
}

// Troca agora ou, no meio de um golpe, quando ele acabar (a mesma fila do JKA)
void RS_SetStyle( gentity_t *ent, int style ) {
	gclient_t *cl = ent->client;

	if ( level.gametype != GT_SIEGE )
		WP_UseFirstValidSaberStyle( &cl->saber[0], &cl->saber[1], cl->ps.saberHolstered, &style );
	if ( cl->ps.weaponTime <= 0 ) {
		cl->ps.fd.saberAnimLevelBase = cl->ps.fd.saberAnimLevel = style;
		cl->saberCycleQueue = 0;
	}
	else {
		cl->ps.fd.saberAnimLevelBase = cl->saberCycleQueue = style;
	}
}

static int RS_CurrentStyle( const gentity_t *ent ) {
	return ent->client->saberCycleQueue ? ent->client->saberCycleQueue : ent->client->ps.fd.saberAnimLevel;
}

// Chamado quando o userinfo muda: lê a escolha do menu e aplica na hora
void RS_StyleUserinfo( gentity_t *ent, const char *userinfo ) {
	rsKit_t	kit, *old;
	int		style;

	if ( !ent->client || ent->s.number >= MAX_CLIENTS || ( ent->r.svFlags & SVF_BOT ) )
		return;

	kit.main = atoi( Info_ValueForKey( userinfo, "rs_styleMain" ) );
	kit.pair = atoi( Info_ValueForKey( userinfo, "rs_stylePair" ) );
	kit.pistol = ( kit.main == RS_STYLE_PISTOL ) ? 1 : 0;
	if ( kit.pistol )
		kit.main = ( atoi( Info_ValueForKey( userinfo, "rs_pistolStyle" ) ) == SS_DESANN ) ? SS_DESANN : SS_TAVION;
	if ( kit.main != SS_DESANN && kit.main != SS_TAVION )
		kit.main = 0;
	if ( kit.pair < SS_FAST || kit.pair > SS_STRONG )
		kit.pair = SS_MEDIUM;

	old = &rsKits[ent->s.number];
	if ( kit.main == old->main && kit.pair == old->pair && kit.pistol == old->pistol )
		return;
	style = ( kit.main && kit.main != old->main ) ? kit.main : 0;	// escolheu Desann ou Tavion: já entra nele
	*old = kit;

	if ( ent->client->pers.connected != CON_CONNECTED || ent->client->sess.sessionTeam == TEAM_SPECTATOR || ent->health <= 0 )
		return;
	if ( RS_StyleKit( ent ) )
		RS_SetStyle( ent, RS_StyleFor( ent, style ? style : RS_CurrentStyle( ent ) ) );
}

// Bots: 0 = o golpe mais rápido do conjunto, 1 = o do meio, 2 = o mais forte, -1 = fica como está.
// Devolve qfalse quando vale a regra do JKA.
qboolean RS_BotStyle( gentity_t *ent, int want ) {
	static const int order[] = { SS_FAST, SS_TAVION, SS_MEDIUM, SS_DESANN, SS_STRONG };
	int mask = RS_StyleKit( ent ), i, pick = 0, best = 99;
	int aim = want == 0 ? 0 : want == 1 ? 2 : 4;

	if ( !mask )
		return qfalse;
	if ( want < 0 )
		return qtrue;
	for ( i = 0; i < (int)ARRAY_LEN( order ); i++ ) {
		int d = abs( i - aim );
		if ( ( mask & RS_BIT( order[i] ) ) && d < best ) {
			best = d;
			pick = order[i];
		}
	}
	if ( pick && pick != RS_CurrentStyle( ent ) )
		RS_SetStyle( ent, pick );
	return qtrue;
}

/*
/rs_style <estilo>: vai direto a um estilo do conjunto, sem passar pelos outros.
Aceita o nome em português ou inglês, ou o número. Boa para ligar a uma tecla.
*/
void Cmd_RsStyle_f( gentity_t *ent ) {
	static const struct { const char *name; int style; } names[] = {
		{ "1", SS_FAST }, { "rapido", SS_FAST }, { "fast", SS_FAST }, { "blue", SS_FAST },
		{ "2", SS_MEDIUM }, { "medio", SS_MEDIUM }, { "medium", SS_MEDIUM }, { "yellow", SS_MEDIUM },
		{ "3", SS_STRONG }, { "forte", SS_STRONG }, { "strong", SS_STRONG }, { "red", SS_STRONG },
		{ "4", SS_DESANN }, { "desann", SS_DESANN },
		{ "5", SS_TAVION }, { "tavion", SS_TAVION },
	};
	char	arg[32];
	int		mask, i, style = 0;

	if ( ent->health <= 0 || ent->client->sess.sessionTeam == TEAM_SPECTATOR || ent->client->ps.weapon != WP_SABER )
		return;
	mask = RS_StyleKit( ent );
	if ( !mask ) {
		trap->SendServerCommand( ent - g_entities, "print \"^3RESOLVE^7 /rs_style vale para um sabre so, com rs_allStyles 1.\n\"" );
		return;
	}
	trap->Argv( 1, arg, sizeof( arg ) );
	for ( i = 0; i < (int)ARRAY_LEN( names ); i++ ) {
		if ( !Q_stricmp( arg, names[i].name ) )
			style = names[i].style;
	}
	if ( !style )
		trap->SendServerCommand( ent - g_entities, "print \"^3RESOLVE^7 Uso: /rs_style rapido | medio | forte | desann | tavion\n\"" );
	else if ( !( mask & RS_BIT( style ) ) )
		trap->SendServerCommand( ent - g_entities, "print \"^3RESOLVE^7 Esse estilo nao esta no seu conjunto. Escolha no menu do sabre de luz.\n\"" );
	else
		RS_SetStyle( ent, style );
}

/*
===========================================================================
Saber & Blaster Pistol (1.2.2): um estilo próprio, com os golpes do Desann ou do Tavion
(RS_StyleUserinfo). O servidor marca o playerState, e o pmove cuida do resto.
Os bots ainda não sabem usar a pistola, e o conjunto deles nunca é este.
===========================================================================
*/

static qboolean rsPistolPose2[MAX_CLIENTS];

void RS_PistolUserinfo( gentity_t *ent, const char *userinfo ) {
	if ( !ent->client || ent->s.number >= MAX_CLIENTS )
		return;
	rsPistolPose2[ent->s.number] = ( atoi( Info_ValueForKey( userinfo, "rs_pistolPose" ) ) == 2 ) ? qtrue : qfalse;
}

void RS_PistolThink( gentity_t *ent ) {
	int *flags2;

	if ( !ent->client || ent->s.number >= MAX_CLIENTS )
		return;
	flags2 = &ent->client->ps.stats[STAT_RS_FLAGS2];
	*flags2 &= ~( RS_FLAG2_PISTOL | RS_FLAG2_PISTOLPOSE2 );
	if ( RS_StylesActive( ent ) && RS_KitOf( ent ).pistol )
		*flags2 |= RS_FLAG2_PISTOL;
	if ( rsPistolPose2[ent->s.number] )
		*flags2 |= RS_FLAG2_PISTOLPOSE2;
}
