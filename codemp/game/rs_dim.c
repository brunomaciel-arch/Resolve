/*
===========================================================================
RESOLVE 1.3.0 — dimensões, duelos isolados e Arena (só servidor)

Cada dupla que duela fica numa camada própria do mesmo mapa. Quem está em
outra camada não esbarra, não acerta e não é acertado. A regra é uma só,
RS_SameDim, usada em quatro lugares:

  - colisão: todo trap->Trace do módulo passa por RS_DimTrace;
  - dano: G_Damage;
  - buscas por perto: aparada automática e bots;
  - rede: cada tiro, som e efeito leva uma etiqueta com o dono, e o cliente
    (cg_resolve_duel.c) tira da própria tela e do próprio som o que não é da
    camada dele.

A Arena (1.3.1) é outra camada, para vários jogadores: entra e sai quem quer,
com /rs_dim. Um duelo começado nela volta para ela. Quem está em qual fica na
configstring CS_RS_ARENA.

A ideia de isolar o duelo sem mexer no motor vem do EternalJK/JA+. A técnica
aqui é outra: em vez de trocar o dono das entidades, o traço que bateu em
alguém de outra camada é refeito com essa entidade sem conteúdo.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "g_local.h"
#include "rs_main.h"

void Cmd_EngageDuel_f( gentity_t *ent );
static void RS_DuelBotAnswer( gentity_t *bot );
static void RS_DuelRefill( gentity_t *ent );

#define RS_DIM_ANY		-1		// do mapa: existe em todas as camadas
#define RS_DIM_MAIN		0		// a Principal
#define RS_DIM_ARENA	1		// a Arena (1.3.1)
#define RS_DIM_VANISH	200		// 1.3.4: + o número de quem está invisível: não esbarra em ninguém, não acerta nem é acertado
#define RS_DUEL_FULL		300		// 1.3.3: a vida fica cheia estes ms antes de a contagem acabar
#define RS_DUEL_PREPARE	2000	// ms de contagem entre aceitar e começar (o mesmo do JKA)
#define RS_DIM_DUEL		100		// + o menor número da dupla

static int		(*rsEngineBox)( const vec3_t mins, const vec3_t maxs, int *list, int maxcount );
static unsigned	rsArenaMask;		// quem está na Arena (o que já foi para a configstring)
static void		(*rsEngineTrace)( trace_t *results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask, int capsule, int traceFlags, int useLod );
static qboolean	rsDimActive;		// há duelo isolado ou alguém saindo de um: só então o traço é conferido
static int		rsActor;			// etiqueta de quem está agindo agora
static short	rsWins[MAX_CLIENTS][MAX_CLIENTS];	// vitórias em duelo desde que os dois estão no servidor

static qboolean RS_DuelIsolated( const gentity_t *ent ) {
	return ( rsParams.rs_enable && rsParams.rs_duelIsolate && ent->client->ps.duelInProgress ) ? qtrue : qfalse;
}

/*
De quem é a entidade: 0 = do mapa; 1 a 32 = jogador (número + 1); RS_DIMTAG_WORLD = NPC.
*/
int RS_DimTag( const gentity_t *ent ) {
	int hops;

	for ( hops = 0; ent && hops < 4; hops++ ) {
		if ( ent->s.number < MAX_CLIENTS && ent->client )
			return ent->s.number + 1;
		if ( ent->s.eType == ET_NPC || ( ent->client && ent->s.number >= MAX_CLIENTS ) )
			return RS_DIMTAG_WORLD;
		if ( ent->r.ownerNum >= 0 && ent->r.ownerNum < ENTITYNUM_WORLD && ent->r.ownerNum != ent->s.number )
			ent = &g_entities[ent->r.ownerNum];
		else if ( ent->parent && ent->parent != ent && ent->parent->client )
			ent = ent->parent;
		else
			break;
	}
	return 0;
}

// em que dimensão a pessoa está quando não duela
static int RS_ArenaOf( const gentity_t *ent ) {
	return ( rsParams.rs_enable && rsParams.rs_arena && ent->client->pers.rsDim == RS_DIM_ARENA ) ? RS_DIM_ARENA : RS_DIM_MAIN;
}

static int RS_DimOf( const gentity_t *ent ) {
	const int tag = RS_DimTag( ent );
	const gentity_t *owner;

	if ( !tag )
		return RS_DIM_ANY;
	if ( tag == RS_DIMTAG_WORLD )
		return RS_DIM_MAIN;
	owner = &g_entities[tag - 1];
	if ( !owner->client )
		return RS_DIM_MAIN;
	if ( RS_AdminVanished( tag - 1 ) )
		return RS_DIM_VANISH + tag - 1;
	if ( !RS_DuelIsolated( owner ) )
		return RS_ArenaOf( owner );
	return RS_DIM_DUEL + ( owner->client->ps.duelIndex < owner->s.number ? owner->client->ps.duelIndex : owner->s.number );
}

qboolean RS_SameDim( const gentity_t *a, const gentity_t *b ) {
	int da, db;

	if ( !rsDimActive || !a || !b || a == b )
		return qtrue;
	da = RS_DimOf( a );
	if ( da == RS_DIM_ANY )
		return qtrue;
	db = RS_DimOf( b );
	return ( db == RS_DIM_ANY || da == db ) ? qtrue : qfalse;
}

/*
Fim do duelo: alguém pode estar dentro de quem volta. Enquanto se encostam,
os dois se atravessam (só no movimento; golpes valem).
*/
static qboolean RS_IsGhost( const gentity_t *ent ) {
	return ( ent->s.number < MAX_CLIENTS && ent->client && ( ent->client->ps.stats[STAT_RS_FLAGS2] & RS_FLAG2_GHOST ) ) ? qtrue : qfalse;
}

static qboolean RS_PassesThrough( const gentity_t *mover, const gentity_t *touch, int mask ) {
	if ( mover == touch || !touch->inuse )
		return qfalse;
	if ( ( mask & CONTENTS_PLAYERCLIP ) && touch->client && mover->client && ( RS_IsGhost( mover ) || RS_IsGhost( touch ) ) )
		return qtrue;
	return RS_SameDim( mover, touch ) ? qfalse : qtrue;
}

static void RS_DimTrace( trace_t *results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentmask, int capsule, int traceFlags, int useLod ) {
	static int		saved[MAX_GENTITIES], list[MAX_GENTITIES];
	const gentity_t	*mover;
	int				i, n = 0;

	rsEngineTrace( results, start, mins, maxs, end, passEntityNum, contentmask, capsule, traceFlags, useLod );
	if ( !rsDimActive || passEntityNum < 0 || passEntityNum >= ENTITYNUM_WORLD )
		return;
	mover = &g_entities[passEntityNum];
	if ( !mover->inuse || !RS_DimTag( mover ) )
		return;		// portas e elevadores empurram todo mundo
	if ( !results->startsolid && !results->allsolid
		&& ( results->entityNum >= ENTITYNUM_WORLD || !RS_PassesThrough( mover, &g_entities[results->entityNum], contentmask ) ) )
		return;		// não bateu em ninguém de outra camada

	for ( i = 0; i < level.num_entities; i++ ) {
		gentity_t *e = &g_entities[i];
		if ( e->inuse && e->r.linked && ( e->r.contents & contentmask ) && RS_PassesThrough( mover, e, contentmask ) ) {
			list[n] = i;
			saved[n++] = e->r.contents;
			e->r.contents = 0;
		}
	}
	if ( !n )
		return;
	rsEngineTrace( results, start, mins, maxs, end, passEntityNum, contentmask, capsule, traceFlags, useLod );
	while ( n-- )
		g_entities[list[n]].r.contents = saved[n];
}

/*
1.3.1: quem está por perto (explosões, Força, nascimento, golpes em área). Essa
busca não diz para quem é; vale a dimensão de quem está agindo.
*/
static int RS_DimBox( const vec3_t mins, const vec3_t maxs, int *list, int maxcount ) {
	int			i, n = 0, count = rsEngineBox( mins, maxs, list, maxcount );
	int			mine;

	if ( !rsDimActive || !rsActor )
		return count;
	mine = rsActor == RS_DIMTAG_WORLD ? RS_DIM_MAIN : RS_DimOf( &g_entities[rsActor - 1] );
	for ( i = 0; i < count; i++ ) {
		const int dim = RS_DimOf( &g_entities[list[i]] );
		if ( dim == RS_DIM_ANY || dim == mine )
			list[n++] = list[i];
	}
	return n;
}

// a tabela do motor com o nosso traço no lugar do dele
gameImport_t *RS_DimTable( gameImport_t *import ) {
	static gameImport_t table;

	table = *import;
	rsEngineTrace = import->Trace;
	rsEngineBox = import->EntitiesInBox;
	table.Trace = RS_DimTrace;
	table.EntitiesInBox = RS_DimBox;
	rsDimActive = qfalse;
	rsArenaMask = ~0u;		// mapa novo: a configstring está vazia
	return &table;
}

/*
===========================================================================
Etiquetas de rede

Sons e efeitos são entidades criadas no meio do quadro, sem dizer de quem
são. O jogo avisa quem está agindo (RS_DimActor) e a etiqueta sai daí.
===========================================================================
*/

void RS_DimActor( const gentity_t *ent ) {
	rsActor = ent ? RS_DimTag( ent ) : 0;
}

void RS_DimStamp( gentity_t *e, int event ) {
	switch ( event ) {
	case EV_GLOBAL_SOUND:		// avisos do servidor e controle do cliente: todo mundo recebe
	case EV_GLOBAL_TEAM_SOUND:
	case EV_OBITUARY:
	case EV_MUTE_SOUND:
	case EV_DESTROY_GHOUL2_INSTANCE:
	case EV_DESTROY_WEAPON_MODEL:
	case EV_GIVE_NEW_RANK:
	case EV_SET_FREE_SABER:
	case EV_SET_FORCE_DISABLE:
	case EV_SIEGE_ROUNDOVER:
	case EV_SIEGE_OBJECTIVECOMPLETE:
	case EV_CTFMESSAGE:
	case EV_CLIENTJOIN:
		RS_PackDimTag( &e->s, 0 );
		break;
	default:
		RS_PackDimTag( &e->s, rsActor );
	}
}

// som ou evento que sai de alguém: vale o dono dele, não quem está agindo (porta aberta por um duelista: todos ouvem)
void RS_DimStampFor( gentity_t *e, const gentity_t *from ) {
	RS_PackDimTag( &e->s, RS_DimTag( from ) );
}

static void RS_DimRefresh( void ) {
	int i;

	rsDimActive = qfalse;
	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t *e = &g_entities[i];
		if ( e->inuse && e->client && ( RS_DuelIsolated( e ) || RS_IsGhost( e ) || RS_AdminVanished( i ) || RS_ArenaOf( e ) != RS_DIM_MAIN ) ) {
			rsDimActive = qtrue;
			return;
		}
	}
}

static qboolean RS_Overlaps( const gentity_t *a, const gentity_t *b ) {
	int i;

	for ( i = 0; i < 3; i++ ) {
		if ( a->client->ps.origin[i] + a->r.mins[i] > b->client->ps.origin[i] + b->r.maxs[i] + 1.0f )
			return qfalse;
		if ( a->client->ps.origin[i] + a->r.maxs[i] < b->client->ps.origin[i] + b->r.mins[i] - 1.0f )
			return qfalse;
	}
	return qtrue;
}

/*
===========================================================================
Arena (1.3.1)
===========================================================================
*/

static qboolean RS_ArenaMode( void ) {
	return ( rsParams.rs_enable && rsParams.rs_arena && ( level.gametype == GT_FFA || level.gametype == GT_TEAM ) ) ? qtrue : qfalse;
}

static qboolean RS_IsPlaying( const gentity_t *e ) {
	return ( e->inuse && e->client && e->client->pers.connected == CON_CONNECTED && e->client->sess.sessionTeam != TEAM_SPECTATOR ) ? qtrue : qfalse;
}

// o bot que chega já vai atrás da pessoa mais perto (senão só a acharia de frente ou pelo barulho)
static void RS_ArenaBotFoe( gentity_t *bot ) {
	gentity_t	*foe = NULL;
	float		bestDist = 0.0f;
	int			i;

	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t	*e = &g_entities[i];
		float		d;

		if ( !RS_IsPlaying( e ) || ( e->r.svFlags & SVF_BOT ) || e->health <= 0 || OnSameTeam( bot, e ) || !RS_SameDim( bot, e ) )
			continue;
		d = Distance( e->client->ps.origin, bot->client->ps.origin );
		if ( !foe || d < bestDist ) {
			foe = e;
			bestDist = d;
		}
	}
	RS_BotSetEnemy( bot - g_entities, foe );
}

// bots que estão nesta dimensão, menos quem está em duelo
static int RS_ArenaBotsIn( int dim ) {
	int i, n = 0;

	for ( i = 0; i < level.maxclients; i++ )
		if ( RS_IsPlaying( &g_entities[i] ) && ( g_entities[i].r.svFlags & SVF_BOT ) && !g_entities[i].client->ps.duelInProgress && g_entities[i].client->pers.rsDim == dim )
			n++;
	return n;
}

static void RS_ArenaMove( gentity_t *ent, int dim, int bots ) {
	gclient_t	*c = ent->client;
	const int	from = c->pers.rsDim;
	int			i;

	if ( from == dim )
		return;
	RS_GrappleDrop( ent );
	c->pers.rsDim = dim;
	c->rsLastFight = 0;
	RS_DimRefresh();	// antes de tudo: sem isto, na primeira troca o RS_SameDim ainda não separa ninguém
	if ( ent->r.svFlags & SVF_BOT )
		RS_ArenaBotFoe( ent );
	else
		trap->SendServerCommand( ent - g_entities, va( "rsd dim %d %d %d", dim, bots, RS_ArenaBotsIn( from ) - bots ) );	// quantos vão e quantos ficam
	if ( RS_IsPlaying( ent ) && ent->health > 0 )
		c->ps.stats[STAT_RS_FLAGS2] |= RS_FLAG2_GHOST;	// pode haver alguém neste ponto do outro lado
	for ( i = 0; i < level.maxclients; i++ )	// os bots que ficaram largam quem saiu
		if ( g_entities[i].inuse && g_entities[i].client && ( g_entities[i].r.svFlags & SVF_BOT ) && RS_BotEnemyOf( i ) == ent && !RS_SameDim( &g_entities[i], ent ) )
			RS_BotSetEnemy( i, NULL );
	RS_DimRefresh();
}

// leva os n bots livres mais perto de quem pediu
static int RS_ArenaTakeBots( gentity_t *ent, int dim, int n ) {
	int took = 0;

	while ( took < n ) {
		gentity_t	*best = NULL;
		float		bestDist = 0.0f;
		int			i;

		for ( i = 0; i < level.maxclients; i++ ) {
			gentity_t	*b = &g_entities[i];
			float		d;

			if ( !RS_IsPlaying( b ) || !( b->r.svFlags & SVF_BOT ) || b->client->ps.duelInProgress || b->client->pers.rsDim == dim )
				continue;
			d = Distance( b->client->ps.origin, ent->client->ps.origin );
			if ( !best || d < bestDist ) {
				best = b;
				bestDist = d;
			}
		}
		if ( !best )
			break;
		RS_ArenaMove( best, dim, 0 );
		took++;
	}
	return took;
}

// 1.3.4: quem administra muda alguém de dimensão, sem as esperas de /rs_dim
qboolean RS_AdminDim( gentity_t *ent, int dim ) {
	if ( !RS_ArenaMode() )
		return qfalse;
	if ( ent->client->pers.rsDim != dim )
		RS_ArenaMove( ent, dim, 0 );
	return qtrue;
}

/*
A cada quadro, e a configstring. Os bots ficam onde estão: só trocam quando alguém
os leva. Segui-los sozinhos (rs_arenaBots 2) faz a Arena parecer igual à Principal
para quem joga só com bots. Sem ninguém no servidor, todos voltam à Principal.
*/
static void RS_ArenaFrame( void ) {
	static int	nextBots;
	unsigned	mask = 0;
	int			i, people[2] = { 0, 0 };
	qboolean	anyone = qfalse;
	const qboolean on = RS_ArenaMode();

	if ( nextBots > level.time + 2000 )
		nextBots = 0;		// mapa novo
	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t *e = &g_entities[i];
		if ( !e->inuse || !e->client )
			continue;
		if ( !on && e->client->pers.rsDim != RS_DIM_MAIN && !e->client->ps.duelInProgress )
			RS_ArenaMove( e, RS_DIM_MAIN, 0 );	// desligaram a Arena
		if ( !( e->r.svFlags & SVF_BOT ) )
			anyone = qtrue;
		if ( RS_IsPlaying( e ) && !( e->r.svFlags & SVF_BOT ) )
			people[e->client->pers.rsDim == RS_DIM_ARENA ? 1 : 0]++;
	}
	if ( on && level.time >= nextBots && ( !anyone || ( rsParams.rs_arenaBots >= 2 && !people[0] != !people[1] ) ) ) {
		const int to = people[1] ? RS_DIM_ARENA : RS_DIM_MAIN;

		nextBots = level.time + 500;
		for ( i = 0; i < level.maxclients; i++ ) {
			gentity_t *e = &g_entities[i];
			if ( RS_IsPlaying( e ) && ( e->r.svFlags & SVF_BOT ) && !e->client->ps.duelInProgress )
				RS_ArenaMove( e, to, 0 );
		}
	}
	for ( i = 0; i < level.maxclients; i++ )
		if ( g_entities[i].inuse && g_entities[i].client && RS_ArenaOf( &g_entities[i] ) == RS_DIM_ARENA )
			mask |= 1u << i;
	if ( mask != rsArenaMask ) {
		rsArenaMask = mask;
		trap->SetConfigstring( CS_RS_ARENA, va( "%x", mask ) );
	}
}

/*
/rs_dim [arena | principal] [bots]: sem nada, troca. Com um número, leva junto
esses tantos bots (e, se a pessoa já está lá, só os bots vão).
*/
void Cmd_RsDim_f( gentity_t *ent ) {
	char		arg[32];
	const int	me = ent - g_entities;
	int			to, bots = 0, left = 0;

	if ( !RS_ArenaMode() ) {
		trap->SendServerCommand( me, "rsd nodim" );
		return;
	}
	to = ent->client->pers.rsDim == RS_DIM_ARENA ? RS_DIM_MAIN : RS_DIM_ARENA;
	if ( trap->Argc() > 1 ) {
		trap->Argv( 1, arg, sizeof( arg ) );
		if ( !Q_stricmpn( arg, "ar", 2 ) || !strcmp( arg, "1" ) )
			to = RS_DIM_ARENA;
		else if ( !Q_stricmpn( arg, "pr", 2 ) || !Q_stricmpn( arg, "ma", 2 ) || !strcmp( arg, "0" ) )
			to = RS_DIM_MAIN;
		else {
			trap->SendServerCommand( me, "rsd dimhelp" );
			return;
		}
	}
	if ( trap->Argc() > 2 && rsParams.rs_arenaBots ) {
		trap->Argv( 2, arg, sizeof( arg ) );
		bots = Com_Clampi( 0, MAX_CLIENTS, atoi( arg ) );
	}

	if ( ent->client->pers.rsDim != to ) {
		if ( ent->client->ps.duelInProgress ) {
			trap->SendServerCommand( me, "rsd dimduel" );
			return;
		}
		if ( RS_IsPlaying( ent ) && ent->health > 0 ) {
			const int foe = ent->client->rsLastFoe - 1;

			// lutar com um bot não prende ninguém, como no desafio de duelo
			if ( rsParams.rs_arenaCalm > 0 && ent->client->rsLastFight && !( foe >= 0 && foe < MAX_CLIENTS && ( g_entities[foe].r.svFlags & SVF_BOT ) ) )
				left = ent->client->rsLastFight + rsParams.rs_arenaCalm - level.time;
			if ( left < ent->client->pers.rsDimNext - level.time )
				left = ent->client->pers.rsDimNext - level.time;
		}
		if ( left > 0 ) {
			trap->SendServerCommand( me, va( "rsd dimwait %d", left ) );
			return;
		}
		ent->client->pers.rsDimNext = level.time + 3000;
		if ( bots )
			left = RS_ArenaBotsIn( 1 - to );	// quantos vão, para o aviso
		RS_ArenaMove( ent, to, Q_min( bots, left ) );
		if ( bots )
			RS_ArenaTakeBots( ent, to, bots );
	}
	else if ( bots )
		trap->SendServerCommand( me, va( "rsd dimbots %d", RS_ArenaTakeBots( ent, to, bots ) ) );
}

// começo de cada quadro do servidor
void RS_DimFrame( void ) {
	int i, j;

	rsActor = 0;
	for ( i = 0; i < level.maxclients; i++ ) {
		gentity_t *a = &g_entities[i];

		if ( a->inuse && a->client && ( a->r.svFlags & SVF_BOT ) )
			RS_DuelBotAnswer( a );
		if ( a->inuse && a->client )
			RS_DuelRefill( a );
		if ( a->inuse && a->client && RS_AdminVanished( i ) ) {	// 1.3.4: quem o vê também o atravessa
			a->client->ps.stats[STAT_RS_FLAGS2] |= RS_FLAG2_GHOST;
			continue;
		}
		if ( !a->inuse || !a->client || !RS_IsGhost( a ) )
			continue;
		for ( j = 0; j < level.num_entities; j++ ) {
			gentity_t *b = &g_entities[j];
			if ( b != a && b->inuse && b->client && b->health > 0 && ( b->r.contents & CONTENTS_BODY ) && RS_SameDim( a, b ) && RS_Overlaps( a, b ) )
				break;
		}
		if ( j == level.num_entities || a->health <= 0 )
			a->client->ps.stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_GHOST;
	}
	RS_ArenaFrame();	// 1.3.1
	RS_DimRefresh();
}

// fim do quadro: tiros, sabres soltos, minas e o que mais tiver dono
void RS_DimEndFrame( void ) {
	int i;

	for ( i = MAX_CLIENTS; i < level.num_entities; i++ ) {
		gentity_t *e = &g_entities[i];
		if ( !e->inuse || e->client || e->s.eType == ET_NPC || e->s.eType == ET_BODY || e->s.eType >= ET_EVENTS )
			continue;
		RS_PackDimTag( &e->s, RS_DimTag( e ) );
	}
	// 1.3.4: quem está invisível, e o que é dele, só vai para quem administra
	for ( i = 0; i < level.num_entities; i++ ) {
		gentity_t *e = &g_entities[i];
		if ( e->inuse && ( i >= MAX_CLIENTS || e->client ) && e->s.eType != ET_NPC )
			RS_AdminVeil( e, i < MAX_CLIENTS ? i : RS_UnpackDimTag( &e->s ) - 1 );
	}
	rsActor = 0;
}

/*
===========================================================================
Duelo
===========================================================================
*/

// alguém bateu ou apanhou (de jogador ou NPC)
void RS_DuelMarkFight( gentity_t *a, gentity_t *b ) {
	if ( !a || !b || a == b || !a->client || !b->client )
		return;
	a->client->rsLastFight = b->client->rsLastFight = level.time;
	a->client->rsLastFoe = b->s.number + 1;
	b->client->rsLastFoe = a->s.number + 1;
}

// ms que ainda faltam sem lutar para poder duelar
static int RS_DuelCalmLeft( const gentity_t *ent ) {
	int left;

	if ( !rsParams.rs_enable || rsParams.rs_duelCalm <= 0 || !ent->client->rsLastFight )
		return 0;
	left = ent->client->rsLastFight + rsParams.rs_duelCalm - level.time;
	return left > 0 ? left : 0;
}

// desafiar ou aceitar: qfalse se lutou há pouco (e avisa quanto falta)
qboolean RS_DuelMayEngage( gentity_t *ent, gentity_t *challenged ) {
	const int left = RS_DuelCalmLeft( ent );

	if ( !left || ( ent->r.svFlags & SVF_BOT ) )
		return qtrue;
	if ( rsParams.rs_duelBots && challenged && ( challenged->r.svFlags & SVF_BOT ) && ent->client->rsLastFoe == challenged->s.number + 1 )
		return qtrue;	// o bot não para de lutar para esperar: vale desafiá-lo no meio da luta com ele
	if ( ent->client->rsCalmNotice <= level.time && !( ent->r.svFlags & SVF_BOT ) ) {
		ent->client->rsCalmNotice = level.time + 500;
		trap->SendServerCommand( ent - g_entities, va( "rsd calm %d", left ) );
	}
	return qfalse;
}

// desafiou um bot: ele aceita dali a pouco
void RS_DuelChallenged( gentity_t *ent, gentity_t *challenged ) {
	if ( rsParams.rs_enable && rsParams.rs_duelBots && ( challenged->r.svFlags & SVF_BOT )
		&& !( ent->r.svFlags & SVF_BOT ) && !challenged->client->ps.duelInProgress ) {
		challenged->client->rsBotAnswer = level.time + 700;
		challenged->client->rsBotAnswerTo = ent->s.number;
	}
}

static void RS_DuelBotAnswer( gentity_t *bot ) {
	const int	foe = bot->client->rsBotAnswerTo;
	gentity_t	*who = ( foe >= 0 && foe < MAX_CLIENTS ) ? &g_entities[foe] : NULL;
	vec3_t		saved, dir;

	if ( !bot->client->rsBotAnswer || bot->client->rsBotAnswer > level.time )
		return;
	bot->client->rsBotAnswer = 0;
	if ( bot->health <= 0 || bot->client->ps.duelInProgress || !who || !who->inuse || !who->client
		|| who->client->ps.duelIndex != bot->s.number || who->client->ps.duelTime < level.time || who->client->ps.duelInProgress )
		return;
	// o comando aceita quem está na mira
	VectorCopy( bot->client->ps.viewangles, saved );
	VectorSubtract( who->client->ps.origin, bot->client->ps.origin, dir );
	vectoangles( dir, bot->client->ps.viewangles );
	Cmd_EngageDuel_f( bot );
	VectorCopy( saved, bot->client->ps.viewangles );
}

// desafiado, o bot só espera para aceitar: nada de golpear nesse meio tempo (1.3.3)
void RS_DuelBotWaits( gentity_t *ent, usercmd_t *ucmd ) {
	if ( rsParams.rs_enable && ent->client->rsBotAnswer > level.time )
		ucmd->buttons &= ~( BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCEPOWER | BUTTON_FORCEGRIP | BUTTON_FORCE_LIGHTNING | BUTTON_FORCE_DRAIN | BUTTON_RS_KICK );
}

/*
A vida enche durante a contagem (rs_duelHeal, 1.3.3; pedido do Bruno). Quem aceitou logo
depois de apanhar, ou no mesmo quadro de um golpe, entrava no duelo quase morto. Se o
duelo é cancelado, cada um volta com a vida de antes (RS_DuelCancelled).
*/
static void RS_DuelRefill( gentity_t *ent ) {
	gclient_t	*c = ent->client;
	const int	from = c->rsDuelRefill - 1, full = c->ps.stats[STAT_MAX_HEALTH];
	int			now = full;

	if ( !c->rsDuelRefill )
		return;
	if ( !c->ps.duelInProgress || ent->health <= 0 ) {
		c->rsDuelRefill = 0;
		return;
	}
	if ( RS_DuelPreparing( &c->ps, level.time ) ) {
		const int past = RS_DUEL_PREPARE - ( c->ps.duelTime - level.time );

		if ( past < RS_DUEL_PREPARE - RS_DUEL_FULL )
			now = from + ( full - from ) * past / ( RS_DUEL_PREPARE - RS_DUEL_FULL );
	}
	else
		c->rsDuelRefill = 0;	// começou: a última conferência
	if ( ent->health < now )
		ent->health = c->ps.stats[STAT_HEALTH] = now;
}

static void RS_DuelTell( gentity_t *ent, const char *what, gentity_t *opp ) {
	const int me = ent - g_entities, him = opp ? opp - g_entities : -1;

	trap->SendServerCommand( me, va( "rsd %s %d %d %d", what, him,
		him >= 0 && him < MAX_CLIENTS ? rsWins[me][him] : 0, him >= 0 && him < MAX_CLIENTS ? rsWins[him][me] : 0 ) );
}

/*
1.3.3: a janela do desafio. Só quem tem o cliente do Resolve a desenha (ele manda
rs_styleMain no userinfo); os outros continuam com o aviso do JKA.
*/
qboolean RS_DuelAskWindow( gentity_t *to, const char *what, gentity_t *who ) {
	char info[MAX_INFO_STRING];

	if ( to->r.svFlags & SVF_BOT )
		return qtrue;
	trap->GetUserinfo( to - g_entities, info, sizeof( info ) );
	if ( !rsParams.rs_enable || !Info_ValueForKey( info, "rs_styleMain" )[0] )
		return qfalse;
	trap->SendServerCommand( to - g_entities, va( "rsd %s %d", what, (int)( who - g_entities ) ) );
	return qtrue;
}

void RS_DuelStart( gentity_t *a, gentity_t *b ) {
	gentity_t	*who[2];
	int			i;

	if ( !rsParams.rs_enable )
		return;
	who[0] = a;
	who[1] = b;
	for ( i = 0; i < 2; i++ ) {
		gclient_t *c = who[i]->client;
		if ( who[i]->r.svFlags & SVF_BOT )
			RS_BotSetEnemy( who[i] - g_entities, who[1 - i] );
		c->rsDuelHealth = who[i]->health;
		c->rsDuelArmor = c->ps.stats[STAT_ARMOR];
		c->ps.stats[STAT_RS_FLAGS2] &= ~RS_FLAG2_GHOST;
		RS_DuelTell( who[i], "start", who[1 - i] );
	}
	RS_DimRefresh();
}

static void RS_DuelLeave( gentity_t *ent ) {
	if ( ent->health > 0 && rsParams.rs_duelIsolate )
		ent->client->ps.stats[STAT_RS_FLAGS2] |= RS_FLAG2_GHOST;	// RS_DimFrame tira quando ninguém estiver encostado
}

/*
ent venceu opp (ou empataram, se os dois morreram). O JKA já devolve a vida toda e a proteção
de g_spawnInvulnerability a quem vence; aqui entram escudo, Força e Postura. Devolve qtrue se o
aviso do JKA no meio da tela de todo mundo não deve sair: com vários duelos, ele atrapalharia.
*/
qboolean RS_DuelWon( gentity_t *ent, gentity_t *opp ) {
	const int	a = ent - g_entities, b = opp - g_entities;
	qboolean	won = ( ent->health > 0 && ent->client->ps.stats[STAT_HEALTH] > 0 ) ? qtrue : qfalse;

	if ( !rsParams.rs_enable )
		return qfalse;
	if ( won ) {
		if ( a < MAX_CLIENTS && b < MAX_CLIENTS )
			rsWins[a][b]++;
		if ( ent->client->ps.stats[STAT_ARMOR] < ent->client->rsDuelArmor )
			ent->client->ps.stats[STAT_ARMOR] = ent->client->rsDuelArmor;
		if ( ent->client->ps.fd.forcePower < ent->client->ps.fd.forcePowerMax )
			ent->client->ps.fd.forcePower = ent->client->ps.fd.forcePowerMax;
		if ( !RS_PostureBroken( &ent->client->ps ) )
			ent->client->ps.stats[STAT_RS_POSTURE] = 0;
	}
	ent->client->rsLastFight = opp->client->rsLastFight = 0;	// a luta do duelo não conta como combate
	RS_DuelTell( ent, won ? "win" : "draw", opp );
	RS_DuelTell( opp, won ? "lose" : "draw", ent );
	RS_DuelLeave( ent );
	RS_DimRefresh();

	if ( won )
		trap->SendServerCommand( -1, va( "print \"%s" S_COLOR_WHITE " %s %s" S_COLOR_WHITE "!\n\"", ent->client->pers.netname, G_GetStringEdString( "MP_SVGAME", "PLDUELWINNER" ), opp->client->pers.netname ) );
	return qtrue;
}

/*
Desafio aceito. Quem estava no meio de um golpe (ou com um golpe engatado, a
guarda erguida, a postura alta) larga tudo: a contagem é a mesma para os dois
e o duelo começa do zero. O resto fica com RS_DuelPreparing: o pmove ignora os
botões e o G_Damage ignora o que ainda estava no ar.
*/
void RS_DuelPrepare( gentity_t *a, gentity_t *b ) {
	gentity_t	*who[2];
	int			i;

	if ( !rsParams.rs_enable )
		return;
	who[0] = a;
	who[1] = b;
	for ( i = 0; i < 2; i++ ) {
		playerState_t *ps = &who[i]->client->ps;

		RS_GrappleDrop( who[i] );
		who[i]->client->rsHookFall = qfalse;
		ps->duelTime = level.time + RS_DUEL_PREPARE;
		ps->saberMove = LS_READY;
		ps->saberBlocked = BLOCKED_NONE;
		ps->saberBlocking = 0;
		ps->torsoTimer = 0;
		if ( ps->groundEntityNum != ENTITYNUM_NONE )
			ps->legsTimer = 0;
		if ( ps->weaponTime > 400 )
			ps->weaponTime = 400;
		ps->stats[STAT_RS_SWING] = 0;
		ps->stats[STAT_RS_BREAK] = 0;
		ps->stats[STAT_RS_POSTURE] = 0;
		if ( ps->stats[STAT_RS_GUARD] > 0 )
			ps->stats[STAT_RS_GUARD] = -1;
		ps->stats[STAT_RS_FLAGS] &= ( RS_FLAG_BTN_BLOCK | RS_FLAG_BTN_FEINT );
		ps->stats[STAT_RS_FLAGS2] &= ~( RS_FLAG2_SWINGBLOCK | RS_FLAG2_GUARDWAIT | RS_FLAG2_PISTOLAIM );
		who[i]->client->rs.openEnd = 0;
		who[i]->client->rsDuelRefill = rsParams.rs_duelHeal ? 1 + who[i]->health : 0;
	}
}

// duelo interrompido: cada um volta com a vida e o escudo de antes. opp é NULL se saiu do
// servidor ou virou espectador. Devolve qtrue se o aviso do JKA para o servidor inteiro não deve sair.
qboolean RS_DuelCancelled( gentity_t *ent, gentity_t *opp ) {
	gentity_t	*who[2];
	int			i;

	if ( !rsParams.rs_enable )
		return qfalse;
	who[0] = ent;
	who[1] = opp;
	for ( i = 0; i < 2; i++ ) {
		gentity_t *e = who[i];
		if ( !e || !e->inuse || !e->client )
			continue;
		if ( e->health > 0 && e->client->rsDuelHealth > 0 ) {
			e->health = e->client->ps.stats[STAT_HEALTH] = e->client->rsDuelHealth;
			e->client->ps.stats[STAT_ARMOR] = e->client->rsDuelArmor;
		}
		e->client->rsDuelHealth = 0;
		e->client->rsDuelRefill = 0;
		e->client->rsLastFight = 0;
		RS_DuelTell( e, "cancel", who[1 - i] && who[1 - i]->inuse ? who[1 - i] : NULL );
		RS_DuelLeave( e );
	}
	RS_DimRefresh();
	return qtrue;
}

qboolean RS_DuelTooFar( float dist ) {
	if ( !rsParams.rs_enable )
		return dist >= 1024 ? qtrue : qfalse;
	return ( rsParams.rs_duelDistance > 0 && dist >= rsParams.rs_duelDistance ) ? qtrue : qfalse;
}

/*
Entrou no servidor agora (não vale para troca de mapa): zera as vitórias desse lugar e avisa o
cliente, que manda a mensagem automática de entrada, se houver.
*/
void RS_ClientFirstConnect( int clientNum ) {
	int i;

	if ( clientNum < 0 || clientNum >= MAX_CLIENTS )
		return;
	for ( i = 0; i < MAX_CLIENTS; i++ )
		rsWins[clientNum][i] = rsWins[i][clientNum] = 0;
	level.clients[clientNum].pers.rsHello = qtrue;
}

void RS_ClientBegin( gentity_t *ent ) {
	if ( !ent->client->pers.rsHello || ( ent->r.svFlags & SVF_BOT ) )
		return;
	ent->client->pers.rsHello = qfalse;
	trap->SendServerCommand( ent - g_entities, "rsd hello" );
}
