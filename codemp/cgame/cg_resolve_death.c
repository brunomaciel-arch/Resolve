/*
===========================================================================
RESOLVE — morte: corpo solto (ragdoll) e corte quente (1.0.4)

Ragdoll
  O motor do JKA já tem um ragdoll, que o jogo só ligava pela cvar broadsword
  (desligada de fábrica) e só quando o corpo batia em alguma coisa. Aqui ele
  entra sempre, logo depois do começo da animação de morte, e o corpo recebe um
  empurrão na direção da lâmina que matou (ou da velocidade do corpo, em
  explosões e na Força). Só vale para quem já morreu, e só para o esqueleto
  humano: nos outros esqueletos continua a animação de morte.
  É só desenho: o corpo não bloqueia ninguém, e nada disso vai ao servidor.

  O cálculo do motor anda um passo por chamada, sem olhar o relógio. Por isso
  CG_RsRagSkip limita os passos (100 por segundo): o corpo cai na mesma
  velocidade a 60 ou a 250 quadros por segundo, e fica parado quando o jogo
  está congelado (Photo mode).

Corte quente
  No desmembramento, os dois lados do corte brilham e esfriam em alguns
  segundos, com um pouco de fumaça. Sem sangue. O pedaço cortado gira no ar.

Licença: GPLv2, a mesma do OpenJK.
===========================================================================
*/

// RESOLVE: arquivo novo do mod

#include "cg_local.h"
#include "cg_resolve.h"

#define RS_RAG_DELAY		220		// ms de animação de morte antes de soltar o corpo
#define RS_RAG_DELAY_HARD	120		// golpe decisivo
#define RS_RAG_KICK_MS		160		// duração do empurrão
#define RS_RAG_KICK			170.0f	// empurrão total, na escala de velocidade do ragdoll
#define RS_RAG_STEP			10		// ms mínimos entre passos do cálculo
#define RS_RAG_WINDOW		2500	// ms em que um corpo costuma assentar
#define RS_RAG_MAX			8		// corpos caindo ao mesmo tempo
#define RS_RAG_SETTLE		3000	// 1.3.2: depois disso, parado, o corpo não é mais calculado
#define RS_RAG_FAR			1500.0f	// mais longe que isso, fica a animação de morte do JKA
#define RS_CUT_MS			4000	// tempo para o corte esfriar

typedef enum { RS_LIFE_UNSEEN, RS_LIFE_ALIVE, RS_LIFE_DYING, RS_LIFE_RAG, RS_LIFE_SKIP } rsLife_t;

typedef struct {
	rsLife_t	life;
	int			lastAlive;
	int			deathTime;
	int			ragStart;
	int			lastStep;
	int			lastKick;
	int			stillSince;	// 1.3.2: desde quando está parado
	vec3_t		stillOrg;
	int			hardTime;	// golpe decisivo recebido
	float		force;		// força do empurrão (1 = golpe normal)
	vec3_t		dir;
} rsDeath_t;

typedef struct {
	int			time;		// 0 = nenhum corte
	int			owner;
	int			stubBolt;
	int			nextSmoke;
	float		spin;
} rsCut_t;

static rsDeath_t	rsDeath[MAX_GENTITIES];
static rsCut_t		rsCuts[MAX_GENTITIES];
static int			rsRagStarts[RS_RAG_MAX];
static qhandle_t	rsShCut;

void CG_RsDeathRegister( void ) {
	memset( rsDeath, 0, sizeof( rsDeath ) );
	memset( rsCuts, 0, sizeof( rsCuts ) );
	memset( rsRagStarts, 0, sizeof( rsRagStarts ) );
	rsShCut = trap->R_RegisterShader( "gfx/rs/saber_glow" );
}

/*
rs_ragdoll manda; broadsword é a cvar do motor que libera o cálculo, então fica
ligada enquanto rs_ragdoll estiver ligada.
*/
qboolean CG_RsRagAllowed( void ) {
	if ( !rs_ragdoll.integer )
		return qfalse;
	if ( !broadsword.integer ) {
		trap->Cvar_Set( "broadsword", "1" );
		trap->Cvar_Update( &broadsword );
	}
	return qtrue;
}

void CG_RsDecisiveHit( int entNum ) {
	if ( entNum >= 0 && entNum < MAX_GENTITIES )
		rsDeath[entNum].hardTime = cg.time;
}

// de onde veio o golpe que matou: a lâmina mais rápida perto do corpo, ou a velocidade do próprio corpo
static void RsDeathPush( centity_t *cent, rsDeath_t *d ) {
	int		i;
	float	best = 0.0f, sp;
	vec3_t	tip, vel, away;

	VectorClear( d->dir );
	d->force = 0.0f;

	for ( i = 0; cg.snap && i <= cg.snap->numEntities; i++ ) {
		int n = ( i == cg.snap->numEntities ) ? cg.snap->ps.clientNum : cg.snap->entities[i].number;
		centity_t *e = &cg_entities[n];
		if ( n == cent->currentState.number || ( e->currentState.eType != ET_PLAYER && e->currentState.eType != ET_NPC ) )
			continue;
		if ( DistanceSquared( e->lerpOrigin, cent->lerpOrigin ) > 220 * 220 && !e->currentState.saberInFlight )
			continue;
		if ( !CG_RsBladeMotion( n, tip, vel ) || Distance( tip, cent->lerpOrigin ) > 110.0f )
			continue;
		sp = VectorLength( vel );
		if ( sp <= best || sp < 80.0f )
			continue;
		best = sp;
		VectorScale( vel, 0.65f / sp, d->dir );
		// um corte de lado também empurra para longe de quem bateu
		VectorSubtract( cent->lerpOrigin, e->lerpOrigin, away );
		away[2] = 0;
		VectorNormalize( away );
		VectorMA( d->dir, 0.6f, away, d->dir );
	}
	if ( best > 0.0f )
		d->force = Com_Clamp( 0.6f, 1.3f, best / 900.0f );

	// explosão, Força, queda: vai com o corpo
	sp = VectorLength( cent->currentState.pos.trDelta );
	if ( sp > 220.0f && ( best <= 0.0f || sp > 420.0f ) ) {
		VectorScale( cent->currentState.pos.trDelta, 1.0f / sp, d->dir );
		d->force = Com_Clamp( 0.4f, 1.5f, sp / 400.0f );
	}
	d->dir[2] = Com_Clamp( -0.15f, 0.35f, d->dir[2] );
	if ( VectorNormalize( d->dir ) < 0.01f )
		d->force = 0.0f;
}

// chamado todo quadro para cada personagem desenhado: percebe o instante da morte
void CG_RsDeathTrack( centity_t *cent ) {
	rsDeath_t *d = &rsDeath[cent->currentState.number];

	if ( cg.time < d->lastAlive || cg.time < d->deathTime )
		memset( d, 0, sizeof( *d ) );	// demo que voltou, partida nova
	if ( !( cent->currentState.eFlags & EF_DEAD ) ) {
		d->life = RS_LIFE_ALIVE;
		d->lastAlive = cg.time;
		return;
	}
	if ( d->life == RS_LIFE_ALIVE ) {
		if ( cg.time - d->lastAlive > 400 ) {	// morreu longe daqui
			d->life = RS_LIFE_SKIP;
			return;
		}
		d->life = RS_LIFE_DYING;
		d->deathTime = cg.time;
		d->ragStart = 0;
		RsDeathPush( cent, d );
		if ( cg.time - d->hardTime < 300 && d->hardTime )
			d->force *= 1.5f;
	}
}

// corpos demais caindo juntos: os próximos esperam a vez (a animação de morte segue enquanto isso)
static qboolean RsRagSlot( void ) {
	int i;
	for ( i = 0; i < RS_RAG_MAX; i++ ) {
		if ( !rsRagStarts[i] || cg.time < rsRagStarts[i] || cg.time - rsRagStarts[i] > RS_RAG_WINDOW ) {
			rsRagStarts[i] = cg.time;
			return qtrue;
		}
	}
	return qfalse;
}

// hora de soltar o corpo?
qboolean CG_RsRagNow( centity_t *cent ) {
	rsDeath_t *d = &rsDeath[cent->currentState.number];

	if ( cent->currentState.eType == ET_BODY )
		return qfalse;		// corpo deixado para trás: só continua se já estava solto
	CG_RsDeathTrack( cent );
	if ( d->life != RS_LIFE_DYING )
		return qfalse;
	if ( cg.time - d->deathTime < ( d->hardTime && d->deathTime - d->hardTime < 300 ? RS_RAG_DELAY_HARD : RS_RAG_DELAY ) )
		return qfalse;
	if ( DistanceSquared( cent->lerpOrigin, cg.refdef.vieworg ) > RS_RAG_FAR * RS_RAG_FAR ) {
		d->life = RS_LIFE_SKIP;
		return qfalse;
	}
	if ( !RsRagSlot() )
		return qfalse;
	return qtrue;
}

// o corpo entrou no ragdoll agora (por aqui ou pelas regras antigas do JKA)
void CG_RsRagBegin( centity_t *cent ) {
	rsDeath_t *d = &rsDeath[cent->currentState.number];
	d->ragStart = cg.time;
	d->lastStep = -1;
	d->lastKick = cg.time;
	d->stillSince = cg.time;
	VectorCopy( cent->lerpOrigin, d->stillOrg );
	if ( cent->currentState.eType == ET_BODY )
		d->force = 0.0f;
	d->life = RS_LIFE_RAG;
}

// qtrue = ainda não é hora de outro passo do cálculo (jogo congelado ou quadros muito rápidos)
qboolean CG_RsRagSkip( centity_t *cent ) {
	rsDeath_t *d = &rsDeath[cent->currentState.number];
	if ( d->lastStep > 0 && cg.time >= d->lastStep && cg.time - d->lastStep < RS_RAG_STEP )
		return qtrue;
	// 1.3.2: já assentou. Cada corpo solto custa dezenas de colisões por quadro enquanto existir, e
	// com muitos bots há sempre vários no chão. Se algo o mover (elevador, empurrão), volta a calcular.
	if ( cg.time < d->stillSince || DistanceSquared( cent->lerpOrigin, d->stillOrg ) > 1.0f ) {
		d->stillSince = cg.time;
		VectorCopy( cent->lerpOrigin, d->stillOrg );
	}
	if ( cg.time - d->ragStart > RS_RAG_SETTLE && cg.time - d->stillSince > 1000 && !( cent->currentState.eFlags & EF_RAG ) ) {
		d->lastStep = cg.time;
		return qtrue;
	}
	d->lastStep = cg.time;
	return qfalse;
}

// empurrão, distribuído nos primeiros instantes e mais forte no tronco e na cabeça
void CG_RsRagKick( centity_t *cent ) {
	static const struct { const char *bone; float k; } bones[] = {
		{ "thoracic", 1.0f }, { "ceyebrow", 0.9f }, { "rhand", 0.8f }, { "lhand", 0.8f }, { "rradiusX", 0.7f }, { "lradiusX", 0.7f },
		{ "rfemurX", 0.5f }, { "lfemurX", 0.5f }, { "rtibia", 0.35f }, { "ltibia", 0.35f }, { "rtalus", 0.25f }, { "ltalus", 0.25f }
	};
	rsDeath_t	*d = &rsDeath[cent->currentState.number];
	int			from, to, i;
	float		a, b, amount;
	vec3_t		v;

	if ( d->life != RS_LIFE_RAG || d->force <= 0.0f || rs_ragdollPush.value <= 0.0f )
		return;
	from = d->lastKick - d->ragStart;
	to = cg.time - d->ragStart;
	if ( to <= from || from >= RS_RAG_KICK_MS )
		return;
	d->lastKick = cg.time;
	if ( to > RS_RAG_KICK_MS )
		to = RS_RAG_KICK_MS;
	// parte do empurrão que cabe neste quadro: forte no começo, zero no fim (a soma dá sempre 1)
	a = from / (float)RS_RAG_KICK_MS;
	b = to / (float)RS_RAG_KICK_MS;
	amount = ( 1.0f - a ) * ( 1.0f - a ) - ( 1.0f - b ) * ( 1.0f - b );
	amount *= RS_RAG_KICK * d->force * Com_Clamp( 0.0f, 3.0f, rs_ragdollPush.value );
	for ( i = 0; i < (int)ARRAY_LEN( bones ); i++ ) {
		VectorScale( d->dir, amount * bones[i].k, v );
		trap->G2API_RagEffectorKick( cent->ghoul2, bones[i].bone, v );
	}
}

// ---------------------------------------------------------------- desmembramento
void CG_RsLimbMade( centity_t *limb, centity_t *owner, int stubBolt ) {
	rsCut_t *c = &rsCuts[limb->currentState.number];
	c->time = cg.time ? cg.time : 1;
	c->owner = owner->currentState.number;
	c->stubBolt = stubBolt;
	c->nextSmoke = cg.time + 250;
	c->spin = ( limb->currentState.number & 1 ) ? 360.0f : -360.0f;
	if ( limb->currentState.modelGhoul2 == G2_MODELPART_RHAND )
		c->spin *= 2.0f;
	else if ( limb->currentState.modelGhoul2 == G2_MODELPART_WAIST )
		c->spin = 0.0f;		// o tronco inteiro cai, não rodopia
	// o dono já estava solto: o pedaço copiado não pode continuar como ragdoll
	if ( owner->isRagging && limb->ghoul2 )
		trap->G2API_SetRagDoll( limb->ghoul2, NULL );
}

// brilho de metal quente: branco-amarelo, laranja, vermelho escuro, apagado
void CG_RsCutColor( float f, vec3_t rgb ) {
	float heat = 1.0f - Com_Clamp( 0.0f, 1.0f, f );
	rgb[0] = Com_Clamp( 0, 1, heat * 1.9f );
	rgb[1] = Com_Clamp( 0, 1, heat * heat * 0.95f );
	rgb[2] = Com_Clamp( 0, 1, ( heat - 0.75f ) * 1.6f );
}

static void RsCutGlow( centity_t *cent, int bolt, float f, float size, qboolean smoke ) {
	mdxaBone_t	m;
	vec3_t		org, dir, rgb;
	refEntity_t	re;
	int			k;

	trap->G2API_GetBoltMatrix( cent->ghoul2, 0, bolt, &m, cent->lerpAngles, cent->lerpOrigin, cg.time, cgs.gameModels, cent->modelScale );
	BG_GiveMeVectorFromMatrix( &m, ORIGIN, org );
	BG_GiveMeVectorFromMatrix( &m, NEGATIVE_Y, dir );
	CG_RsCutColor( f, rgb );
	for ( k = 0; k < 2; k++ ) {		// brilho largo e, menor, o miolo
		memset( &re, 0, sizeof( re ) );
		re.reType = RT_SPRITE;
		re.customShader = rsShCut;
		re.radius = k ? size * 0.55f : size;
		VectorMA( org, 0.5f, dir, re.origin );
		re.shaderRGBA[0] = (byte)( rgb[0] * 255 );
		re.shaderRGBA[1] = (byte)( rgb[1] * 255 );
		re.shaderRGBA[2] = (byte)( rgb[2] * 255 );
		re.shaderRGBA[3] = 255;
		trap->R_AddRefEntityToScene( &re );
	}
	if ( f < 0.35f )
		trap->R_AddLightToScene( org, 50.0f * ( 1.0f - f / 0.35f ), 1.0f, 0.45f, 0.12f );
	if ( smoke )
		trap->FX_PlayEffectID( cgs.effects.mBlasterSmoke, org, dir, -1, -1, qfalse );
}

// chamado a cada quadro para o pedaço cortado
void CG_RsLimbFrame( centity_t *limb ) {
	rsCut_t		*c = &rsCuts[limb->currentState.number];
	centity_t	*owner;
	int			t = cg.time - c->time;
	float		size;

	if ( !c->time || t < 0 ) {
		c->time = 0;
		return;
	}
	// gira no ar e termina sempre na posição em que deve ficar no chão
	if ( t < 900 && c->spin ) {
		float r = 1.0f - t / 900.0f;
		limb->lerpAngles[PITCH] += c->spin * r * r;
	}
	if ( t >= RS_CUT_MS )
		return;

	switch ( limb->currentState.modelGhoul2 ) {
	case G2_MODELPART_WAIST:	size = 7.0f; break;
	case G2_MODELPART_LLEG:
	case G2_MODELPART_RLEG:		size = 5.0f; break;
	case G2_MODELPART_HEAD:		size = 4.0f; break;
	case G2_MODELPART_RHAND:	size = 2.6f; break;
	default:					size = 3.6f; break;
	}
	if ( limb->ghoul2 && limb->bolt4 != -1 )
		RsCutGlow( limb, limb->bolt4, t / (float)RS_CUT_MS, size, qfalse );

	// o lado do corpo, enquanto o dono ainda está lá, morto
	owner = &cg_entities[c->owner];
	if ( owner->currentValid || c->owner == ( cg.snap ? cg.snap->ps.clientNum : -1 ) ) {
		if ( owner->ghoul2 && c->stubBolt != -1 && owner->torsoBolt && ( owner->currentState.eFlags & EF_DEAD ) && !( owner->currentState.eFlags & EF_NODRAW ) ) {
			qboolean smoke = ( t < 1500 && cg.time >= c->nextSmoke ) ? qtrue : qfalse;
			if ( smoke )
				c->nextSmoke = cg.time + 400;
			RsCutGlow( owner, c->stubBolt, t / (float)RS_CUT_MS, size, smoke );
		}
	}
}
